#include "automaton_to_regex.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LABEL 128

typedef struct {
    char label[MAX_LABEL];
} EdgeLabel;

static char *label_union(const char *a, const char *b) {
    if (!a || !a[0]) return str_dup(b ? b : "1");
    if (!b || !b[0]) return str_dup(a);
    if (strcmp(a, "0") == 0) return str_dup(b);
    if (strcmp(b, "0") == 0) return str_dup(a);
    char *buf = malloc(strlen(a) + strlen(b) + 6);
    snprintf(buf, strlen(a) + strlen(b) + 6, "(%s+%s)", a, b);
    return buf;
}

static char *label_concat(const char *a, const char *b) {
    if (!a || strcmp(a, "0") == 0 || !b || strcmp(b, "0") == 0) return str_dup("0");
    if (strcmp(a, "1") == 0) return str_dup(b);
    if (strcmp(b, "1") == 0) return str_dup(a);
    char *buf = malloc(strlen(a) + strlen(b) + 2);
    snprintf(buf, strlen(a) + strlen(b) + 2, "%s%s", a, b);
    return buf;
}

static char *label_star(const char *a) {
    if (!a || strcmp(a, "0") == 0) return str_dup("1");
    if (strcmp(a, "1") == 0) return str_dup("1");
    char *buf = malloc(strlen(a) + 2);
    snprintf(buf, strlen(a) + 2, "%s*", a);
    return buf;
}

char *automaton_to_regex(const Automaton *a) {
    int n = a->state_count;
    int total = n + 2;
    int qI = n;
    int qF = n + 1;

    EdgeLabel **R = calloc(total, sizeof(EdgeLabel *));
    for (int i = 0; i < total; i++) {
        R[i] = calloc(total, sizeof(EdgeLabel));
        for (int j = 0; j < total; j++)
            snprintf(R[i][j].label, MAX_LABEL, "0");
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            char acc[MAX_LABEL] = "0";
            for (int t = 0; t < a->transition_count; t++) {
                Transition *tr = &a->transitions[t];
                if (tr->from == i && tr->to == j) {
                    char sl[8];
                    if (tr->symbol == EPSILON) strcpy(sl, "1");
                    else snprintf(sl, sizeof(sl), "%c", tr->symbol);
                    char *u = label_union(acc, sl);
                    strncpy(acc, u, MAX_LABEL - 1);
                    free(u);
                }
            }
            strncpy(R[i][j].label, acc, MAX_LABEL - 1);
        }
    }

    for (int i = 0; i < n; i++) {
        if (a->states[i].is_initial)
            strncpy(R[qI][i].label, "1", MAX_LABEL - 1);
        if (a->states[i].is_final)
            strncpy(R[i][qF].label, "1", MAX_LABEL - 1);
    }

    for (int k = 0; k < n; k++) {
        char *loop = label_star(R[k][k].label);
        for (int i = 0; i < total; i++) {
            for (int j = 0; j < total; j++) {
                if (i == k || j == k) continue;
                char *via = label_concat(label_concat(R[i][k].label, loop), R[k][j].label);
                char *nu = label_union(R[i][j].label, via);
                strncpy(R[i][j].label, nu, MAX_LABEL - 1);
                free(via);
                free(nu);
            }
        }
        free(loop);
    }

    char *result = str_dup(R[qI][qF].label);
    for (int i = 0; i < total; i++) free(R[i]);
    free(R);
    return result;
}
