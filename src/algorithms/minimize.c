#include "minimize.h"
#include "nfa_to_dfa.h"
#include "complete_dfa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Moore's partition-refinement minimisation.
 *
 * The algorithm requires a COMPLETE, DETERMINISTIC automaton, so we first
 * determinise the input (harmless if it is already a DFA) and complete it.
 * This makes option "Minimisation" robust for any automaton the user loads.
 */
Automaton *minimize_dfa(const Automaton *input) {
    Automaton *det = nfa_to_dfa(input);
    Automaton *dfa = complete_dfa(det);
    auto_free(det);

    int n = dfa->state_count;
    int na = dfa->alphabet.count;

    int *block = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++)
        block[i] = dfa->states[i].is_final ? 1 : 0;

    int nb = -1; /* forces at least one refinement pass */
    while (1) {
        int *newblock = malloc(n * sizeof(int));
        int *sig_self = malloc(n * sizeof(int));
        int **sig_tgt = malloc(n * sizeof(int *));
        int newcount = 0;

        for (int q = 0; q < n; q++) {
            int self = block[q];
            int *tgt = malloc((na > 0 ? na : 1) * sizeof(int));
            for (int ai = 0; ai < na; ai++) {
                IntSet t = auto_get_targets(dfa, q, dfa->alphabet.items[ai]);
                tgt[ai] = (t.count > 0) ? block[t.items[0]] : -1;
                intset_free(&t);
            }
            int found = -1;
            for (int b = 0; b < newcount; b++) {
                if (sig_self[b] != self) continue;
                int match = 1;
                for (int ai = 0; ai < na; ai++)
                    if (sig_tgt[b][ai] != tgt[ai]) { match = 0; break; }
                if (match) { found = b; break; }
            }
            if (found < 0) {
                found = newcount++;
                sig_self[found] = self;
                sig_tgt[found] = tgt;
            } else {
                free(tgt);
            }
            newblock[q] = found;
        }

        for (int b = 0; b < newcount; b++) free(sig_tgt[b]);
        free(sig_tgt);
        free(sig_self);

        memcpy(block, newblock, n * sizeof(int));
        free(newblock);

        if (newcount == nb) break; /* partition is stable */
        nb = newcount;
    }

    Automaton *min = auto_create("minimal", AUTO_DFA);
    min->alphabet = dfa->alphabet;

    int *rep = malloc(nb * sizeof(int));
    for (int i = 0; i < nb; i++) rep[i] = -1;

    for (int q = 0; q < n; q++) {
        int b = block[q];
        if (rep[b] < 0) {
            char name[MAX_NAME];
            snprintf(name, MAX_NAME, "B%d", b);
            rep[b] = auto_add_state(min, name,
                                    dfa->states[q].is_initial,
                                    dfa->states[q].is_final);
        } else {
            if (dfa->states[q].is_initial) min->states[rep[b]].is_initial = true;
            if (dfa->states[q].is_final)   min->states[rep[b]].is_final = true;
        }
    }

    for (int q = 0; q < n; q++) {
        int bq = rep[block[q]];
        for (int ai = 0; ai < na; ai++) {
            char sym = dfa->alphabet.items[ai];
            IntSet t = auto_get_targets(dfa, q, sym);
            if (t.count > 0) {
                int bt = rep[block[t.items[0]]];
                if (!auto_has_transition(min, bq, sym, bt))
                    auto_add_transition(min, bq, bt, sym);
            }
            intset_free(&t);
        }
    }

    free(block);
    free(rep);
    auto_free(dfa);
    return min;
}
