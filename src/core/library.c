#include "library.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIBRARY_DIR "library"

static const LibraryEntry ENTRIES[] = {
    {1, "library/01_nfa_nondeterministe.txt",
     "AFN non-deterministe",
     "Deux lectures possibles sur 'a' — ideal pour tester la determinisation (fig. 3.8 cours)"},
    {2, "library/02_dfa_compte_a_mod3.txt",
     "AFD compteur modulo 3",
     "Reconnait les mots dont le nombre de 'a' est divisible par 3 (fig. 3.3 cours)"},
    {3, "library/03_epsilon_afn_a_star_b_star.txt",
     "epsilon-AFN pour a*b*",
     "Transitions spontanees — tester epsilon-fermeture et suppression des eps (fig. 3.11)"},
    {4, "library/04_dfa_finit_par_bb.txt",
     "AFD mots finissant par bb",
     "Langage (a+b)*bb — bon candidat pour minimisation et extraction regex"},
};

static bool file_readable(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    fclose(f);
    return true;
}

static const char *library_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

int library_count(void) {
    return (int)(sizeof(ENTRIES) / sizeof(ENTRIES[0]));
}

const LibraryEntry *library_get(int index) {
    if (index < 0 || index >= library_count()) return NULL;
    return &ENTRIES[index];
}

const char *library_dir(void) {
    return LIBRARY_DIR;
}

void library_print_catalog(void) {
    printf("=== Automates disponibles (dossier %s/) ===\n\n", LIBRARY_DIR);
    for (int i = 0; i < library_count(); i++) {
        printf(" %d. %s\n", ENTRIES[i].id, ENTRIES[i].title);
        printf("    Fichier : %s\n", library_basename(ENTRIES[i].filename));
        printf("    %s\n\n", ENTRIES[i].description);
    }
    printf("Astuce : entrez un numero (1-%d) ou juste le nom du fichier.\n", library_count());
    printf("         Ex: 1  ou  01_nfa_nondeterministe.txt\n");
    printf(" 0. Annuler\n");
}

static char *try_resolve_path(const char *input) {
    if (!input || !input[0]) return NULL;

    if (file_readable(input))
        return str_dup(input);

    char buf[512];
    snprintf(buf, sizeof(buf), "%s/%s", LIBRARY_DIR, input);
    if (file_readable(buf))
        return str_dup(buf);

    snprintf(buf, sizeof(buf), "./%s/%s", LIBRARY_DIR, input);
    if (file_readable(buf))
        return str_dup(buf);

    for (int i = 0; i < library_count(); i++) {
        const char *base = library_basename(ENTRIES[i].filename);
        if (strcmp(base, input) == 0) {
            if (file_readable(ENTRIES[i].filename))
                return str_dup(ENTRIES[i].filename);
            snprintf(buf, sizeof(buf), "%s/%s", LIBRARY_DIR, base);
            if (file_readable(buf))
                return str_dup(buf);
        }
    }
    return NULL;
}

Automaton *library_load(int index) {
    const LibraryEntry *e = library_get(index);
    if (!e) return NULL;
    char *resolved = try_resolve_path(e->filename);
    if (!resolved) resolved = try_resolve_path(library_basename(e->filename));
    if (!resolved) return NULL;
    Automaton *a = auto_load_from_file(resolved);
    free(resolved);
    return a;
}

Automaton *library_load_from_input(const char *input) {
    if (!input || !input[0]) return NULL;

    char *end = NULL;
    long num = strtol(input, &end, 10);
    if (end && *end == '\0' && num >= 1 && num <= library_count())
        return library_load((int)num - 1);

    char *resolved = try_resolve_path(input);
    if (!resolved) return NULL;
    Automaton *a = auto_load_from_file(resolved);
    free(resolved);
    return a;
}
