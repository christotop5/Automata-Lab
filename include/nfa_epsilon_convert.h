#ifndef NFA_EPSILON_CONVERT_H
#define NFA_EPSILON_CONVERT_H
#include "automaton.h"
Automaton *nfa_to_epsilon_nfa(const Automaton *nfa);
Automaton *epsilon_nfa_to_nfa(const Automaton *enfa);
#endif
