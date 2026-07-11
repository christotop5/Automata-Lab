#include "closure_ops.h"
#include "complete_dfa.h"
#include "nfa_to_dfa.h"
#include <stdio.h>
#include <string.h>

/* Returns a complete, deterministic copy of any automaton (needed for
   intersection and complement, which are defined on complete DFAs). */
static Automaton *as_complete_dfa(const Automaton *a) {
    Automaton *det = nfa_to_dfa(a);
    Automaton *comp = complete_dfa(det);
    auto_free(det);
    return comp;
}

Automaton *closure_union(const Automaton *a1, const Automaton *a2) {
    Automaton *u = auto_create("union", AUTO_NFA);
    CharSet alpha = a1->alphabet;
    charset_merge(&alpha, &a2->alphabet);
    u->alphabet = alpha;

    int off2 = a1->state_count;
    int qs = auto_add_state(u, "qs", true, false);
    int qf = auto_add_state(u, "qf", false, true);

    for (int i = 0; i < a1->state_count; i++)
        auto_add_state(u, a1->states[i].name, false, false);
    for (int i = 0; i < a2->state_count; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "b%d", i);
        auto_add_state(u, name, false, false);
    }

    for (int i = 0; i < a1->state_count; i++) {
        if (a1->states[i].is_initial)
            auto_add_transition(u, qs, 1 + i, EPSILON);
        if (a1->states[i].is_final)
            auto_add_transition(u, 1 + i, qf, EPSILON);
    }
    for (int i = 0; i < a2->state_count; i++) {
        int id = 1 + off2 + i;
        if (a2->states[i].is_initial)
            auto_add_transition(u, qs, id, EPSILON);
        if (a2->states[i].is_final)
            auto_add_transition(u, id, qf, EPSILON);
    }

    for (int t = 0; t < a1->transition_count; t++) {
        Transition *tr = &a1->transitions[t];
        auto_add_transition(u, 1 + tr->from, 1 + tr->to, tr->symbol);
    }
    for (int t = 0; t < a2->transition_count; t++) {
        Transition *tr = &a2->transitions[t];
        auto_add_transition(u, 1 + off2 + tr->from, 1 + off2 + tr->to, tr->symbol);
    }
    u->type = AUTO_EPSILON_NFA;
    return u;
}

Automaton *closure_intersection(const Automaton *a1, const Automaton *a2) {
    Automaton *c1 = as_complete_dfa(a1);
    Automaton *c2 = as_complete_dfa(a2);
    Automaton *p = auto_create("inter", AUTO_DFA);
    p->alphabet = c1->alphabet;
    charset_merge(&p->alphabet, &c2->alphabet);

    for (int i = 0; i < c1->state_count * c2->state_count; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "(%d,%d)", i / c2->state_count, i % c2->state_count);
        bool init = (i / c2->state_count == 0) && (i % c2->state_count == 0);
        bool fin = c1->states[i / c2->state_count].is_final &&
                   c2->states[i % c2->state_count].is_final;
        auto_add_state(p, name, init, fin);
    }

    for (int i = 0; i < p->state_count; i++) {
        int q1 = i / c2->state_count;
        int q2 = i % c2->state_count;
        for (int ai = 0; ai < p->alphabet.count; ai++) {
            char sym = p->alphabet.items[ai];
            IntSet t1 = auto_get_targets(c1, q1, sym);
            IntSet t2 = auto_get_targets(c2, q2, sym);
            if (t1.count && t2.count) {
                int dest = t1.items[0] * c2->state_count + t2.items[0];
                auto_add_transition(p, i, dest, sym);
            }
            intset_free(&t1);
            intset_free(&t2);
        }
    }
    auto_free(c1);
    auto_free(c2);
    return p;
}

Automaton *closure_complement(const Automaton *dfa) {
    Automaton *c = as_complete_dfa(dfa);
    for (int i = 0; i < c->state_count; i++)
        c->states[i].is_final = !c->states[i].is_final;
    snprintf(c->name, MAX_NAME, "complement");
    return c;
}

Automaton *closure_concatenation(const Automaton *a1, const Automaton *a2) {
    Automaton *c = auto_create("concat", AUTO_EPSILON_NFA);
    c->alphabet = a1->alphabet;
    charset_merge(&c->alphabet, &a2->alphabet);
    int off2 = a1->state_count;
    for (int i = 0; i < a1->state_count; i++)
        auto_add_state(c, a1->states[i].name, a1->states[i].is_initial, false);
    for (int i = 0; i < a2->state_count; i++) {
        char name[MAX_NAME];
        snprintf(name, MAX_NAME, "b%d", i);
        auto_add_state(c, name, false, a2->states[i].is_final);
    }
    for (int t = 0; t < a1->transition_count; t++) {
        Transition *tr = &a1->transitions[t];
        auto_add_transition(c, tr->from, tr->to, tr->symbol);
    }
    for (int t = 0; t < a2->transition_count; t++) {
        Transition *tr = &a2->transitions[t];
        auto_add_transition(c, off2 + tr->from, off2 + tr->to, tr->symbol);
    }
    for (int i = 0; i < a1->state_count; i++)
        if (a1->states[i].is_final)
            for (int j = 0; j < a2->state_count; j++)
                if (a2->states[j].is_initial)
                    auto_add_transition(c, i, off2 + j, EPSILON);
    return c;
}

Automaton *closure_star(const Automaton *a) {
    Automaton *s = auto_copy(a);
    s->type = AUTO_EPSILON_NFA;
    for (int i = 0; i < s->state_count; i++) {
        if (s->states[i].is_final) {
            for (int j = 0; j < s->state_count; j++)
                if (s->states[j].is_initial)
                    auto_add_transition(s, i, j, EPSILON);
        }
        if (s->states[i].is_initial)
            s->states[i].is_final = true;
    }
    snprintf(s->name, MAX_NAME, "star");
    return s;
}
