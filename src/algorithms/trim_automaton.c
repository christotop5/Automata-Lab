#include "trim_automaton.h"
#include "state_analysis.h"
#include <stdlib.h>

Automaton *trim_automaton(const Automaton *a) {
    IntSet useful = states_useful(a);
    Automaton *t = auto_create("trimmed", a->type);
    t->alphabet = a->alphabet;

    int *map = malloc(a->state_count * sizeof(int));
    for (int i = 0; i < a->state_count; i++) map[i] = -1;

    for (int i = 0; i < useful.count; i++) {
        int old = useful.items[i];
        State *s = &a->states[old];
        map[old] = auto_add_state(t, s->name, s->is_initial, s->is_final);
    }

    for (int i = 0; i < a->transition_count; i++) {
        Transition *tr = &a->transitions[i];
        if (map[tr->from] >= 0 && map[tr->to] >= 0)
            auto_add_transition(t, map[tr->from], map[tr->to], tr->symbol);
    }

    free(map);
    intset_free(&useful);
    return t;
}
