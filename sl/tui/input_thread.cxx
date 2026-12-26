#include <sl/tui/input_thread.h>
#include <sl/tui/event.h>
#include <sl/log.h>
#include <utility>

namespace sl::tui {

input_thread::input_thread(event_queue& events) : m_events(events) {}

input_thread::~input_thread() {
    stop();
}

rem::code input_thread::start() {
    if (m_running.load(std::memory_order_acquire)) {
        return rem::code::Blocked;
    }
    if (m_worker.joinable()) {
        m_worker.join();
    }
    m_cin.reset_stop();
    m_running.store(true, std::memory_order_release);
    m_worker = std::jthread([this](std::stop_token token) { run(std::move(token)); });
    return rem::code::Ok;
}

rem::code input_thread::stop() {
    if (m_worker.joinable()) {
        m_worker.request_stop();
        m_cin.request_stop();
        m_worker.join();
    } else {
        m_cin.request_stop();
    }
    m_running.store(false, std::memory_order_release);
    return rem::code::Ok;
}

void input_thread::run(std::stop_token token) {
    bool keep_running = true;
    while (keep_running && !token.stop_requested()) {
        const auto polled = m_cin.poll();
        if (token.stop_requested() || polled == rem::code::Terminate) {
            break;
        }
        if (polled == rem::code::Cancel || polled == rem::code::Dismissed || polled == rem::code::Hup) {
            break;
        }

        // Parse as many complete events as the buffered bytes allow.
        // On rejection, restore the buffer so the next read can complete a sequence.
        while (keep_running && !token.stop_requested() && m_cin.size > 0) {
            m_cin.drop();
            auto [code, ev] = event::parse_input(m_cin);
            if (code != rem::code::Ready) {
                m_cin.rollback();
                break;
            }
            if (!ev) {
                continue;
            }
            const auto pushed = m_events.push(std::move(ev));
            if (pushed == rem::code::Terminate) {
                keep_running = false;
                break;
            }
            if (pushed == rem::code::Full) {
                log::warning << rem::this_location() << " event_queue is full - event dropped" << log::eol;
            }
        }
    }
    m_running.store(false, std::memory_order_release);
}

} // namespace sl::tui
