#include "dfa_to_epsilon_nfa.h"

Automaton *dfa_to_epsilon_nfa(const Automaton *dfa) {
    Automaton *e = auto_copy(dfa);
    e->type = AUTO_EPSILON_NFA;
    return e;
}
