#pragma once
#include <sl/tui/event_queue.h>
#include <atomic>
#include <functional>

namespace sl::tui {

/// Minimal main-thread event loop foundation.
/// The handler runs on the loop thread; returning false stops the loop.
class event_loop {
public:
    using handler = std::function<bool(event&)>;

    explicit event_loop(event_queue& events);

    /// Runs until the handler returns false, the queue is closed, or stop() is called.
    rem::code run(const handler& on_event);

    /// Stops the loop. Closes the underlying queue to wake a blocked wait_pop().
    void stop();

    [[nodiscard]] bool running() const noexcept { return m_running.load(std::memory_order_acquire); }

private:
    event_queue& m_events;
    std::atomic<bool> m_running{false};
};

} // namespace sl::tui
