#pragma once
#include <sl/rem.h>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace sl::tui {

/// Fixed-size pool of worker threads.
/// With concurrency == 0, every submitted task runs inline on the caller thread
/// (useful to keep the sequential code path for tests and low-latency frames).
class thread_pool {
public:
    using task = std::function<void()>;

    explicit thread_pool(std::size_t concurrency = 0);
    ~thread_pool();

    thread_pool(const thread_pool&) = delete;
    thread_pool& operator=(const thread_pool&) = delete;

    /// Queues a task (or runs it inline when concurrency == 0).
    rem::code submit(task work);

    /// Stops accepting tasks, drains pending tasks and joins the workers.
    rem::code shutdown();

    [[nodiscard]] std::size_t workers() const noexcept { return m_workers; }
    [[nodiscard]] bool stopped() const;

private:
    void worker_loop();

    std::size_t m_workers{0};
    mutable std::mutex m_mutex{};
    std::condition_variable m_cv{};
    std::deque<task> m_tasks{};
    std::vector<std::jthread> m_threads{};
    bool m_stopping{false};
};

} // namespace sl::tui
