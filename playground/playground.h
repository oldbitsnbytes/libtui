#pragma once

#include <functional>

#include <sl/log.h>
#include <sl/tui/elements/desktop.h>
#include <sl/tui/elements/widget.h>
#include <sl/tui/elements/window.h>
#include <sl/tui/event.h>
#include <sl/tui/event_loop.h>
#include <sl/tui/event_queue.h>
#include <sl/tui/input_thread.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/canvas.h>
#include <sl/tui/tcio/console.h>
#include <sl/tui/tcio/keymap.h>
#include <sl/tui/tcio/tcell.h>


namespace playground {

using test_function = std::function<rem::code()>;



rem::code run();

} // namespace playground
