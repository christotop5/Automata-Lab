#ifndef LIBRARY_H
#define LIBRARY_H

#include "automaton.h"

typedef struct {
    int id;
    const char *filename;
    const char *title;
    const char *description;
} LibraryEntry;

int library_count(void);
const LibraryEntry *library_get(int index);
const char *library_dir(void);
Automaton *library_load(int index);
Automaton *library_load_from_input(const char *input);
void library_print_catalog(void);

#endif
