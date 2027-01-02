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

#include <sl/tui/elements/input_field.h>

#include <sl/glyphs.h>
#include <sl/tui/event.h>
#include <sl/tui/tcio/accent_fr.h>
#include <sl/tui/tcio/canvas.h>

#include <algorithm>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sl::tui {

namespace {

// ---------------------------------------------------------------------------
// Minimal UTF-8 decoding/encoding helpers. The keyboard layer already delivers
// decoded codepoints (keymap::codepoint()/utf8()); these helpers make the field
// self-contained for programmatic text and keep the cursor on codepoint
// boundaries instead of raw bytes.
// ---------------------------------------------------------------------------

struct utf8_symbol {
    char32_t codepoint{0};
    int length{0}; ///< Consumed bytes; always >= 1 while bytes remain.
};

utf8_symbol decode_utf8(std::string_view text, std::size_t pos) noexcept {
    if (pos >= text.size()) {
        return {0, 0};
    }

    const auto* bytes = reinterpret_cast<const unsigned char*>(text.data());
    const std::size_t available = text.size() - pos;
    const unsigned char first = bytes[pos];

    if (first < 0x80) {
        return {static_cast<char32_t>(first), 1};
    }

    int length = 0;
    char32_t codepoint = 0;
    char32_t minimum = 0;

    if ((first & 0xE0) == 0xC0) {
        length = 2;
        codepoint = first & 0x1F;
        minimum = 0x80;
    } else if ((first & 0xF0) == 0xE0) {
        length = 3;
        codepoint = first & 0x0F;
        minimum = 0x800;
    } else if ((first & 0xF8) == 0xF0) {
        length = 4;
        codepoint = first & 0x07;
        minimum = 0x10000;
    } else {
        // Isolated continuation byte or invalid lead (0xC0/0xC1, 0xF5..0xFF).
        return {0xFFFD, 1};
    }

    if (available < static_cast<std::size_t>(length)) {
        // Truncated sequence: consume the lead byte as a replacement so a walk
        // over the buffer always makes progress.
        return {0xFFFD, 1};
    }

    for (int i = 1; i < length; ++i) {
        const unsigned char next = bytes[pos + static_cast<std::size_t>(i)];
        if ((next & 0xC0) != 0x80) {
            return {0xFFFD, 1};
        }
        codepoint = (codepoint << 6) | static_cast<char32_t>(next & 0x3F);
    }

    if (codepoint < minimum || codepoint > 0x10FFFF
        || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return {0xFFFD, length};
    }
    return {codepoint, length};
}

std::string encode_utf8(char32_t codepoint) {
    if (codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        codepoint = 0xFFFD;
    }
    std::string out;
    if (codepoint <= 0x7F) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return out;
}

int count_codepoints(std::string_view text) {
    int count = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto symbol = decode_utf8(text, pos);
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
        ++count;
    }
    return count;
}

/// Byte offset of the boundary before codepoint @p codepoint_index
/// (0 == start, count == end).
std::size_t byte_offset_for_codepoint(std::string_view text, int codepoint_index) {
    std::size_t pos = 0;
    int index = 0;
    while (pos < text.size() && index < codepoint_index) {
        const auto symbol = decode_utf8(text, pos);
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
        ++index;
    }
    return pos;
}

char32_t codepoint_at(std::string_view text, int codepoint_index) {
    const std::size_t offset = byte_offset_for_codepoint(text, codepoint_index);
    if (offset >= text.size()) {
        return 0;
    }
    return decode_utf8(text, offset).codepoint;
}

bool is_printable_codepoint(char32_t cp) {
    return cp >= 0x20 && cp != 0x7F && !(cp >= 0x80 && cp <= 0x9F);
}

/// Tabs/newlines are whitespace in a single-line field: collapse them to a
/// space; every other control character is dropped.
char32_t sanitize_codepoint(char32_t cp) {
    if (cp == '\t' || cp == '\n' || cp == '\r') {
        return U' ';
    }
    return is_printable_codepoint(cp) ? cp : 0;
}

bool is_word_codepoint(char32_t cp) {
    if (cp < 0x80) {
        return (cp >= 'a' && cp <= 'z')
            || (cp >= 'A' && cp <= 'Z')
            || (cp >= '0' && cp <= '9')
            || cp == '_';
    }
    // Non-ASCII letters/ideographs are treated as word characters.
    return cp >= 0xA0;
}

/// Conservative East-Asian-Wide / fullwidth / emoji classification. The
/// engine renders a width-2 glyph through a head cell + a `Skip` ghost.
bool is_wide_codepoint(char32_t cp) {
    if (cp >= 0x1100 && cp <= 0x115F) return true;   // Hangul Jamo
    if (cp == 0x2329 || cp == 0x232A) return true;   // angle brackets
    if (cp >= 0x2E80 && cp <= 0x303E) return true;   // CJK radicals / symbols
    if (cp >= 0x3041 && cp <= 0x33FF) return true;   // Hiragana .. CJK compat
    if (cp >= 0x3400 && cp <= 0x4DBF) return true;   // CJK Ext A
    if (cp >= 0x4E00 && cp <= 0xA4CF) return true;   // CJK Unified .. Yi
    if (cp >= 0xAC00 && cp <= 0xD7A3) return true;   // Hangul syllables
    if (cp >= 0xF900 && cp <= 0xFAFF) return true;   // CJK compat ideographs
    if (cp >= 0xFE10 && cp <= 0xFE19) return true;   // vertical forms
    if (cp >= 0xFE30 && cp <= 0xFE6F) return true;   // CJK compat forms
    if (cp >= 0xFF01 && cp <= 0xFF60) return true;   // fullwidth ASCII
    if (cp >= 0xFFE0 && cp <= 0xFFE6) return true;   // fullwidth signs
    if (cp >= 0x1F300 && cp <= 0x1FAFF) return true; // emoji / symbols
    if (cp >= 0x20000 && cp <= 0x3FFFD) return true; // CJK Ext B+
    return false;
}

/// Display width in terminal columns (combining marks are treated as narrow
/// because the cell model cannot attach them to a previous glyph).
int codepoint_width(char32_t cp) {
    return is_wide_codepoint(cp) ? 2 : 1;
}

/// One codepoint laid out on the display column ruler.
struct span {
    int cp;    ///< Codepoint index in the source string.
    int col;   ///< Start display column (relative to text start).
    int width; ///< Occupied columns (1 or 2).
};

std::vector<span> build_spans(std::string_view text, bool password) {
    std::vector<span> spans;
    int column = 0;
    int cp_index = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto symbol = decode_utf8(text, pos);
        const int width = password ? 1 : codepoint_width(symbol.codepoint);
        spans.push_back({cp_index, column, width});
        column += width;
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
        ++cp_index;
    }
    return spans;
}

int display_width(std::string_view text, bool password) {
    int width = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto symbol = decode_utf8(text, pos);
        width += password ? 1 : codepoint_width(symbol.codepoint);
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
    }
    return width;
}

/// Display column of the boundary before codepoint @p target_cp.
int column_of_codepoint(std::string_view text, int target_cp, bool password) {
    int column = 0;
    int cp_index = 0;
    std::size_t pos = 0;
    while (pos < text.size() && cp_index < target_cp) {
        const auto symbol = decode_utf8(text, pos);
        column += password ? 1 : codepoint_width(symbol.codepoint);
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
        ++cp_index;
    }
    return column;
}

/// Bridges arbitrary Unicode codepoints to the existing `Img` glyph channel
/// of `tcell`. A `tcell` stores an 8-bit glyph index, so the global
/// `glyph::table` (125 built-in entries) is extended lazily: each new
/// codepoint gets stable UTF-8 storage owned here and one appended `glyph`
/// whose width follows `codepoint_width()`. Registration runs on the main
/// thread during `paint()` (inside `desktop::compose()`), before renderer
/// workers read the table; workers are joined at the end of each render.
class dynamic_glyph_registry {
public:
    static dynamic_glyph_registry& instance() {
        static dynamic_glyph_registry registry;
        return registry;
    }

    /// Returns the `glyph::table` index for @p codepoint, or -1 when the
    /// catalog is full (cell index is 8-bit) or the codepoint is ASCII.
    int index_for(char32_t codepoint) {
        if (codepoint < 0x80) {
            return -1;
        }

        const auto found = m_index.find(codepoint);
        if (found != m_index.end()) {
            return found->second;
        }

        if (glyph::table.size() >= 256) {
            return -1;
        }

        // Heap-owned, never-moved UTF-8 payload: glyph::value is a raw
        // `const char*` and must stay valid for the process lifetime.
        m_storage.push_back(std::make_unique<std::string>(encode_utf8(codepoint)));
        const char* utf8 = m_storage.back()->c_str();

        glyph entry;
        entry.name = "dyn_unicode";
        entry.desc = "dynamic input_field unicode glyph";
        entry.value = utf8;
        entry.width = static_cast<Integers::i8>(codepoint_width(codepoint));

        const int index = static_cast<int>(glyph::table.size());
        glyph::table.push_back(entry);
        m_index.emplace(codepoint, index);
        return index;
    }

private:
    dynamic_glyph_registry() = default;

    std::unordered_map<char32_t, int> m_index{};
    std::vector<std::unique_ptr<std::string>> m_storage{};
};

enum class symbol_kind {
    ascii_char,
    accent,
    glyph
};

struct symbol {
    symbol_kind kind{symbol_kind::ascii_char};
    char ch{' '};
    int index{-1}; ///< accent_fr or glyph::table index.
};

/// Resolves one codepoint to what the painter must emit.
symbol resolve_symbol(char32_t codepoint, bool password, char mask, char replacement) {
    symbol out;

    if (password) {
        out.kind = symbol_kind::ascii_char;
        out.ch = mask;
        return out;
    }

    if (codepoint >= 0x20 && codepoint <= 0x7E) {
        out.kind = symbol_kind::ascii_char;
        out.ch = static_cast<char>(codepoint);
        return out;
    }

    if (const auto accent = accent_fr::index_of(codepoint)) {
        out.kind = symbol_kind::accent;
        out.index = static_cast<int>(*accent);
        return out;
    }

    if (const int glyph_index = dynamic_glyph_registry::instance().index_for(codepoint);
        glyph_index >= 0) {
        out.kind = symbol_kind::glyph;
        out.index = glyph_index;
        return out;
    }

    out.kind = symbol_kind::ascii_char;
    out.ch = replacement;
    return out;
}

} // namespace

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

input_field::input_field() : widget() {
    init_input_field();
}

input_field::input_field(std::string id) : widget(std::move(id)) {
    init_input_field();
}

input_field::input_field(object* parent, std::string id)
    : widget(parent, std::move(id)) {
    init_input_field();
}

void input_field::init_input_field() {
    m_focusable = true;
    m_flags + bits::Class::Edit;

    // Recessed dark field on the default black desktop/window background.
    m_colors = color::pair{color::White, color::Grey23};
    // Reverse-video block cursor: dark glyph on a bright block.
    m_cursor_colors = color::pair{m_colors.Bg, m_colors.Fg};
    m_placeholder_colors = color::pair{color::Grey, m_colors.Bg};
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------

std::string input_field::text() const {
    return m_text;
}

void input_field::refresh_length() {
    m_length = count_codepoints(m_text);
}

void input_field::set_text(std::string_view utf8) {
    m_text.clear();
    m_text.reserve(utf8.size());

    std::size_t pos = 0;
    while (pos < utf8.size()) {
        const auto symbol = decode_utf8(utf8, pos);
        const char32_t kept = sanitize_codepoint(symbol.codepoint);
        if (kept != 0) {
            m_text += encode_utf8(kept);
        }
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);
    }

    refresh_length();

    // Respect an already configured length cap so the invariant holds even
    // for a programmatic full replacement.
    if (m_max_length >= 0 && m_length > m_max_length) {
        m_text.resize(byte_offset_for_codepoint(m_text, m_max_length));
        refresh_length();
    }

    m_cursor = m_length;
    m_scroll_col = 0;
    normalize_view();
    invalidate();
}

void input_field::clear() {
    set_text(std::string_view{});
}

bool input_field::empty() const noexcept {
    return m_text.empty();
}

int input_field::length() const noexcept {
    return m_length;
}

// ---------------------------------------------------------------------------
// Placeholder
// ---------------------------------------------------------------------------

void input_field::set_placeholder(std::string utf8) {
    m_placeholder = std::move(utf8);
    invalidate();
}

const std::string& input_field::placeholder() const noexcept {
    return m_placeholder;
}

// ---------------------------------------------------------------------------
// Cursor / navigation
// ---------------------------------------------------------------------------

int input_field::cursor() const noexcept {
    return m_cursor;
}

void input_field::clamp_cursor() {
    m_cursor = std::clamp(m_cursor, 0, m_length);
}

int input_field::text_display_width() const {
    return display_width(m_text, m_password);
}

int input_field::caret_display_column() const {
    return column_of_codepoint(m_text, m_cursor, m_password);
}

int input_field::caret_block_width() const {
    if (m_cursor >= m_length) {
        return 1; // trailing insertion caret (blank cell)
    }
    const char32_t cp = codepoint_at(m_text, m_cursor);
    return m_password ? 1 : codepoint_width(cp);
}

void input_field::ensure_cursor_visible(int columns) {
    clamp_cursor();
    if (columns <= 0) {
        m_scroll_col = std::max(0, m_scroll_col);
        return;
    }

    const int caret = caret_display_column();
    const int block_width = caret_block_width();

    if (caret < m_scroll_col) {
        m_scroll_col = caret;
    } else if (caret + block_width > m_scroll_col + columns) {
        m_scroll_col = caret + block_width - columns;
    }

    // Keep the trailing caret cell reachable and never leave a negative offset.
    const int total_width = text_display_width();
    const int maximum_scroll = std::max(0, total_width + 1 - columns);
    m_scroll_col = std::clamp(m_scroll_col, 0, maximum_scroll);
}

void input_field::normalize_view() {
    refresh_length();
    clamp_cursor();
    ensure_cursor_visible(compute_layout().columns);
}

void input_field::set_cursor(int codepoint_index) {
    refresh_length();
    m_cursor = codepoint_index;
    normalize_view();
    invalidate();
}

void input_field::cursor_home() {
    m_cursor = 0;
    normalize_view();
    invalidate();
}

void input_field::cursor_end() {
    m_cursor = m_length;
    normalize_view();
    invalidate();
}

void input_field::move_cursor_left(bool word) {
    refresh_length();
    clamp_cursor();
    if (m_cursor <= 0) {
        return;
    }

    if (!word) {
        --m_cursor;
    } else {
        while (m_cursor > 0 && !is_word_codepoint(codepoint_at(m_text, m_cursor - 1))) {
            --m_cursor;
        }
        while (m_cursor > 0 && is_word_codepoint(codepoint_at(m_text, m_cursor - 1))) {
            --m_cursor;
        }
    }

    normalize_view();
    invalidate();
}

void input_field::move_cursor_right(bool word) {
    refresh_length();
    clamp_cursor();
    if (m_cursor >= m_length) {
        return;
    }

    if (!word) {
        ++m_cursor;
    } else {
        while (m_cursor < m_length && is_word_codepoint(codepoint_at(m_text, m_cursor))) {
            ++m_cursor;
        }
        while (m_cursor < m_length && !is_word_codepoint(codepoint_at(m_text, m_cursor))) {
            ++m_cursor;
        }
    }

    normalize_view();
    invalidate();
}

// ---------------------------------------------------------------------------
// Editing
// ---------------------------------------------------------------------------

bool input_field::insert_codepoint(char32_t codepoint) {
    return insert_text(encode_utf8(codepoint));
}

bool input_field::insert_text(std::string_view utf8) {
    if (m_read_only) {
        return false;
    }

    refresh_length();
    clamp_cursor();

    const std::size_t insertion_byte = byte_offset_for_codepoint(m_text, m_cursor);

    std::string chunk;
    chunk.reserve(utf8.size());
    int added = 0;

    std::size_t pos = 0;
    while (pos < utf8.size()) {
        const auto symbol = decode_utf8(utf8, pos);
        const char32_t kept = sanitize_codepoint(symbol.codepoint);
        pos += static_cast<std::size_t>(symbol.length > 0 ? symbol.length : 1);

        if (kept == 0) {
            continue;
        }
        if (m_max_length >= 0 && m_length + added >= m_max_length) {
            break;
        }

        chunk += encode_utf8(kept);
        ++added;
    }

    if (added == 0) {
        return false;
    }

    m_text.insert(insertion_byte, chunk.data(), chunk.size());
    m_cursor += added;
    after_user_edit();
    return true;
}

bool input_field::delete_backward() {
    if (m_read_only) {
        return false;
    }
    refresh_length();
    clamp_cursor();
    if (m_cursor <= 0) {
        return false;
    }

    const std::size_t start = byte_offset_for_codepoint(m_text, m_cursor - 1);
    const std::size_t end = byte_offset_for_codepoint(m_text, m_cursor);
    m_text.erase(start, end - start);
    --m_cursor;

    after_user_edit();
    return true;
}

bool input_field::delete_forward() {
    if (m_read_only) {
        return false;
    }
    refresh_length();
    clamp_cursor();
    if (m_cursor >= m_length) {
        return false;
    }

    const std::size_t start = byte_offset_for_codepoint(m_text, m_cursor);
    const std::size_t end = byte_offset_for_codepoint(m_text, m_cursor + 1);
    m_text.erase(start, end - start);

    after_user_edit();
    return true;
}

void input_field::after_user_edit() {
    refresh_length();
    clamp_cursor();
    ensure_cursor_visible(compute_layout().columns);
    invalidate();
    emit_change();
}

// ---------------------------------------------------------------------------
// Constraints / modes
// ---------------------------------------------------------------------------

void input_field::set_max_length(int codepoints) {
    m_max_length = codepoints;
    refresh_length();

    if (m_max_length >= 0 && m_length > m_max_length) {
        const std::size_t keep_bytes =
            byte_offset_for_codepoint(m_text, m_max_length);
        m_text.resize(keep_bytes);
        m_length = m_max_length;
    }

    clamp_cursor();
    normalize_view();
    invalidate();
}

int input_field::max_length() const noexcept {
    return m_max_length;
}

void input_field::set_password(bool enabled, char mask) {
    m_password = enabled;
    m_mask = mask;
    // Password mode collapses every glyph to one column: recompute scroll.
    m_scroll_col = 0;
    normalize_view();
    invalidate();
}

bool input_field::is_password() const noexcept {
    return m_password;
}

char input_field::password_mask() const noexcept {
    return m_mask;
}

void input_field::set_read_only(bool read_only) noexcept {
    m_read_only = read_only;
}

bool input_field::is_read_only() const noexcept {
    return m_read_only;
}

void input_field::set_replacement_char(char ch) noexcept {
    m_replacement = ch;
    invalidate();
}

char input_field::replacement_char() const noexcept {
    return m_replacement;
}

// ---------------------------------------------------------------------------
// Colors / callbacks
// ---------------------------------------------------------------------------

void input_field::set_cursor_colors(color::pair colors) {
    m_cursor_colors = colors;
    invalidate();
}

color::pair input_field::cursor_colors() const noexcept {
    return m_cursor_colors;
}

void input_field::set_placeholder_colors(color::pair colors) {
    m_placeholder_colors = colors;
    invalidate();
}

color::pair input_field::placeholder_colors() const noexcept {
    return m_placeholder_colors;
}

void input_field::set_on_change(callback cb) {
    m_on_change = std::move(cb);
}

void input_field::set_on_submit(callback cb) {
    m_on_submit = std::move(cb);
}

void input_field::set_on_cancel(callback cb) {
    m_on_cancel = std::move(cb);
}

void input_field::emit_change() {
    if (m_on_change) {
        m_on_change(*this);
    }
}

void input_field::emit_submit() {
    if (m_on_submit) {
        m_on_submit(*this);
    }
}

void input_field::emit_cancel() {
    if (m_on_cancel) {
        m_on_cancel(*this);
    }
}

// ---------------------------------------------------------------------------
// Layout / painting
// ---------------------------------------------------------------------------

input_field::line_layout input_field::compute_layout() const {
    line_layout layout{};
    const int width = m_geometry.width;
    const int height = m_geometry.height;
    if (width <= 0 || height <= 0) {
        return layout;
    }

    // One cell of horizontal breathing room on each side when the field is
    // wide enough; tiny fields use every column.
    int padding_x = 1;
    int columns = width - 2 * padding_x;
    if (columns < 1) {
        padding_x = 0;
        columns = width;
    }

    layout.text_x = padding_x;
    layout.text_y = std::clamp((height - 1) / 2, 0, height - 1);
    layout.columns = std::max(0, columns);
    return layout;
}

char input_field::cell_char(char32_t codepoint) const {
    if (codepoint >= 0x20 && codepoint <= 0x7E) {
        return static_cast<char>(codepoint);
    }
    return m_replacement;
}

void input_field::paint(canvas& target, const rect& area, const rect& clip) {
    if (!clip || !area) {
        return;
    }

    auto [painter_code, painter] = target.new_painter(clip);
    (void)painter_code;

    // Fill the whole visible part of the field with its background.
    painter << m_colors;
    painter.clear();

    const line_layout layout = compute_layout();
    if (layout.columns <= 0) {
        target.release_painter(painter);
        return;
    }

    refresh_length();
    clamp_cursor();
    ensure_cursor_visible(layout.columns);

    const bool show_placeholder = m_text.empty() && !m_placeholder.empty();
    const std::string& source = show_placeholder ? m_placeholder : m_text;
    const bool masked = m_password && !show_placeholder;
    const std::vector<span> spans = build_spans(source, masked);

    // Caret column is computed from the real content (0 when empty), which
    // also aligns with the first placeholder span.
    const int caret_column = caret_display_column();
    const point painter_origin = painter.geometry.a;

    bool cursor_painted = false;

    for (const span& sp : spans) {
        const int head_content_x = sp.col - m_scroll_col;

        if (sp.col + sp.width <= m_scroll_col) {
            continue; // fully scrolled to the left
        }
        if (head_content_x < 0 || head_content_x >= layout.columns) {
            continue; // split at the left edge or beyond the right edge
        }

        const char32_t codepoint = codepoint_at(source, sp.cp);
        const symbol sym = resolve_symbol(codepoint, masked, m_mask, m_replacement);

        const bool is_cursor = m_focused && sp.col == caret_column;
        color::pair colors = m_colors;
        if (is_cursor) {
            colors = m_cursor_colors;
            cursor_painted = true;
        } else if (show_placeholder) {
            colors = m_placeholder_colors;
        }

        const int local_x = layout.text_x + head_content_x;
        const int local_y = layout.text_y;
        const int painter_x = area.a.x + local_x - painter_origin.x;
        const int painter_y = area.a.y + local_y - painter_origin.y;

        if (painter_x < 0 || painter_y < 0
            || painter_x >= painter.geometry.width
            || painter_y >= painter.geometry.height) {
            continue;
        }
        if (painter.to(point{painter_x, painter_y}).first != rem::code::Ready) {
            continue;
        }

        painter << colors;
        if (sym.kind == symbol_kind::accent) {
            painter << static_cast<accent_fr::index>(sym.index);
        } else if (sym.kind == symbol_kind::glyph) {
            // Le painter gère la paire tête + Skip des glyphes larges.
            painter << static_cast<grapheme::value>(sym.index);
        } else {
            painter << sym.ch;
        }
    }

    // End-of-text insertion caret (or a caret whose span had no glyph): a
    // reversed blank cell at the caret column.
    if (m_focused && !cursor_painted) {
        const int caret_content_x = caret_column - m_scroll_col;
        if (caret_content_x >= 0 && caret_content_x < layout.columns) {
            const int local_x = layout.text_x + caret_content_x;
            const int local_y = layout.text_y;
            const int painter_x = area.a.x + local_x - painter_origin.x;
            const int painter_y = area.a.y + local_y - painter_origin.y;

            if (painter_x >= 0 && painter_y >= 0
                && painter_x < painter.geometry.width
                && painter_y < painter.geometry.height
                && painter.to(point{painter_x, painter_y}).first == rem::code::Ready) {
                painter << m_cursor_colors;
                painter << ' ';
            }
        }
    }

    target.release_painter(painter);
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

void input_field::on_focus_changed(bool focused) {
    (void)focused;
    normalize_view();
    invalidate();
}

bool input_field::on_event(event& ev) {
    if (!is_enabled()) {
        return false;
    }
    if (ev.is_kbhit()) {
        return handle_key(ev);
    }
    if (ev.is_mouse()) {
        return handle_mouse(ev);
    }
    return false;
}

bool input_field::handle_key(event& ev) {
    const auto [code, key] = ev.get_key_data();
    if (code != rem::code::Ready) {
        return false;
    }

    using key_id = input::keymap::key;

    switch (key.mnemonic) {
    case key_id::CHARACTER: {
        const char32_t codepoint = key.codepoint();
        if (!is_printable_codepoint(codepoint)) {
            return false; // Contrôle non géré : laisser buller.
        }
        if (!m_read_only) {
            (void)insert_codepoint(codepoint);
        }
        // Consommer même si la longueur max est atteinte ou en lecture seule :
        // une touche de texte destinée au champ ne doit pas déclencher un
        // raccourci applicatif par rebond.
        return true;
    }

    case key_id::BACKSPACE:
        if (!m_read_only) {
            (void)delete_backward();
        }
        return true;

    case key_id::DELETE:
        if (!m_read_only) {
            (void)delete_forward();
        }
        return true;

    case key_id::ARROW_LEFT:
        move_cursor_left(false);
        return true;

    case key_id::ARROW_RIGHT:
        move_cursor_right(false);
        return true;

    case key_id::CTRL_ARROW_LEFT:
        move_cursor_left(true);
        return true;

    case key_id::CTRL_ARROW_RIGHT:
        move_cursor_right(true);
        return true;

    case key_id::HOME:
        cursor_home();
        return true;

    case key_id::END:
        cursor_end();
        return true;

    case key_id::ENTER:
        emit_submit();
        return true;

    case key_id::ESCAPE:
        if (m_on_cancel) {
            emit_cancel();
            return true;
        }
        return false;

    // TAB / SHIFT_TAB et toutes les autres touches restent non consommés :
    // le repli de desktop::handle_key assure la navigation de focus.
    default:
        return false;
    }
}

bool input_field::handle_mouse(event& ev) {
    const auto [code, mouse_event] = ev.get_mouse_data();
    if (code != rem::code::Ready) {
        return false;
    }

    // Seul le presse bouton gauche positionne le curseur ; les relâchements et
    // autres boutons sont ignorés (le focus a déjà été fait par desktop).
    if (!mouse_event.Pressed || mouse_event.Button.Left != 1) {
        return false;
    }

    refresh_length();
    const line_layout layout = compute_layout();
    const point origin = absolute_origin();
    const int local_x = mouse_event.Pos.x - origin.x;

    // Colonne d'affichage cliquée, décalée du scroll courant.
    const int click_column =
        (local_x - layout.text_x) + m_scroll_col;

    const std::vector<span> spans = build_spans(m_text, m_password);
    const int total_width = spans.empty()
        ? 0
        : spans.back().col + spans.back().width;

    const int target_column = std::clamp(click_column, 0, total_width);

    // Choisit la frontière de caractère la plus proche : début de chaque
    // codepoint (index cp) ou fin (index cp+1). Sur un glyphe large, cliquer
    // dans sa moitié droite place le curseur après lui.
    int best_cp = 0;
    int best_distance = target_column; // distance à la frontière 0
    for (const span& sp : spans) {
        const int start_distance = target_column >= sp.col
            ? target_column - sp.col
            : sp.col - target_column;
        if (start_distance < best_distance) {
            best_distance = start_distance;
            best_cp = sp.cp;
        }

        const int end_column = sp.col + sp.width;
        const int end_distance = target_column >= end_column
            ? target_column - end_column
            : end_column - target_column;
        if (end_distance < best_distance) {
            best_distance = end_distance;
            best_cp = sp.cp + 1;
        }
    }

    m_cursor = std::clamp(best_cp, 0, m_length);
    ensure_cursor_visible(layout.columns);
    invalidate();
    return true;
}

} // namespace sl::tui
