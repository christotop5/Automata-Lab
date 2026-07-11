#ifndef GLUSHKOV_H
#define GLUSHKOV_H
#include "regex.h"
Automaton *glushkov_build(const RegexNode *regex);
Automaton *glushkov_from_string(const char *regex_str);
#endif
