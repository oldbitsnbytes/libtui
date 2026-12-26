#include <sl/tui/thread_pool.h>
#include <sl/log.h>
#include <utility>

namespace sl::tui {

thread_pool::thread_pool(std::size_t concurrency) : m_workers(concurrency) {
    m_threads.reserve(m_workers);
    for (std::size_t i = 0; i < m_workers; ++i) {
        m_threads.emplace_back([this] { worker_loop(); });
    }
}

thread_pool::~thread_pool() {
    shutdown();
}

void thread_pool::worker_loop() {
    while (true) {
        task work{};
        {
            std::unique_lock lock(m_mutex);
            m_cv.wait(lock, [this] { return m_stopping || !m_tasks.empty(); });
            if (m_stopping && m_tasks.empty()) {
                return;
            }
            work = std::move(m_tasks.front());
            m_tasks.pop_front();
        }

        try {
            if (work) {
                work();
            }
        } catch (const std::exception& e) {
            log::error << "thread_pool task exception: " << e.what() << log::eol;
        } catch (...) {
            log::error << "thread_pool task exception: unknown" << log::eol;
        }
    }
}

rem::code thread_pool::submit(task work) {
    if (!work) {
        return rem::code::Ok;
    }

    if (m_workers == 0) {
        if (stopped()) {
            return rem::code::Terminate;
        }
        work();
        return rem::code::Ok;
    }

    {
        std::lock_guard lock(m_mutex);
        if (m_stopping) {
            return rem::code::Terminate;
        }
        m_tasks.push_back(std::move(work));
    }
    m_cv.notify_one();
    return rem::code::Ok;
}

rem::code thread_pool::shutdown() {
    {
        std::lock_guard lock(m_mutex);
        if (m_stopping) {
            return rem::code::Ok;
        }
        m_stopping = true;
    }
    m_cv.notify_all();

    for (auto& worker : m_threads) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    m_threads.clear();
    return rem::code::Ok;
}

bool thread_pool::stopped() const {
    std::lock_guard lock(m_mutex);
    return m_stopping;
}

} // namespace sl::tui
