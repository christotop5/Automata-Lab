#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdbool.h>

#define EPSILON '\0'
#define MAX_ALPHABET 64
#define MAX_STATES 256
#define MAX_NAME 64

typedef struct IntSet {
    int *items;
    int count;
    int capacity;
} IntSet;

typedef struct CharSet {
    char items[MAX_ALPHABET];
    int count;
} CharSet;

IntSet intset_create(void);
void intset_free(IntSet *s);
void intset_clear(IntSet *s);
bool intset_contains(const IntSet *s, int v);
void intset_add(IntSet *s, int v);
void intset_remove(IntSet *s, int v);
IntSet intset_copy(const IntSet *s);
bool intset_equal(const IntSet *a, const IntSet *b);
int intset_find_index(const IntSet *list, int count, const IntSet *target);
char *intset_to_string(const IntSet *s);

CharSet charset_create(void);
bool charset_contains(const CharSet *s, char c);
void charset_add(CharSet *s, char c);
void charset_merge(CharSet *dst, const CharSet *src);
char *charset_to_string(const CharSet *s);

char *str_dup(const char *s);
char *str_trim(char *s);
void *xrealloc(void *ptr, size_t size);

#endif
