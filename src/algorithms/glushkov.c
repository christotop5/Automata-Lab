#include "glushkov.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void compute_first_last(const RegexNode *node, LinPos *lp, int lc,
                               IntSet *first, IntSet *last) {
    if (!node) return;
    (void)lp; (void)lc;
    switch (node->type) {
    case RE_SYMBOL:
        /* Each symbol leaf carries its own position, so repeated symbols
           (e.g. the two 'b' in "abb") are handled correctly. */
        intset_add(first, node->pos);
        intset_add(last, node->pos);
        break;
    case RE_UNION:
        compute_first_last(node->left, lp, lc, first, last);
        compute_first_last(node->right, lp, lc, first, last);
        break;
    case RE_CONCAT: {
        /* first(L.R) = first(L) U (nullable(L) ? first(R) : {})
           last(L.R)  = last(R)  U (nullable(R) ? last(L)  : {}) */
        IntSet f1 = intset_create(), l1 = intset_create();
        IntSet f2 = intset_create(), l2 = intset_create();
        compute_first_last(node->left, lp, lc, &f1, &l1);
        compute_first_last(node->right, lp, lc, &f2, &l2);
        for (int i = 0; i < f1.count; i++) intset_add(first, f1.items[i]);
        if (regex_is_nullable(node->left))
            for (int i = 0; i < f2.count; i++) intset_add(first, f2.items[i]);
        for (int i = 0; i < l2.count; i++) intset_add(last, l2.items[i]);
        if (regex_is_nullable(node->right))
            for (int i = 0; i < l1.count; i++) intset_add(last, l1.items[i]);
        intset_free(&f1); intset_free(&l1); intset_free(&f2); intset_free(&l2);
        break;
    }
    case RE_STAR: {
        IntSet f1 = intset_create(), l1 = intset_create();
        compute_first_last(node->left, lp, lc, &f1, &l1);
        for (int i = 0; i < f1.count; i++) intset_add(first, f1.items[i]);
        for (int i = 0; i < l1.count; i++) intset_add(last, l1.items[i]);
        intset_free(&f1); intset_free(&l1);
        break;
    }
    default: break;
    }
}

static void compute_follow_rec(const RegexNode *node, LinPos *lp, int lc, IntSet *follow) {
    if (!node) return;
    if (node->type == RE_CONCAT) {
        IntSet fl = intset_create(), ll = intset_create();
        IntSet fr = intset_create(), lr = intset_create();
        compute_first_last(node->left, lp, lc, &fl, &ll);
        compute_first_last(node->right, lp, lc, &fr, &lr);
        for (int i = 0; i < ll.count; i++)
            for (int j = 0; j < fr.count; j++)
                intset_add(&follow[ll.items[i] - 1], fr.items[j]);
        intset_free(&fl); intset_free(&ll); intset_free(&fr); intset_free(&lr);
        compute_follow_rec(node->left, lp, lc, follow);
        compute_follow_rec(node->right, lp, lc, follow);
    } else if (node->type == RE_STAR) {
        IntSet fl = intset_create(), ll = intset_create();
        compute_first_last(node->left, lp, lc, &fl, &ll);
        for (int i = 0; i < ll.count; i++)
            for (int j = 0; j < fl.count; j++)
                intset_add(&follow[ll.items[i] - 1], fl.items[j]);
        intset_free(&fl); intset_free(&ll);
        compute_follow_rec(node->left, lp, lc, follow);
    } else if (node->type == RE_UNION) {
        compute_follow_rec(node->left, lp, lc, follow);
        compute_follow_rec(node->right, lp, lc, follow);
    }
}

Automaton *glushkov_build(const RegexNode *regex) {
    LinPos *lp = NULL;
    int lc = 0;
    regex_linearize(regex, &lp, &lc);
    if (lc == 0) {
        Automaton *a = auto_create("glushkov", AUTO_NFA);
        int q = auto_add_state(a, "q0", true, true);
        (void)q;
        free(lp);
        return a;
    }

    IntSet *follow = calloc(lc, sizeof(IntSet));
    for (int i = 0; i < lc; i++) follow[i] = intset_create();
    compute_follow_rec(regex, lp, lc, follow);

    IntSet first = intset_create();
    IntSet last = intset_create();
    compute_first_last(regex, lp, lc, &first, &last);

    /* States : q0 (the unique initial state, position 0) plus one state p_x per
       linearised position x. A position state is FINAL iff x belongs to last(E);
       q0 is final iff E is nullable (recognises the empty word). */
    Automaton *a = auto_create("glushkov", AUTO_NFA);
    int q0 = auto_add_state(a, "q0", true, regex_is_nullable(regex));
    for (int i = 0; i < lc; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "p%d", lp[i].id);
        bool is_final = intset_contains(&last, i + 1);
        auto_add_state(a, name, false, is_final);
    }

    /* q0 --a_x--> x  for every x in first(E) */
    for (int i = 0; i < first.count; i++)
        auto_add_transition(a, q0, first.items[i], lp[first.items[i] - 1].symbol);

    /* x --a_y--> y  for every y in follow(x) */
    for (int i = 0; i < lc; i++) {
        for (int j = 0; j < follow[i].count; j++) {
            int tgt = follow[i].items[j];
            auto_add_transition(a, i + 1, tgt, lp[tgt - 1].symbol);
        }
    }

    (void)q0;
    intset_free(&first);
    intset_free(&last);
    for (int i = 0; i < lc; i++) intset_free(&follow[i]);
    free(follow);
    free(lp);
    auto_update_alphabet(a);
    return a;
}

Automaton *glushkov_from_string(const char *regex_str) {
    RegexNode *node = regex_parse(regex_str);
    Automaton *a = glushkov_build(node);
    regex_free(node);
    return a;
}
