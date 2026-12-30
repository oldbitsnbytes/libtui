////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,... by Serge Lussier
//   serge.lussier@oldbitsnbytes.club / lussier.serge@gmail.com
//   ----------------------------------------------------------------------------------
//   Unless otherwise specified, all Codes and files in this project is written
//   by the author and owned by the author (Serge Lussier), unless otherwise specified.
//   ----------------------------------------------------------------------------------
//   Copyrights from authors other than Serge Lussier also apply here.
//   Open source FREE licences also apply to the code from the author (Serge Lussier)
//   ----------------------------------------------------------------------------------
//   Usual GNU FREE GPL-1,2, MIT... or whatever -  apply to this project.
//   ----------------------------------------------------------------------------------
//   NOTE : All source code that I am the only author, I reserve for myself, the rights to
//   make it to restricted private license.
////////////////////////////////////////////////////////////////////////////////////////////
//------------------------------------------------------------------------------------------

#include <sl/tui/elements/window.h>
#include <algorithm>
#include <cstddef>
#include <utility>

namespace sl::tui {

window::window() : widget() {
    apply_window_flags();
}

window::window(std::string id) : widget(std::move(id)) {
    apply_window_flags();
}

window::window(object* parent, std::string id) : widget(parent, std::move(id)) {
    apply_window_flags();
}

void window::apply_window_flags() {
    m_flags - bits::Class::Child;
    m_flags + bits::Class::TopLevel;
    m_flags + bits::Class::Window;
    m_flags + bits::Class::Widget;
}

rem::code window::set_geometry(const rect& r) {
    const auto rc = widget::set_geometry(r);
    if (rc == rem::code::Rejected) {
        return rc;
    }
    if (rc == rem::code::Accepted) {
        ensure_backbuffer();
    }
    return rc;
}

void window::invalidate() {
    m_backbuffer_dirty = true;
    widget::invalidate();
}

void window::allocate_backbuffer() {
    const int w = std::max(0, m_geometry.width);
    const int h = std::max(0, m_geometry.height);
    m_backbuffer = std::make_unique<canvas>(point{w, h}, m_colors);
    m_backbuffer_dirty = true;
}

rem::code window::ensure_backbuffer() {
    const int w = std::max(0, m_geometry.width);
    const int h = std::max(0, m_geometry.height);
    if (!m_backbuffer || m_backbuffer->width != w || m_backbuffer->height != h) {
        allocate_backbuffer();
        return (w > 0 && h > 0) ? rem::code::Accepted : rem::code::Empty;
    }
    return rem::code::Ok;
}

canvas& window::backbuffer() {
    ensure_backbuffer();
    return *m_backbuffer;
}

const canvas& window::backbuffer() const {
    const_cast<window*>(this)->ensure_backbuffer();
    return *m_backbuffer;
}

void window::clear_backbuffer() {
    if (!m_backbuffer) {
        return;
    }
    m_backbuffer->colors = m_colors;
    tcell blank{};
    blank = ' ';
    blank.set_colors(m_colors);
    for (auto& cell : m_backbuffer->buffer) {
        cell = blank;
    }
    m_backbuffer->dirty_areas.clear();
}

rem::code window::redraw() {
    const auto rc = ensure_backbuffer();
    if (!m_backbuffer || m_backbuffer->width <= 0 || m_backbuffer->height <= 0) {
        return rem::code::Empty;
    }
    (void)rc;

    clear_backbuffer();
    const rect area{0, 0, m_backbuffer->width, m_backbuffer->height};
    paint_tree(*m_backbuffer, area);
    m_backbuffer_dirty = false;
    return rem::code::Ok;
}

rem::code window::composite(canvas& target, const point& origin) {
    if (!is_visible()) {
        return rem::code::Empty;
    }
    if (!m_backbuffer || m_backbuffer_dirty) {
        const auto rc = redraw();
        if (rc != rem::code::Ok) {
            return rc;
        }
    }
    if (!m_backbuffer || m_backbuffer->width <= 0 || m_backbuffer->height <= 0) {
        return rem::code::Empty;
    }

    const rect dst_bounds{origin.x, origin.y, m_backbuffer->width, m_backbuffer->height};
    const rect target_bounds{0, 0, target.width, target.height};
    const rect dst = dst_bounds & target_bounds;
    if (!dst) {
        return rem::code::Empty;
    }

    for (int y = dst.a.y; y <= dst.b.y; ++y) {
        const int sy = y - origin.y;
        const int sx = dst.a.x - origin.x;
        const auto src = m_backbuffer->buffer.begin()
            + static_cast<std::ptrdiff_t>(sy) * m_backbuffer->width + sx;
        const auto out = target.buffer.begin()
            + static_cast<std::ptrdiff_t>(y) * target.width + dst.a.x;
        std::copy_n(src, dst.width, out);
    }

    target.dirty_areas.push_back(dst);
    return rem::code::Ok;
}

rem::code window::composite(canvas& target) {
    return composite(target, absolute_origin());
}

bool window::caption_hit(const point& absolute) const {
    if (!is_visible()) {
        return false;
    }
    const rect r = absolute_rect();
    // La barre de titre / zone de déplacement par défaut est la première ligne.
    return r.Contains(absolute) && absolute.y == r.a.y;
}

} // namespace sl::tui
