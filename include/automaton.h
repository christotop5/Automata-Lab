#ifndef AUTOMATON_H
#define AUTOMATON_H

#include "utils.h"
#include <stdbool.h>

typedef enum {
    AUTO_NFA,
    AUTO_DFA,
    AUTO_EPSILON_NFA
} AutomatonType;

typedef struct Transition {
    int from;
    int to;
    char symbol; /* EPSILON for epsilon transitions */
} Transition;

typedef struct State {
    int id;
    char name[MAX_NAME];
    bool is_initial;
    bool is_final;
} State;

typedef struct Automaton {
    char name[MAX_NAME];
    AutomatonType type;
    State *states;
    int state_count;
    Transition *transitions;
    int transition_count;
    CharSet alphabet;
    bool is_complete;
    int sink_state; /* -1 if none */
} Automaton;

Automaton *auto_create(const char *name, AutomatonType type);
void auto_free(Automaton *a);
Automaton *auto_copy(const Automaton *a);

int auto_add_state(Automaton *a, const char *name, bool initial, bool final);
State *auto_find_state(const Automaton *a, int id);
State *auto_find_state_by_name(const Automaton *a, const char *name);
void auto_set_initial(Automaton *a, int id);
void auto_set_final(Automaton *a, int id, bool final);

void auto_add_transition(Automaton *a, int from, int to, char symbol);
bool auto_has_transition(const Automaton *a, int from, char symbol, int to);
IntSet auto_get_targets(const Automaton *a, int from, char symbol);
IntSet auto_get_epsilon_targets(const Automaton *a, int from);

void auto_update_alphabet(Automaton *a);
void auto_renumber_states(Automaton *a);
void auto_print(const Automaton *a);
bool auto_save_dot(const Automaton *a, const char *path);
Automaton *auto_load_from_file(const char *path);

#endif
