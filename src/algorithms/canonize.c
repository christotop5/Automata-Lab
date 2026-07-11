#include "canonize.h"
#include "minimize.h"
#include "complete_dfa.h"
#include <stdio.h>

Automaton *canonize_automaton(const Automaton *dfa) {
    Automaton *work = auto_copy(dfa);
    work->type = AUTO_DFA;
    Automaton *complete = complete_dfa(work);
    auto_free(work);
    Automaton *minimal = minimize_dfa(complete);
    auto_free(complete);
    snprintf(minimal->name, MAX_NAME, "canonique");
    return minimal;
}
