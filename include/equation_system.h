#ifndef EQUATION_SYSTEM_H
#define EQUATION_SYSTEM_H

#include <stdbool.h>

#define MAX_EQUATIONS 32
#define MAX_EQ_TERMS 32
#define MAX_EQ_SYMBOL 8

typedef struct EqTerm {
    char coeff[MAX_EQ_SYMBOL * 8]; /* language coefficient as regex string */
    int var_index;               /* -1 for constant term */
} EqTerm;

typedef struct Equation {
    int var_index;
    char var_name[MAX_EQ_SYMBOL];
    EqTerm terms[MAX_EQ_TERMS];
    int term_count;
    char constant[MAX_EQ_SYMBOL * 8];
    bool has_constant;
} Equation;

typedef struct EquationSystem {
    Equation equations[MAX_EQUATIONS];
    int count;
} EquationSystem;

EquationSystem *eqsys_parse(const char *input);
void eqsys_free(EquationSystem *sys);
void eqsys_print(const EquationSystem *sys);

#endif
