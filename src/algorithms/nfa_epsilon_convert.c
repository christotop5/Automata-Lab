#include "nfa_epsilon_convert.h"
#include "epsilon_closure.h"

Automaton *nfa_to_epsilon_nfa(const Automaton *nfa) {
    Automaton *e = auto_copy(nfa);
    e->type = AUTO_EPSILON_NFA;
    return e;
}

Automaton *epsilon_nfa_to_nfa(const Automaton *enfa) {
    Automaton *nfa = auto_create("no_eps", AUTO_NFA);
    nfa->alphabet = enfa->alphabet;

    for (int i = 0; i < enfa->state_count; i++) {
        State *s = &enfa->states[i];
        auto_add_state(nfa, s->name, s->is_initial, s->is_final);
    }

    for (int i = 0; i < enfa->state_count; i++) {
        IntSet closure = epsilon_closure_state(enfa, i);
        bool final = false;
        for (int j = 0; j < closure.count; j++)
            if (enfa->states[closure.items[j]].is_final) final = true;
        if (final) auto_set_final(nfa, i, true);

        for (int ai = 0; ai < enfa->alphabet.count; ai++) {
            char sym = enfa->alphabet.items[ai];
            IntSet moved = auto_transiter(enfa, &closure, sym);
            for (int j = 0; j < moved.count; j++)
                auto_add_transition(nfa, i, moved.items[j], sym);
            intset_free(&moved);
        }
        intset_free(&closure);
    }

    for (int t = 0; t < enfa->transition_count; t++) {
        if (enfa->transitions[t].symbol != EPSILON)
            continue;
    }
    return nfa;
}
