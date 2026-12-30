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

#pragma once

#include <sl/exports.h>
#include <sl/object.h>
#include <sl/tui/elements/bitflags.h>
#include <sl/tui/rect.h>
#include <sl/rem.h>
#include <string>
#include <vector>

namespace sl::tui {

struct canvas;
class event;

/// Base class of all TUI elements.
///
/// A widget is a node in the object tree. Its geometry is expressed in the
/// coordinate space of its parent's content rectangle (top-left origin), while
/// the root/window coordinates are resolved through the parent chain.
///
/// The widget tree is owned and mutated by the main thread only. Paint methods
/// receive the canvas to draw into and must not spawn threads.
class widget : public object {
    CLASSNAME_DERIVED(widget)
public:
    using list = std::vector<widget*>;

    widget();
    explicit widget(std::string id);
    explicit widget(object* parent, std::string id = "widget");
    ~widget() override = default;

    // ----- geometry -------------------------------------------------------
    [[nodiscard]] const rect&   geometry() const noexcept { return m_geometry; }
    virtual rem::code           set_geometry(const rect& r);
    rem::code                   set_position(const point& p);
    rem::code                   set_size(const dim& d);

    /// Rectangle occupied by children, in this widget's local coordinates.
    [[nodiscard]] virtual rect  content_local_rect() const;
    /// Rectangle occupied by this widget in root/screen coordinates.
    [[nodiscard]] rect          absolute_rect() const;
    [[nodiscard]] point         absolute_origin() const;
    /// Content rectangle in root/screen coordinates.
    [[nodiscard]] rect          content_rect() const;
    [[nodiscard]] bool          contains_absolute(const point& p) const;

    // ----- flags / state --------------------------------------------------
    [[nodiscard]] bits::bitflags& flags() noexcept { return m_flags; }
    [[nodiscard]] const bits::bitflags& flags() const noexcept { return m_flags; }
    void                        set_flags(bits::bitflags flags);

    [[nodiscard]] bool is_visible() const;
    [[nodiscard]] bool is_enabled() const;
    [[nodiscard]] bool is_focused() const noexcept { return m_focused; }
    [[nodiscard]] bool is_focusable() const noexcept { return m_focusable; }

    void set_visible(bool visible);
    void set_enabled(bool enabled);
    void set_focusable(bool focusable);
    void set_focused(bool focused);
    virtual void on_focus_changed(bool focused);

    // ----- colors ---------------------------------------------------------
    [[nodiscard]] const color::pair& colors() const noexcept { return m_colors; }
    void set_colors(color::pair colors);

    // ----- layout / paint -------------------------------------------------
    /// Gives the widget a chance to arrange its children inside @p available.
    virtual rem::code layout(const rect& available);
    /// Draws this widget inside @p area (in target coordinates).
    /// @p clip is the visible part already intersected with target bounds and
    /// ancestor clipping. Subclasses should restrict drawing to @p clip.
    virtual void paint(canvas& target, const rect& area, const rect& clip);
    /// Paints this widget and its children recursively into @p target.
    void paint_tree(canvas& target, const rect& area);

    // ----- dirty / invalidate --------------------------------------------
    [[nodiscard]] bool dirty() const noexcept { return m_dirty; }
    void clear_dirty() noexcept { m_dirty = false; }
    virtual void invalidate();

    // ----- events ---------------------------------------------------------
    /// Handles an event. Return true when the event was consumed.
    virtual bool on_event(event& ev);
    /// Returns the deepest visible widget under a root/screen coordinate.
    [[nodiscard]] widget* hit_test(const point& absolute);

private:
    void paint_tree_clipped(canvas& target, const rect& area, const rect& clip);

protected:
    rect m_geometry{};
    bits::bitflags m_flags{};
    color::pair m_colors{color::White, color::Black};
    bool m_focusable{false};
    bool m_focused{false};
    bool m_dirty{true};
};

} // namespace sl::tui
