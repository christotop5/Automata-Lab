#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *xrealloc(void *ptr, size_t size) {
    void *p = realloc(ptr, size);
    if (!p && size > 0) {
        fprintf(stderr, "memoire insuffisante\n");
        exit(1);
    }
    return p;
}

char *str_dup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

char *str_trim(char *s) {
    if (!s) return NULL;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
    return s;
}

IntSet intset_create(void) {
    IntSet s = {0};
    s.capacity = 8;
    s.items = malloc(s.capacity * sizeof(int));
    s.count = 0;
    return s;
}

void intset_free(IntSet *s) {
    if (!s) return;
    free(s->items);
    s->items = NULL;
    s->count = s->capacity = 0;
}

void intset_clear(IntSet *s) {
    if (!s) return;
    s->count = 0;
}

bool intset_contains(const IntSet *s, int v) {
    for (int i = 0; i < s->count; i++)
        if (s->items[i] == v) return true;
    return false;
}

void intset_add(IntSet *s, int v) {
    if (intset_contains(s, v)) return;
    if (s->count >= s->capacity) {
        s->capacity *= 2;
        s->items = xrealloc(s->items, s->capacity * sizeof(int));
    }
    s->items[s->count++] = v;
}

void intset_remove(IntSet *s, int v) {
    for (int i = 0; i < s->count; i++) {
        if (s->items[i] == v) {
            s->items[i] = s->items[s->count - 1];
            s->count--;
            return;
        }
    }
}

IntSet intset_copy(const IntSet *s) {
    IntSet c = intset_create();
    for (int i = 0; i < s->count; i++)
        intset_add(&c, s->items[i]);
    return c;
}

bool intset_equal(const IntSet *a, const IntSet *b) {
    if (a->count != b->count) return false;
    for (int i = 0; i < a->count; i++)
        if (!intset_contains(b, a->items[i])) return false;
    return true;
}

int intset_find_index(const IntSet *list, int count, const IntSet *target) {
    for (int i = 0; i < count; i++)
        if (intset_equal(&list[i], target)) return i;
    return -1;
}

char *intset_to_string(const IntSet *s) {
    if (s->count == 0) return str_dup("{}");
    size_t cap = 16;
    char *buf = malloc(cap);
    strcpy(buf, "{");
    for (int i = 0; i < s->count; i++) {
        char tmp[32];
        snprintf(tmp, sizeof(tmp), "%s%d", i ? "," : "", s->items[i]);
        size_t need = strlen(buf) + strlen(tmp) + 2;
        if (need > cap) {
            cap = need * 2;
            buf = xrealloc(buf, cap);
        }
        strcat(buf, tmp);
    }
    strcat(buf, "}");
    return buf;
}

CharSet charset_create(void) {
    CharSet s = {0};
    return s;
}

bool charset_contains(const CharSet *s, char c) {
    for (int i = 0; i < s->count; i++)
        if (s->items[i] == c) return true;
    return false;
}

void charset_add(CharSet *s, char c) {
    if (charset_contains(s, c) || s->count >= MAX_ALPHABET) return;
    s->items[s->count++] = c;
}

void charset_merge(CharSet *dst, const CharSet *src) {
    for (int i = 0; i < src->count; i++)
        charset_add(dst, src->items[i]);
}

char *charset_to_string(const CharSet *s) {
    size_t cap = s->count + 4;
    char *buf = malloc(cap);
    buf[0] = '{';
    buf[1] = '\0';
    for (int i = 0; i < s->count; i++) {
        char tmp[8];
        snprintf(tmp, sizeof(tmp), "%s%c", i ? "," : "", s->items[i]);
        size_t need = strlen(buf) + strlen(tmp) + 2;
        if (need > cap) {
            cap = need * 2;
            buf = xrealloc(buf, cap);
        }
        strcat(buf, tmp);
    }
    strcat(buf, "}");
    return buf;
}
