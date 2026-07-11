#define _GNU_SOURCE
#include "equation_system.h"
#include "utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void eq_trim(char *s) { str_trim(s); }

/* Returns the variable index of a name like "X0", "X12" (the number after X),
   or -1 if the string is not a variable reference. */
static int parse_var_index(const char *s) {
    if (!s || (s[0] != 'X' && s[0] != 'x')) return -1;
    if (!isdigit((unsigned char)s[1])) return -1;
    return atoi(s + 1);
}

/* Splits one right-hand-side term (e.g. "abX1", "X0", "b", "1") into a
   coefficient (regex string, "" if none) and a referenced variable index
   (-1 if the term is a pure constant). A variable is written X<number>. */
static void split_term(const char *part, char *coeff, size_t coeff_sz, int *var_index) {
    coeff[0] = '\0';
    *var_index = -1;

    const char *xp = NULL;
    for (const char *p = part; *p; p++) {
        if ((*p == 'X' || *p == 'x') && isdigit((unsigned char)p[1])) { xp = p; break; }
    }

    if (!xp) {
        /* Pure constant term. "1"/"eps"/"epsilon" mean the empty word. */
        if (strcmp(part, "1") == 0 || strcmp(part, "eps") == 0 || strcmp(part, "epsilon") == 0)
            snprintf(coeff, coeff_sz, "1");
        else
            snprintf(coeff, coeff_sz, "%s", part);
        *var_index = -1;
        return;
    }

    *var_index = parse_var_index(xp);
    size_t clen = (size_t)(xp - part);
    if (clen >= coeff_sz) clen = coeff_sz - 1;
    memcpy(coeff, part, clen);
    coeff[clen] = '\0';
    if (!coeff[0]) snprintf(coeff, coeff_sz, "1"); /* bare variable -> coeff 1 */
}

EquationSystem *eqsys_parse(const char *input) {
    EquationSystem *sys = calloc(1, sizeof(EquationSystem));
    char *copy = str_dup(input);
    char *save = NULL;
    char *line = strtok_r(copy, ";\n", &save);

    while (line) {
        eq_trim(line);
        if (!line[0]) { line = strtok_r(NULL, ";\n", &save); continue; }

        char *eq = strchr(line, '=');
        if (!eq) { line = strtok_r(NULL, ";\n", &save); continue; }
        *eq = '\0';
        char *lhs = str_trim(line);
        char *rhs = str_trim(eq + 1);

        int idx = parse_var_index(lhs);
        if (idx < 0) idx = sys->count;            /* fall back to reading order */
        if (idx < 0 || idx >= MAX_EQUATIONS) { line = strtok_r(NULL, ";\n", &save); continue; }

        /* Place each equation at the slot matching its variable number, so the
           solver can index solutions[] directly by variable. */
        Equation *e = &sys->equations[idx];
        e->var_index = idx;
        snprintf(e->var_name, MAX_EQ_SYMBOL, "%s", lhs);
        e->term_count = 0;
        e->has_constant = false;
        if (idx + 1 > sys->count) sys->count = idx + 1;

        char *rsave = NULL;
        char *part = strtok_r(rhs, "+", &rsave);
        while (part) {
            eq_trim(part);
            if (!part[0]) { part = strtok_r(NULL, "+", &rsave); continue; }

            char coeff[MAX_EQ_SYMBOL * 8];
            int var_index;
            split_term(part, coeff, sizeof(coeff), &var_index);

            if (var_index >= 0) {
                if (e->term_count < MAX_EQ_TERMS) {
                    EqTerm *t = &e->terms[e->term_count++];
                    snprintf(t->coeff, sizeof(t->coeff), "%s", coeff);
                    t->var_index = var_index;
                }
            } else {
                /* Accumulate constants with '+'. */
                if (!e->has_constant) {
                    e->has_constant = true;
                    snprintf(e->constant, sizeof(e->constant), "%s", coeff);
                } else {
                    char prev[MAX_EQ_SYMBOL * 8];
                    snprintf(prev, sizeof(prev), "%s", e->constant);
                    snprintf(e->constant, sizeof(e->constant), "(%.28s+%.28s)", prev, coeff);
                }
            }
            part = strtok_r(NULL, "+", &rsave);
        }
        line = strtok_r(NULL, ";\n", &save);
    }
    free(copy);
    return sys;
}

void eqsys_free(EquationSystem *sys) {
    free(sys);
}

void eqsys_print(const EquationSystem *sys) {
    for (int i = 0; i < sys->count; i++) {
        const Equation *e = &sys->equations[i];
        printf("  %s = ", e->var_name[0] ? e->var_name : "X?");
        bool printed = false;
        for (int j = 0; j < e->term_count; j++) {
            if (printed) printf(" + ");
            printf("%s.X%d", e->terms[j].coeff, e->terms[j].var_index);
            printed = true;
        }
        if (e->has_constant) {
            if (printed) printf(" + ");
            printf("%s", e->constant);
            printed = true;
        }
        if (!printed) printf("(vide)");
        printf("\n");
    }
}
