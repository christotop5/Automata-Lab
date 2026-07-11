#ifndef REGEX_H
#define REGEX_H

#include "automaton.h"

typedef enum {
    RE_EMPTY_SET,
    RE_EPSILON,
    RE_SYMBOL,
    RE_UNION,
    RE_CONCAT,
    RE_STAR
} RegexNodeType;

typedef struct RegexNode {
    RegexNodeType type;
    char symbol;
    int pos; /* position number for a symbol leaf (Glushkov), 0 otherwise */
    struct RegexNode *left;
    struct RegexNode *right;
} RegexNode;

RegexNode *regex_parse(const char *input);
void regex_free(RegexNode *node);
char *regex_to_string(const RegexNode *node);
void regex_print(const RegexNode *node);
bool regex_is_nullable(const RegexNode *node);
int regex_count_positions(const RegexNode *node);

/* Assigns a unique position (1,2,3,...) to every symbol leaf, left to right.
   Needed by Glushkov's construction so that repeated symbols (e.g. the two
   'b' in "abb") get distinct positions. */
void regex_number_positions(RegexNode *node);

typedef struct LinPos {
    int id;
    char symbol;
} LinPos;

int regex_linearize(const RegexNode *node, LinPos **out, int *count);
void regex_compute_follow(const RegexNode *node, int npos, IntSet *follow, LinPos *pos);

#endif
