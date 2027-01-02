////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,... by Serge Lussier
//   serge.lussier@olddnbytes.club / lussier.serge@gmail.com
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
#include <sl/log.h>
#include <sl/border_glyphes_set.h>
#include <sl/tui/tcio/accent_fr.h>

namespace sl::tui
{

struct tcell {
    using string = std::vector<tcell>;  ///< alias, chaine de characteres 'tcell'
    using iterator = tcell::string::iterator;
    using const_iterator = tcell::string::const_iterator;
    using shared   = std::shared_ptr<tcell::string>;

    // Octets de la cellule :
    //   bits  0.. 7 : caractère ASCII ou index dans un catalogue de glyphes
    //   bits  8..15 : couleur de premier plan (palette 8 bits)
    //   bits 16..23 : couleur de fond (palette 8 bits)
    //   bits 24..31 : tags source (exclusifs) + attributs de style
    static constexpr u32 CharMask   = 0x000000FF; ///< Octet de caractère / index de glyphe.
    static constexpr u32 FGMask     = 0x0000FF00;
    static constexpr u32 BGMask     = 0x00FF0000;
    static constexpr u32 CMask      = 0x00FFFF00;
    static constexpr u32 ColorsMask = 0x00FFFF00; ///< Masque de d de couleurs. Même chose que CMask.
    static constexpr u32 AttrMask   = 0xFF000000;
    // ============== attributs ==============================================================================
    // Tags de source (un seul tag source doit être actif ; ASCII est le tag canonique par défaut).
    static constexpr u32 Img       = 0x01000000; ///< Index dans le catalogue de graphemes / glyphes.
    static constexpr u32 Braille   = 0x08000000; ///< Index d'un motif braille (0..255).
    static constexpr u32 Accent    = 0x10000000; ///< Index dans le catalogue accent_fr.
    static constexpr u32 Frame     = 0x20000000; ///< Index border_glyphes_set.
    static constexpr u32 ASCII     = 0x80000000; ///< Octet bas = code ASCII standard.
    // Attributs orthogonaux aux tags source.
    static constexpr u32 Underline = 0x02000000; ///< Souligné.
    static constexpr u32 Skip      = 0x04000000; ///< Cellule fantôme (ne pas afficher).
    static constexpr u32 TRGB      = 0x40000000; ///< EXPÉRIMENTAL / non contrôlé : pas de payload RGB dans une cellule 32 bits.
    static constexpr u32 UTFd      = Accent | Frame | Img | Braille; ///< Tags de glyphes indexés (hors ASCII).
    static constexpr u32 TagMask   = UTFd | ASCII;  ///< Tous les tags source ; un seul doit être actif.
    static constexpr u32 UtfMask   = TagMask;       ///< Alias historique.
    static constexpr u32 StyleMask = Underline | Skip | TRGB; ///< Attributs conservés lors d'un changement de source.
    // ============== Bit Shift ===============================================================================
    static constexpr int FGShift = 0x08;
    static constexpr int BGShift = 0x10;
    static constexpr int ATShift = 0x18;

    u32 d{ASCII | 0x00FF0020}; ///< Cellule ASCII par défaut : espace, couleurs par défaut.

    tcell() = default;
    tcell(U32 Ch);
    tcell(const tcell* C);
    tcell(const tcell& C) = default;
    tcell(color::pair Cp);
    ~tcell() = default;
    tcell& set_fg(color::value aFg);
    tcell& set_bg(color::value aBg);
    tcell& set_attributes(U32 Ch);
    tcell& set_colors(const color::pair& Cp);
    tcell& operator=(U32 Ch);               ///< Affectation brute des bits complets.
    tcell& operator=(const tcell& Ch) = default;
    tcell& operator=(const U32* Ch);       ///< Affectation brute des bits complets.
    tcell& operator=(char Ch);
    tcell& operator=(int Ch) { d = static_cast<u32>(Ch); return *this; }; ///< Affectation brute.

    [[nodiscard]] u32               source_tag() const noexcept { return d & TagMask; }
    [[nodiscard]] std::string       utf_str() const;
    [[nodiscard]] color::value      foreground() const;
    [[nodiscard]] color::value      background() const;
    [[nodiscard]] color::pair       colors() const;
    [[nodiscard]] grapheme::value   glyph_index() const;
    [[nodiscard]] std::string       render_glyph() const;
    //[[nodiscard]] accent_fr::value AccentFRIndex() const;
    //[[nodiscard]] std::string     AccentStr() const;
    [[nodiscard]] border_glyphes_set::index      box_index() const;
    [[nodiscard]] int               braille_index() const;
    [[nodiscard]] char              ascii() const;
    [[nodiscard]] std::string       braille_wchar() const;

    //U32&              operator*() { return d; }
    std::string       operator-() const;
    [[nodiscard]] U16 Attributes() const;
    tcell&             operator <<(grapheme::value gl);
    tcell&             operator <<(accent_fr::index ac);
    tcell&             operator << (border_glyphes_set::index fr);
    tcell&             operator <<(color::pair cp);
    tcell&             operator <<(const tcell& ch)
    {
        d = ch.d;
        return *this;
    }

    [[nodiscard]] bool                      is_tag() const;
    [[nodiscard]] bool                      is_fr_ca() const;
    [[nodiscard]] bool                      is_braille() const;
    [[nodiscard]] bool                      is_box_char() const;
    [[nodiscard]] bool                      is_rgb() const;
    [[nodiscard]] bool                      is_ascii() const;
    [[nodiscard]] bool                      is_wchar() const;
    [[nodiscard]] bool                      is_skip() const;
    tcell&                     operator <<(char ch);
    [[nodiscard]] std::string render_colors() const;
    explicit                  operator std::string() const;
    std::string               operator *() const;
    [[nodiscard]] std::string details() const;

    struct bloc {
        bloc(int ww,int hh):w(ww),h(hh) { data.resize(ww*hh); }
        tcell::string data{};

        int            w{};
        int            h{};
    };


};


} // namespace sl::tui

/*
 Qwen3.6 27B - Oops arrete context-length a %100 ...  Voici son thinking avant son arret :

Here's a thinking process:

Understand User's Goal: The user wants to implement a 2D virtual pixel canvas using Braille characters, leveraging their existing tcell structure which already has:
A Braille flag bit in the upper byte (0x08000000)
The lower byte (0x000000FF) to store an index (0-255) corresponding to Braille Unicode patterns (U+2800 to U+28FF)
Each tcell represents one terminal cell
They want to map a 2D pixel grid to these Braille cells
Analyze Braille Unicode Characteristics:
Braille patterns in Unicode range from U+2800 to U+28FF (256 characters)
Each Braille character represents a 2x4 grid of dots (2 columns, 4 rows)
This means one terminal cell (one tcell) can represent 8 pixels (2 wide × 4 high)
To create a 2D pixel canvas, we need to map pixel coordinates (x, y) to:
Terminal cell coordinates (col, row)
Dot position within that Braille character
Mathematical Mapping:
Pixel grid: (px, py) where px is horizontal, py is vertical

Terminal cell grid: (cx, cy)

Relationship:

cx = px / 2 (integer division)
cy = py / 4
Dot column within cell: dx = px % 2 (0 or 1)
Dot row within cell: dy = py % 4 (0, 1, 2, or 3)
Braille dot numbering (standard):

1 4
2 5
3 6
  7 8 (sometimes, but Unicode Braille only uses 1-6 for standard patterns, plus 7-8 for extended)
Actually, Unicode Braille patterns U+2800-U+28FF map to an 8-dot Braille system, but the standard 6-dot is most common. The bit mapping for Unicode Braille is:

Bit 0: Dot 1 (top-left)
Bit 1: Dot 2 (mid-left)
Bit 2: Dot 3 (bottom-left)
Bit 3: Dot 4 (top-right)
Bit 4: Dot 5 (mid-right)
Bit 5: Dot 6 (bottom-right)
Bit 6: Dot 7 (bottom-center)
Bit 7: Dot 8 (bottom-center right) Wait, let's verify the exact Unicode Braille bit mapping: According to Unicode standard, Braille patterns are encoded as:
Bit 0: Dot 1
Bit 1: Dot 2
Bit 2: Dot 3
Bit 3: Dot 4
Bit 4: Dot 5
Bit 5: Dot 6
Bit 6: Dot 7
Bit 7: Dot 8 The layout is:
1 4
2 5
3 6
  7 8
So for a 2x4 grid, we can map:

(dx=0, dy=0) -> Dot 1 -> Bit 0
(dx=0, dy=1) -> Dot 2 -> Bit 1
(dx=0, dy=2) -> Dot 3 -> Bit 2
(dx=1, dy=0) -> Dot 4 -> Bit 3
(dx=1, dy=1) -> Dot 5 -> Bit 4
(dx=1, dy=2) -> Dot 6 -> Bit 5
(dx=0, dy=3) -> Dot 7 -> Bit 6 (or maybe we just ignore dy=3 for 6-dot, but Unicode supports 8-dot)
(dx=1, dy=3) -> Dot 8 -> Bit 7 Actually, standard terminal Braille usually only uses 6 dots (2x3). But Unicode goes to 2x4. I'll stick to the standard 2x4 mapping for completeness, but note that terminals might render dots 7&8 differently or not at all. I'll provide a mapping that works with the 2x4 grid.
Let's map (dx, dy) to bit position:

dy\dx | 0    | 1
------+------+------
0     | Bit0 | Bit3
1     | Bit1 | Bit4
2     | Bit2 | Bit5
3     | Bit6 | Bit7
This matches the Unicode Braille encoding exactly.

Design the Canvas Class:
Need a class to manage the 2D pixel grid
Should store a 2D array of tcell objects (or pointers/references)
Methods: set_pixel(x, y, bool on), clear(), render() or direct access to tcell grid
Important: When setting a pixel, we need to:
Calculate which tcell it belongs to
Ensure that tcell has the Braille flag set
Update the lower byte (index) by setting/clearing the appropriate bit
Keep other d (colors, attributes) intact
Let's draft the logic for updating a pixel:

cpp
void set_pixel(int px, int py, bool on) {
    int cx = px / 2;
    int cy = py / 4;
    int dx = px % 2;
    int dy = py % 4;

    // Map (dx, dy) to bit position
    int bit_pos = (dy * 2) + dx; // Wait, this gives 0,1,2,3,4,5,6,7 but not in Unicode order
    // Let's use a lookup table or formula:
    // dy=0: dx=0->0, dx=1->3
    // dy=1: dx=0->1, dx=1->4
    // dy=2: dx=0->2, dx=1->5
    // dy=3: dx=0->6, dx=1->7
    // Formula: bit = (dy << 1) | dx; -> gives 0,1,2,3,4,5,6,7 but not matching Unicode
    // Actually, Unicode order is: 1,2,3,4,5,6,7,8 which corresponds to d 0-7
    // Layout:
    // (0,0)->0, (1,0)->3
    // (0,1)->1, (1,1)->4
    // (0,2)->2, (1,2)->5
    // (0,3)->6, (1,3)->7
    // So bit = (dx << 2) | dy; -> Let's test:
    // dx=0, dy=0 -> 0
    // dx=1, dy=0 -> 4 (wrong, should be 3)
    // Let's just use a small 2D array or switch/case, or formula:
    // bit = (dy * 2) + dx; gives 0,1,2,3,4,5,6,7 but layout is different
    // Actually, the standard mapping is:
    // bit = (dy << 1) | dx; -> 0,1,2,3,4,5,6,7
    // But Unicode expects:
    // 0 3
    // 1 4
    // 2 5
    // 6 7
    // So bit = (dy * 2) + dx is actually correct if we consider the visual layout matches the bit order? Wait.
    // Let's check Unicode Braille pattern encoding:
    // U+2800 + pattern_value
    // pattern_value d: b0=dot1, b1=dot2, b2=dot3, b3=dot4, b4=dot5, b5=dot6, b6=dot7, b7=dot8
    // Visual layout:
    // dot1 dot4
    // dot2 dot5
    // dot3 dot6
    // dot7 dot8
    // So:
    // (0,0) -> dot1 -> bit0
    // (1,0) -> dot4 -> bit3
    // (0,1) -> dot2 -> bit1
    // (1,1) -> dot5 -> bit4
    // (0,2) -> dot3 -> bit2
    // (1,2) -> dot6 -> bit5
    // (0,3) -> dot7 -> bit6
    // (1,3) -> dot8 -> bit7
    // Formula: bit = (dy * 2) + dx; -> Let's test:
    // dy=0, dx=0 -> 0 ✓
    // dy=0, dx=1 -> 1 ✗ (should be 3)
    // So formula doesn't work directly. I'll use a lookup table or explicit mapping.
    // Actually, bit = (dx << 2) | dy; -> dy=0,dx=0->0; dy=0,dx=1->4 (no)
    // Let's just hardcode a 2x4 array:
    // const int bit_map[4][2] = {{0,3}, {1,4}, {2,5}, {6,7}};
    // int bit = bit_map[dy][dx];
}
Wait, the user's tcell stores the Braille index in the lower byte. So if I set bit k, the index becomes index | (1 << k). The tcell's lower byte holds this index. So:

cpp
uint8_t& idx = tcell_grid[cy][cx].d & 0xFF; // Actually d is u32, so need to modify carefully
// Better: tcell_grid[cy][cx].d = (tcell_grid[cy][cx].d & ~0xFF) | (idx | (1 << bit));
But we also need to ensure the Braille flag is set: tcell_grid[cy][cx].d |= tcell::Braille;

Actually, the user's tcell has methods like operator<<(char ch) and set_attributes. We can just manipulate d directly or add a helper method to tcell for Braille pixel toggling. But since they want to implement it in this context, I'll provide a BrailleCanvas class that wraps a 2D array of tcell.

Structure the Solution:
Explain the mathematical mapping (pixel -> cell -> dot bit)
Provide the bit mapping table for Unicode Braille
Show how to integrate with existing tcell structure
Provide a complete BrailleCanvas class implementation
Explain how to use it (set pixels, clear, render/access)
Address potential terminal rendering quirks (terminals often only support 6-dot Braille, dots 7&8 might be ignored or rendered differently; mention this)
Show how to preserve colors/attributes while updating pixels
Provide example usage
Let's draft the code mentally:

cpp
class BrailleCanvas {
    int width_px, height_px;
    int width_cells, height_cells;
    std::vector<std::vector<tcell>> grid;

    // Bit mapping for Unicode Braille (2x4 grid)
    static constexpr int DOT_BIT[4][2] = {
        {0, 3}, // row 0: left->bit0, right->bit3
        {1, 4}, // row 1: left->bit1, right->bit4
        {2, 5}, // row 2: left->bit2, right->bit5
        {6, 7}  // row 3: left->bit6, right->bit7
    };

public:
    BrailleCanvas(int w_px, int h_px)
        : width_px(w_px), height_px(h_px),
          width_cells((w_px + 1) / 2), height_cells((h_px + 1) / 4) {
        grid.resize(height_cells, std::vector<tcell>(width_cells));
        // Initialize all cells as Braille with index 0
        for(auto& row : grid)
            for(auto& cell : row)
                cell.d = tcell::Braille; // index 0 = U+2800 (empty)
    }

    void set_pixel(int x, int y, bool on) {
        if(x < 0 || x >= width_px || y < 0 || y >= height_px) return;
        int cx = x / 2;
        int cy = y / 4;
        int dx = x % 2;
        int dy = y % 4;

        tcell& cell = grid[cy][cx];
        // Ensure Braille flag is set (should already be, but safe)
        cell.d |= tcell::Braille;

        // Get current index (lower byte)
        uint8_t idx = static_cast<uint8_t>(cell.d & 0xFF);
        int bit = DOT_BIT[dy][dx];

        if(on) idx |= (1 << bit);
        else  idx &= ~(1 << bit);

        // Update lower byte, preserve upper 24 d (colors, attrs)
        cell.d = (cell.d & ~0xFF) | idx;
    }

    // Optional: set color for a pixel (propagates to its cell)
    void set_pixel_color(int x, int y, color::pair cp) {
        int cx = x / 2;
        int cy = y / 4;
        grid[cy][cx].set_colors(cp);
    }

    // Accessors
    const tcell& get_cell(int cx, int cy) const { return grid[cy][cx]; }
    int cell_width() const { return width_cells; }
    int cell_height() const { return height_cells; }
};
Refine & Check against User's Code:
User's tcell uses u32 d, U8, U32 (from ansi/lib.h)
User has Braille constant: 0x08000000
User's utf_str() and operator*() already handle Braille case by calling braille_wchar() which does std::format("\\u28{:02X}", d & 0xFF)
This matches perfectly: the lower byte is the index added to 0x2800
I should make sure the code integrates cleanly with their namespace sl::tui
I'll add a method to tcell itself for toggling Braille dots, or keep it in a separate canvas class. A canvas class is better for 2D management.
I'll also point out that terminal Braille rendering often uses a 2x3 grid (dots 1-6), and dots 7-8 might be ignored or cause weird rendering. I'll suggest sticking to 2x3 if needed, but keep 2x4 for completeness.
I'll also show how to draw shapes (lines, rectangles) as examples.
I'll make sure to use their types (u32, U8, etc.) or standard equivalents with notes.
Let's structure the response:

Explain the Braille-to-pixel mapping mathematically
Provide the BrailleCanvas class implementation
Show how it interacts with tcell
Explain terminal limitations (2x3 vs 2x4)
Provide usage examples
Suggest minor improvements to tcell if needed (like a direct set_braille_dot method)

----------------------------------------------




*/
