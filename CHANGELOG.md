# Changelog

Toutes les évolutions notables de `libtui` sont consignées ici.

## [Non publié] — 2026-12-30

### Ajouté
- `application` (`sl/tui/application.h/.cxx`, ajoutée à la cible `tui`) : orchestrateur complet d'application TUI possédant `console`, `event_queue`, `event_loop`, `input_thread`, `renderer` (pool de workers) et `desktop`.
  - Cycle de vie : `begin()`, `run()`, `stop()`, `request_quit()`, `quit_requested()`, avec restauration console/terminal et arrêt propre des threads.
  - Hooks protégés : `setup()` (construction de l'UI), `teardown()`, `on_event()` (dispatch vers le `desktop` par défaut), `on_tick()`.
  - Accesseurs : `console()`, `events()`, `loop()`, `input()`, `renderer()`, `desktop()`, `instance()`, `args()`, `env()`.
  - Ticker optionnel via `set_tick_interval()` poussant des `ev_message` pour les animations.
- `canvas::get_pixel(x, y)` / `canvas::set_pixel(x, y, on)` (surcharges `point`) : adressage de pseudo-pixels Braille 2×4 par cellule, coordonnées dans `[0, width*2) × [0, height*4)`, retour `rem::code::Oob` hors bornes ; l'activation d'un pixel convertit la cellule en cellule Braille en préservant couleurs/styles, avec mapping Unicode `{0,1,2,6}` / `{3,4,5,7}`.
- `playground` : squelette d'exécutable de tests/démo (`playground/CMakeLists.txt`, `main.cxx`, `playground.cxx`, `playground.h`), option CMake `LIBTUI_BUILD_PLAYGROUND` (activée par défaut) ; retourne actuellement `rem::NotImplemented`.
- `desktop` : API publique de bornage des fenêtres — `clamp_window_position(point, dim)` (confinement total quand la fenêtre tient dans le bureau ; repli garantissant la première ligne + `kClampMinVisibleColumns` colonnes sinon), `clamp_window_size(dim)` (entre les minimums et les dimensions du bureau), constantes `kClampMinVisibleColumns` (8), `kClampMinWindowWidth/Height` (1), et helper privé `clamp_windows_to_bounds()`.

### Modifié
- `canvas` : `at()` remplacé par `to()` retournant `std::pair<rem::code, tcell::iterator>` ; `allocate()` renommé `init()` (`std::ranges::fill`) ; contrôles de bornes et codes retour corrigés dans `line()`, `painter::clear()`, `painter::to()` et `canvas::to()` ; les appels de la démo passent par un helper `put_cell()`.
- `colors_db` : thème `C64`, fond des états `Focused`/`Disabled`/`Selected`/`Pressed`/`Released`/`ToggledOn`/`ToggledOff`/`Active`/`Inactive`/`Opened` passé de `White` à `DarkSeaGreen`.
- `README.md` : mise à jour en anglais de l'état du projet et de l'architecture (application, canvas Braille, playground, exemple `application`, feuille de route).
- Démo `examples/demo.cxx` : migration vers `canvas::to()` ; elle reste un aperçu figé de la fondation.

### Corrigé
- `application` : instanciation correcte des membres dépendants (`event_queue`, `event_loop`, `input_thread`, `renderer`, `desktop`), codes de sortie et arrêt propre du ticker/input/console.
- `modules/libsl/CMakeLists.txt` : retrait d'une entrée accidentelle des fichiers `application.*` dans la cible `sl` (ils appartiennent uniquement à la cible `tui`).
- Chasse aux bugs **Clamp/Clip/Oob** — lot 1, `rect` (`sl/tui/rect.h/.cxx`) :
  - `operator&` renvoie un rect vide canonicalisé quand l'intersection est nulle (`width = height = 0`, `b = a - 1`) au lieu de conserver des dimensions négatives ; `Area()` ne peut plus redevenir positive par double négation et `Contains()` reste faux sur une intersection vide. Ajout de `normalize()` (recalcule `width/height` depuis `a/b`) et `empty()`.
  - `operator&=`, `operator|=` et `operator+=`/`-=` (version rect) synchronisent désormais `width/height` avec `a/b` via `normalize()` ; ils ne laissent plus les dimensions désynchronisées des coins.
  - `Contains()` exige des dimensions strictement positives : un rect nul ou default (les membres `point` démarrent à `-1,-1`) ne contient plus accidentellement `(0,0)` ou `(-1,-1)` ; le bord inférieur/droit reste inclusif (`b`).
  - `operator==` compare la zone complète (`a`, `b`, `width`, `height`) au lieu de la seule `Area()` : deux rects de même surface mais de positions différentes sont désormais distincts.
  - `Local()` passe `const` ; `operator bool()` est `explicit` (les usages `if (!rect)` restent valides).
  - Curseur : `cursor` est initialisé à `{0,0}` (il héritait du `(-1,-1)` par défaut de `point`) ; les `operator++/--` de `rect` implantent un parcours row-major borné à `[0,width) × [0,height)`, avec retour à la ligne et maintien sur la dernière/première cellule en signalant la fin (plus de `cursor.x == width` hors zone). `widget::set_geometry` réinitialise aussi `cursor` à `{0,0}`.
- Chasse aux bugs **Clip/Oob** — lot 2, `canvas::painter` (`sl/tui/tcio/canvas.h`, `canvas.painter.cxx`) et `canvas::new_painter` (`canvas.cxx`) :
  - Constructeur : `geometry.cursor` initialisé à `{0,0}`, pointeur initial borné dans le canvas, membre `end` aligné sur `buffer.end()` ; un rect vide ou hors canvas rend le painter inoffensif (les écritures sont ignorées) au lieu de calculer un itérateur avant `begin()`.
  - Toutes les écritures (`operator<<` cellule, `char*`, `string_view`, couleurs, glyphe, cadre) vérifient que `ptr` est valide ; `operator<<(const tcell&)` ne déréférence plus un itérateur de fin.
  - `operator<<(point)` interprète `_pt` comme des coordonnées **locales** et stocke un curseur local (l'ancien code ajoutait `geometry.a` puis le réajoutait dans `operator++`/`to()`, provoquant un double décalage) ; `to()` met également à jour `geometry.cursor`.
  - `operator++/--` synchronisent `ptr` sur `cursor + a` via un helper centralisé ; en fin de rect, `ptr` pointe sur `buffer.end()` au lieu de laisser écrire dans la cellule voisine hors clip après la dernière colonne.
  - `clear()` remplit chaque ligne du rect en recalculant le départ (l'ancien `std::fill_n(ptr, geometry.width, ...)` dans la boucle `y` réutilisait le même pointeur et ne remplissait qu'une seule ligne).
  - `operator<<(const char*)` et `(std::string_view)` écrivent en boucle avec retour à la ligne row-major et clip en fin de rect ; `string_view` n'est plus transmis à `std::strlen`.
  - Glyphes larges : l'index `grapheme` est borné sur `glyph::table.size()` ; la cellule fantôme `Skip` n'est posée que si une colonne existe encore à droite **dans le rect**, évitant de marquer la première cellule de la ligne suivante après un wrap.
  - `operator<<(rect)` clippe le cadre contre `geometry.Local()` et utilise les coordonnées `_rect.a`/`_rect.b` pour les coins et les boucles (un sous-rect décalé était dessiné depuis `x=1`/`y=1`).
  - `operator[](point)` (lecture ponctuelle) valide les bornes locales **et** canvas et retourne `Oob`/`end()` sinon.
  - `canvas::new_painter` : un rect demandé vide couvre désormais la surface entière (au lieu de construire un painter ancré en `(-1,-1)`) ; un clip partiel retourne `rem::code::Oob` conformément au commentaire (seul le rejet total le faisait auparavant), et le painter retourné reste utilisable.
- Vérifications (2026-12-30) : build CMake complet sans warning (`libtui.so`, démo, playground) et `libtui-demo --snapshot 100 30` OK ; tests ciblés sous ASan/UBSan dans `/tmp/opencode` — `test_rect_painter` (259 assertions : intersections, opérateurs composés, `Contains`/`==`, curseur, écritures clippées, `clear` multilinge, `point`/`to`/`[]`, wrap, Oob, glyphe large) et `test_regression` (255 assertions : géométrie `widget`, clip de `paint_tree`, `window::composite` à origine négative, `desktop::compose`/dirty/move/resize/destroy), aucune erreur sanitizer.
- Chasse aux bugs **Move/Clamp** — déplacement/redimensionnement des fenêtres (`sl/tui/elements/desktop.h/.cxx`) :
  - `move_window()` clampe la position demandée via `clamp_window_position()` : une fenêtre ne peut plus être perdue totalement hors du bureau. Quand elle tient, elle est entièrement contenue (`x ∈ [0, W-w]`, `y ∈ [0, H-h]`) ; si elle est surdimensionnée, le clamp garantit la barre de titre (première ligne) et 8 colonnes accessibles.
  - `resize_window()` clampe la taille au bureau (`1×1` minimum, `W×H` maximum) et re-clame l'origine pour la nouvelle taille via `set_geometry()` (le backbuffer suit) ; un agrandissement près d'un bord garde la fenêtre accessible, et une taille énorme est ramenée à `W×H` à l'origine `(0,0)`.
  - `desktop::set_geometry()` (donc `resize()` / resize terminal) appelle `clamp_windows_to_bounds()` : un bureau rétréci re-clame les positions des fenêtres existantes pour qu'aucune ne devienne inaccessible (la taille des fenêtres n'est pas modifiée par ce passage).
  - Cohérence vérifiée après move/resize : `a/b/width/height` recalculés par `widget::set_geometry`, `absolute_origin()` correct, taille du backbuffer inchangée par un move et synchronisée au resize. Les dirty rects de `compute_dirty()` couvrent l'ancienne **et** la nouvelle position (diff complet de la surface) ; testé via les lignes sales 1 (ancienne barre découverte) et 11 (nouveau bas couvert).
  - Le déplacement clavier de la démo (`move_active_window`, qui pré-clame déjà plus strictement avec une marge de menu) transite par la même API `move_window()` ; le `desktop` ne capture pas lui-même les flèches (elles restent destinées à la navigation des widgets, le déplacement de fenêtre reste une décision applicative / du futur cadre).
  - Vérifications : nouveau `test_move_clamp` ASan/UBSan (78 assertions : math de clamp, cas surdimensionnés/bureau étroit, intégration move/resize, re-clamp après shrink, dirty old/new) ; non-régression `test_regression` (255) et `test_rect_painter` (259) ; snapshot démo `--snapshot 100 30` octet-identique ; build CMake sans warning.
- Chasse aux bugs **Oob/Clip** — `canvas::line()` et rempart renderer (`canvas.cxx`, `renderer.cxx`) :
  - `canvas::line(int)` et `line(int, start, end)` ne déréférencent plus d'itérateur hors de la ligne : l'ancien code faisait `s += **i++; if (i->is_skip()) ...` et lisait donc la première cellule de la ligne suivante (ou `buffer.end()` pour la dernière ligne) après la dernière cellule. Les deux surcharges passent par un helper `render_line_range()` indexé et borné `[x0,x1]` (vérification `y`/`x`), qui ignore les cellules `Skip` sans avancer d'itérateur ; suppression du double test `_end_offset > width` mort (déjà rejeté par `>= width`).
  - Renderer : `encode_rows()` calcule désormais une intersection effective avec les bornes de la frame via `clip_row_span()` (x/y bornés, `first_y > last_y` ou `x0 > x1` => aucun accès), et indexe via `row_base` ; une zone entièrement hors cadre ne rend plus la dernière ligne par clamp des extrémités.
  - `render_sequential()` et `render_parallel()` clippent chaque zone (`area & bounds`) avant les réservations et le découpage en tuiles : un rect mal formé (négatif, inversé, hors cadre, dimensions incohérentes) ne peut plus provoquer de réserve géante (`size_t` depuis un `int` négatif), de tuiles à bornes inversées ou d'accès OOB, y compris en appel direct des méthodes privées. Le chemin public `render()` continue de passer par `coalesce()` (clamp + fusion).
  - Vérifications : nouveau `test_line_renderer` ASan/UBSan (45 assertions) — `line()` sur largeurs 1/2/3/7 × hauteurs 1/3 (le cas `h=1` crashait sur `end()` avant le correctif), plages d'offsets, cellule `Skip` en milieu/fin de ligne ; renderer avec 7 rects mal formés + rect inversé (aucun OOB), clip partiel `{5,2,20,20}` sur frame 8×4 => exactement `VWXDEF`, et `render_full` en chemin parallèle tuilé (workers=4, seuil=1) => les 240 lettres dans l'ordre ; régressions 255/259/78 toujours vertes ; snapshot démo octet-identique ; build sans warning.

## [Non publié] — 2026-12-29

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
- Démo `examples/demo.cxx` (exécutable `libtui-demo`, cible `libtui_demo`) : vitrine interactive du socle actuel (desktop/fenêtres/widgets, focus, souris, braille animé, glyphes libsl, dirty rects + renderer pool) avec mode `--snapshot` sans terminal.

### Modifié
- `sl::object` (libsl) : accès `children()` / `child_count()` / `parent_object()` (const et non-const), `parent<T>() const`, suppression de l'itérateur `_pos` fragile, `next()`/`previous()` robustes, `detach()` et destructeur corrigés (un enfant supprimé se retire de son parent ; le parent détruit ses enfants) ; ajout de `attach(new_parent)` (re-parentage sûr, rejet des cycles).
- `libsl` (sous-module) mis à jour vers `b02cb17` : scanning numérique base 2/8/16 via `std::from_chars` (`rem::Invalid`/`rem::Overflow`), ajout des glyphes `gear` et `folder`, renommage `folder` → `open_folder` et correction de son nom dans `glyph_names`.
- `console::cin` : réveil/arrêt propre via `eventfd` (`request_stop()`, `reset_stop()`, `stop_requested()`).
- `keymap::parse` : prise en charge des buffers multi-événements (frappe rapide/collage) ; ESC seul → `ESCAPE`.
- `elements/bitflags` : includes migrés vers `<sl/...>`, `Class` corrigé en 64 bits (opérateurs et `text`), textes robustes aux bits inconnus, `str<T>()` `const` ; enums nettoyés : `State::Null`/`Anchor::None` = 0, tous les états distincts (plus de collision `Focused`/`UnFocused`, `Pressed`/`Checked`).
- `CMakeLists.txt` : cible `tui` (`libtui.so`), sources/headers complets, liaison `sl` + `Threads::Threads`, installation des headers.
- Organisation des sources : les éléments TUI (`widget`, `window`, `desktop`, `bitflags`) sont regroupés dans `sl/tui/elements/` ; includes internes alignés (`<sl/tui/elements/widget.h>`, `<sl/tui/elements/window.h>`, `<sl/tui/elements/desktop.h>`), `CMakeLists.txt` mis à jour.
- `README.md` : rédaction complète en français — description du projet, architecture, modèle `tcell`, threading, prérequis/compilation, exemple minimal et feuille de route de ce qui reste à faire.
- Démo `braille_widget` : constantes de rendu nommées et documentées (géométrie de cellule braille 2×4, table des bits Unicode, fréquences/amplitudes/phase des deux courbes, épaisseur du trait, ligne de grille et séparation des couleurs).
- Documentation : `README.md` précise que `examples/demo.cxx` est un aperçu figé de la fondation (bugs out-of-bounds connus laissés de côté pour l’instant) et que la prochaine étape de conception porte sur la classe `canvas`.

### Corrigé
- `tcell` : durcissement du format 32 bits à référentiel fermé et des tags de source.
  - Masques clarifiés : `CharMask = 0x000000FF`, `TagMask = UTFd | ASCII`, `UtfMask` conservé comme alias historique ; `UTFd` reste les tags de glyphes indexés (hors ASCII). Commentaire fg/bg aligné sur `FGShift`/`BGShift` (`fg` bits 8..15, `bg` bits 16..23).
  - Canonicalité : `tcell()` par défaut et `tcell(U32)`/`tcell(color::pair)` portent `ASCII | espace` ; `source_tag()` expose le tag actif ; un seul tag source doit être posé. `operator=(char)` et tous les setters de source effacent `TagMask | CharMask` avant de poser le nouveau tag + l'octet bas, tout en préservant couleurs et attributs orthogonaux (`Underline`/`Skip`/`TRGB`).
  - Copies : constructeur de copie, `operator=(const tcell&)` et `tcell(const tcell*)` copient `d` tel quel (plus de `| ASCII` forcé) ; pointeur nul protégé (cellule ASCII espace).
  - Rendu unifié : `utf_str()` centralise ASCII / `Img` (via `glyph::table`, bornes vérifiées) / `Frame` / `Braille` / `Accent` (en attente du catalogue) ; `operator*` et `operator std::string()` le réutilisent. `braille_wchar()` encode désormais le vrai caractère UTF-8 U+2800..U+28FF ; `box_index()` borne sur `DownTowardsUp` (0..10) ; `render_colors()` utilise `colors()` (fg/bg cohérents).
  - `TRGB` documenté comme expérimental/non contrôlé (pas de payload RGB 24 bits dans une cellule 32 bits).
- `widget` : `class_name()` utilise désormais `CLASSNAME_DERIVED(widget)` (`override`) au lieu de `CLASSNAME_START(widget)`.
- `bitflags` : `has_state()` / `has_anchor()` ne renvoyaient plus `true` sur un `bitflags` vide ; `operator+` sur `Direction` utilisait `ClassBits` par erreur ; opérateurs de retrait `-` corrigés.
- `point` : opérateurs inline `+(int)` / `-(int)` et définitions `point.cxx` alignées sur le header.
