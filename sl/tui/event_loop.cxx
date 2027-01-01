#include <sl/tui/event_loop.h>
#include <sl/log.h>

namespace sl::tui {

event_loop::event_loop(event_queue& events) : m_events(events) {}

rem::code event_loop::run(const handler& on_event) {
    bool expected = false;
    auto _ = log::enter("event_loop start:");
    if (!m_running.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        return rem::code::Blocked;
    }

    rem::code result = rem::code::Eos;
    event ev{};
    while (m_running.load(std::memory_order_acquire)) {
        const auto code = m_events.wait_pop(ev);
        if (code != rem::code::Ready) {
            result = code;
            break;
        }
        if (on_event && !on_event(ev)) {
            result = rem::code::Done;
            break;
        }
    }

    m_running.store(false, std::memory_order_release);
    return result;
}

void event_loop::stop() {
    auto _ = log::enter("event_loop stop");
    m_running.store(false, std::memory_order_release);
    m_events.close();
}

} // namespace sl::tui
