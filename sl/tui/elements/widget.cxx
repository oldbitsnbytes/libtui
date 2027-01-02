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

#include <sl/tui/elements/widget.h>
#include <sl/tui/event.h>
#include <sl/tui/tcio/canvas.h>
#include <utility>

namespace sl::tui {

namespace {

void init_default_flags(bits::bitflags& flags, bool has_parent) {
    flags + bits::Class::Widget;
    flags + bits::Class::TopLevel;
    flags + bits::State::Visible;
    flags + bits::State::Enabled;
    if (has_parent) {
        flags - bits::Class::TopLevel;
        flags + bits::Class::Child;
    }
}

} // namespace

widget::widget() : object() {
    init_default_flags(m_flags, false);
}

widget::widget(std::string id) : object(nullptr, std::move(id)) {
    init_default_flags(m_flags, false);
}

widget::widget(object* parent, std::string id) : object(parent, std::move(id)) {
    init_default_flags(m_flags, parent != nullptr);
}

rem::code widget::set_geometry(const rect& r) {
    if (!r) {
        return rem::code::Rejected;
    }

    const bool unchanged = m_geometry.a.x == r.a.x
        && m_geometry.a.y == r.a.y
        && m_geometry.width == r.width
        && m_geometry.height == r.height;
    if (unchanged) {
        return rem::code::Ready;
    }

    m_geometry = r;
    m_geometry.b = point{
        m_geometry.a.x + m_geometry.width - 1,
        m_geometry.a.y + m_geometry.height - 1
    };
    m_geometry.cursor = point{0, 0};
    invalidate();
    return rem::code::Accepted;
}

rem::code widget::set_position(const point& p) {
    if (!m_geometry) {
        return rem::code::Rejected;
    }
    return set_geometry(rect{p, dim{m_geometry.width, m_geometry.height}});
}

rem::code widget::set_size(const dim& d) {
    if (d.width <= 0 || d.height <= 0) {
        return rem::code::Rejected;
    }
    point origin = m_geometry.a;
    if (origin.x < 0 || origin.y < 0) {
        origin = {0, 0};
    }
    return set_geometry(rect{origin, d});
}

rect widget::content_local_rect() const {
    if (!m_geometry) {
        return {};
    }
    return rect{0, 0, m_geometry.width, m_geometry.height};
}

point widget::absolute_origin() const {
    point origin = m_geometry.a;
    if (const auto* p = parent<widget>(); p && p != this) {
        const rect parent_content = p->content_local_rect();
        const point parent_origin = p->absolute_origin();
        origin.x += parent_origin.x + parent_content.a.x;
        origin.y += parent_origin.y + parent_content.a.y;
    }
    return origin;
}

rect widget::absolute_rect() const {
    if (!m_geometry) {
        return {};
    }
    const point origin = absolute_origin();
    return rect{origin.x, origin.y, m_geometry.width, m_geometry.height};
}

rect widget::content_rect() const {
    const rect self = absolute_rect();
    if (!self) {
        return {};
    }
    const rect local = content_local_rect();
    if (!local) {
        return {};
    }
    return rect{self.a.x + local.a.x, self.a.y + local.a.y, local.width, local.height};
}

bool widget::contains_absolute(const point& p) const {
    return is_visible() && absolute_rect().Contains(p);
}

void widget::set_flags(bits::bitflags flags) {
    m_flags = flags;
    invalidate();
}

bool widget::is_visible() const {
    return !(m_flags && bits::State::Hidden);
}

bool widget::is_enabled() const {
    return !(m_flags && bits::State::Disabled);
}

void widget::set_visible(bool visible) {
    if (visible) {
        m_flags - bits::State::Hidden;
        m_flags + bits::State::Visible;
    } else {
        m_flags - bits::State::Visible;
        m_flags + bits::State::Hidden;
    }
    invalidate();
}

void widget::set_enabled(bool enabled) {
    if (enabled) {
        m_flags - bits::State::Disabled;
        m_flags + bits::State::Enabled;
    } else {
        m_flags - bits::State::Enabled;
        m_flags + bits::State::Disabled;
    }
    invalidate();
}

void widget::set_focusable(bool focusable) {
    m_focusable = focusable;
    if (!focusable && m_focused) {
        set_focused(false);
    }
}

void widget::set_focused(bool focused) {
    if (m_focused == focused) {
        return;
    }
    m_focused = focused;
    if (focused) {
        m_flags - bits::State::UnFocused;
        m_flags + bits::State::Focused;
    } else {
        m_flags - bits::State::Focused;
        m_flags + bits::State::UnFocused;
    }
    invalidate();
    on_focus_changed(focused);
}

void widget::on_focus_changed(bool focused) {
    (void)focused;
}

void widget::set_colors(color::pair colors) {
    if (m_colors == colors) {
        return;
    }
    m_colors = colors;
    invalidate();
}

rem::code widget::layout(const rect& available) {
    (void)available;
    return rem::code::Ok;
}

void widget::paint(canvas& target, const rect& area, const rect& clip) {
    (void)target;
    (void)area;
    (void)clip;
}

void widget::paint_tree(canvas& target, const rect& area) {
    const rect bounds{0, 0, target.width, target.height};
    paint_tree_clipped(target, area, bounds);
}

void widget::paint_tree_clipped(canvas& target, const rect& area, const rect& clip) {
    if (!is_visible()) {
        return;
    }

    const rect visible = area & clip;
    if (!visible) {
        return;
    }

    paint(target, area, visible);

    const rect content_local = content_local_rect();
    if (!content_local) {
        return;
    }

    const point content_origin{
        area.a.x + content_local.a.x,
        area.a.y + content_local.a.y
    };
    const rect content_area{
        content_origin.x,
        content_origin.y,
        content_local.width,
        content_local.height
    };
    const rect child_clip = visible & content_area;
    if (!child_clip) {
        return;
    }

    for (object* obj : children()) {
        auto* child = dynamic_cast<widget*>(obj);
        if (!child || !child->is_visible()) {
            continue;
        }
        const rect& g = child->geometry();
        if (!g) {
            continue;
        }
        const rect child_area{
            content_origin.x + g.a.x,
            content_origin.y + g.a.y,
            g.width,
            g.height
        };
        child->paint_tree_clipped(target, child_area, child_clip);
    }
}

void widget::invalidate() {
    m_dirty = true;
    if (auto* p = parent<widget>(); p && p != this) {
        p->invalidate();
    }
}

bool widget::on_event(event& ev) {
    (void)ev;
    return false;
}

widget* widget::hit_test(const point& absolute) {
    if (!is_visible() || !absolute_rect().Contains(absolute)) {
        return nullptr;
    }

    const rect content = content_rect();
    if (content.Contains(absolute)) {
        auto& kids = children();
        for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
            auto* child = dynamic_cast<widget*>(*it);
            if (!child || !child->is_visible() || !child->absolute_rect().Contains(absolute)) {
                continue;
            }
            if (auto* hit = child->hit_test(absolute); hit) {
                return hit;
            }
        }
    }
    return this;
}

} // namespace sl::tui
