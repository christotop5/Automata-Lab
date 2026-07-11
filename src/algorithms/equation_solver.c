#include "equation_solver.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Regular-expression string algebra.
 * Convention: "0" is the empty language, "1" is the empty word (epsilon).
 * These helpers keep the results readable by simplifying with 0 and 1. */

static bool is_zero(const char *r) { return !r || !r[0] || strcmp(r, "0") == 0; }
static bool is_one(const char *r)  { return r && strcmp(r, "1") == 0; }

static char *r_union(const char *a, const char *b) {
    if (is_zero(a)) return str_dup(is_zero(b) ? "0" : b);
    if (is_zero(b)) return str_dup(a);
    if (strcmp(a, b) == 0) return str_dup(a);
    char *buf = malloc(strlen(a) + strlen(b) + 4);
    sprintf(buf, "(%s+%s)", a, b);
    return buf;
}

static char *r_concat(const char *a, const char *b) {
    if (is_zero(a) || is_zero(b)) return str_dup("0");
    if (is_one(a)) return str_dup(b);
    if (is_one(b)) return str_dup(a);
    char *buf = malloc(strlen(a) + strlen(b) + 1);
    sprintf(buf, "%s%s", a, b);
    return buf;
}

static char *r_star(const char *a) {
    if (is_zero(a) || is_one(a)) return str_dup("1");
    /* Wrap in parentheses unless it is a single symbol, so a* stays a* but
       (a+b)* keeps its grouping. */
    size_t n = strlen(a);
    char *buf = malloc(n + 4);
    if (n == 1) sprintf(buf, "%s*", a);
    else        sprintf(buf, "(%s)*", a);
    return buf;
}

/* Solves the system by Gaussian elimination. Each equation is kept as a row of
 * coefficients coef[i][j] (language multiplying Xj in equation i) plus a
 * constant term cst[i]. Arden's lemma removes self-references, then the
 * variable is substituted into the remaining equations. */
char *eqsys_solve(EquationSystem *sys, int target_var) {
    int n = sys->count;
    if (n <= 0 || target_var < 0 || target_var >= n) return str_dup("0");

    char ***coef = malloc(n * sizeof(char **));
    char **cst = malloc(n * sizeof(char *));
    for (int i = 0; i < n; i++) {
        coef[i] = malloc(n * sizeof(char *));
        for (int j = 0; j < n; j++) coef[i][j] = str_dup("0");
        cst[i] = str_dup("0");
    }

    for (int i = 0; i < n; i++) {
        Equation *e = &sys->equations[i];
        for (int t = 0; t < e->term_count; t++) {
            int j = e->terms[t].var_index;
            if (j < 0 || j >= n) continue;
            char *u = r_union(coef[i][j], e->terms[t].coeff);
            free(coef[i][j]);
            coef[i][j] = u;
        }
        if (e->has_constant) {
            char *u = r_union(cst[i], e->constant);
            free(cst[i]);
            cst[i] = u;
        }
    }

    for (int i = 0; i < n; i++) {
        /* Arden: Xi = coef[i][i]* . (rest of equation i). */
        if (!is_zero(coef[i][i])) {
            char *star = r_star(coef[i][i]);
            for (int j = 0; j < n; j++) {
                if (j == i) continue;
                char *nc = r_concat(star, coef[i][j]);
                free(coef[i][j]);
                coef[i][j] = nc;
            }
            char *ncst = r_concat(star, cst[i]);
            free(cst[i]);
            cst[i] = ncst;
            free(coef[i][i]);
            coef[i][i] = str_dup("0");
            free(star);
        }
        /* Substitute Xi into every other equation. */
        for (int k = 0; k < n; k++) {
            if (k == i || is_zero(coef[k][i])) continue;
            char *f = str_dup(coef[k][i]);
            free(coef[k][i]);
            coef[k][i] = str_dup("0");
            for (int j = 0; j < n; j++) {
                char *add = r_concat(f, coef[i][j]);
                char *nu = r_union(coef[k][j], add);
                free(add);
                free(coef[k][j]);
                coef[k][j] = nu;
            }
            char *addc = r_concat(f, cst[i]);
            char *nuc = r_union(cst[k], addc);
            free(addc);
            free(cst[k]);
            cst[k] = nuc;
            free(f);
        }
    }

    char *result = str_dup(cst[target_var]);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) free(coef[i][j]);
        free(coef[i]);
        free(cst[i]);
    }
    free(coef);
    free(cst);
    return result;
}
