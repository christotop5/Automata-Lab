#include "dfa_to_nfa.h"

Automaton *dfa_to_nfa(const Automaton *dfa) {
    Automaton *nfa = auto_copy(dfa);
    nfa->type = AUTO_NFA;
    return nfa;
}
