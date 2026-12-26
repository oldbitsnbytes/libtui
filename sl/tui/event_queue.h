#pragma once
#include <sl/tui/event.h>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>

namespace sl::tui {

/// Thread-safe queue used to pass events from the input thread to the main loop.
class event_queue {
public:
    /// @param capacity Maximum number of queued events; 0 means unbounded.
    explicit event_queue(std::size_t capacity = 0);
    event_queue(const event_queue&) = delete;
    event_queue& operator=(const event_queue&) = delete;

    rem::code push(const event& ev);
    rem::code push(event&& ev);

    /// Non-blocking pop. Returns rem::code::Ready or rem::code::Empty.
    rem::code try_pop(event& out);

    /// Blocking pop. Returns rem::code::Ready, or rem::code::Eos when closed and empty.
    rem::code wait_pop(event& out);

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] bool empty() const;
    [[nodiscard]] bool closed() const;

    /// Closes the queue and wakes all waiting consumers. Pending events can still be popped.
    void close();
    /// Re-opens a closed queue (used when restarting a loop in tests).
    void reopen();

private:
    std::size_t m_capacity{0};
    mutable std::mutex m_mutex{};
    std::condition_variable m_cv{};
    std::deque<event> m_items{};
    bool m_closed{false};
};

} // namespace sl::tui
