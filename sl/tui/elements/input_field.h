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

#include <functional>
#include <string>
#include <string_view>

namespace sl::tui {

class event;
struct canvas;

/// Single-line text entry widget.
///
/// `input_field` is the first interactive editor control of the toolkit. It
/// owns an UTF-8 text buffer, a codepoint-indexed cursor and an horizontal
/// scroll offset expressed in *display columns*. All editing operations are
/// codepoint aware: backspace and delete remove a whole Unicode scalar value,
/// and the arrows move by codepoint (or by word with the Ctrl variants).
///
/// The widget is focusable and participates in the desktop focus traversal
/// (`Tab` / `Shift+Tab` are intentionally not consumed so the desktop default
/// traversal keeps working). Mouse left presses position the cursor (nearest
/// character boundary, wide characters split into two halves).
///
/// @par Display columns vs codepoints
/// A narrow codepoint occupies one terminal column; a wide one (CJK, emoji,
/// ...) occupies two and is painted through the engine's head + `Skip` ghost
/// pair. The cursor stays a codepoint index for editing, while scrolling,
/// hit-testing and painting use the summed display widths, so alignment,
/// clipping and dirty rectangles stay correct for mixed text.
///
/// @par Glyph resolution
/// Printable ASCII is drawn directly. French accented characters and
/// typographic punctuation use the dedicated `accent_fr` catalog (`Accent`
/// tag). Any other narrow or wide codepoint is bridged to a lazily-registered
/// entry of the existing `glyph::table` (`Img` tag, stable UTF-8 owned by the
/// field). The 8-bit cell index caps each catalog at 256 entries; an exhausted
/// catalog falls back to a configurable replacement character. The stored
/// and reported text is always full, lossless UTF-8.
///
/// Typical usage:
/// @code
/// auto* name = new input_field(window, "name");
/// name->set_geometry(rect{2, 2, 30, 1});
/// name->set_placeholder("Name...");
/// name->set_on_submit([](input_field& f) { log::info << f.text(); });
/// @endcode
class input_field : public widget {
    CLASSNAME_DERIVED(input_field)

public:
    /// Notification callback (text changed, submitted or editing cancelled).
    using callback = std::function<void(input_field&)>;

    input_field();
    explicit input_field(std::string id);
    explicit input_field(object* parent, std::string id = "input_field");
    ~input_field() override = default;

    // ----- text -------------------------------------------------------------
    /// Current content as an UTF-8 string.
    [[nodiscard]] std::string text() const;
    /// Replaces the whole content. The cursor is moved to the end and the
    /// change callback is not invoked (programmatic assignment).
    void set_text(std::string_view utf8);
    /// Removes all characters and resets cursor/scroll.
    void clear();
    [[nodiscard]] bool empty() const noexcept;
    /// Number of Unicode scalar values in the content.
    [[nodiscard]] int length() const noexcept;

    // ----- placeholder ------------------------------------------------------
    /// Text displayed in the field while it is empty.
    void set_placeholder(std::string utf8);
    [[nodiscard]] const std::string& placeholder() const noexcept;

    // ----- cursor / navigation ---------------------------------------------
    /// Cursor position as a codepoint index in `[0, length()]`.
    [[nodiscard]] int cursor() const noexcept;
    /// Sets the cursor position (clamped to the valid range).
    void set_cursor(int codepoint_index);
    void cursor_home();
    void cursor_end();

    // ----- editing operations (also usable programmatically) ----------------
    /// Inserts an UTF-8 string at the cursor. Control characters are skipped.
    /// Returns true when the content changed.
    bool insert_text(std::string_view utf8);
    /// Inserts a single Unicode scalar value at the cursor.
    bool insert_codepoint(char32_t codepoint);
    /// Deletes the codepoint before the cursor (Backspace).
    bool delete_backward();
    /// Deletes the codepoint after the cursor (Delete).
    bool delete_forward();
    /// Moves the cursor one codepoint to the left, or one word with @p word.
    void move_cursor_left(bool word = false);
    /// Moves the cursor one codepoint to the right, or one word with @p word.
    void move_cursor_right(bool word = false);

    // ----- constraints / modes ---------------------------------------------
    /// Sets the maximum number of codepoints accepted. A negative value
    /// (the default) means unlimited.
    void set_max_length(int codepoints);
    [[nodiscard]] int max_length() const noexcept;

    /// Enables/disables password masking. When enabled every character is
    /// displayed as @p mask while the real UTF-8 text is preserved.
    void set_password(bool enabled, char mask = '*');
    [[nodiscard]] bool is_password() const noexcept;
    [[nodiscard]] char password_mask() const noexcept;

    /// Read-only fields still allow focus, cursor movement and navigation
    /// but reject every modification.
    void set_read_only(bool read_only) noexcept;
    [[nodiscard]] bool is_read_only() const noexcept;

    /// Character used when a codepoint cannot be represented by any catalog.
    void set_replacement_char(char ch) noexcept;
    [[nodiscard]] char replacement_char() const noexcept;

    // ----- colors -----------------------------------------------------------
    /// Colors of the block cursor cell (defaults to reversed field colors).
    void set_cursor_colors(color::pair colors);
    [[nodiscard]] color::pair cursor_colors() const noexcept;
    /// Colors used to draw the placeholder text.
    void set_placeholder_colors(color::pair colors);
    [[nodiscard]] color::pair placeholder_colors() const noexcept;

    // ----- callbacks --------------------------------------------------------
    /// Invoked after every user-driven content modification.
    void set_on_change(callback cb);
    /// Invoked when Enter is pressed.
    void set_on_submit(callback cb);
    /// Invoked when Escape is pressed (only when a cancel callback is set,
    /// otherwise Escape is left unhandled for ancestor/application use).
    void set_on_cancel(callback cb);

    // ----- widget overrides -------------------------------------------------
    void paint(canvas& target, const rect& area, const rect& clip) override;
    bool on_event(event& ev) override;
    void on_focus_changed(bool focused) override;

protected:
    /// Geometry of the single text line inside the widget, in local
    /// coordinates. `columns` is the number of cells available for codepoints.
    struct line_layout {
        int text_x{0};
        int text_y{0};
        int columns{0};
    };

    [[nodiscard]] line_layout compute_layout() const;
    /// Clamps the cursor to `[0, length()]` and keeps its block visible.
    void normalize_view();
    /// Display width (columns) of the whole content, honoring password mode.
    [[nodiscard]] int text_display_width() const;
    /// Display column of the cursor (sum of widths of codepoints before it).
    [[nodiscard]] int caret_display_column() const;
    /// Display width of the codepoint at @p codepoint_index (1 in password
    /// mode), or 1 for the end-of-text caret.
    [[nodiscard]] int caret_block_width() const;
    /// Maps a codepoint to the fallback character drawn when no catalog can
    /// represent it. Printable ASCII maps to itself.
    [[nodiscard]] virtual char cell_char(char32_t codepoint) const;

private:
    void init_input_field();
    void refresh_length();
    void clamp_cursor();
    void ensure_cursor_visible(int columns);
    /// Recomputes cached length, clamps cursor/scroll, invalidates and emits
    /// the change callback after a user edit.
    void after_user_edit();

    bool handle_key(event& ev);
    bool handle_mouse(event& ev);

    void emit_change();
    void emit_submit();
    void emit_cancel();

    std::string m_text{};
    std::string m_placeholder{};

    int m_length{0};      ///< Cached number of codepoints in m_text.
    int m_cursor{0};      ///< Cursor position as a codepoint index.
    int m_scroll_col{0};  ///< First visible display column.

    int  m_max_length{-1};
    char m_mask{'*'};
    char m_replacement{'?'};
    bool m_password{false};
    bool m_read_only{false};

    color::pair m_cursor_colors{color::Grey23, color::White};
    color::pair m_placeholder_colors{color::Grey, color::Grey23};

    callback m_on_change{};
    callback m_on_submit{};
    callback m_on_cancel{};
};

} // namespace sl::tui
