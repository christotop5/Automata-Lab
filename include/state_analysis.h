#ifndef STATE_ANALYSIS_H
#define STATE_ANALYSIS_H
#include "automaton.h"
IntSet states_accessible(const Automaton *a);
IntSet states_coaccessible(const Automaton *a);
IntSet states_useful(const Automaton *a);
void states_print_analysis(const Automaton *a);
#endif
