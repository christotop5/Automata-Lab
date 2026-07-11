#ifndef THOMPSON_H
#define THOMPSON_H
#include "regex.h"
Automaton *thompson_build(const RegexNode *regex);
Automaton *thompson_from_string(const char *regex_str);
#endif
