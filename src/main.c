#include "automaton.h"
#include "regex.h"
#include "equation_system.h"
#include "graph.h"
#include "ui.h"
#include "library.h"
#include "equation_solver.h"
#include "nfa_to_dfa.h"
#include "automaton_to_regex.h"
#include "complete_dfa.h"
#include "state_analysis.h"
#include "trim_automaton.h"
#include "dfa_to_nfa.h"
#include "nfa_epsilon_convert.h"
#include "epsilon_closure.h"
#include "epsilon_nfa_to_dfa.h"
#include "dfa_to_epsilon_nfa.h"
#include "thompson.h"
#include "minimize.h"
#include "glushkov.h"
#include "canonize.h"
#include "closure_ops.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Automaton *current = NULL;

static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static char *read_line(const char *prompt) {
    static char buf[512];
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, sizeof(buf), stdin)) return NULL;
    buf[strcspn(buf, "\n")] = '\0';
    return buf;
}

static void replace_current(Automaton *a) {
    if (current) auto_free(current);
    current = a;
}

/* Proposes to render the automaton to an image so the user can visualise it
   right after an operation. The format is inferred from the file extension
   (.pdf / .svg / .png); a bare name defaults to PNG. */
static void offer_visualize(const Automaton *a) {
    if (!a) return;
    char *ans = read_line("\nSauvegarder une image de cet automate ? "
                          "(ex: resultat.png / resultat.pdf, ENTER = ignorer) : ");
    if (!ans || !ans[0]) return;

    char path[512];
    snprintf(path, sizeof(path), "%s", ans);
    const char *dot = strrchr(path, '.');

    bool ok;
    if (dot && strcmp(dot, ".pdf") == 0) {
        ok = graph_render_pdf(a, path);
    } else if (dot && strcmp(dot, ".svg") == 0) {
        ok = graph_render_svg(a, path);
    } else if (dot && strcmp(dot, ".png") == 0) {
        ok = graph_render_png(a, path);
    } else {
        strncat(path, ".png", sizeof(path) - strlen(path) - 1);
        ok = graph_render_png(a, path);
    }

    if (!ok) {
        printf("Echec du rendu (installez graphviz : sudo apt install graphviz).\n");
        return;
    }
    printf("Image ecrite : %s\n", path);
    char *open = read_line("Ouvrir maintenant ? (o/N) : ");
    if (open && (open[0] == 'o' || open[0] == 'O')) {
        char cmd[600];
        snprintf(cmd, sizeof(cmd), "xdg-open \"%s\" >/dev/null 2>&1 &", path);
        if (system(cmd) != 0)
            printf("(Impossible d'ouvrir automatiquement, ouvrez %s manuellement.)\n", path);
    }
}

/* Installs the result of an operation as the current automaton, prints it in
   full so the user sees exactly what was produced, then offers to save it. */
static void show_result(Automaton *a, const char *title) {
    if (!a) {
        printf("Echec de l'operation.\n");
        return;
    }
    replace_current(a);
    printf("=== %s ===\n", title);
    printf("Resultat : %d etats, %d transitions.\n\n",
           a->state_count, a->transition_count);
    auto_print(a);
    offer_visualize(a);
}

static void menu_print(void) {
    ui_clear_screen();
    printf("=== INF342 Automata Lab ===\n\n");
    if (current)
        printf("Automate courant : %s [%d etats, %d transitions]\n\n",
               current->name, current->state_count, current->transition_count);
    else
        printf("Aucun automate charge. Utilisez l'option 2 (bibliotheque).\n\n");

    printf(
        " 1. Creer automate vide (AFN)\n"
        " 2. Charger un automate (bibliotheque %s/)\n"
        " 3. Ajouter etat\n"
        " 4. Ajouter transition\n"
        " 5. Afficher automate\n"
        " 6. Visualiser (SVG/PDF/PNG)\n"
        " 7. Resoudre systeme d'equations -> regex\n"
        " 8. AFN -> AFD (determinisation)\n"
        " 9. Automate -> expression reguliere\n"
        "10. Completer AFD\n"
        "11. Etats accessibles / co-accessibles / utiles\n"
        "12. Emondage (trim)\n"
        "13. AFD -> AFN\n"
        "14. AFN <-> epsilon-AFN\n"
        "15. Epsilon-fermeture d'un etat\n"
        "16. epsilon-AFN -> AFD\n"
        "17. AFD -> epsilon-AFN\n"
        "18. Construction de Thompson (regex -> epsilon-AFN)\n"
        "19. Minimisation AFD (Moore)\n"
        "20. Construction de Glushkov (regex -> AFN)\n"
        "21. Canonisation\n"
        "22. Operations de cloture (union, intersection, ...)\n"
        " 0. Quitter\n\n"
        "Choix : ", library_dir());
    fflush(stdout);
}

static void menu_load_automaton(void) {
    ui_clear_screen();
    library_print_catalog();
    char *input = read_line("\nVotre choix (numero ou nom de fichier) : ");
    if (!input || !input[0] || strcmp(input, "0") == 0) return;

    Automaton *a = library_load_from_input(input);
    if (a) {
        replace_current(a);
        printf("\nCharge : %s (%d etats)\n", a->name, a->state_count);
    } else {
        printf("\nEchec. Essayez un numero (1-%d) ou un nom comme :\n",
               library_count());
        printf("  01_nfa_nondeterministe.txt\n");
        printf("Voir library/FORMAT.txt pour le format.\n");
    }
    ui_pause(NULL);
}

static Automaton *read_second_automaton(void) {
    library_print_catalog();
    char *input = read_line("\n2e automate (numero/nom fichier, ENTER = copie actuel) : ");
    if (input && input[0]) return library_load_from_input(input);
    if (!current) return NULL;
    return auto_copy(current);
}

int main(void) {
    int choice;
    while (1) {
        menu_print();
        if (scanf("%d", &choice) != 1) break;
        clear_input();

        if (choice == 0) break;

        if (choice == 1) {
            ui_clear_screen();
            char *name = read_line("Nom de l'automate : ");
            replace_current(auto_create(name && name[0] ? name : "A", AUTO_NFA));
            printf("Automate vide cree.\n");
            ui_pause(NULL);
            continue;
        }

        if (choice == 2) {
            menu_load_automaton();
            continue;
        }

        /* Options 7 (equations), 18 (Thompson) and 20 (Glushkov) build an
           automaton from scratch, so they do not need a current one. */
        bool builds_from_scratch = (choice == 7 || choice == 18 || choice == 20);
        if (!current && choice > 2 && !builds_from_scratch) {
            ui_clear_screen();
            printf("Chargez d'abord un automate (option 2) ou creez-en un (option 1).\n");
            ui_pause(NULL);
            continue;
        }

        ui_clear_screen();

        switch (choice) {
        case 3: {
            char *name = read_line("Nom etat : ");
            char *flags = read_line("Initial(1/0) Final(1/0) : ");
            int ini = 0, fin = 0;
            sscanf(flags, "%d %d", &ini, &fin);
            auto_add_state(current, name, ini != 0, fin != 0);
            printf("Etat '%s' ajoute.\n", name);
            break;
        }
        case 4: {
            char *from = read_line("Etat source : ");
            char *to = read_line("Etat destination : ");
            char *sym = read_line("Symbole (epsilon / eps / e) : ");
            State *sf = auto_find_state_by_name(current, from);
            State *st = auto_find_state_by_name(current, to);
            if (!sf || !st) {
                printf("Etat inconnu.\n");
                break;
            }
            char c = EPSILON;
            if (strcmp(sym, "epsilon") && strcmp(sym, "eps") && strcmp(sym, "e") && sym[0])
                c = sym[0];
            auto_add_transition(current, sf->id, st->id, c);
            if (c == EPSILON) current->type = AUTO_EPSILON_NFA;
            printf("Transition ajoutee.\n");
            break;
        }
        case 5:
            auto_print(current);
            break;
        case 6: {
            char *fmt = read_line("Format (pdf/svg/png) : ");
            char *out = read_line("Fichier sortie : ");
            bool ok = false;
            if (strcmp(fmt, "pdf") == 0) ok = graph_render_pdf(current, out);
            else if (strcmp(fmt, "svg") == 0) ok = graph_render_svg(current, out);
            else ok = graph_render_png(current, out);
            printf("%s\n", ok ? "Rendu OK." : "Echec (installez graphviz : sudo apt install graphviz).");
            break;
        }
        case 7: {
            char *sys = read_line("Systeme (ex: X0=aX1; X1=bX0+1) : ");
            EquationSystem *es = eqsys_parse(sys);
            printf("\nSysteme lu :\n");
            eqsys_print(es);
            char *sol = eqsys_solve(es, 0);
            printf("\n== Resolution (lemme d'Arden) ==\n");
            printf("Expression reguliere : X0 = %s\n", sol);
            free(sol);
            eqsys_free(es);
            break;
        }
        case 8: {
            printf("Automate de depart (%s) :\n", current->name);
            auto_print(current);
            printf("\n");
            Automaton *d = nfa_to_dfa(current);
            snprintf(d->name, MAX_NAME, "determinise");
            show_result(d, "AFN -> AFD (construction des sous-ensembles)");
            break;
        }
        case 9: {
            printf("Automate analyse (%s) :\n", current->name);
            auto_print(current);
            char *re = automaton_to_regex(current);
            printf("\n== Elimination des etats (Brzozowski-McCluskey) ==\n");
            printf("Expression reguliere equivalente : %s\n", re);
            free(re);
            break;
        }
        case 10: {
            Automaton *c = complete_dfa(current);
            show_result(c, "AFD -> AFDC (completion, ajout d'un etat puits)");
            break;
        }
        case 11:
            printf("Automate analyse (%s) :\n", current->name);
            auto_print(current);
            printf("\n== Classification des etats ==\n");
            states_print_analysis(current);
            break;
        case 12: {
            printf("Automate de depart (%s) :\n", current->name);
            auto_print(current);
            printf("\n");
            Automaton *t = trim_automaton(current);
            show_result(t, "Emondage (conservation des seuls etats utiles)");
            break;
        }
        case 13: {
            Automaton *n = dfa_to_nfa(current);
            show_result(n, "AFD -> AFN (conversion triviale)");
            break;
        }
        case 14: {
            char *dir = read_line("Direction (to_eps / from_eps) : ");
            if (strcmp(dir, "to_eps") == 0)
                show_result(nfa_to_epsilon_nfa(current), "AFN -> epsilon-AFN");
            else
                show_result(epsilon_nfa_to_nfa(current), "epsilon-AFN -> AFN (suppression des epsilon)");
            break;
        }
        case 15: {
            char *st = read_line("Nom etat : ");
            State *s = auto_find_state_by_name(current, st);
            if (!s) { printf("Etat inconnu : %s\n", st); break; }
            IntSet cl = epsilon_closure_state(current, s->id);
            printf("\n== Epsilon-fermeture de %s ==\n", st);
            printf("Etats atteignables par transitions spontanees :\n  { ");
            for (int i = 0; i < cl.count; i++)
                printf("%s ", current->states[cl.items[i]].name);
            printf("}\n");
            intset_free(&cl);
            break;
        }
        case 16: {
            printf("epsilon-AFN de depart (%s) :\n", current->name);
            auto_print(current);
            printf("\n");
            Automaton *d = epsilon_nfa_to_dfa(current);
            show_result(d, "epsilon-AFN -> AFD (fermetures + sous-ensembles)");
            break;
        }
        case 17: {
            Automaton *e = dfa_to_epsilon_nfa(current);
            show_result(e, "AFD -> epsilon-AFN");
            break;
        }
        case 18: {
            char *re = read_line("Expression reguliere : ");
            printf("Expression lue : %s\n", re && re[0] ? re : "(vide)");
            show_result(thompson_from_string(re), "Construction de Thompson (regex -> epsilon-AFN)");
            break;
        }
        case 19: {
            printf("Automate de depart (%s) :\n", current->name);
            auto_print(current);
            printf("\n");
            Automaton *m = minimize_dfa(current);
            show_result(m, "Minimisation (Moore : determinisation + fusion des etats equivalents)");
            break;
        }
        case 20: {
            char *re = read_line("Expression reguliere : ");
            printf("Expression lue : %s\n", re && re[0] ? re : "(vide)");
            show_result(glushkov_from_string(re), "Construction de Glushkov (regex -> AFN)");
            break;
        }
        case 21: {
            printf("Automate de depart (%s) :\n", current->name);
            auto_print(current);
            printf("\n");
            Automaton *c = canonize_automaton(current);
            show_result(c, "Canonisation (AFD complet minimal, forme unique)");
            break;
        }
        case 22: {
            char *op = read_line("Operation (union/inter/compl/concat/star) : ");
            char opname[32];
            snprintf(opname, sizeof(opname), "%s", op);
            bool needs_second = (strcmp(opname, "union") == 0 ||
                                 strcmp(opname, "inter") == 0 ||
                                 strcmp(opname, "concat") == 0);
            Automaton *a2 = needs_second ? read_second_automaton() : NULL;
            Automaton *res = NULL;
            if (strcmp(opname, "union") == 0) res = closure_union(current, a2);
            else if (strcmp(opname, "inter") == 0) res = closure_intersection(current, a2);
            else if (strcmp(opname, "compl") == 0) res = closure_complement(current);
            else if (strcmp(opname, "concat") == 0) res = closure_concatenation(current, a2);
            else if (strcmp(opname, "star") == 0) res = closure_star(current);
            else { printf("Operation inconnue : %s\n", opname); }
            if (res) {
                char title[64];
                snprintf(title, sizeof(title), "Operation de cloture : %s", opname);
                show_result(res, title);
            } else if (strcmp(opname, "union") == 0 || strcmp(opname, "inter") == 0 ||
                       strcmp(opname, "compl") == 0 || strcmp(opname, "concat") == 0 ||
                       strcmp(opname, "star") == 0) {
                printf("Echec de l'operation '%s'.\n", opname);
            }
            if (a2) auto_free(a2);
            break;
        }
        default:
            printf("Choix invalide.\n");
        }

        ui_pause(NULL);
    }

    ui_clear_screen();
    if (current) auto_free(current);
    printf("Au revoir.\n");
    return 0;
}
