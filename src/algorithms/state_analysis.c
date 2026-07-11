#include "state_analysis.h"
#include <stdio.h>
#include <string.h>

static IntSet bfs_forward(const Automaton *a) {
    IntSet visited = intset_create();
    IntSet queue = intset_create();
    for (int i = 0; i < a->state_count; i++)
        if (a->states[i].is_initial)
            intset_add(&queue, i);

    if (queue.count == 0 && a->state_count > 0)
        intset_add(&queue, 0);

    while (queue.count > 0) {
        int s = queue.items[0];
        for (int i = 1; i < queue.count; i++) queue.items[i - 1] = queue.items[i];
        queue.count--;
        if (intset_contains(&visited, s)) continue;
        intset_add(&visited, s);
        for (int t = 0; t < a->transition_count; t++) {
            if (a->transitions[t].from == s)
                intset_add(&queue, a->transitions[t].to);
        }
    }
    intset_free(&queue);
    return visited;
}

static IntSet bfs_backward(const Automaton *a) {
    IntSet visited = intset_create();
    IntSet queue = intset_create();
    for (int i = 0; i < a->state_count; i++)
        if (a->states[i].is_final)
            intset_add(&queue, i);

    while (queue.count > 0) {
        int s = queue.items[0];
        for (int i = 1; i < queue.count; i++) queue.items[i - 1] = queue.items[i];
        queue.count--;
        if (intset_contains(&visited, s)) continue;
        intset_add(&visited, s);
        for (int t = 0; t < a->transition_count; t++) {
            if (a->transitions[t].to == s)
                intset_add(&queue, a->transitions[t].from);
        }
    }
    intset_free(&queue);
    return visited;
}

IntSet states_accessible(const Automaton *a) {
    return bfs_forward(a);
}

IntSet states_coaccessible(const Automaton *a) {
    return bfs_backward(a);
}

IntSet states_useful(const Automaton *a) {
    IntSet acc = states_accessible(a);
    IntSet coacc = states_coaccessible(a);
    IntSet useful = intset_create();
    for (int i = 0; i < acc.count; i++)
        if (intset_contains(&coacc, acc.items[i]))
            intset_add(&useful, acc.items[i]);
    intset_free(&acc);
    intset_free(&coacc);
    return useful;
}

void states_print_analysis(const Automaton *a) {
    IntSet acc = states_accessible(a);
    IntSet coacc = states_coaccessible(a);
    IntSet useful = states_useful(a);

    printf("Etats accessibles: ");
    for (int i = 0; i < acc.count; i++) printf("%s ", a->states[acc.items[i]].name);
    printf("\nEtats co-accessibles: ");
    for (int i = 0; i < coacc.count; i++) printf("%s ", a->states[coacc.items[i]].name);
    printf("\nEtats utiles: ");
    for (int i = 0; i < useful.count; i++) printf("%s ", a->states[useful.items[i]].name);
    printf("\n");

    intset_free(&acc);
    intset_free(&coacc);
    intset_free(&useful);
}
