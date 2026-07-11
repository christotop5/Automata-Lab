#ifndef EPSILON_CLOSURE_H
#define EPSILON_CLOSURE_H
#include "automaton.h"
IntSet epsilon_closure(const Automaton *a, const IntSet *states);
IntSet epsilon_closure_state(const Automaton *a, int state);
IntSet auto_transiter(const Automaton *a, const IntSet *T, char symbol);
#endif
