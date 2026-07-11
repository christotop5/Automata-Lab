#include "regex.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *input;
    int pos;
} Parser;

static RegexNode *regex_node(RegexNodeType type) {
    RegexNode *n = calloc(1, sizeof(RegexNode));
    n->type = type;
    return n;
}

static char peek(Parser *p) { return p->input[p->pos]; }
static char next(Parser *p) { return p->input[p->pos++]; }
static bool eof(Parser *p) { return p->input[p->pos] == '\0'; }

static void skip_ws(Parser *p) {
    while (isspace((unsigned char)peek(p))) p->pos++;
}

static RegexNode *parse_expr(Parser *p);
static RegexNode *parse_term(Parser *p);
static RegexNode *parse_factor(Parser *p);
static RegexNode *parse_atom(Parser *p);

static RegexNode *parse_atom(Parser *p) {
    skip_ws(p);
    if (peek(p) == '(') {
        next(p);
        RegexNode *e = parse_expr(p);
        skip_ws(p);
        if (peek(p) == ')') next(p);
        return e;
    }
    if (peek(p) == '\0') return regex_node(RE_EPSILON);
    if (peek(p) == '$' || peek(p) == '0') {
        next(p);
        return regex_node(RE_EMPTY_SET);
    }
    if (peek(p) == '1' || peek(p) == 'e') {
        next(p);
        return regex_node(RE_EPSILON);
    }
    char c = next(p);
    if (c == '+' || c == '*' || c == ')' || c == '|') {
        p->pos--;
        return regex_node(RE_EPSILON);
    }
    RegexNode *n = regex_node(RE_SYMBOL);
    n->symbol = c;
    return n;
}

static RegexNode *parse_factor(Parser *p) {
    RegexNode *a = parse_atom(p);
    skip_ws(p);
    if (peek(p) == '*') {
        next(p);
        RegexNode *s = regex_node(RE_STAR);
        s->left = a;
        return s;
    }
    return a;
}

static RegexNode *parse_term(Parser *p) {
    RegexNode *left = parse_factor(p);
    skip_ws(p);
    if (eof(p) || peek(p) == ')' || peek(p) == '+' || peek(p) == '|') return left;
    RegexNode *right = parse_term(p);
    RegexNode *c = regex_node(RE_CONCAT);
    c->left = left;
    c->right = right;
    return c;
}

static RegexNode *parse_expr(Parser *p) {
    RegexNode *left = parse_term(p);
    skip_ws(p);
    if (peek(p) == '+' || peek(p) == '|') {
        next(p);
        RegexNode *right = parse_expr(p);
        RegexNode *u = regex_node(RE_UNION);
        u->left = left;
        u->right = right;
        return u;
    }
    return left;
}

RegexNode *regex_parse(const char *input) {
    Parser p = {input, 0};
    return parse_expr(&p);
}

void regex_free(RegexNode *node) {
    if (!node) return;
    regex_free(node->left);
    regex_free(node->right);
    free(node);
}

static char *regex_to_string_rec(const RegexNode *node) {
    if (!node) return str_dup("1");
    char *l, *r, *buf;
    switch (node->type) {
    case RE_EMPTY_SET: return str_dup("0");
    case RE_EPSILON: return str_dup("1");
    case RE_SYMBOL: {
        buf = malloc(4);
        snprintf(buf, 4, "%c", node->symbol);
        return buf;
    }
    case RE_UNION:
        l = regex_to_string_rec(node->left);
        r = regex_to_string_rec(node->right);
        buf = malloc(strlen(l) + strlen(r) + 4);
        snprintf(buf, strlen(l) + strlen(r) + 4, "(%s+%s)", l, r);
        free(l); free(r);
        return buf;
    case RE_CONCAT:
        l = regex_to_string_rec(node->left);
        r = regex_to_string_rec(node->right);
        buf = malloc(strlen(l) + strlen(r) + 2);
        snprintf(buf, strlen(l) + strlen(r) + 2, "%s%s", l, r);
        free(l); free(r);
        return buf;
    case RE_STAR:
        l = regex_to_string_rec(node->left);
        buf = malloc(strlen(l) + 2);
        snprintf(buf, strlen(l) + 2, "%s*", l);
        free(l);
        return buf;
    }
    return str_dup("?");
}

char *regex_to_string(const RegexNode *node) {
    return regex_to_string_rec(node);
}

void regex_print(const RegexNode *node) {
    char *s = regex_to_string(node);
    printf("%s\n", s);
    free(s);
}

int regex_count_positions(const RegexNode *node) {
    if (!node) return 0;
    if (node->type == RE_SYMBOL) return 1;
    if (node->type == RE_STAR) return regex_count_positions(node->left);
    return regex_count_positions(node->left) + regex_count_positions(node->right);
}

static int number_rec(RegexNode *node, int next) {
    if (!node) return next;
    switch (node->type) {
    case RE_SYMBOL:
        node->pos = next;
        return next + 1;
    case RE_STAR:
        return number_rec(node->left, next);
    case RE_UNION:
    case RE_CONCAT:
        next = number_rec(node->left, next);
        return number_rec(node->right, next);
    default:
        return next;
    }
}

void regex_number_positions(RegexNode *node) {
    number_rec(node, 1);
}

static int linearize_rec(const RegexNode *node, LinPos *arr, int idx) {
    if (!node) return idx;
    switch (node->type) {
    case RE_SYMBOL:
        arr[idx].id = node->pos;
        arr[idx].symbol = node->symbol;
        return idx + 1;
    case RE_UNION:
        idx = linearize_rec(node->left, arr, idx);
        return linearize_rec(node->right, arr, idx);
    case RE_CONCAT:
        idx = linearize_rec(node->left, arr, idx);
        return linearize_rec(node->right, arr, idx);
    case RE_STAR:
        return linearize_rec(node->left, arr, idx);
    default:
        return idx;
    }
}

int regex_linearize(const RegexNode *node, LinPos **out, int *count) {
    /* number_positions writes into the tree; safe to cast away const here */
    regex_number_positions((RegexNode *)node);
    int n = regex_count_positions(node);
    LinPos *arr = calloc(n > 0 ? n : 1, sizeof(LinPos));
    linearize_rec(node, arr, 0);
    *out = arr;
    *count = n;
    return n;
}

bool regex_is_nullable(const RegexNode *node) {
    if (!node) return true;
    switch (node->type) {
    case RE_EMPTY_SET: return false;
    case RE_EPSILON: return true;
    case RE_SYMBOL: return false;
    case RE_UNION: return regex_is_nullable(node->left) || regex_is_nullable(node->right);
    case RE_CONCAT: return regex_is_nullable(node->left) && regex_is_nullable(node->right);
    case RE_STAR: return true;
    }
    return false;
}

void regex_compute_follow(const RegexNode *node, int npos, IntSet *follow, LinPos *pos) {
    (void)node; (void)npos; (void)follow; (void)pos;
    /* Implemented in glushkov.c via compute_follow_rec */
}
