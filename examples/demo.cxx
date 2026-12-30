// libtui demo — showcases the current state of the library:
// desktop/window/widget tree, focus & keyboard/mouse dispatch, Braille tcell,
// libsl glyphs/frames, dirty-rect composition and the threaded renderer.
//
// Build: cmake -S . -B build && cmake --build build -j
// Run:   ./build/libtui-demo
//        ./build/libtui-demo --snapshot [cols rows]   (plain text, no tty needed)

#include <sl/log.h>
#include <sl/tui/elements/desktop.h>
#include <sl/tui/elements/widget.h>
#include <sl/tui/elements/window.h>
#include <sl/tui/event.h>
#include <sl/tui/event_loop.h>
#include <sl/tui/event_queue.h>
#include <sl/tui/input_thread.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/canvas.h>
#include <sl/tui/tcio/console.h>
#include <sl/tui/tcio/keymap.h>
#include <sl/tui/tcio/tcell.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

using namespace sl;
using namespace sl::tui;

namespace {

// ---------------------------------------------------------------------------
// Small canvas helpers (all drawing is clipped by the widget's clip rect)
// ---------------------------------------------------------------------------

rect canvas_bounds(const canvas& target) {
    return rect{0, 0, target.width, target.height};
}

void put_cell(canvas& target, point pos, const tcell& cell) {
    auto [code, it] = target.to(pos);
    if (code == rem::Ready) {
        *it = cell;
    }
}

void fill_area(canvas& target, const rect& area, const rect& clip,
               color::pair colors, char glyph = ' ') {
    const rect vis = area & clip & canvas_bounds(target);
    if (!vis) {
        return;
    }
    tcell cell{colors};
    cell = glyph;
    for (int y = vis.a.y; y <= vis.b.y; ++y) {
        for (int x = vis.a.x; x <= vis.b.x; ++x) {
            put_cell(target, point{x, y}, cell);
        }
    }
}

void draw_text(canvas& target, const rect& clip, point pos,
               std::string_view text, color::pair colors,
               bool underline = false) {
    const rect bounds = canvas_bounds(target);
    for (const unsigned char ch : text) {
        if (pos.x > clip.b.x) {
            break;
        }
        if (clip.Contains(pos) && bounds.Contains(pos)) {
            tcell cell{colors};
            if (underline) {
                cell.d |= tcell::Underline;
            }
            cell = static_cast<char>(ch);
            put_cell(target, pos, cell);
        }
        ++pos.x;
    }
}

void draw_frame_box(canvas& target, const rect& clip, const rect& box,
                    color::pair colors) {
    if (box.width < 2 || box.height < 2) {
        return;
    }
    const rect bounds = canvas_bounds(target);
    const auto put = [&](int x, int y, border_glyphes_set::index glyph) {
        const point p{x, y};
        if (!clip.Contains(p) || !bounds.Contains(p)) {
            return;
        }
        tcell cell{colors};
        cell << glyph;
        put_cell(target, p, cell);
    };

    put(box.a.x, box.a.y, border_glyphes_set::TopLeft);
    put(box.b.x, box.a.y, border_glyphes_set::TopRight);
    put(box.a.x, box.b.y, border_glyphes_set::BottomLeft);
    put(box.b.x, box.b.y, border_glyphes_set::BottomRight);
    for (int x = box.a.x + 1; x < box.b.x; ++x) {
        put(x, box.a.y, border_glyphes_set::Horizontal);
        put(x, box.b.y, border_glyphes_set::Horizontal);
    }
    for (int y = box.a.y + 1; y < box.b.y; ++y) {
        put(box.a.x, y, border_glyphes_set::Vertical);
        put(box.b.x, y, border_glyphes_set::Vertical);
    }
}

void draw_glyph(canvas& target, const rect& clip, point& pos,
                grapheme::value glyph, color::pair colors) {
    const rect bounds = canvas_bounds(target);
    const int width = std::max(1, static_cast<int>(glyph::table[glyph].width));
    if (clip.Contains(pos) && bounds.Contains(pos)) {
        tcell cell{colors};
        cell << glyph;
        put_cell(target, pos, cell);
    }
    if (width > 1) {
        const point next{pos.x + 1, pos.y};
        if (clip.Contains(next) && bounds.Contains(next)) {
            tcell skip{colors};
            skip.d |= tcell::Skip;
            put_cell(target, next, skip);
        }
    }
    pos.x += width;
}

// ---------------------------------------------------------------------------
// Demo widgets
// ---------------------------------------------------------------------------

class label_widget : public widget {
    CLASSNAME_DERIVED(label_widget)
public:
    label_widget(object* parent, std::string id, std::string text,
                 color::pair colors)
        : widget(parent, std::move(id)), m_text(std::move(text)) {
        set_colors(colors);
    }

    void set_text(std::string text) {
        if (m_text == text) {
            return;
        }
        m_text = std::move(text);
        invalidate();
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        fill_area(target, area, clip, m_colors);
        draw_text(target, clip, area.a, m_text, m_colors);
    }

private:
    std::string m_text;
};

class button_widget : public widget {
    CLASSNAME_DERIVED(button_widget)
public:
    button_widget(object* parent, std::string id, std::string text,
                  bool toggled, color::pair colors)
        : widget(parent, std::move(id)), m_text(std::move(text)),
          m_toggled(toggled) {
        set_colors(colors);
        set_focusable(true);
    }

    [[nodiscard]] bool toggled() const noexcept { return m_toggled; }

    void set_toggled(bool toggled) {
        if (m_toggled == toggled) {
            return;
        }
        m_toggled = toggled;
        invalidate();
    }

    std::function<void(bool)> on_toggle{};

    void paint(canvas& target, const rect& area, const rect& clip) override {
        color::pair colors = m_colors;
        if (is_focused()) {
            colors = color::pair{color::Black, color::Cyan};
        } else if (m_toggled) {
            colors = color::pair{color::Black, color::Green1};
        }
        fill_area(target, area, clip, colors);
        const std::string line = std::format(" [{}] {}", m_toggled ? "x" : " ", m_text);
        draw_text(target, clip, area.a, line, colors);
        if (is_focused()) {
            const rect outline{area.a.x, area.a.y, area.width, area.height};
            draw_frame_box(target, clip, outline, color::pair{color::White, color::Cyan});
        }
    }

    bool on_event(event& ev) override {
        bool activate = false;
        if (ev.is_kbhit()) {
            auto [code, key] = ev.get_key_data();
            if (code == rem::Ready) {
                activate = key.mnemonic == input::keymap::ENTER
                    || (key.mnemonic == input::keymap::CHARACTER
                        && (key.kcode == ' ' || key.kcode == '\r' || key.kcode == '\n'));
            }
        } else if (ev.is_mouse()) {
            auto [code, mouse] = ev.get_mouse_data();
            if (code == rem::Ready) {
                activate = mouse.Pressed
                    || mouse.Button.Left == 1
                    || mouse.Button.Mid == 1
                    || mouse.Button.Right == 1;
            }
        }
        if (!activate) {
            return false;
        }
        m_toggled = !m_toggled;
        invalidate();
        if (on_toggle) {
            on_toggle(m_toggled);
        }
        return true;
    }

private:
    std::string m_text;
    bool m_toggled{false};
};

class progress_widget : public widget {
    CLASSNAME_DERIVED(progress_widget)
public:
    progress_widget(object* parent, std::string id, std::string label,
                    double value, color::pair colors)
        : widget(parent, std::move(id)), m_label(std::move(label)),
          m_value(value) {
        set_colors(colors);
    }

    void set_value(double value) {
        value = std::clamp(value, 0.0, 1.0);
        if (std::abs(value - m_value) < 0.004) {
            return;
        }
        m_value = value;
        invalidate();
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        fill_area(target, area, clip, m_colors);
        const std::string label = std::format("{:<14}", m_label);
        draw_text(target, clip, area.a, label, m_colors);

        const int bar_x = area.a.x + 14;
        const int bar_w = std::max(4, area.width - 21);
        const int filled = static_cast<int>(std::lround(m_value * bar_w));
        const color::pair bar_on{color::Green1, m_colors.Bg};
        const color::pair bar_off{color::Grey, m_colors.Bg};

        if (clip.Contains(point{bar_x, area.a.y})) {
            draw_text(target, clip, point{bar_x, area.a.y}, "[", color::pair{color::Silver, m_colors.Bg});
        }
        for (int i = 0; i < bar_w; ++i) {
            const point p{bar_x + 1 + i, area.a.y};
            if (p.x > clip.b.x) {
                break;
            }
            draw_text(target, clip, p, i < filled ? "#" : ".",
                      i < filled ? bar_on : bar_off);
        }
        draw_text(target, clip, point{bar_x + 1 + bar_w, area.a.y}, "]",
                  color::pair{color::Silver, m_colors.Bg});
        const std::string pct = std::format("{:3.0f}%", m_value * 100.0);
        draw_text(target, clip, point{bar_x + bar_w + 3, area.a.y}, pct,
                  color::pair{color::Yellow, m_colors.Bg});
    }

private:
    std::string m_label;
    double m_value{0.0};
};

class braille_widget : public widget {
    CLASSNAME_DERIVED(braille_widget)
public:
    braille_widget(object* parent, std::string id, color::pair colors)
        : widget(parent, std::move(id)) {
        set_colors(colors);
    }

    void advance() {
        ++m_phase;
        invalidate();
    }

    void set_grid(bool enabled) {
        if (m_grid == enabled) {
            return;
        }
        m_grid = enabled;
        invalidate();
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        fill_area(target, area, clip, m_colors);
        if (area.width <= 0 || area.height <= 0) {
            return;
        }

        const int w = area.width;
        const int h = area.height;
        // Coordinate space for the waves: one pixel = one Braille dot.
        // x grows rightward, y grows downward, origin is the widget's top-left.
        const int pixel_h = h * kDotsPerCellY;
        const double phase = static_cast<double>(m_phase) * kPhaseStepRad;
        const double center_y = static_cast<double>(pixel_h - 1) * kCenterYRatio;
        const double amplitude1 = static_cast<double>(pixel_h) * kWave1AmplitudeRatio;
        const double amplitude2 = static_cast<double>(pixel_h) * kWave2AmplitudeRatio;

        // Optional dotted grid: one horizontal line per terminal cell row.
        if (m_grid) {
            const color::pair grid_colors{color::Grey37, m_colors.Bg};
            const rect bounds = canvas_bounds(target);
            for (int gy = kGridStepDots; gy < pixel_h; gy += kGridStepDots) {
                const int row = area.a.y + gy / kDotsPerCellY;
                for (int lx = 0; lx < w; ++lx) {
                    const point p{area.a.x + lx, row};
                    if (clip.Contains(p) && bounds.Contains(p)) {
                        tcell cell{grid_colors};
                        cell = '.';
                        put_cell(target, p, cell);
                    }
                }
            }
        }

        for (int cy = 0; cy < h; ++cy) {
            for (int cx = 0; cx < w; ++cx) {
                std::uint8_t mask = 0;
                for (int dx = 0; dx < kDotsPerCellX; ++dx) {
                    const int px = cx * kDotsPerCellX + dx;

                    // Two sine curves sampled at each dot column. Their amplitude is
                    // a ratio of the widget's dot height and they are centered on
                    // the middle dot row; phase animates them horizontally.
                    const double wave1 =
                        center_y + std::sin(px * kWave1SpatialFreq + phase) * amplitude1;
                    const double wave2 =
                        center_y + std::cos(px * kWave2SpatialFreq
                                           - phase * kWave2PhaseScale) * amplitude2;

                    for (int dy = 0; dy < kDotsPerCellY; ++dy) {
                        const int py = cy * kDotsPerCellY + dy;
                        const double dy1 = std::abs(static_cast<double>(py) - wave1);
                        const double dy2 = std::abs(static_cast<double>(py) - wave2);
                        // Light the dot if either curve passes close enough to its
                        // center; kStrokeHalfThicknessDots controls curve thickness.
                        const bool on = dy1 < kStrokeHalfThicknessDots
                            || dy2 < kStrokeHalfThicknessDots;
                        if (on) {
                            mask |= static_cast<std::uint8_t>(
                                1u << kDotBit[dx][dy]);
                        }
                    }
                }
                const point p{area.a.x + cx, area.a.y + cy};
                if (!clip.Contains(p) || !canvas_bounds(target).Contains(p)) {
                    continue;
                }
                if (mask == 0) {
                    continue;
                }
                // Top half and bottom half use different foreground colors so the
                // two strokes stay visually readable on a monochrome palette.
                const color::value fg = static_cast<double>(cy) < static_cast<double>(h) * kColorSplitRatio
                    ? color::Cyan1
                    : color::Aqua;
                tcell cell{color::pair{fg, m_colors.Bg}};
                cell.d = (cell.d & ~(tcell::TagMask | tcell::CharMask))
                    | tcell::Braille
                    | (static_cast<u32>(mask) & tcell::CharMask);
                put_cell(target, p, cell);
            }
        }
    }

private:
    // ---- Braille cell geometry -------------------------------------------
    // One terminal cell maps to a 2x4 dot matrix (8 bits = one UTF-8 Braille
    // character in U+2800..U+28FF).
    static constexpr int kDotsPerCellX = 2; ///< Dot columns per terminal cell.
    static constexpr int kDotsPerCellY = 4; ///< Dot rows per terminal cell.
    static constexpr int kGridStepDots = kDotsPerCellY; ///< Grid line every cell row.

    /// Unicode Braille bit for dot (dx, dy), dy from top to bottom:
    ///   dot layout:  1 4     bit layout: 0 3
    ///                2 5                 1 4
    ///                3 6                 2 5
    ///                7 8                 6 7
    static constexpr int kDotBit[kDotsPerCellX][kDotsPerCellY] = {
        {0, 1, 2, 6},
        {3, 4, 5, 7},
    };

    // ---- Wave parameters (all lengths in Braille dots) -------------------
    /// Vertical origin of both curves, as a fraction of the dot-grid height.
    static constexpr double kCenterYRatio = 0.5;
    /// Phase advance per advance() call, in radians (animation speed).
    static constexpr double kPhaseStepRad = 0.17;

    /// Wave 1 = center + sin(px * kWave1SpatialFreq + phase) * amplitude.
    static constexpr double kWave1SpatialFreq = 0.17; ///< Angular frequency vs x (rad/dot).
    static constexpr double kWave1AmplitudeRatio = 0.30; ///< Amplitude fraction of pixel_h.

    /// Wave 2 = center + cos(px * kWave2SpatialFreq - phase * kWave2PhaseScale) * amplitude.
    static constexpr double kWave2SpatialFreq = 0.11; ///< Angular frequency vs x (rad/dot).
    static constexpr double kWave2AmplitudeRatio = 0.20; ///< Amplitude fraction of pixel_h.
    static constexpr double kWave2PhaseScale = 0.7; ///< Phase multiplier (animation speed ratio).

    /// Max vertical distance (in dots) from a dot center to a curve to light it.
    static constexpr double kStrokeHalfThicknessDots = 0.70;

    /// Vertical split between top and bottom foreground colors (fraction of h).
    static constexpr double kColorSplitRatio = 0.5;

    int m_phase{0};
    bool m_grid{false};
};

class glyph_widget : public widget {
    CLASSNAME_DERIVED(glyph_widget)
public:
    glyph_widget(object* parent, std::string id, color::pair colors)
        : widget(parent, std::move(id)) {
        set_colors(colors);
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        fill_area(target, area, clip, m_colors);
        const grapheme::value glyphs[] = {
            grapheme::gear,
            grapheme::open_folder,
            grapheme::folder,
            grapheme::bug,
            grapheme::info,
            grapheme::warning,
            grapheme::ok,
            grapheme::star5,
        };
        const color::pair colors[] = {
            {color::Cyan, m_colors.Bg},
            {color::Yellow, m_colors.Bg},
            {color::Green1, m_colors.Bg},
            {color::Red, m_colors.Bg},
            {color::LightCyan1, m_colors.Bg},
            {color::OrangeRed1, m_colors.Bg},
            {color::Green, m_colors.Bg},
            {color::Gold1, m_colors.Bg},
        };
        point p{area.a.x + 1, area.a.y};
        for (std::size_t i = 0; i < std::size(glyphs); ++i) {
            if (p.x >= area.b.x) {
                break;
            }
            draw_glyph(target, clip, p, glyphs[i], colors[i]);
            p.x += 2;
        }
    }
};

class frame_window : public window {
    CLASSNAME_DERIVED(frame_window)
public:
    frame_window(std::string id, std::string title, color::pair colors)
        : window(std::move(id)), m_title(std::move(title)) {
        set_colors(colors);
    }

    rect content_local_rect() const override {
        if (m_geometry.width <= 2 || m_geometry.height <= 2) {
            return {};
        }
        return rect{1, 1, m_geometry.width - 2, m_geometry.height - 2};
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        fill_area(target, area, clip, m_colors);
        const rect box{area.a.x, area.a.y, area.width, area.height};
        draw_frame_box(target, clip, box,
                       color::pair{color::Cyan, m_colors.Bg});
        const std::string title = std::format(" {} ", m_title);
        draw_text(target, clip, point{area.a.x + 2, area.a.y}, title,
                  color::pair{color::Yellow, m_colors.Bg});
    }

private:
    std::string m_title;
};

// ---------------------------------------------------------------------------
// Desktop subclass: background, global keys and animation tick
// ---------------------------------------------------------------------------

class demo_desktop : public desktop {
    CLASSNAME_DERIVED(demo_desktop)
public:
    demo_desktop(const dim& size, bool animate)
        : desktop(size, "demo-desktop"), m_animate(animate) {
        set_colors(color::pair{color::LightCyan3, color::Grey11});
        build(size);
    }

    [[nodiscard]] bool quit_requested() const noexcept { return m_quit; }

    void on_message() {
        if (!m_animate) {
            return;
        }
        ++m_tick;
        if (m_waves) {
            m_waves->advance();
        }
        if (m_p1) {
            m_p1->set_value(0.58 + 0.34 * std::sin(m_tick * 0.08));
        }
        if (m_p2) {
            m_p2->set_value(0.42 + 0.28 * std::cos(m_tick * 0.05));
        }
        if (m_p3) {
            m_p3->set_value(0.72 + 0.18 * std::sin(m_tick * 0.13 + 1.4));
        }
        if (m_status) {
            m_status->set_text(std::format(
                "tick {:04d} | dirty rects + parallel renderer | C++23",
                m_tick));
        }
        invalidate();
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        const rect bounds = area & clip & canvas_bounds(target);
        if (!bounds) {
            return;
        }
        fill_area(target, area, clip, colors());

        const int width = m_geometry.width;
        const int height = m_geometry.height;

        const color::pair header_colors{color::Black, color::Cyan};
        fill_area(target, rect{0, 0, width, 1}, clip, header_colors);
        draw_text(target, clip, point{2, 0},
                  "libtui demo - desktop / window / widget / tcell / renderer",
                  header_colors);
        if (width >= 70) {
            draw_text(target, clip, point{width - 10, 0}, "v0.1.0", header_colors);
        }

        const color::pair footer_colors{color::White, color::NavyBlue};
        fill_area(target, rect{0, height - 1, width, 1}, clip, footer_colors);
        draw_text(target, clip, point{2, height - 1},
                  "Tab focus | Espace/Entree toggle | Fleches move | a pause | w window | clic raise | q quitter",
                  footer_colors);
    }

    bool on_event(event& ev) override {
        if (ev.is_message()) {
            on_message();
            return true;
        }
        if (!ev.is_kbhit()) {
            return false;
        }
        auto [code, key] = ev.get_key_data();
        if (code != rem::Ready) {
            return false;
        }

        if (key.mnemonic == input::keymap::TAB) {
            (void)focus_next();
            return true;
        }
        if (key.mnemonic == input::keymap::CTRL_Q
            || key.mnemonic == input::keymap::ESCAPE
            || (key.mnemonic == input::keymap::CHARACTER
                && (key.kcode == 'q' || key.kcode == 'Q'))) {
            m_quit = true;
            return true;
        }
        if (key.mnemonic == input::keymap::CHARACTER
            && (key.kcode == 'a' || key.kcode == 'A')) {
            m_animate = !m_animate;
            if (m_btn_anim) {
                m_btn_anim->set_toggled(m_animate);
            }
            invalidate();
            return true;
        }
        if (key.mnemonic == input::keymap::CHARACTER
            && (key.kcode == 'w' || key.kcode == 'W')) {
            cycle_window();
            return true;
        }

        int dx = 0;
        int dy = 0;
        switch (key.mnemonic) {
        case input::keymap::ARROW_UP:    dy = -1; break;
        case input::keymap::ARROW_DOWN:  dy = 1;  break;
        case input::keymap::ARROW_LEFT:  dx = -1; break;
        case input::keymap::ARROW_RIGHT: dx = 1;  break;
        default: break;
        }
        if (dx != 0 || dy != 0) {
            move_active_window(dx, dy);
            return true;
        }
        return false;
    }

private:
    void build(const dim& size) {
        const int w = size.width;
        const int h = size.height;

        const int left_w = std::max(36, w - 36);
        const int left_h = std::max(12, h - 6);
        const rect left_bounds{2, 2, std::min(left_w, w - 4), left_h};
        const int right_w = std::max(30, std::min(38, w - 4));
        const int right_h = std::min(14, std::max(10, h - 8));
        const rect right_bounds{std::max(2, w - right_w - 2), 4, right_w, right_h};

        auto* left = new frame_window(
            "monitor", "SYSTEM MONITOR",
            color::pair{color::LightCyan1, color::Grey11});
        left->set_geometry(left_bounds);
        (void)add_window(left);

        auto* right = new frame_window(
            "lab", "WIDGET LAB",
            color::pair{color::LightCyan1, color::Grey11});
        right->set_geometry(right_bounds);
        (void)add_window(right);

        const int lcw = std::max(8, left_bounds.width - 2);
        const int lch = std::max(8, left_bounds.height - 2);

        auto* info = new label_widget(
            left, "info",
            "C++23 | libsl scanner+glyphs | tcell braille",
            color::pair{color::Silver, color::Grey11});
        info->set_geometry(rect{1, 0, lcw - 2, 1});

        const int wave_h = std::max(4, lch - 10);
        m_waves = new braille_widget(
            left, "waves",
            color::pair{color::Cyan, color::Black});
        m_waves->set_geometry(rect{1, 2, lcw - 2, wave_h});

        m_p1 = new progress_widget(
            left, "progress_render", "render",
            0.72, color::pair{color::White, color::Grey11});
        m_p1->set_geometry(rect{1, lch - 7, lcw - 2, 1});

        m_p2 = new progress_widget(
            left, "progress_pool", "pool",
            0.55, color::pair{color::White, color::Grey11});
        m_p2->set_geometry(rect{1, lch - 5, lcw - 2, 1});

        m_p3 = new progress_widget(
            left, "progress_focus", "focus",
            0.80, color::pair{color::White, color::Grey11});
        m_p3->set_geometry(rect{1, lch - 3, lcw - 2, 1});

        m_status = new label_widget(
            left, "status",
            "tick 0000 | dirty rects + parallel renderer | C++23",
            color::pair{color::Green, color::Grey11});
        m_status->set_geometry(rect{1, lch - 1, lcw - 2, 1});

        const int rcw = std::max(8, right_bounds.width - 2);
        const int rch = std::max(8, right_bounds.height - 2);

        auto* lab_header = new label_widget(
            right, "lab_header", "Focus & interaction",
            color::pair{color::Silver, color::Grey11});
        lab_header->set_geometry(rect{1, 0, rcw - 2, 1});

        m_btn_anim = new button_widget(
            right, "btn_anim", "Animation", m_animate,
            color::pair{color::White, color::Grey11});
        m_btn_anim->set_geometry(rect{2, 2, rcw - 4, 1});
        m_btn_anim->on_toggle = [this](bool on) {
            m_animate = on;
            invalidate();
        };

        auto* btn_grid = new button_widget(
            right, "btn_grid", "Grille braille", false,
            color::pair{color::White, color::Grey11});
        btn_grid->set_geometry(rect{2, 4, rcw - 4, 1});
        btn_grid->on_toggle = [this](bool on) {
            if (m_waves) {
                m_waves->set_grid(on);
            }
        };

        auto* btn_raise = new button_widget(
            right, "btn_raise", "Fenetre avant", true,
            color::pair{color::White, color::Grey11});
        btn_raise->set_geometry(rect{2, 6, rcw - 4, 1});
        btn_raise->on_toggle = [this](bool on) {
            if (on) {
                raise_active();
            }
        };

        auto* glyph_label = new label_widget(
            right, "glyph_label", "libsl glyph atlas:",
            color::pair{color::Silver, color::Grey11});
        glyph_label->set_geometry(rect{1, rch - 4, rcw - 2, 1});

        auto* glyphs = new glyph_widget(
            right, "glyphs",
            color::pair{color::White, color::Black});
        glyphs->set_geometry(rect{1, rch - 2, rcw - 2, 1});

        (void)focus(m_btn_anim);
    }

    void move_active_window(int dx, int dy) {
        auto* win = active_window();
        if (!win) {
            return;
        }
        point pos = win->geometry().a;
        const int max_x = std::max(0, m_geometry.width - win->geometry().width);
        const int max_y = std::max(1, m_geometry.height - win->geometry().height - 1);
        pos.x = std::clamp(pos.x + dx, 0, max_x);
        pos.y = std::clamp(pos.y + dy, 1, max_y);
        (void)move_window(win, pos);
    }

    void cycle_window() {
        const auto all = windows();
        if (all.empty()) {
            return;
        }
        auto* active = active_window();
        std::size_t next = 0;
        for (std::size_t i = 0; i < all.size(); ++i) {
            if (all[i] == active) {
                next = (i + 1) % all.size();
                break;
            }
        }
        (void)activate_window(all[next], true);
    }

    void raise_active() {
        if (auto* win = active_window()) {
            (void)raise_window(win);
            invalidate();
        }
    }

    bool m_animate{true};
    bool m_quit{false};
    std::uint64_t m_tick{0};
    braille_widget* m_waves{nullptr};
    progress_widget* m_p1{nullptr};
    progress_widget* m_p2{nullptr};
    progress_widget* m_p3{nullptr};
    label_widget* m_status{nullptr};
    button_widget* m_btn_anim{nullptr};
};

// ---------------------------------------------------------------------------
// Snapshot (plain text, no tty) and interactive mode
// ---------------------------------------------------------------------------

void print_snapshot(const canvas& surface) {
    std::string out;
    out.reserve(static_cast<std::size_t>(surface.width) * surface.height * 2);
    for (int y = 0; y < surface.height; ++y) {
        for (int x = 0; x < surface.width; ++x) {
            const tcell& cell = surface.buffer[static_cast<std::size_t>(y) * surface.width + x];
            if (cell.is_skip()) {
                continue;
            }
            out += cell.utf_str();
        }
        out += '\n';
    }
    std::cout << out;
}

} // namespace

int main(int argc, char** argv) {
    // `class` disambiguates sl's log class from ::log(double) pulled in by <cmath>.
    class log demo_log("/tmp/opencode/libtui-demo.log");

    bool snapshot = false;
    int cols = 100;
    int rows = 30;
    if (argc >= 2 && std::string_view(argv[1]) == "--snapshot") {
        snapshot = true;
        if (argc >= 4) {
            cols = std::atoi(argv[2]);
            rows = std::atoi(argv[3]);
        }
        cols = std::clamp(cols, 60, 200);
        rows = std::clamp(rows, 20, 60);
    }

    if (snapshot) {
        demo_desktop dt(dim{cols, rows}, true);
        dt.on_message(); // advance one animation frame
        (void)dt.compose();
        print_snapshot(dt.surface());
        return 0;
    }

    console con;
    con.begin();
    con.save_screen();
    con.clear();
    con.set_title("libtui demo");
    dim size{con.width(), con.height()};
    if (size.width <= 0 || size.height <= 0) {
        size = dim{80, 24};
    }

    bool animate = true;
    {
        demo_desktop dt(size, animate);
        event_queue queue(256);
        input_thread input(queue);
        input.start();

        renderer rend(std::min<std::size_t>(2, renderer::recommended_workers() + 1),
                      STDOUT_FILENO);
        rend.set_parallel_threshold(1);

        (void)dt.render_full(rend);

        event_loop loop(queue);
        std::jthread ticker([&](std::stop_token token) {
            while (!token.stop_requested()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(120));
                if (token.stop_requested()) {
                    break;
                }
                event ev;
                ev.type = event::ev_message;
                ev.event_data = event::message{};
                if (queue.push(std::move(ev)) == rem::Terminate) {
                    break;
                }
            }
        });

        (void)loop.run([&](event& ev) {
            (void)dt.dispatch_event(ev);
            if (dt.quit_requested()) {
                return false;
            }
            const auto rc = dt.render(rend);
            return rc != rem::Failed;
        });

        ticker.request_stop();
        ticker.join();
        input.stop();
        queue.close();
    }

    con.end();
    con.restore_screen();
    return 0;
}
