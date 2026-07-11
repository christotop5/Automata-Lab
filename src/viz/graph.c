#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool run_dot(const char *dot_path, const char *fmt, const char *out_path) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "dot -T%s \"%s\" -o \"%s\" 2>/dev/null", fmt, dot_path, out_path);
    return system(cmd) == 0;
}

bool graph_render_pdf(const Automaton *a, const char *pdf_path) {
    char dot_path[256];
    snprintf(dot_path, sizeof(dot_path), "%s.dot", pdf_path);
    if (!auto_save_dot(a, dot_path)) return false;
    bool ok = run_dot(dot_path, "pdf", pdf_path);
    remove(dot_path);
    return ok;
}

bool graph_render_svg(const Automaton *a, const char *svg_path) {
    char dot_path[256];
    snprintf(dot_path, sizeof(dot_path), "%s.dot", svg_path);
    if (!auto_save_dot(a, dot_path)) return false;
    bool ok = run_dot(dot_path, "svg", svg_path);
    remove(dot_path);
    return ok;
}

bool graph_render_png(const Automaton *a, const char *png_path) {
    char dot_path[256];
    snprintf(dot_path, sizeof(dot_path), "%s.dot", png_path);
    if (!auto_save_dot(a, dot_path)) return false;
    bool ok = run_dot(dot_path, "png", png_path);
    remove(dot_path);
    return ok;
}

bool graph_open_viewer(const Automaton *a) {
    const char *svg = "/tmp/automata_preview.svg";
    if (!graph_render_svg(a, svg)) return false;
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "xdg-open \"%s\" 2>/dev/null &", svg);
    return system(cmd) == 0;
}
