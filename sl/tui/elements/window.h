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

#include <sl/tui/elements/widget.h>
#include <sl/tui/tcio/canvas.h>
#include <memory>

namespace sl::tui {

/// Top-level / floating widget with its own private backbuffer.
///
/// Children are painted into the window's backbuffer (coordinates relative to
/// the window). The backbuffer is then composited into the root/screen canvas
/// by composite(). No worker thread accesses the window or its backbuffer.
class window : public widget {
    CLASSNAME_DERIVED(window)
public:
    window();
    explicit window(std::string id);
    explicit window(object* parent, std::string id = "window");
    ~window() override = default;

    rem::code set_geometry(const rect& r) override;

    void invalidate() override;

    [[nodiscard]] canvas& backbuffer();
    [[nodiscard]] const canvas& backbuffer() const;
    [[nodiscard]] bool has_backbuffer() const noexcept { return m_backbuffer != nullptr; }
    rem::code ensure_backbuffer();
    [[nodiscard]] bool backbuffer_dirty() const noexcept { return m_backbuffer_dirty; }

    /// Rebuilds the private backbuffer by painting this window and its children.
    rem::code redraw();

    /// Composites the backbuffer at an explicit position in the target canvas.
    rem::code composite(canvas& target, const point& origin);
    /// Composites the backbuffer at the window's absolute origin.
    rem::code composite(canvas& target);

    /// True if @p absolute (screen/root coordinates) lies on the window's
    /// caption/title area used as the interactive move handle. The base
    /// window treats its top row as the caption; a future framed window can
    /// override this to extend the bar or exclude caption buttons.
    [[nodiscard]] virtual bool caption_hit(const point& absolute) const;

private:
    void apply_window_flags();
    void allocate_backbuffer();
    void clear_backbuffer();

    std::unique_ptr<canvas> m_backbuffer{};
    bool m_backbuffer_dirty{true};
};

} // namespace sl::tui
