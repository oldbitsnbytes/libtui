# libtui

Framework C++23 de **TUI (Text User Interface)** standalone pour terminaux POSIX, construit au-dessus de [`libsl`](https://github.com/oldbitsnbytes/libsl) (sous-module `modules/libsl`).
`libtui` fournit une cellule vidéo compacte, un canvas, une hiérarchie de widgets, un compositeur racine (`desktop`) et un pipeline d'événements multi-thread maîtrisé — **sans ncurses ni bibliothèque terminal externe**.

> Projet en développement actif (version `0.1.0`). Le socle est fonctionnel et testé, mais l'API publique et certains sous-systèmes restent expérimentaux ou incomplets ; voir [Ce qui reste à faire](#ce-qui-reste-à-faire).

## État actuel

Le socle TUI est opérationnel et couvre :

- **Cellule `tcell` sur 32 bits** à référentiel fermé : octet bas = code ASCII ou index dans un catalogue de glyphes taggé, octets fg/bg = palette 8 bits, octet haut = tags source + attributs.
- **Canvas / painter** : buffer 2D de `tcell`, peinture via `painter` (`<<` chaînes, couleurs, glyphes, cadres), zones sales (`dirty_areas`).
- **Hiérarchie de widgets** : `widget` (base de tous les éléments), `window` (top-level/flottant avec backbuffer privé), `desktop` (compositeur racine standalone).
- **Compositeur `desktop`** : gestion du z-order des fenêtres, focus clavier, activation, hit-test souris, propagation des événements, composition et calcul de dirty rects minimaux par comparaison de `tcell::d`.
- **Pipeline d'entrées** : `console::cin` (thread d'entrée dédié), `keymap`/`mouse` (décodage clavier/souris), `event`, `event_queue`, `input_thread`, `event_loop`.
- **Rendu** : `renderer` séquentiel ou pool de workers configurable, encodage de tuiles/lignes en parallèle, écriture terminal unique sur le fd de sortie.
- **Thèmes** : `colors_db` (`thèmes → éléments → états`) avec API simplifiée (`find`, `color`, `set_color`, `has_theme`, `has_element`) et auto-initialisation.
- **Utilitaires** : `point`, `rect`/`dim`, `bitflags` (états, ancrages, classes, directions), `command`, `thread_pool`.
- **`sl::object` (libsl)** : arbre parent/enfants fiable, `attach()` avec rejet des cycles, `detach()` et destruction propres.

Les tests runtime de développement couvrent les fondations, `tcell`, `colors_db`, `widget`/`window`, `desktop`, la boucle d'événements, le rendu et le multi-thread. Ils sont actuellement exécutés hors dépôt (`/tmp/opencode`) ; leur intégration dans le dépôt reste à faire.

## Architecture

| Domaine | Fichiers principaux | Rôle |
|---|---|---|
| Géométrie | `sl/tui/point.*`, `sl/tui/rect.*` | Points, dimensions, rectangles, intersection/clipping, itération. |
| Cellule & glyphes | `sl/tui/tcio/tcell.*` | Cellule 32 bits, tags source, rendu UTF-8 (ASCII, graphemes, frames, braille). |
| Surface | `sl/tui/tcio/canvas.*`, `canvas.painter.cxx` | Buffer 2D de cellules, `painter`, zones sales. |
| Terminal | `sl/tui/tcio/console.*` | Termios, géométrie, titre, curseur, souris, `console::cin` (poll/eventfd). |
| Entrées | `sl/tui/tcio/keymap.*`, `mouse.*` | Décodage des séquences clavier et souris. |
| Événements | `sl/tui/event.*`, `event_queue.*`, `input_thread.*`, `event_loop.*` | File thread-safe, thread d'entrée, boucle principale. |
| Rendu | `sl/tui/renderer.*`, `sl/tui/thread_pool.*` | Encodage ANSI des zones sales, tuiles parallèles optionnelles. |
| Widgets | `sl/tui/elements/widget.*`, `window.*` | Arbre de widgets, géométrie relative/absolue, flags, focus, paint/clip, backbuffer. |
| Compositeur | `sl/tui/elements/desktop.*` | Racine standalone : fenêtres, z-order, focus, dispatch, composition, dirty rects, `run()`. |
| Thèmes | `sl/tui/colors_db.*`, `sl/tui/elements/bitflags.*` | Base de couleurs par thème/élément/état, états/ancrages/classes. |
| Commandes | `sl/tui/command.*` | Registre de commandes et événements de commande. |

### Modèle de `tcell`

`tcell::d` est un `u32` :

- **bits 0..7** : caractère ASCII **ou** index `0..255` dans un catalogue choisi par le tag source ;
- **bits 8..15** : couleur de premier plan (palette 8 bits) ;
- **bits 16..23** : couleur de fond (palette 8 bits) ;
- **bits 24..31** : tags source exclusifs (`ASCII`, `Img`, `Frame`, `Accent`, `Braille`) et attributs (`Underline`, `Skip`, `TRGB`).

Un seul tag source est actif à la fois ; `ASCII` est le tag canonique par défaut. Les setters de source (`operator=(char)`, `operator<<(grapheme::value)`, `operator<<(border_glyphes_set::index)`) remplacent le tag + l'index tout en préservant couleurs et attributs orthogonaux. `UTFd` désigne les tags de glyphes indexés (hors ASCII).

Catalogues associés :

- `ASCII` → octet = code ASCII ;
- `Img` → `glyph::table` / `grapheme` (`glyphs.h/.cxx`) ;
- `Frame` → `border_glyphes_set` (index `0..10`) ;
- `Braille` → motif `U+2800..U+28FF` (encodage UTF-8 réel dans la cellule) ;
- `Accent` → tag réservé au futur catalogue `accent_fr` (rendu vide pour l'instant) ;
- `TRGB` → **expérimental**, sans payload RGB 24 bits dans la cellule.

### Threading

- Le **thread principal** possède l'état UI et l'ordonnancement : arbre de widgets, `desktop`, focus, `compose()`, `dispatch_event()`, rendu logique.
- Un **thread d'entrée** dédié possède `console::cin` et pousse les événements dans `event_queue`.
- Le **renderer** peut encoder des tranches de lignes dans un pool de workers ; les workers n'accèdent jamais à l'arbre de widgets.
- Un **seul écrivain** écrit sur le fd de sortie terminal, dans un ordre déterministe.

## Prérequis et compilation

- Linux/POSIX (termios, `poll`, `eventfd` ; Windows non supporté actuellement).
- Compilateur C++23 et CMake récent (le `CMakeLists.txt` demande `3.40`).
- Sous-module `libsl` initialisé :

```bash
git submodule update --init --recursive
```

Compilation :

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

Le dépôt produit la bibliothèque partagée `libtui` (cible CMake `tui`) et `libsl` depuis `modules/libsl`. Il construit aussi la démo interactive `libtui-demo` (cible `libtui_demo`, désactivable avec `-DLIBTUI_BUILD_DEMO=OFF`).

> `libsl` exige qu'une instance `log logger(...)` existe avant tout usage de `log::*` (sinon comportement indéfini/crash dans le logger).

## Démo interactive

```bash
./build/libtui-demo                 # application TUI interactive
./build/libtui-demo --snapshot 100 30   # rendu texte unique, sans terminal
```

La démo `examples/demo.cxx` exerce le socle actuel : `desktop`/`window`/`widget`, fenêtres superposées et z-order, focus au clavier (`Tab`), déplacement de la fenêtre active (`flèches`), activation au clic souris, boutons togglables, courbes braille animées (`tcell::Braille`), glyphes libsl (`gear`, `open_folder`, `folder`…), barres de progression, composition avec dirty rects et `renderer` avec pool de workers. `q` (ou `Ctrl+Q`/`Échap`) quitte et restaure le terminal.

Cette démo est un **aperçu figé de la fondation** : elle n’est pas destinée à être étendue telle quelle et sert de référence visuelle. Des bugs connus aux limites de géométrie (out-of-bounds) sont laissés de côté à ce stade.

## Exemple minimal

```cpp
#include <sl/tui/elements/desktop.h>
#include <sl/tui/elements/window.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/console.h>
#include <sl/log.h>

using namespace sl;
using namespace sl::tui;

int main() {
    log logger("/tmp/libtui-demo");       // requis avant tout log::* de libsl

    console con;
    con.begin();
    con.sync_geometry();

    desktop dt(dim{con.width(), con.height()});
    if (!dt.create_window("main", rect{2, 1, 40, 12})) {
        con.end();
        return 1;
    }

    renderer screen(renderer::recommended_workers());
    dt.compose();
    dt.render_full(screen);

    con.end();
    return 0;
}
```

Pour une application interactive, brancher `event_queue` + `input_thread` + `event_loop` et utiliser `desktop::dispatch_event()` / `desktop::render()` (ou `desktop::run(loop, renderer)`) sur le thread principal.

## Ce qui reste à faire

- **Prochaine session — classe `canvas`** : approfondir et reconcevoir `canvas` selon le design de l’auteur ; la démo actuelle reste un aperçu figé du socle.
- **Widgets et cadre de fenêtre** : implémenter `frame_widget`/`frame_gadget` (titre, boutons `close`, `minimize`, `maximize`), puis les widgets spécialisés (boutons, labels interactifs, champs, listes, menus, etc.) avec leur intégration `layout`/`paint`/`on_event`/thèmes.
- **Catalogues de glyphes** :
  - ajouter le catalogue `accent_fr` et brancher le tag `Accent` ;
  - intégrer `unicode_glyphs_table.i.h` et exploiter `width`/`Skip` pour les glyphes larges ;
  - concevoir le canvas de **pseudo-pixels braille** (la cellule `Braille` encode déjà `U+2800..U+28FF`, mais le canvas de motifs n'est pas commencé ; fragments de code à réintégrer).
- **`TRGB`** : décider de son sort (expérimentation non contrôlée, pas de payload RGB 24 bits dans une cellule 32 bits) : l'isoler, le retirer ou redéfinir un format compatible.
- **Tests** : intégrer les tests runtime au dépôt (CMake/CTest) et élargir la couverture (widgets, rendu, entrées, résize, cas limites).
- **Cycle de vie applicatif** : clarifier l'arrêt propre de la boucle d'événements et des commandes (quit), la gestion des dimensions/redimensionnement, et la stabilisation de l'API publique.
- **Documentation** : exemples d'utilisation, guide de création de widgets et de thèmes.

## Organisation du dépôt

```text
sl/tui/                 cœur TUI (événements, rendu, géométrie, thèmes, commandes)
sl/tui/tcio/            terminal, canvas, tcell, console, keymap, souris
sl/tui/elements/        widget, window, desktop, bitflags
modules/libsl/          sous-module libsl (sl::object, log, couleurs, glyphes, rem...)
examples/demo.cxx       démo interactive et mode snapshot (`libtui-demo`)
CHANGELOG.md            historique des évolutions notables
CMakeLists.txt          cible tui, démo et installation
```
