#include "complete_dfa.h"
#include <string.h>

Automaton *complete_dfa(const Automaton *dfa) {
    Automaton *c = auto_copy(dfa);
    c->type = AUTO_DFA;

    int original_count = c->state_count;
    int sink = -1;

    /* Reuse an existing sink if the file already declares one. */
    for (int i = 0; i < original_count; i++) {
        if (strcmp(c->states[i].name, "puits") == 0 || strcmp(c->states[i].name, "sink") == 0)
            sink = i;
    }

    /* The sink (etat puits) is created lazily: only if a transition is
       actually missing. An already complete DFA is returned unchanged. */
    for (int i = 0; i < original_count; i++) {
        for (int ai = 0; ai < c->alphabet.count; ai++) {
            char sym = c->alphabet.items[ai];
            IntSet t = auto_get_targets(c, i, sym);
            bool missing = (t.count == 0);
            intset_free(&t);
            if (!missing) continue;

            if (sink < 0) {
                sink = auto_add_state(c, "puits", false, false);
                for (int aj = 0; aj < c->alphabet.count; aj++)
                    auto_add_transition(c, sink, sink, c->alphabet.items[aj]);
            }
            auto_add_transition(c, i, sink, sym);
        }
    }

    c->is_complete = true;
    c->sink_state = sink;
    return c;
}
