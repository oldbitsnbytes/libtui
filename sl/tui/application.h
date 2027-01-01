//
// Created by bretzelus on 30/12/2026.
//

////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,... by Serge Lussier
//   serge.lussier@oldbitsnbytes.club / lussier.serge@gmail.com
//   ----------------------------------------------------------------------------------
//   Unless otherwise specified, all Codes and files in this project is written
//   by the author and owned by the author (Serge Lussier), unless otherwise specified.
//   ----------------------------------------------------------------------------------
//   Copyrights from authors other than Serge Lussier also apply here.
//   Open source FREE licences also apply to the code from the author (Serge Lussier)
//   ----------------------------------------------------------------------------------
//   Usual GNU FREE GPL-1,2, MIT... or whatever -  apply to this project.
//   ----------------------------------------------------------------------------------
//   NOTE : All source code that I am the only author, I reserve for myself, the rights to
//   make it to restricted private license.
////////////////////////////////////////////////////////////////////////////////////////////
//------------------------------------------------------------------------------------------

#pragma once

#include <sl/object.h>
#include <sl/rem.h>
#include <sl/string.h>
#include <sl/tui/elements/desktop.h>
#include <sl/tui/event.h>
#include <sl/tui/event_loop.h>
#include <sl/tui/event_queue.h>
#include <sl/tui/input_thread.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/console.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace sl::tui {

/// Root of an interactive libtui application.
///
/// Owns and wires the terminal console, event queue, event loop, input thread,
/// renderer (with its worker pool) and the root desktop. Subclasses build their
/// widget tree in setup() and may override on_event()/on_tick().
///
/// Default run() flow:
///   begin() -> setup() -> initial render_full() -> start input/ticker
///   -> event_loop: on_tick/on_event/render dirty -> teardown -> console restore.
class application : public object {
public:
    using args_list = sl::string::viewlist;

    application();
    application(const std::string& app_name, args_list _args);
    application(const std::string& app_name, args_list _args, args_list _env);
    ~application() override;

    application(const application&) = delete;
    application& operator=(const application&) = delete;

    [[nodiscard]] static application* instance() noexcept { return _app; }

    // ----- owned services --------------------------------------------------
    [[nodiscard]] sl::tui::console& console() noexcept { return m_console; }
    [[nodiscard]] const sl::tui::console& console() const noexcept { return m_console; }
    [[nodiscard]] event_queue& events() noexcept { return m_events; }
    [[nodiscard]] const event_queue& events() const noexcept { return m_events; }
    [[nodiscard]] event_loop& loop() noexcept { return m_loop; }
    [[nodiscard]] input_thread& input() noexcept { return m_input; }
    [[nodiscard]] sl::tui::renderer& renderer() noexcept { return m_renderer; }
    [[nodiscard]] const sl::tui::renderer& renderer() const noexcept { return m_renderer; }
    [[nodiscard]] sl::tui::desktop& desktop() noexcept { return m_desktop; }
    [[nodiscard]] const sl::tui::desktop& desktop() const noexcept { return m_desktop; }

    // ----- application metadata -------------------------------------------
    [[nodiscard]] const std::vector<std::string>& args() const noexcept { return m_args; }
    [[nodiscard]] const std::vector<std::string>& env() const noexcept { return m_env; }

    // ----- lifecycle -------------------------------------------------------
    /// Initializes the terminal, creates the desktop surface and prepares the
    /// event queue. Called automatically by run().
    rem::code begin();
    /// Runs the application event loop. Returns rem::code::Ok after a clean quit.
    virtual rem::code run();
    /// Stops threads, closes the event queue and restores the terminal.
    rem::code stop();

    /// Requests a clean shutdown (thread-safe): only sets the quit flag.
    /// The event loop observes it after the current event and exits cleanly.
    void request_quit() noexcept;
    [[nodiscard]] bool quit_requested() const noexcept {
        return m_quit_requested.load(std::memory_order_acquire);
    }

    /// Periodic message events. 0 disables the ticker (default); set before run().
    void set_tick_interval(std::chrono::milliseconds interval) noexcept {
        m_tick_interval = interval;
    }
    [[nodiscard]] std::chrono::milliseconds tick_interval() const noexcept {
        return m_tick_interval;
    }

    /// Renders the desktop dirty areas / full surface through the owned renderer.
    rem::code render();
    rem::code render_full();
    rem::code start_log_thread();
    rem::code end_log_thread();
protected:
    /// Called once after terminal/desktop initialization, before the loop starts.
    /// Build the windows/widgets here (desktop() is already sized).
    virtual rem::code setup() { return rem::code::Ok; }
    /// Called once on shutdown, before the terminal is restored.
    virtual void teardown() {}
    /// Called for every event in the main loop before rendering. Default:
    /// forwards the event to desktop().dispatch_event().
    virtual bool on_event(event& ev);
    /// Called for message events before on_event() (ticker / user messages).
    virtual void on_tick() {}

private:
    void start_ticker();
    void stop_ticker();

    /// Doit rester le premier membre : détruit en dernier, il reste valide
    /// pendant la destruction des autres membres (desktop/widgets, console...).
    class log m_log{"application"};

    sl::tui::console m_console;
    event_queue m_events;
    event_loop m_loop;
    input_thread m_input;
    sl::tui::renderer m_renderer;
    sl::tui::desktop m_desktop;

    std::vector<std::string> m_args;
    std::vector<std::string> m_env;

    std::chrono::milliseconds m_tick_interval{0};
    std::jthread m_ticker;
    std::condition_variable_any m_tick_cv;
    std::mutex m_tick_mutex;

    std::atomic<bool> m_quit_requested{false};
    bool m_started{false};
    bool m_setup_done{false};

    static application* _app;
};

} // namespace sl::tui
