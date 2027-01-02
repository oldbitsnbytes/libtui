#include <sl/tui/tcio/tcell.h>
#include <string>

namespace sl::tui {

namespace {

/// Remplace uniquement le tag source et l'octet d'index/caractère.
/// Les couleurs et les attributs orthogonaux (Underline/Skip/TRGB) sont préservés.
void replace_source(tcell& cell, u32 tag, u32 index) {
    cell.d = (cell.d & ~(tcell::TagMask | tcell::CharMask))
           | (tag & tcell::TagMask)
           | (index & tcell::CharMask);
}

std::string encode_utf8(u32 cp) {
    std::string out;
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return out;
}

} // namespace

tcell::tcell(U32 Ch) : d(ASCII | (Ch & CharMask)) {}

tcell::tcell(const tcell* C) : d(C ? C->d : (ASCII | 0x20)) {}

tcell::tcell(color::pair cc) : d(ASCII | 0x20) {
    set_colors(cc);
}

tcell& tcell::set_fg(color::value fg) {
    d = (d & ~FGMask) | (static_cast<U8>(fg) << FGShift);
    return *this;
}

tcell& tcell::set_bg(color::value bg) {
    d = (d & ~BGMask) | (static_cast<U8>(bg) << BGShift);
    return *this;
}

tcell& tcell::set_attributes(U32 Ch) {
    d = (d & ~AttrMask) | (Ch & AttrMask);
    return *this;
}

tcell& tcell::set_colors(const color::pair& Cp) {
    d = (d & ~ColorsMask)
      | (static_cast<U8>(Cp.Fg) << FGShift)
      | (static_cast<U8>(Cp.Bg) << BGShift);
    return *this;
}

tcell& tcell::operator=(U32 Ch) {
    d = Ch;
    return *this;
}

tcell& tcell::operator=(const U32* Ch) {
    if (Ch) {
        d = *Ch;
    }
    return *this;
}

tcell& tcell::operator=(char Ch) {
    replace_source(*this, ASCII, static_cast<unsigned char>(Ch));
    return *this;
}

std::string tcell::utf_str() const {
    switch (source_tag()) {
    case Img:
        return render_glyph();
    case Frame: {
        // Accès sûr au catalogue de cadres : un index invalide ou une entrée
        // absente (pointeur nul après construction d'un frame_weight non mappé)
        // ne doit jamais lever dans le renderer (workers) ni construire une
        // std::string depuis nullptr.
        const u32 index = d & CharMask;
        if (index > static_cast<u32>(border_glyphes_set::DownTowardsUp)) {
            return {};
        }
        static const border_glyphes_set frames{};
        const char* glyph = *frames.seg_data[index];
        return glyph ? std::string(glyph) : std::string{};
    }
    case Braille:
        return braille_wchar();
    case Accent: {
        // Catalogue français dédié (accent_fr) : l'octet bas indexe une entrée
        // UTF-8. Un index invalide rend une chaîne vide (le renderer la
        // remplace par une espace pour conserver l'alignement).
        const u32 index = d & CharMask;
        return std::string(accent_fr::utf8(static_cast<accent_fr::index_t>(index)));
    }
    case ASCII:
    default:
        return std::string(1, ascii());
    }
}

color::value tcell::foreground() const {
    return static_cast<color::value>((d & FGMask) >> FGShift);
}

color::value tcell::background() const {
    return static_cast<color::value>((d & BGMask) >> BGShift);
}

color::pair tcell::colors() const {
    return {foreground(), background()};
}

grapheme::value tcell::glyph_index() const {
    return static_cast<grapheme::value>(d & CharMask);
}

std::string tcell::render_glyph() const {
    const auto index = static_cast<std::size_t>(glyph_index());
    if (index >= glyph::table.size()) {
        return {};
    }
    const auto* value = glyph::table[index].value;
    return value ? std::string(value) : std::string{};
}

border_glyphes_set::index tcell::box_index() const {
    const auto index = d & CharMask;
    if (index > static_cast<u32>(border_glyphes_set::DownTowardsUp)) {
        throw log::exception() [log::error << rem::Oob
                               << " invalid frame index: " << color::Red4];
    }
    return static_cast<border_glyphes_set::index>(index);
}

int tcell::braille_index() const {
    return static_cast<int>(d & CharMask);
}

char tcell::ascii() const {
    return static_cast<char>(d & CharMask);
}

std::string tcell::braille_wchar() const {
    return encode_utf8(0x2800u + (d & CharMask));
}

std::string tcell::operator-() const {
    std::string str;
    str += color::ansi::pair(colors());
    str += utf_str();
    return str;
}

U16 tcell::Attributes() const {
    return static_cast<U16>((d & AttrMask) >> ATShift);
}

tcell& tcell::operator<<(grapheme::value gl) {
    replace_source(*this, Img, gl);
    return *this;
}

tcell& tcell::operator<<(border_glyphes_set::index fr) {
    replace_source(*this, Frame, static_cast<u32>(fr));
    return *this;
}

tcell& tcell::operator<<(accent_fr::index ac) {
    replace_source(*this, Accent, static_cast<u32>(ac));
    return *this;
}

tcell& tcell::operator<<(color::pair cp) {
    d = (d & ~ColorsMask)
      | (static_cast<U8>(cp.Fg) << FGShift)
      | (static_cast<U8>(cp.Bg) << BGShift);
    return *this;
}

bool tcell::is_tag() const {
    return (d & UTFd) != 0;
}

bool tcell::is_fr_ca() const {
    return source_tag() == Accent;
}

bool tcell::is_braille() const {
    return source_tag() == Braille;
}

bool tcell::is_box_char() const {
    return source_tag() == Frame;
}

bool tcell::is_rgb() const {
    return (d & TRGB) != 0;
}

bool tcell::is_ascii() const {
    return source_tag() == ASCII;
}

bool tcell::is_wchar() const {
    return (d & UTFd) != 0;
}

bool tcell::is_skip() const {
    return (d & Skip) != 0;
}

tcell& tcell::operator<<(char ch) {
    return *this = ch;
}

std::string tcell::render_colors() const {
    return color::ansi::pair(colors());
}

tcell::operator std::string() const {
    return utf_str();
}

std::string tcell::operator*() const {
    return utf_str();
}

std::string tcell::details() const {
    sl::string infos;
    infos << color::White << sl::string::Hex(d) << "{";
    sl::string utf_info{};
    switch (source_tag()) {
    case Img:
        utf_info << "grapheme:" << glyph_index();
        break;
    case Frame:
        utf_info << "frame char:" << box_index();
        break;
    case Braille:
        utf_info << "Braille Cell:" << braille_index();
        break;
    case Accent:
        utf_info << "accent index:" << (d & CharMask);
        break;
    case ASCII:
    default:
        utf_info << ascii();
        break;
    }
    infos << "| " << colors().Name() << color::R;
    infos << " char:['" << colors() << *utf_info << color::R << "']";
    if (d & Underline) infos << "|Underline";
    if (d & Skip) infos << "|Skip";
    if (d & Braille) infos << "|Braille";
    infos << "}";
    return *infos;
}

} // namespace sl::tui
