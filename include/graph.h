#ifndef GRAPH_H
#define GRAPH_H

#include "automaton.h"

bool graph_render_pdf(const Automaton *a, const char *pdf_path);
bool graph_render_svg(const Automaton *a, const char *svg_path);
bool graph_render_png(const Automaton *a, const char *png_path);
bool graph_open_viewer(const Automaton *a);

#endif
