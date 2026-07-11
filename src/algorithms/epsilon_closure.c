#include "epsilon_closure.h"

IntSet epsilon_closure_state(const Automaton *a, int state) {
    IntSet start = intset_create();
    intset_add(&start, state);
    return epsilon_closure(a, &start);
}

IntSet epsilon_closure(const Automaton *a, const IntSet *states) {
    IntSet closure = intset_copy(states);
    IntSet stack = intset_copy(states);

    while (stack.count > 0) {
        int s = stack.items[stack.count - 1];
        stack.count--;
        IntSet eps = auto_get_epsilon_targets(a, s);
        for (int i = 0; i < eps.count; i++) {
            if (!intset_contains(&closure, eps.items[i])) {
                intset_add(&closure, eps.items[i]);
                intset_add(&stack, eps.items[i]);
            }
        }
        intset_free(&eps);
    }
    intset_free(&stack);
    return closure;
}

IntSet auto_transiter(const Automaton *a, const IntSet *T, char symbol) {
    IntSet result = intset_create();
    for (int i = 0; i < T->count; i++) {
        IntSet targets = auto_get_targets(a, T->items[i], symbol);
        for (int j = 0; j < targets.count; j++)
            intset_add(&result, targets.items[j]);
        intset_free(&targets);
    }
    return result;
}
