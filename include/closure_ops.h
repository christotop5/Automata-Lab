#ifndef CLOSURE_OPS_H
#define CLOSURE_OPS_H
#include "automaton.h"
Automaton *closure_union(const Automaton *a1, const Automaton *a2);
Automaton *closure_intersection(const Automaton *a1, const Automaton *a2);
Automaton *closure_complement(const Automaton *dfa);
Automaton *closure_concatenation(const Automaton *a1, const Automaton *a2);
Automaton *closure_star(const Automaton *a);
#endif
