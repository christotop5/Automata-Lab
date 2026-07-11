#include "epsilon_nfa_to_dfa.h"
#include "nfa_to_dfa.h"

Automaton *epsilon_nfa_to_dfa(const Automaton *enfa) {
    return nfa_to_dfa(enfa);
}
