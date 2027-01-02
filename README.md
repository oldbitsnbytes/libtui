# libtui

Standalone C++23 **TUI (Text User Interface)** framework for POSIX/ANSI terminals, built on top of [`libsl`](https://github.com/oldbitsnbytes/libsl) (submodule `modules/libsl`).
`libtui` provides a compact video cell, a canvas, a widget hierarchy, a root compositor (`desktop`), and a controlled multi-threaded event pipeline — **without ncurses or any external terminal library**.

> Actively developed project (version `0.1.0`). The foundation is functional and tested, but the public API and some subsystems remain experimental or incomplete; see [What remains to be done](#what-remains-to-be-done).

## Current status

The TUI foundation is operational and covers:

- **32-bit `tcell`** with a closed referential: low byte = ASCII code or index into a tagged glyph catalog, fg/bg bytes = 8-bit palette, high byte = source tags + attributes.
- **Canvas / painter**: 2D buffer of `tcell`, painting via `painter` (`<<` strings, colors, glyphs, frames) with clipped wide-glyph pairs, dirty areas (`dirty_areas`), and Braille pseudo-pixel addressing (`get_pixel()` / `set_pixel()`, 2×4 dots per cell).
- **Widget hierarchy**: `widget` (base of all elements), `window` (top-level/floating with private backbuffer), `desktop` (standalone root compositor), and `input_field` (first interactive control: single-line, codepoint-aware UTF-8 text entry with a display-column cursor; French accents use the dedicated `accent_fr` catalog, other narrow/wide Unicode glyphs are bridged dynamically with head+`Skip` pairs, plus scrolling, placeholder, password mode and mouse positioning).
- **`desktop` compositor**: window z-order management, keyboard focus, activation, mouse hit-testing, event propagation, composition, and minimal dirty rect computation by comparing `tcell::d`.
- **`application` lifecycle**: orchestrates `console`, `event_queue`, `input_thread`, `event_loop`, `renderer`/worker pool, `desktop`, and an optional message ticker, with `setup()` / `on_event()` / `on_tick()` / `teardown()` hooks and clean `run()` / `stop()` / `request_quit()` handling; `start_log_thread()` / `end_log_thread()` open and cleanly stop the application's own `application.log` logger.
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
| Cell & glyphs | `sl/tui/tcio/tcell.*`, `sl/tui/tcio/accent_fr.*` | 32-bit cell, source tags, UTF-8 rendering (ASCII, graphemes, frames, braille, dedicated French `accent_fr` catalog). |
| Surface | `sl/tui/tcio/canvas.*`, `canvas.painter.cxx` | 2D cell buffer, `painter`, dirty areas, Braille pseudo-pixels (`get_pixel`/`set_pixel`). |
| Terminal | `sl/tui/tcio/console.*` | Termios, geometry, title, cursor, mouse, `console::cin` (poll/eventfd). |
| Input | `sl/tui/tcio/keymap.*`, `mouse.*` | Keyboard and mouse sequence decoding. |
| Events | `sl/tui/event.*`, `event_queue.*`, `input_thread.*`, `event_loop.*` | Thread-safe queue, input thread, main loop. |
| Rendering | `sl/tui/renderer.*`, `sl/tui/thread_pool.*` | ANSI encoding of dirty areas, optional parallel tiles. |
| Widgets | `sl/tui/elements/widget.*`, `window.*`, `input_field.*` | Widget tree, relative/absolute geometry, flags, focus, paint/clip, backbuffer; `input_field` is the single-line UTF-8 text entry control. |
| Compositor | `sl/tui/elements/desktop.*` | Standalone root: windows, z-order, focus, dispatch, composition, dirty rects, `run()`. |
| Application | `sl/tui/application.*` | Full application lifecycle: console, input/event loop, renderer pool, desktop, hooks and optional ticker. |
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
- `Braille` → `U+2800..U+28FF` pattern (actual UTF-8 encoding in the cell); each cell is a 2×4 dot matrix, addressable through `canvas::get_pixel(x, y)` / `canvas::set_pixel(x, y, on)` in `[0, width*2) × [0, height*4)` (the Unicode bit order is `{0,1,2,6}` for the left column and `{3,4,5,7}` for the right column);
- `Accent` → tag reserved for the future `accent_fr` catalog (renders empty for now);
- `TRGB` → **experimental**, with no 24-bit RGB payload in the cell.

### Threading

- The **main thread** owns UI state and scheduling: widget tree, `desktop`, focus, `compose()`, `dispatch_event()`, logical rendering.
- A dedicated **input thread** owns `console::cin` and pushes events into `event_queue`.
- The **renderer** can encode line slices in a worker pool; workers never access the widget tree.
- An optional **ticker thread** (enabled with `application::set_tick_interval()`) pushes `ev_message` events at a fixed interval for animations.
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

The repository produces the shared library `libtui` (CMake target `tui`) and `libsl` from `modules/libsl`. It also builds the `playground` development/test executable (target `playground`, disable with `-DLIBTUI_BUILD_PLAYGROUND=OFF`; `playground` derives from `sl::tui::application`, creates and draws a custom `widget` through `canvas::painter`, invalidates/redraws it on key presses via the desktop/renderer chain, logs keyboard and mouse events, and exits cleanly on `q`). The current milestone adds an `input_field` in coexistence with the demo widget: focus it with `Tab` or a left click, type (UTF-8, with horizontal scrolling), press `Enter` to submit the value into the demo widget, and `Escape` to clear focus. Plain `q` quits while the field is unfocused (the initial state), while `Ctrl+Q` quits globally so the letter `q` remains typeable in the field.

> `libsl` requires a `log` instance to exist before any `log::*` use, and its file must be opened explicitly (`open(...)`); `playground` starts and stops it as a minimal test.

Development proceeds in milestones in `playground`: a new milestone is added only after the bugs of the previous milestone are fixed.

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
    log logger("/tmp/libtui");            // required before any libsl log::*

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

For an interactive application, subclass `sl::tui::application` instead of wiring everything manually. `application::run()` owns the console setup/restore, starts the input thread and renderer pool, runs the event loop and renders dirty areas:

```cpp
#include <sl/tui/application.h>
#include <sl/log.h>

using namespace sl;
using namespace sl::tui;

class my_app : public application {
public:
    my_app() : application("my-app") {}

    rem::code setup() override {
        if (!desktop().create_window("main", rect{2, 1, 40, 12})) {
            return rem::code::Failed;
        }
        set_tick_interval(std::chrono::milliseconds(120)); // optional animation tick
        return rem::code::Ok;
    }

    void on_tick() override { /* update widgets / invalidate */ }
    bool on_event(event& ev) override { return application::on_event(ev); }
};

int main() {
    my_app app;
    app.start_log_thread(); // opens application.log and starts the log worker
    const auto rc = app.run();
    app.end_log_thread();   // flushes/stops the log worker
    return rc == rem::code::Ok ? 0 : 1;
}
```

The lower-level pieces remain available (`event_queue`, `input_thread`, `event_loop`, `renderer`, `desktop::dispatch_event()`, `desktop::render()`, `desktop::run(loop, renderer)`) when you need custom orchestration. `canvas::get_pixel(x, y)` returns whether a Braille dot is lit, and `canvas::set_pixel(x, y, on)` updates it, returning `rem::code::Oob` outside the pseudo-pixel bounds.

## What remains to be done

Development is now driven by `playground`, the repository's only executable: features are added milestone by milestone, and a new milestone is started only after the bugs of the previous one are fixed.

- **Playground milestones**: the current milestone covers creating a custom widget, drawing it with `canvas::painter`, invalidating it on update, rendering it through the desktop/renderer chain, and logging keyboard and mouse events (press, drag and wheel; hover motion is ignored) while forwarding mouse input to the desktop (using `log::enter()` scopes so log indentation reflects the call stack). The `canvas::painter`, clipping (including wide glyph pairs and terminal geometry) and renderer bugs exposed by this chain have been fixed; next: extend to resize handling, windows and interactive behaviors.
- **Canvas**: deepen, refine and redesign.
- **Widgets**: all widgets are roughly at the beginning; no definitive design yet.
- **Glyph catalogs**:
  - add the `accent_fr` catalog and wire up the `Accent` tag;
  - integrate `unicode_glyphs_table.i.h` and leverage `width`/`Skip` for wide glyphs;
  - build higher-level **braille pseudo-pixel** widgets/overlays on top of `canvas::get_pixel()` / `canvas::set_pixel()`.
- **`TRGB`**: decide its fate (uncontrolled experiment, no 24-bit RGB payload in a 32-bit cell): isolate it, remove it, or define a compatible format.
  - Actually used to indicate to use the RGB components of the xTerm256 colors table instead of the index number of the xTerm256.
- **Tests**: keep milestone tests in `playground`; port and broaden the legacy runtime tests from `/tmp/opencode` (foundations, `tcell`, `colors_db`, `widget`/`window`, `desktop`, event loop, rendering, input, resize, threading) into the repository, with CMake/CTest integration where relevant.
- **Application lifecycle**: refine dimension/resize handling and command integration, and stabilize the public `application` API (logger lifecycle, clean thread shutdown, separation of `request_quit()` and `stop()`).
- **Documentation**: usage examples, a guide to creating widgets and themes, and documentation of the milestone workflow.

## Repository layout

```text
sl/tui/                 TUI core (events, rendering, geometry, themes, commands, application)
sl/tui/tcio/            terminal, canvas, tcell, console, keymap, mouse
sl/tui/elements/        widget, window, desktop, bitflags
modules/libsl/          libsl submodule (sl::object, log, colors, glyphs, rem...)
playground/             development/test playground (`playground`, milestone-based tests)
CHANGELOG.md            history of notable changes
CMakeLists.txt          tui target, playground option, and installation
```
