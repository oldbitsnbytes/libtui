# Changelog

Toutes les évolutions notables de `libtui` sont consignées ici.

## [Non publié] — 2026-12-25

### Ajouté
- Import et modernisation de l'ancien projet TUI sous `sl/tui` (namespace racine `sl`).
- `point`, `rect`/`dim`, `tcell`, `canvas`/`painter`, `console::cin`, `keymap`, `mouse`, `event`, `command`.
- Fondations multi-threads : `event_queue`, `thread_pool`, `input_thread`, `event_loop`, `renderer` (dirty rects/tuiles, mode séquentiel et pool configurable).
- `widget` : base de la hiérarchie TUI (`sl::widget : public sl::object`) — géométrie relative au parent, flags, focus, hit-test, invalidation, `paint`/`paint_tree`, `layout`, `on_event`.
- `window` : widget top-level/flottant avec backbuffer privé (`canvas`), `redraw()` et `composite()` vers le canvas racine.
- `desktop` : nouveau compositeur racine indépendant (sans ncurses ni ancien `screen`) — surface `canvas` dimensionnée sur le bureau/console, pile z-order des fenêtres (`create_window`, `add_window`, `raise/lower_window`, `window_at`), focus clavier (`focus`, `focus_next/previous`, `active_window`), dispatch clavier/souris/resize avec propagation, composition des fenêtres et calcul de dirty rects minimal par comparaison de cellules, intégration `renderer` (`render`, `render_full`, `run(event_loop&, renderer&)`).
- `colors_db` (`sl/tui/colors_db.h/.cxx`) : base de thèmes `themes → elements → states` sous `sl::tui` (`sl::tui::colors_db`), importée/migrée (`<sl/tui/elements/bitflags.h>`, `<sl/colors.h>`, `<sl/rem.h>`, `<sl/log.h>`), ajoutée au CMake ; API d'accès simplifiée et sans itérateurs exposés : `init()` idempotent, `set_theme()`/`theme()`, `color(element, state)`, `find(element, state, theme = {})` → `std::optional`, `set_color(...)`, `has_theme()`/`has_element()`, auto-initialisation à la première recherche (structure privée par valeur, plus de `unique_ptr`).
- `elements/bitflags` : `bits::bitflags` et enums `State`, `Anchor`, `Class`, `Direction`, `Justify` (namespace `sl::tui::bits`) ; ajout de `Class::Desktop`.
- `event` : `event::resize` porte désormais `width`/`height` et constructeur `event(resize)`.

### Modifié
- `sl::object` (libsl) : accès `children()` / `child_count()` / `parent_object()` (const et non-const), `parent<T>() const`, suppression de l'itérateur `_pos` fragile, `next()`/`previous()` robustes, `detach()` et destructeur corrigés (un enfant supprimé se retire de son parent ; le parent détruit ses enfants) ; ajout de `attach(new_parent)` (re-parentage sûr, rejet des cycles).
- `console::cin` : réveil/arrêt propre via `eventfd` (`request_stop()`, `reset_stop()`, `stop_requested()`).
- `keymap::parse` : prise en charge des buffers multi-événements (frappe rapide/collage) ; ESC seul → `ESCAPE`.
- `elements/bitflags` : includes migrés vers `<sl/...>`, `Class` corrigé en 64 bits (opérateurs et `text`), textes robustes aux bits inconnus, `str<T>()` `const` ; enums nettoyés : `State::Null`/`Anchor::None` = 0, tous les états distincts (plus de collision `Focused`/`UnFocused`, `Pressed`/`Checked`).
- `CMakeLists.txt` : cible `tui` (`libtui.so`), sources/headers complets, liaison `sl` + `Threads::Threads`, installation des headers.
- Organisation des sources : les éléments TUI (`widget`, `window`, `desktop`, `bitflags`) sont regroupés dans `sl/tui/elements/` ; includes internes alignés (`<sl/tui/elements/widget.h>`, `<sl/tui/elements/window.h>`, `<sl/tui/elements/desktop.h>`), `CMakeLists.txt` mis à jour.

### Corrigé
- `widget` : `class_name()` utilise désormais `CLASSNAME_DERIVED(widget)` (`override`) au lieu de `CLASSNAME_START(widget)`.
- `bitflags` : `has_state()` / `has_anchor()` ne renvoyaient plus `true` sur un `bitflags` vide ; `operator+` sur `Direction` utilisait `ClassBits` par erreur ; opérateurs de retrait `-` corrigés.
- `point` : opérateurs inline `+(int)` / `-(int)` et définitions `point.cxx` alignées sur le header.
