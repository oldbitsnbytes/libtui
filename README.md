# libtui

Standalone C++23 **TUI (Text User Interface)** framework for POSIX terminals, built on top of [`libsl`](https://github.com/oldbitsnbytes/libsl) (submodule `modules/libsl`).
`libtui` provides a compact video cell, a canvas, a widget hierarchy, a root compositor (`desktop`), and a controlled multi-threaded event pipeline — **without ncurses or any external terminal library**.

> Actively developed project (version `0.1.0`). The foundation is functional and tested, but the public API and some subsystems remain experimental or incomplete; see [What remains to be done](#what-remains-to-be-done).

## Current status

The TUI foundation is operational and covers:

- **32-bit `tcell`** with a closed referential: low byte = ASCII code or index into a tagged glyph catalog, fg/bg bytes = 8-bit palette, high byte = source tags + attributes.
- **Canvas / painter**: 2D buffer of `tcell`, painting via `painter` (`<<` strings, colors, glyphs, frames), dirty areas (`dirty_areas`).
- **Widget hierarchy**: `widget` (base of all elements), `window` (top-level/floating with private backbuffer), `desktop` (standalone root compositor).
- **`desktop` compositor**: window z-order management, keyboard focus, activation, mouse hit-testing, event propagation, composition, and minimal dirty rect computation by comparing `tcell::d`.
- **Input pipeline**: `console::cin` (dedicated input thread), `keymap`/`mouse` (keyboard/mouse decoding), `event`, `event_queue`, `input_thread`, `event_loop`.
- **Rendering**: sequential `renderer` or configurable worker pool, parallel tile/line encoding, single terminal write on the output fd.
- **Themes**: `colors_db` (`themes → elements → states`) with a simplified API (`find`, `color`, `set_color`, `has_theme`, `has_element`) and auto-initialization.
- **Utilities**: `point`, `rect`/`dim`, `bitflags` (states, anchors, classes, directions), `command`, `thread_pool`.
- **`sl::object` (libsl)**: reliable parent/child tree, `attach()` with cycle rejection, clean `detach()` and destruction.

Development runtime tests cover the foundations, `tcell`, `colors_db`, `widget`/`window`, `desktop`, the event loop, rendering, and multi-threading. They currently run outside the repository (`/tmp/opencode`); integrating them into the repository remains to be done.

## Architecture

| Domain | Main files | Role |
|---|---|---|
| Geometry | `sl/tui/point.*`, `sl/tui/rect.*` | Points, dimensions, rectangles, intersection/clipping, iteration. |
| Cell & glyphs | `sl/tui/tcio/tcell.*` | 32-bit cell, source tags, UTF-8 rendering (ASCII, graphemes, frames, braille). |
| Surface | `sl/tui/tcio/canvas.*`, `canvas.painter.cxx` | 2D cell buffer, `painter`, dirty areas. |
| Terminal | `sl/tui/tcio/console.*` | Termios, geometry, title, cursor, mouse, `console::cin` (poll/eventfd). |
| Input | `sl/tui/tcio/keymap.*`, `mouse.*` | Keyboard and mouse sequence decoding. |
| Events | `sl/tui/event.*`, `event_queue.*`, `input_thread.*`, `event_loop.*` | Thread-safe queue, input thread, main loop. |
| Rendering | `sl/tui/renderer.*`, `sl/tui/thread_pool.*` | ANSI encoding of dirty areas, optional parallel tiles. |
| Widgets | `sl/tui/elements/widget.*`, `window.*` | Widget tree, relative/absolute geometry, flags, focus, paint/clip, backbuffer. |
| Compositor | `sl/tui/elements/desktop.*` | Standalone root: windows, z-order, focus, dispatch, composition, dirty rects, `run()`. |
| Themes | `sl/tui/colors_db.*`, `sl/tui/elements/bitflags.*` | Theme/element/state color database, states/anchors/classes. |
| Commands | `sl/tui/command.*` | Command registry and command events. |

### `tcell` model

`tcell::d` is a `u32`:

- **bits 0..7**: ASCII character **or** index `0..255` in a catalog chosen by the source tag;
- **bits 8..15**: foreground color (8-bit palette);
- **bits 16..23**: background color (8-bit palette);
- **bits 24..31**: mutually exclusive source tags (`ASCII`, `Img`, `Frame`, `Accent`, `Braille`) and attributes (`Underline`, `Skip`, `TRGB`).

Only one source tag is active at a time; `ASCII` is the canonical default tag. Source setters (`operator=(char)`, `operator<<(grapheme::value)`, `operator<<(border_glyphes_set::index)`) replace the tag + index while preserving orthogonal colors and attributes. `UTFd` refers to indexed glyph tags (non-ASCII).

Associated catalogs:

- `ASCII` → byte = ASCII code;
- `Img` → `glyph::table` / `grapheme` (`glyphs.h/.cxx`);
- `Frame` → `border_glyphes_set` (index `0..10`);
- `Braille` → `U+2800..U+28FF` pattern (actual UTF-8 encoding in the cell);
- `Accent` → tag reserved for the future `accent_fr` catalog (renders empty for now);
- `TRGB` → **experimental**, with no 24-bit RGB payload in the cell.

### Threading

- The **main thread** owns UI state and scheduling: widget tree, `desktop`, focus, `compose()`, `dispatch_event()`, logical rendering.
- A dedicated **input thread** owns `console::cin` and pushes events into `event_queue`.
- The **renderer** can encode line slices in a worker pool; workers never access the widget tree.
- A **single writer** writes to the terminal output fd, in a deterministic order.

## Prerequisites and build

- Linux/POSIX (termios, `poll`, `eventfd`; Windows not supported yet).
- C++23 compiler and recent CMake (`CMakeLists.txt` requires `3.40`).
- Initialized `libsl` submodule:

```bash
git submodule update --init --recursive
```

Build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

The repository produces the shared library `libtui` (CMake target `tui`) and `libsl` from `modules/libsl`. It also builds the interactive demo `libtui-demo` (target `libtui_demo`, disable with `-DLIBTUI_BUILD_DEMO=OFF`).

> `libsl` requires a `log logger(...)` instance to exist before any `log::*` use (otherwise undefined behavior/crash in the logger).

## Interactive demo

```bash
./build/libtui-demo                 # interactive TUI application
./build/libtui-demo --snapshot 100 30   # single text render, no terminal
```

The `examples/demo.cxx` demo exercises the current foundation: `desktop`/`window`/`widget`, overlapping windows and z-order, keyboard focus (`Tab`), moving the active window (`arrow keys`), activation via mouse click, toggleable buttons, animated braille curves (`tcell::Braille`), libsl glyphs (`gear`, `open_folder`, `folder`…), progress bars, dirty-rect composition, and `renderer` with a worker pool. `q` (or `Ctrl+Q`/`Esc`) quits and restores the terminal.

This demo is a **frozen preview of the foundation**: it is not intended to be extended as-is and serves as a visual reference. Known bugs at geometry boundaries (out-of-bounds) are left aside at this stage.

## Minimal example

```cpp
#include <sl/tui/elements/desktop.h>
#include <sl/tui/elements/window.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/console.h>
#include <sl/log.h>

using namespace sl;
using namespace sl::tui;

int main() {
    log logger("/tmp/libtui-demo");       // required before any libsl log::*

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

For an interactive application, wire up `event_queue` + `input_thread` + `event_loop` and use `desktop::dispatch_event()` / `desktop::render()` (or `desktop::run(loop, renderer)`) on the main thread.

## What remains to be done

- **Next session — `canvas` class**: deepen and redesign `canvas` according to the author's design; the current demo remains a frozen preview of the foundation.
- **Widgets and window frame**: implement `frame_widget`/`frame_gadget` (title, `close`, `minimize`, `maximize` buttons), then specialized widgets (buttons, interactive labels, fields, lists, menus, etc.) with their `layout`/`paint`/`on_event`/theme integration.
- **Glyph catalogs**:
  - add the `accent_fr` catalog and wire up the `Accent` tag;
  - integrate `unicode_glyphs_table.i.h` and leverage `width`/`Skip` for wide glyphs;
  - design the **braille pseudo-pixel** canvas (the `Braille` cell already encodes `U+2800..U+28FF`, but the pattern canvas has not been started; code fragments to reintegrate).
- **`TRGB`**: decide its fate (uncontrolled experiment, no 24-bit RGB payload in a 32-bit cell): isolate it, remove it, or define a compatible format.
- **Tests**: integrate the runtime tests into the repository (CMake/CTest) and broaden coverage (widgets, rendering, input, resize, edge cases).
- **Application lifecycle**: clarify clean shutdown of the event loop and commands (quit), dimension/resize handling, and stabilization of the public API.
- **Documentation**: usage examples, guide to creating widgets and themes.

## Repository layout

```text
sl/tui/                 TUI core (events, rendering, geometry, themes, commands)
sl/tui/tcio/            terminal, canvas, tcell, console, keymap, mouse
sl/tui/elements/        widget, window, desktop, bitflags
modules/libsl/          libsl submodule (sl::object, log, colors, glyphs, rem...)
examples/demo.cxx       interactive demo and snapshot mode (`libtui-demo`)
CHANGELOG.md            history of notable changes
CMakeLists.txt          tui target, demo, and installation
```
