#include "automaton.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Automaton *auto_create(const char *name, AutomatonType type) {
    Automaton *a = calloc(1, sizeof(Automaton));
    if (!a) return NULL;
    snprintf(a->name, MAX_NAME, "%s", name ? name : "A");
    a->type = type;
    a->sink_state = -1;
    a->alphabet = charset_create();
    return a;
}

void auto_free(Automaton *a) {
    if (!a) return;
    free(a->states);
    free(a->transitions);
    free(a);
}

Automaton *auto_copy(const Automaton *src) {
    Automaton *a = auto_create(src->name, src->type);
    a->state_count = src->state_count;
    a->states = calloc(src->state_count, sizeof(State));
    memcpy(a->states, src->states, src->state_count * sizeof(State));
    a->transition_count = src->transition_count;
    a->transitions = calloc(src->transition_count, sizeof(Transition));
    memcpy(a->transitions, src->transitions, src->transition_count * sizeof(Transition));
    a->alphabet = src->alphabet;
    a->is_complete = src->is_complete;
    a->sink_state = src->sink_state;
    return a;
}

int auto_add_state(Automaton *a, const char *name, bool initial, bool final) {
    if (a->state_count >= MAX_STATES) return -1;
    int id = a->state_count;
    a->states = xrealloc(a->states, (a->state_count + 1) * sizeof(State));
    snprintf(a->states[id].name, MAX_NAME, "%s", name ? name : "q");
    a->states[id].id = id;
    a->states[id].is_initial = initial;
    a->states[id].is_final = final;
    a->state_count++;
    return id;
}

State *auto_find_state(const Automaton *a, int id) {
    if (id < 0 || id >= a->state_count) return NULL;
    return &a->states[id];
}

State *auto_find_state_by_name(const Automaton *a, const char *name) {
    for (int i = 0; i < a->state_count; i++)
        if (strcmp(a->states[i].name, name) == 0) return &a->states[i];
    return NULL;
}

void auto_set_initial(Automaton *a, int id) {
    for (int i = 0; i < a->state_count; i++)
        a->states[i].is_initial = (i == id);
}

void auto_set_final(Automaton *a, int id, bool final) {
    State *s = auto_find_state(a, id);
    if (s) s->is_final = final;
}

void auto_add_transition(Automaton *a, int from, int to, char symbol) {
    a->transitions = xrealloc(a->transitions, (a->transition_count + 1) * sizeof(Transition));
    a->transitions[a->transition_count].from = from;
    a->transitions[a->transition_count].to = to;
    a->transitions[a->transition_count].symbol = symbol;
    a->transition_count++;
    if (symbol != EPSILON)
        charset_add(&a->alphabet, symbol);
}

bool auto_has_transition(const Automaton *a, int from, char symbol, int to) {
    for (int i = 0; i < a->transition_count; i++) {
        Transition *t = &a->transitions[i];
        if (t->from == from && t->symbol == symbol && t->to == to) return true;
    }
    return false;
}

IntSet auto_get_targets(const Automaton *a, int from, char symbol) {
    IntSet s = intset_create();
    for (int i = 0; i < a->transition_count; i++) {
        Transition *t = &a->transitions[i];
        if (t->from == from && t->symbol == symbol)
            intset_add(&s, t->to);
    }
    return s;
}

IntSet auto_get_epsilon_targets(const Automaton *a, int from) {
    return auto_get_targets(a, from, EPSILON);
}

void auto_update_alphabet(Automaton *a) {
    a->alphabet = charset_create();
    for (int i = 0; i < a->transition_count; i++)
        if (a->transitions[i].symbol != EPSILON)
            charset_add(&a->alphabet, a->transitions[i].symbol);
}

void auto_renumber_states(Automaton *a) {
    for (int i = 0; i < a->state_count; i++)
        a->states[i].id = i;
}

static const char *auto_type_str(AutomatonType t) {
    switch (t) {
    case AUTO_DFA: return "AFD";
    case AUTO_NFA: return "AFN";
    case AUTO_EPSILON_NFA: return "epsilon-AFN";
    default: return "?";
    }
}

void auto_print(const Automaton *a) {
    printf("Automate: %s [%s]%s\n", a->name, auto_type_str(a->type),
           a->is_complete ? " (complet)" : "");
    char *alpha = charset_to_string(&a->alphabet);
    printf("Alphabet: %s\n", alpha);
    free(alpha);
    printf("Etats:\n");
    for (int i = 0; i < a->state_count; i++) {
        State *s = &a->states[i];
        printf("  %s%s%s\n", s->name,
               s->is_initial ? " (initial)" : "",
               s->is_final ? " (final)" : "");
    }
    printf("Transitions:\n");
    for (int i = 0; i < a->transition_count; i++) {
        Transition *t = &a->transitions[i];
        const char *lbl = (t->symbol == EPSILON) ? "epsilon" : NULL;
        char sym[8];
        if (!lbl) {
            sym[0] = t->symbol;
            sym[1] = '\0';
            lbl = sym;
        }
        printf("  %s --%s--> %s\n", a->states[t->from].name, lbl, a->states[t->to].name);
    }
}

bool auto_save_dot(const Automaton *a, const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "digraph \"%s\" {\n", a->name);
    fprintf(f, "  rankdir=LR;\n");
    fprintf(f, "  node [shape=circle, fontname=Helvetica];\n");
    fprintf(f, "  edge [fontname=Helvetica];\n");

    for (int i = 0; i < a->state_count; i++) {
        State *s = &a->states[i];
        if (s->is_final)
            fprintf(f, "  \"%s\" [shape=doublecircle];\n", s->name);
        if (s->is_initial)
            fprintf(f, "  start [shape=point, width=0.1];\n  start -> \"%s\";\n", s->name);
    }

    for (int i = 0; i < a->transition_count; i++) {
        Transition *t = &a->transitions[i];
        const char *lbl = (t->symbol == EPSILON) ? "ε" : NULL;
        char sym[8];
        if (!lbl) {
            sym[0] = t->symbol;
            sym[1] = '\0';
            lbl = sym;
        }
        fprintf(f, "  \"%s\" -> \"%s\" [label=\"%s\"];\n",
                a->states[t->from].name, a->states[t->to].name, lbl);
    }
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

Automaton *auto_load_from_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;

    Automaton *a = auto_create("loaded", AUTO_NFA);
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *p = str_trim(line);
        if (!p[0] || p[0] == '#') continue;

        if (strncmp(p, "name:", 5) == 0) {
            char *n = str_trim(p + 5);
            snprintf(a->name, MAX_NAME, "%s", n);
        } else if (strncmp(p, "type:", 5) == 0) {
            char *t = str_trim(p + 5);
            if (strcmp(t, "DFA") == 0 || strcmp(t, "AFD") == 0) a->type = AUTO_DFA;
            else if (strcmp(t, "epsilon") == 0) a->type = AUTO_EPSILON_NFA;
            else a->type = AUTO_NFA;
        } else if (strncmp(p, "state:", 6) == 0) {
            char name[MAX_NAME];
            int init = 0, fin = 0;
            sscanf(p + 6, "%63s %d %d", name, &init, &fin);
            auto_add_state(a, name, init != 0, fin != 0);
        } else if (strncmp(p, "trans:", 6) == 0) {
            char from[MAX_NAME], to[MAX_NAME], sym[16];
            sscanf(p + 6, "%63s %63s %15s", from, to, sym);
            State *sf = auto_find_state_by_name(a, from);
            State *st = auto_find_state_by_name(a, to);
            if (!sf || !st) continue;
            char c = EPSILON;
            if (strcmp(sym, "epsilon") != 0 && strcmp(sym, "eps") != 0 && sym[0])
                c = sym[0];
            auto_add_transition(a, sf->id, st->id, c);
        }
    }
    fclose(f);
    auto_update_alphabet(a);
    return a;
}
