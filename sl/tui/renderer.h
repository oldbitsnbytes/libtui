#pragma once
#include <sl/tui/thread_pool.h>
#include <sl/tui/tcio/canvas.h>
#include <cstddef>
#include <span>
#include <unistd.h>
#include <vector>

namespace sl::tui {

/// Terminal frame renderer foundation.
///
/// It serializes dirty rectangles from an immutable canvas snapshot to ANSI
/// sequences. The calling thread is the only writer on the output fd; worker
/// threads only encode row slices (tiles) into private buffers, then the
/// caller flushes the encoded segments in deterministic order.
///
/// Phase 1: workers == 0 -> fully sequential path on the caller thread.
/// Phase 2: workers > 0  -> row-sliced parallel encoding above a cell threshold.
class renderer {
public:
    /// @param workers  Number of encoding worker threads; 0 for sequential.
    /// @param out_fd   Output file descriptor (defaults to stdout).
    explicit renderer(std::size_t workers = 0, int out_fd = STDOUT_FILENO);
    ~renderer();

    renderer(const renderer&) = delete;
    renderer& operator=(const renderer&) = delete;

    /// Renders the given dirty areas from @p frame to the output fd.
    rem::code render(const canvas& frame, std::span<const rect> dirty_areas);

    /// Renders the whole frame (initial paint / full redraw).
    rem::code render_full(const canvas& frame);

    /// Renders and optionally clears frame.dirty_areas.
    rem::code render_dirty(canvas& frame, bool consume = true);

    /// Cell count below which rendering stays sequential even with workers > 0.
    void set_parallel_threshold(std::size_t cells) noexcept { m_threshold = cells; }
    [[nodiscard]] std::size_t parallel_threshold() const noexcept { return m_threshold; }
    [[nodiscard]] std::size_t worker_count() const noexcept { return m_pool.workers(); }

    /// Clamps and merges overlapping/adjacent dirty rectangles.
    static std::vector<rect> coalesce(std::span<const rect> areas, const rect& bounds);

    /// Suggests a pool size leaving room for main + input threads.
    static std::size_t recommended_workers() noexcept;

private:
    rem::code render_sequential(const canvas& frame, std::span<const rect> areas);
    rem::code render_parallel(const canvas& frame, std::span<const rect> areas);

    std::size_t m_threshold{4096};
    int m_out_fd{STDOUT_FILENO};
    thread_pool m_pool;
};

} // namespace sl::tui
