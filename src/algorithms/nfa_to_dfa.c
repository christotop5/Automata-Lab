#include "nfa_to_dfa.h"
#include "epsilon_closure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Automaton *nfa_to_dfa(const Automaton *nfa) {
    Automaton *dfa = auto_create("det", AUTO_DFA);
    IntSet *state_sets = malloc(MAX_STATES * sizeof(IntSet));
    int set_count = 0;
    bool *marked = calloc(MAX_STATES, sizeof(bool));

    int initial = -1;
    for (int i = 0; i < nfa->state_count; i++)
        if (nfa->states[i].is_initial) { initial = i; break; }
    if (initial < 0) initial = 0;

    IntSet start;
    if (nfa->type == AUTO_EPSILON_NFA)
        start = epsilon_closure_state(nfa, initial);
    else {
        start = intset_create();
        intset_add(&start, initial);
    }

    state_sets[0] = start;
    set_count = 1;
    char names[MAX_STATES][MAX_NAME];
    snprintf(names[0], MAX_NAME, "q0");
    auto_add_state(dfa, names[0], true, false);

    CharSet alpha = nfa->alphabet;
    while (1) {
        int t = -1;
        for (int i = 0; i < set_count; i++)
            if (!marked[i]) { t = i; break; }
        if (t < 0) break;
        marked[t] = true;

        for (int ai = 0; ai < alpha.count; ai++) {
            char sym = alpha.items[ai];
            IntSet moved = auto_transiter(nfa, &state_sets[t], sym);
            IntSet U;
            if (nfa->type == AUTO_EPSILON_NFA) {
                U = epsilon_closure(nfa, &moved);
                intset_free(&moved);
            } else {
                U = moved;
            }
            if (U.count == 0) { intset_free(&U); continue; }

            int idx = intset_find_index(state_sets, set_count, &U);
            if (idx < 0) {
                idx = set_count;
                state_sets[set_count] = U;
                snprintf(names[set_count], MAX_NAME, "q%d", set_count);
                bool is_final = false;
                for (int k = 0; k < U.count; k++)
                    if (nfa->states[U.items[k]].is_final) { is_final = true; break; }
                auto_add_state(dfa, names[set_count], false, is_final);
                set_count++;
            } else {
                intset_free(&U);
            }
            auto_add_transition(dfa, t, idx, sym);
        }
    }

    free(marked);
    for (int i = 0; i < set_count; i++) intset_free(&state_sets[i]);
    free(state_sets);
    dfa->alphabet = alpha;
    return dfa;
}
