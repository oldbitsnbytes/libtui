#include <sl/tui/event_queue.h>
#include <sl/log.h>
#include <utility>

namespace sl::tui {

event_queue::event_queue(std::size_t capacity) : m_capacity(capacity) {}

rem::code event_queue::push(const event& ev) {
    {
        std::lock_guard lock(m_mutex);
        if (m_closed) {
            return rem::code::Terminate;
        }
        if (m_capacity && m_items.size() >= m_capacity) {
            return rem::code::Full;
        }
        m_items.push_back(ev);
    }
    m_cv.notify_one();
    return rem::code::Ok;
}

rem::code event_queue::push(event&& ev) {
    {
        std::lock_guard lock(m_mutex);
        if (m_closed) {
            return rem::code::Terminate;
        }
        if (m_capacity && m_items.size() >= m_capacity) {
            return rem::code::Full;
        }
        m_items.push_back(std::move(ev));
    }
    m_cv.notify_one();
    return rem::code::Ok;
}

rem::code event_queue::try_pop(event& out) {
    std::lock_guard lock(m_mutex);
    if (m_items.empty()) {
        return rem::code::Empty;
    }
    out = std::move(m_items.front());
    m_items.pop_front();
    return rem::code::Ready;
}

rem::code event_queue::wait_pop(event& out) {
    std::unique_lock lock(m_mutex);
    m_cv.wait(lock, [this] { return !m_items.empty() || m_closed; });
    if (m_items.empty()) {
        return rem::code::Eos;
    }
    out = std::move(m_items.front());
    m_items.pop_front();
    return rem::code::Ready;
}

std::size_t event_queue::size() const {
    std::lock_guard lock(m_mutex);
    return m_items.size();
}

bool event_queue::empty() const {
    std::lock_guard lock(m_mutex);
    return m_items.empty();
}

bool event_queue::closed() const {
    std::lock_guard lock(m_mutex);
    return m_closed;
}

void event_queue::close() {
    auto _ = log::enter("closing...");
    {
        std::lock_guard lock(m_mutex);
        m_closed = true;
    }
    log::info << color::Lime << "Notify all:" << color::Z << log::eol;
    m_cv.notify_all();
}

void event_queue::reopen() {
    std::lock_guard lock(m_mutex);
    m_closed = false;
}

} // namespace sl::tui
