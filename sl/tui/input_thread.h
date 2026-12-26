#pragma once
#include <sl/tui/event_queue.h>
#include <sl/tui/tcio/console.h>
#include <atomic>
#include <stop_token>
#include <thread>

namespace sl::tui {

/// Dedicated input thread: owns console::cin, blocks in poll(), parses
/// keyboard/mouse events and forwards them to an event_queue.
class input_thread {
public:
    explicit input_thread(event_queue& events);
    ~input_thread();

    input_thread(const input_thread&) = delete;
    input_thread& operator=(const input_thread&) = delete;

    rem::code start();
    rem::code stop();
    [[nodiscard]] bool running() const noexcept { return m_running.load(std::memory_order_acquire); }

private:
    void run(std::stop_token token);

    event_queue& m_events;
    console::cin m_cin{};
    std::jthread m_worker{};
    std::atomic<bool> m_running{false};
};

} // namespace sl::tui
