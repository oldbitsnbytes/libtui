#include <sl/tui/renderer.h>
#include <sl/log.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <format>
#include <latch>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <unistd.h>
#include <utility>

namespace sl::tui {

namespace {

bool rects_overlap_or_touch(const rect& a, const rect& b) {
    return a.a.x <= b.b.x + 1 && b.a.x <= a.b.x + 1
        && a.a.y <= b.b.y + 1 && b.a.y <= a.b.y + 1;
}

void append_cursor(std::string& out, int x, int y) {
    out += std::format("\x1b[{};{}H", y + 1, x + 1);
}

/// Encodes rows [y0, y1] of @p area into ANSI with absolute cursor positioning.
// Dernier rempart contre les rects mal formés : intersection effective avec
// les bornes de la frame (et non simple clamp des extrémités, qui rendrait
// quand même la dernière ligne pour une zone entièrement hors cadre).
bool clip_row_span(const canvas& frame, const rect& area, int y0, int y1,
                   int& x0, int& x1, int& first_y, int& last_y) {
    if (frame.width <= 0 || frame.height <= 0 || frame.buffer.empty()) {
        return false;
    }
    x0 = std::max(area.a.x, 0);
    x1 = std::min(area.b.x, frame.width - 1);
    first_y = std::max({y0, area.a.y, 0});
    last_y = std::min({y1, area.b.y, frame.height - 1});
    return x0 <= x1 && first_y <= last_y;
}

bool is_wide_head(const tcell& cell) {
    if (cell.is_skip() || cell.source_tag() != tcell::Img) {
        return false;
    }
    const auto index = static_cast<std::size_t>(cell.d & tcell::CharMask);
    return index < glyph::table.size() && glyph::table[index].width > 1;
}

std::string display_text(const tcell& cell) {
    std::string text = *cell;
    if (text.empty()) {
        // Cellule invalide / catalogue vide (ex. Accent) : toujours réserver une
        // colonne pour ne pas décaler la suite de la ligne.
        text = " ";
    }
    return text;
}

void encode_rows(const canvas& frame, const rect& area, int y0, int y1, std::string& out) {
    int x0 = 0, x1 = -1, first_y = 0, last_y = -1;
    if (!clip_row_span(frame, area, y0, y1, x0, x1, first_y, last_y)) {
        return;
    }

    for (int y = first_y; y <= last_y; ++y) {
        const auto row_base = static_cast<std::size_t>(y) * static_cast<std::size_t>(frame.width);

        // Étend le clip horizontal d'une colonne si nécessaire pour inclure la
        // paire complète d'un glyphe large qui chevauche la zone sale (sinon un
        // demi-glyphe serait écrit ou laissé obsolète).
        int row_x0 = x0;
        int row_x1 = x1;
        if (row_x0 > 0
            && is_wide_head(frame.buffer[row_base + static_cast<std::size_t>(row_x0 - 1)])) {
            --row_x0;
        }
        if (row_x1 + 1 < frame.width) {
            const auto& last = frame.buffer[row_base + static_cast<std::size_t>(row_x1)];
            const auto& next = frame.buffer[row_base + static_cast<std::size_t>(row_x1 + 1)];
            if (is_wide_head(last) || next.is_skip()) {
                ++row_x1;
            }
        }

        append_cursor(out, row_x0, y);
        bool have_color = false;
        color::pair current{};
        int terminal_x = row_x0;

        const auto apply_colors = [&](color::pair cp) {
            if (!have_color) {
                out += color::ansi::pair(cp);
                current = cp;
                have_color = true;
                return;
            }
            if (cp == current) {
                return;
            }
            if (current.Fg != cp.Fg) {
                out += color::ansi::fg(cp.Fg);
            }
            if (current.Bg != cp.Bg) {
                out += color::ansi::bg(cp.Bg);
            }
            current = cp;
        };

        const auto emit = [&](int x, color::pair cp, const std::string& text) {
            if (terminal_x != x) {
                append_cursor(out, x, y);
            }
            apply_colors(cp);
            out += text;
        };

        for (int x = row_x0; x <= row_x1; ++x) {
            const tcell& cell = frame.buffer[row_base + static_cast<std::size_t>(x)];
            if (cell.is_skip()) {
                // Seule la cellule fantôme qui suit immédiatement une tête
                // large valide est muette ; une Skip orpheline est rendue par un
                // espace pour conserver l'alignement et effacer l'ancien contenu.
                const bool consumed_by_wide = x > row_x0
                    && is_wide_head(frame.buffer[row_base + static_cast<std::size_t>(x - 1)]);
                if (consumed_by_wide) {
                    continue;
                }
                emit(x, cell.colors(), " ");
                terminal_x = x + 1;
                continue;
            }

            if (is_wide_head(cell)) {
                const bool fits = x + 1 <= row_x1
                    && x + 1 < frame.width
                    && frame.buffer[row_base + static_cast<std::size_t>(x + 1)].is_skip();
                if (fits) {
                    emit(x, cell.colors(), display_text(cell));
                    terminal_x = x + 2;
                } else {
                    emit(x, cell.colors(), " ");
                    terminal_x = x + 1;
                }
                continue;
            }

            emit(x, cell.colors(), display_text(cell));
            terminal_x = x + 1;
        }
        out += color::ansi::reset();
    }
}

rem::code write_all(int fd, std::string_view data) {
    auto _ = log::enter("renderer::write_all");
    while (!data.empty()) {
        const ssize_t written = ::write(fd, data.data(), data.size());
        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            log::error << rem::this_location() << " renderer write failed: " << std::strerror(errno) << log::eol;
            return rem::code::Failed;
        }
        data.remove_prefix(static_cast<std::size_t>(written));
    }
    return rem::code::Ok;
}

struct tile {
    rect area{};
    int y0{0};
    int y1{0};
};

struct batch_state {
    explicit batch_state(std::ptrdiff_t count) : done(count) {}
    std::latch done;
};

struct latch_guard {
    std::latch& latch;
    ~latch_guard() { latch.count_down(); }
};

} // namespace

renderer::renderer(std::size_t workers, int out_fd) : m_out_fd(out_fd), m_pool(workers) {}

renderer::~renderer() {
    m_pool.shutdown();
}

std::size_t renderer::recommended_workers() noexcept {
    const auto hw = std::thread::hardware_concurrency();
    if (hw <= 2) {
        return 1;
    }
    return static_cast<std::size_t>(hw - 2);
}

std::vector<rect> renderer::coalesce(std::span<const rect> areas, const rect& bounds) {
    std::vector<rect> out{};
    out.reserve(areas.size());
    for (const auto& area : areas) {
        if (!area) {
            continue;
        }
        rect clamped = area & bounds;
        if (!clamped) {
            continue;
        }
        out.push_back(clamped);
    }

    bool merged = true;
    while (merged) {
        merged = false;
        for (std::size_t i = 0; i < out.size() && !merged; ++i) {
            for (std::size_t j = i + 1; j < out.size(); ++j) {
                if (rects_overlap_or_touch(out[i], out[j])) {
                    out[i] = out[i] | out[j];
                    out.erase(out.begin() + static_cast<std::ptrdiff_t>(j));
                    merged = true;
                    break;
                }
            }
        }
    }
    return out;
}

rem::code renderer::render(const canvas& frame, std::span<const rect> dirty_areas) {
    if (frame.width <= 0 || frame.height <= 0 || dirty_areas.empty()) {
        return rem::code::Empty;
    }

    const rect bounds{0, 0, frame.width, frame.height};
    const auto areas = coalesce(dirty_areas, bounds);
    if (areas.empty()) {
        return rem::code::Empty;
    }

    std::size_t total_cells = 0;
    std::size_t total_rows = 0;
    for (const auto& area : areas) {
        total_cells += static_cast<std::size_t>(area.width) * static_cast<std::size_t>(area.height);
        total_rows += static_cast<std::size_t>(area.height);
    }

    if (m_pool.workers() == 0 || total_cells < m_threshold || total_rows <= 1) {
        return render_sequential(frame, areas);
    }
    return render_parallel(frame, areas);
}

rem::code renderer::render_full(const canvas& frame) {
    if (frame.width <= 0 || frame.height <= 0) {
        return rem::code::Empty;
    }
    const rect full{0, 0, frame.width, frame.height};
    return render(frame, std::span<const rect>(&full, 1));
}

rem::code renderer::render_dirty(canvas& frame, bool consume) {
    if (frame.dirty_areas.empty()) {
        return rem::code::Empty;
    }
    const auto code = render(frame, frame.dirty_areas);
    if (consume && code == rem::code::Ok) {
        frame.dirty_areas.clear();
    }
    return code;
}

rem::code renderer::render_sequential(const canvas& frame, std::span<const rect> areas) {
    if (frame.width <= 0 || frame.height <= 0) {
        return rem::code::Empty;
    }
    const rect bounds{0, 0, frame.width, frame.height};
    std::string out{};
    for (const auto& raw : areas) {
        // Garde-fou : même si un appelant direct passe un rect mal formé,
        // seules les cellules dans les bornes sont encodées/réservées.
        const rect area = raw & bounds;
        if (!area) {
            continue;
        }
        out.reserve(out.size()
            + static_cast<std::size_t>(area.width) * static_cast<std::size_t>(area.height) * 4
            + static_cast<std::size_t>(area.height) * 32);
        encode_rows(frame, area, area.a.y, area.b.y, out);
    }
    return write_all(m_out_fd, out);
}

rem::code renderer::render_parallel(const canvas& frame, std::span<const rect> areas) {
    if (frame.width <= 0 || frame.height <= 0) {
        return rem::code::Empty;
    }
    const rect bounds{0, 0, frame.width, frame.height};

    // Clipper toutes les zones avant de calculer le découpage en tuiles :
    // un rect sale hors cadre ou mal formé ne doit ni fausser le nombre de
    // lignes, ni produire de tuiles avec des bornes invalides.
    std::vector<rect> clipped{};
    clipped.reserve(areas.size());
    std::size_t total_rows = 0;
    for (const auto& raw : areas) {
        rect area = raw & bounds;
        if (!area) {
            continue;
        }
        total_rows += static_cast<std::size_t>(area.height);
        clipped.push_back(area);
    }
    if (clipped.empty()) {
        return rem::code::Empty;
    }

    const std::size_t target_tiles = std::max<std::size_t>(1, m_pool.workers() * 4);
    const int rows_per_tile = static_cast<int>(std::max<std::size_t>(1, total_rows / target_tiles));

    std::vector<tile> tiles{};
    for (const auto& area : clipped) {
        int y = area.a.y;
        while (y <= area.b.y) {
            const int y1 = std::min(area.b.y, y + rows_per_tile - 1);
            tiles.push_back(tile{area, y, y1});
            y = y1 + 1;
        }
    }

    std::vector<std::string> segments(tiles.size());
    auto batch = std::make_shared<batch_state>(static_cast<std::ptrdiff_t>(tiles.size()));

    for (std::size_t i = 0; i < tiles.size(); ++i) {
        auto job = [&frame, &tiles, &segments, batch, i]() {
            latch_guard guard{batch->done};
            const auto& t = tiles[i];
            auto& out = segments[i];
            const int rows = t.y1 - t.y0 + 1;
            out.reserve(static_cast<std::size_t>(t.area.width) * static_cast<std::size_t>(rows) * 4
                + static_cast<std::size_t>(rows) * 32);
            encode_rows(frame, t.area, t.y0, t.y1, out);
        };

        const auto submitted = m_pool.submit(job);
        if (submitted != rem::code::Ok) {
            // Pool shutting down: preserve correctness by doing the tile inline.
            job();
        }
    }

    batch->done.wait();

    rem::code result = rem::code::Ok;
    for (const auto& segment : segments) {
        if (segment.empty()) {
            continue;
        }
        const auto code = write_all(m_out_fd, segment);
        if (code != rem::code::Ok) {
            result = code;
            break;
        }
    }
    return result;
}

} // namespace sl::tui
