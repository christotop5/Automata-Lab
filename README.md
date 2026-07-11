# Automata Lab — INF342

Outil en **C modulaire** pour manipuler les automates finis et les expressions régulières, conforme au cours INF3421 (Dr Etienne Kouokam).

## Prérequis

- `gcc` (C11)
- `make`
- **Graphviz** (`dot`) pour la visualisation PDF/SVG/PNG

```bash
sudo apt install graphviz
```

## Compilation

```bash
cd automata-lab
make
```

## Lancement

```bash
./automata-lab
```

L'interface **efface l'écran** à chaque nouvelle page (`clear`) pour une navigation plus lisible.

## Démarrage rapide

```text
Option 2  → Liste des 4 automates s'affiche
           → Tapez 1  OU  01_nfa_nondeterministe.txt
Option 5  → Afficher l'automate
Option 6  → Exporter en PDF
Option 8  → Déterminiser (si AFN)
```

Le programme cherche automatiquement dans le dossier **`library/`** — pas besoin du chemin complet.

## Affichage et sauvegarde après chaque opération

Chaque transformation (déterminisation, minimisation, émondage, clôtures…) :

1. **affiche l'automate de départ** puis **l'automate résultat en entier**
   (états, transitions, états initiaux/finaux) — plus de simple message
   « opération terminée » ;
2. **propose de sauvegarder une image** du résultat pour le visualiser
   directement. Il suffit de taper un nom :

```text
Sauvegarder une image de cet automate ? (ex: resultat.png / resultat.pdf, ENTER = ignorer) :
```

Le **format est déduit de l'extension** (`.png`, `.pdf`, `.svg`) ; un nom sans
extension est enregistré en PNG. Le programme propose ensuite d'ouvrir l'image
(`xdg-open`).

> Les options 7 (systèmes d'équations), 18 (Thompson) et 20 (Glushkov)
> **construisent** un automate : elles ne nécessitent pas de charger un
> automate au préalable.

## Bibliothèque d'automates (`library/`)

Quatre automates prêts à l'emploi, chargés en un clic via le menu :

| # | Fichier | Type | Description |
|---|---------|------|-------------|
| 1 | `01_nfa_nondeterministe.txt` | AFN | Non-déterminisme sur `a` (fig. 3.8 cours) |
| 2 | `02_dfa_compte_a_mod3.txt` | AFD | Compte les `a` modulo 3 (fig. 3.3) |
| 3 | `03_epsilon_afn_a_star_b_star.txt` | epsilon-AFN | Langage `a*b*` (fig. 3.11) |
| 4 | `04_dfa_finit_par_bb.txt` | AFD | Mots finissant par `bb` — `(a+b)*bb` |

### Charger un automate (option 2)

Le menu affiche la **liste complète** puis accepte :

| Entrée | Exemple | Résultat |
|--------|---------|----------|
| Numéro | `1` | Charge le 1er automate |
| Nom fichier | `01_nfa_nondeterministe.txt` | Cherche dans `library/` |
| Chemin complet | `library/02_dfa_...txt` | Charge directement |

Le code teste automatiquement : `fichier`, `library/fichier`, `./library/fichier`.

### Ajouter vos propres automates

1. Créez un fichier `.txt` dans `library/` en suivant `library/FORMAT.txt`
2. Chargez-le via **option 2** en tapant son nom de fichier
3. Pour l'afficher dans la liste proposée, ajoutez une entrée dans `src/core/library.c`

**Format minimal :**

```txt
name: MonAutomate
type: NFA

state: q0 1 0
state: q1 0 1
trans: q0 q1 a
```

| Ligne | Signification |
|-------|---------------|
| `name:` | Nom affiché (optionnel) |
| `type:` | `NFA`, `DFA` ou `epsilon` |
| `state:` | `nom initial(1/0) final(1/0)` |
| `trans:` | `source destination symbole` (`epsilon` pour ε) |

## Structure du projet

```
automata-lab/
├── include/          # En-têtes (.h) — une par module
├── src/
│   ├── core/         # Structures, UI, bibliothèque
│   ├── algorithms/   # Un fichier par algorithme
│   └── viz/          # Visualisation Graphviz
├── library/          # Automates .txt + FORMAT.txt
├── Makefile
├── README.md
└── understand.md
```

## Structure de données `Automaton`

Représentation unifiée pour **AFN**, **AFD** et **epsilon-AFN** :

| Champ | Rôle |
|-------|------|
| `type` | `AUTO_NFA`, `AUTO_DFA`, `AUTO_EPSILON_NFA` |
| `states[]` | États (id, nom, initial, final) |
| `transitions[]` | Triplets `(from, symbol, to)` — `EPSILON` = transition ε |
| `alphabet` | Ensemble des symboles |
| `is_complete` | AFD complet ou non |

## Bibliothèque graphique : Graphviz

- Génération de fichiers **DOT** depuis l'automate
- Export **PDF**, **SVG**, **PNG** via `dot`
- Standard pour les diagrammes de transition en théorie des langages

## Algorithmes implémentés

| Menu | Module | Description |
|------|--------|-------------|
| 7 | `equation_solver` | Système d'équations → regex (Arden/Gauss) |
| 8 | `nfa_to_dfa` | Déterminisation (sous-ensembles) |
| 9 | `automaton_to_regex` | Extraction regex (Brzozowski-McCluskey) |
| 10 | `complete_dfa` | Complétion AFD |
| 11 | `state_analysis` | États accessibles / co-accessibles / utiles |
| 12 | `trim_automaton` | Émondage |
| 13–17 | conversions | AFN ↔ AFD ↔ epsilon-AFN |
| 18 | `thompson` | Regex → epsilon-AFN |
| 19 | `minimize` | Minimisation Moore |
| 20 | `glushkov` | Regex → AFN |
| 21 | `canonize` | Automate canonique |
| 22 | `closure_ops` | Union, intersection, complément, concat, étoile |

## Chaîne complète (cours §4.4)

```
Expression régulière → Thompson → epsilon-AFN → AFD → Minimisation → AFD minimal
```

## Parcours suggéré avec la bibliothèque

```text
# Automate 1 (AFN) : option 2→1, puis 9 (déterminiser), 7 (PDF)
# Automate 3 (ε-AFN) : option 2→3, puis 16 (ε-fermeture), 17 (→ AFD)
# Automate 4 (AFD) : option 2→4, puis 10 (regex), 20 (minimiser)
```

## Auteur

Projet INF342 — L3 Informatique, Université de Yaoundé I
