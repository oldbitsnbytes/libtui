//
// Created by bretzelus on 30/12/2026.
//

#include <sl/tui/application.h>
#include <sl/log.h>

#include <algorithm>
#include <utility>

namespace sl::tui {

namespace {

constexpr std::size_t k_default_queue_capacity = 256;

std::vector<std::string> copy_views(sl::string::viewlist views) {
    std::vector<std::string> out;
    out.reserve(views.size());
    for (const auto& view : views) {
        out.emplace_back(view);
    }
    return out;
}

std::size_t default_render_workers() {
    return std::min<std::size_t>(2, renderer::recommended_workers() + 1);
}

bool success(rem::code code) {
    return code == rem::code::Ok
        || code == rem::code::Accepted
        || code == rem::code::Complete
        || code == rem::code::Success;
}

} // namespace

application* application::_app{nullptr};

application::application()
    : application("application", {}, {}) {}

application::application(const std::string& app_name, args_list _args)
    : application(app_name, std::move(_args), {}) {}

application::application(const std::string& app_name, args_list _args, args_list _env)
    : object(nullptr, app_name)
    , m_events(k_default_queue_capacity)
    , m_loop(m_events)
    , m_input(m_events)
    , m_renderer(default_render_workers(), STDOUT_FILENO)
    , m_args(copy_views(std::move(_args)))
    , m_env(copy_views(std::move(_env)))
{
    m_renderer.set_parallel_threshold(1);
    _app = this;
}

application::~application() {
    (void)stop();
    if (_app == this) {
        _app = nullptr;
    }
}



rem::code application::start_log_thread()
{
    m_log.open(std::ios_base::out|std::ios_base::trunc);
    log::info << rem::this_location() << log::eol;
    log::write << "Started logbook thread." << log::eol;
    return rem::Ready;
}

rem::code application::end_log_thread()
{
    log::info << rem::this_location() << log::eol;
    m_log.stop(); // waits for  the log::file::run to gracefully terminates.
    return rem::Done;
}

rem::code application::begin() {
    if (m_started) {
        return rem::code::Blocked;
    }

    m_quit_requested.store(false, std::memory_order_release);
    m_events.reopen();

    m_console.begin();
    m_console.save_screen();
    m_console.clear();
    m_console.set_title(id().empty() ? "libtui" : id());

    dim size{m_console.width(), m_console.height()};
    if (size.width <= 0 || size.height <= 0) {
        size = dim{80, 24};
    }

    const auto rc = m_desktop.resize(size);
    if (rc == rem::code::Rejected) {
        m_console.end();
        m_console.restore_screen();
        return rc;
    }

    m_started = true;
    return rem::code::Ok;
}

rem::code application::run() {
    rem::code rc = begin();
    if (!success(rc)) {
        return rc;
    }

    m_setup_done = true;
    rc = setup();
    if (!success(rc)) {
        (void)stop();
        return rc;
    }
    (void)m_desktop.layout();

    rc = render_full();
    if (!success(rc) && rc != rem::code::Empty) {
        (void)stop();
        return rc;
    }

    rc = m_input.start();
    if (!success(rc)) {
        (void)stop();
        return rc;
    }

    start_ticker();

    bool render_failed = false;
    const auto loop_rc = m_loop.run([this, &render_failed](event& ev) {
        if (ev.is_message()) {
            on_tick();
        }
        (void)on_event(ev);
        if (quit_requested()) {
            return false;
        }
        const auto render_rc = render();
        if (render_rc == rem::code::Failed) {
            render_failed = true;
            return false;
        }
        return true;
    });

    stop_ticker();
    (void)stop();

    if (render_failed) {
        return rem::code::Failed;
    }
    if (loop_rc == rem::code::Done || loop_rc == rem::code::Eos
        || loop_rc == rem::code::Ok || loop_rc == rem::code::Empty) {
        return rem::code::Ok;
    }
    return loop_rc;
}

rem::code application::stop() {
    stop_ticker();
    (void)m_input.stop();
    m_events.close();

    if (m_setup_done) {
        teardown();
        m_setup_done = false;
    }
    if (m_started) {
        (void)m_console.end();
        (void)m_console.restore_screen();
        m_started = false;
    }
    return rem::code::Ok;
}

void application::request_quit() noexcept {
    m_quit_requested.store(true, std::memory_order_release);
    m_loop.stop();
}

bool application::on_event(event& ev) {
    return m_desktop.dispatch_event(ev);
}

rem::code application::render() {
    return m_desktop.render(m_renderer);
}

rem::code application::render_full() {
    return m_desktop.render_full(m_renderer);
}

void application::start_ticker() {
    if (m_tick_interval.count() <= 0 || m_ticker.joinable()) {
        return;
    }

    m_ticker = std::jthread([this](std::stop_token token) {
        std::stop_callback wake(token, [this] { m_tick_cv.notify_all(); });
        auto next = std::chrono::steady_clock::now();
        while (!token.stop_requested() && !quit_requested()) {
            next += m_tick_interval;
            {
                std::unique_lock lock(m_tick_mutex);
                m_tick_cv.wait_until(lock, next, [&token] {
                    return token.stop_requested();
                });
            }
            if (token.stop_requested() || quit_requested()) {
                break;
            }

            event ev;
            ev.type = event::ev_message;
            ev.event_data = event::message{};
            const auto pushed = m_events.push(std::move(ev));
            if (pushed == rem::code::Terminate) {
                break;
            }
        }
    });
}

void application::stop_ticker() {
    if (!m_ticker.joinable()) {
        return;
    }
    m_ticker.request_stop();
    m_tick_cv.notify_all();
    m_ticker.join();
}

} // namespace sl::tui
