#include "thompson.h"
#include <stdio.h>
#include <string.h>

static Automaton *thompson_base_empty(void) {
    Automaton *a = auto_create("empty", AUTO_EPSILON_NFA);
    int q0 = auto_add_state(a, "q0", true, false);
    int q1 = auto_add_state(a, "q1", false, true);
    (void)q0; (void)q1;
    return a;
}

static Automaton *thompson_base_epsilon(void) {
    Automaton *a = auto_create("eps", AUTO_EPSILON_NFA);
    int q0 = auto_add_state(a, "q0", true, true);
    (void)q0;
    return a;
}

static Automaton *thompson_base_symbol(char c) {
    Automaton *a = auto_create("sym", AUTO_EPSILON_NFA);
    int q0 = auto_add_state(a, "q0", true, false);
    int q1 = auto_add_state(a, "q1", false, true);
    auto_add_transition(a, q0, q1, c);
    return a;
}

static Automaton *thompson_union(const Automaton *a1, const Automaton *a2) {
    Automaton *a = auto_create("union", AUTO_EPSILON_NFA);
    int offset1 = 1;
    int offset2 = 1 + a1->state_count;
    int qs = auto_add_state(a, "qs", true, false);
    int qf = auto_add_state(a, "qf", false, true);

    for (int i = 0; i < a1->state_count; i++) {
        State *s = &a1->states[i];
        auto_add_state(a, s->name, false, false);
    }
    for (int i = 0; i < a2->state_count; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "%.40s_%d", a2->states[i].name, i);
        auto_add_state(a, name, false, false);
    }

    for (int i = 0; i < a1->state_count; i++) {
        if (a1->states[i].is_initial)
            auto_add_transition(a, qs, offset1 + i, EPSILON);
        if (a1->states[i].is_final)
            auto_add_transition(a, offset1 + i, qf, EPSILON);
    }
    for (int i = 0; i < a2->state_count; i++) {
        int id = offset2 + i;
        if (a2->states[i].is_initial)
            auto_add_transition(a, qs, id, EPSILON);
        if (a2->states[i].is_final)
            auto_add_transition(a, id, qf, EPSILON);
    }

    for (int t = 0; t < a1->transition_count; t++) {
        Transition *tr = &a1->transitions[t];
        auto_add_transition(a, offset1 + tr->from, offset1 + tr->to, tr->symbol);
    }
    for (int t = 0; t < a2->transition_count; t++) {
        Transition *tr = &a2->transitions[t];
        auto_add_transition(a, offset2 + tr->from, offset2 + tr->to, tr->symbol);
    }
    auto_update_alphabet(a);
    return a;
}

static Automaton *thompson_concat(const Automaton *a1, const Automaton *a2) {
    Automaton *a = auto_create("concat", AUTO_EPSILON_NFA);
    int off2 = a1->state_count;
    for (int i = 0; i < a1->state_count; i++)
        auto_add_state(a, a1->states[i].name, a1->states[i].is_initial, false);
    for (int i = 0; i < a2->state_count; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "b%.60s", a2->states[i].name);
        auto_add_state(a, name, false, a2->states[i].is_final);
    }
    for (int t = 0; t < a1->transition_count; t++) {
        Transition *tr = &a1->transitions[t];
        auto_add_transition(a, tr->from, tr->to, tr->symbol);
    }
    for (int t = 0; t < a2->transition_count; t++) {
        Transition *tr = &a2->transitions[t];
        auto_add_transition(a, off2 + tr->from, off2 + tr->to, tr->symbol);
    }
    for (int i = 0; i < a1->state_count; i++)
        if (a1->states[i].is_final)
            for (int j = 0; j < a2->state_count; j++)
                if (a2->states[j].is_initial)
                    auto_add_transition(a, i, off2 + j, EPSILON);
    auto_update_alphabet(a);
    return a;
}

static Automaton *thompson_star(const Automaton *a1) {
    Automaton *a = auto_create("star", AUTO_EPSILON_NFA);
    int qs = auto_add_state(a, "qs", true, true);
    int qf = qs;
    int off = 1;
    for (int i = 0; i < a1->state_count; i++)
        auto_add_state(a, a1->states[i].name, false, false);
    for (int t = 0; t < a1->transition_count; t++) {
        Transition *tr = &a1->transitions[t];
        auto_add_transition(a, off + tr->from, off + tr->to, tr->symbol);
    }
    for (int i = 0; i < a1->state_count; i++) {
        if (a1->states[i].is_initial)
            auto_add_transition(a, qs, off + i, EPSILON);
        if (a1->states[i].is_final) {
            auto_add_transition(a, off + i, qf, EPSILON);
            auto_add_transition(a, off + i, off + 0, EPSILON);
        }
    }
    auto_add_transition(a, qs, off, EPSILON);
    auto_update_alphabet(a);
    return a;
}

Automaton *thompson_build(const RegexNode *regex) {
    if (!regex) return thompson_base_epsilon();
    switch (regex->type) {
    case RE_EMPTY_SET: return thompson_base_empty();
    case RE_EPSILON: return thompson_base_epsilon();
    case RE_SYMBOL: return thompson_base_symbol(regex->symbol);
    case RE_UNION: {
        Automaton *l = thompson_build(regex->left);
        Automaton *r = thompson_build(regex->right);
        Automaton *u = thompson_union(l, r);
        auto_free(l); auto_free(r);
        return u;
    }
    case RE_CONCAT: {
        Automaton *l = thompson_build(regex->left);
        Automaton *r = thompson_build(regex->right);
        Automaton *c = thompson_concat(l, r);
        auto_free(l); auto_free(r);
        return c;
    }
    case RE_STAR: {
        Automaton *l = thompson_build(regex->left);
        Automaton *s = thompson_star(l);
        auto_free(l);
        return s;
    }
    }
    return thompson_base_epsilon();
}

Automaton *thompson_from_string(const char *regex_str) {
    RegexNode *node = regex_parse(regex_str);
    Automaton *a = thompson_build(node);
    regex_free(node);
    snprintf(a->name, MAX_NAME, "thompson");
    return a;
}
