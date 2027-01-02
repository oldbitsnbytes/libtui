////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,2026... by Serge Lussier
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
#include <sl/tui/tcio/tcell.h>
#include <sl/tui/rect.h>
#include <cstddef>
#include <memory>

namespace sl::tui {

struct  canvas {
    tcell::string   buffer{};
    int             width{0};
    int             height{0};
    using shared = std::shared_ptr<canvas>;
    tcell::iterator ptr{};
    tcell::iterator end{};    ///< Véritablement le dernier tcell valide dans le buffer.

    color::pair     colors{color::White,color::Black};

    canvas() = default;
    ~canvas();
    canvas(point _dimensions, color::pair _colors);

    std::string line(int _line);
    [[nodiscard]] std::string line(int _line, int _start_offset, int _end_offset) ;

    /// Braille pseudo-pixel access. One canvas cell holds a 2x4 dot matrix,
    /// so pixel coordinates span [0, width * 2) x [0, height * 4).
    /// get_pixel() returns false for out-of-bounds pixels or cells that are
    /// not Braille cells.
    [[nodiscard]] bool get_pixel(int _x, int _y) const noexcept;
    [[nodiscard]] bool get_pixel(point _pt) const noexcept {
        return get_pixel(_pt.x, _pt.y);
    }

    /// Sets or clears a Braille pseudo-pixel. Returns rem::code::Oob when the
    /// pixel coordinates are outside the canvas. Turning a pixel on converts
    /// the target cell to a Braille cell while preserving its colors/styles.
    rem::code set_pixel(int _x, int _y, bool _on = true) noexcept;
    rem::code set_pixel(point _pt, bool _on = true) noexcept {
        return set_pixel(_pt.x, _pt.y, _on);
    }

    struct painter {
        color::pair colors{};
        rect        geometry{};
        tcell::iterator ptr{};
        tcell::iterator end{};
        canvas*     dc{};
        tcell       cellattr{}; ///< Attributs courants de la cellule ( couleurs et style. )

        painter()=default;
        painter(canvas* _dc, rect _rect, color::pair _colors)
            : colors(_colors), geometry(_rect), dc(_dc) {
            // Le curseur de geometry est LOCAL au rect ; l'origine geometry.a
            // est, elle, absolue dans le canvas.
            geometry.cursor = {0, 0};
            end = dc ? dc->buffer.end() : tcell::iterator{};
            if (dc && geometry.width > 0 && geometry.height > 0
                && geometry.a.x >= 0 && geometry.a.y >= 0
                && geometry.a.x + geometry.width <= dc->width
                && geometry.a.y + geometry.height <= dc->height) {
                ptr = dc->buffer.begin()
                    + static_cast<std::ptrdiff_t>(geometry.a.y) * dc->width
                    + geometry.a.x;
            } else {
                // Rect vide ou hors canvas : le painter reste inoffensif,
                // ptr pointe sur end() et toutes les écritures sont ignorées.
                ptr = end;
            }
        }

#pragma region drawing
        painter& clear();
        painter& home();

        painter& operator << (const tcell& _cell);
        painter& operator << (char _ch);
        painter& operator << (const tcell::string& _str);
        painter& operator << (const char* _str);
        painter& operator << (const std::string& _str);
        painter& operator << (const std::string_view& _str);
        painter& operator << (color::value _color);
        painter& operator << (color::pair _colors);
        painter& operator << (grapheme::value _tag);
        painter& operator << (accent_fr::index _accent);
        painter& operator << (border_glyphes_set::index _frame);
        painter& operator << (point _pt);       ///< Positionnement &agrave; la valeur de _pt ( en local, assign&eacute; au cursor du rectangle ).
        painter& operator << (rect _rect);      ///< Dessiner un cadre (tux:boxes) dont les dimensions sont données par _rect.
#pragma endregion

        std::pair<rem::code, tcell::iterator> operator [](point _pt); ///< 'peek' indépendant du positionnement interne.
        bool operator ++();
        bool operator ++(int);
        bool operator --();
        bool operator --(int);

        std::pair<rem::code, tcell::iterator> to(point pt);

    };

    rem::code init();
    /// Réinitialise le buffer à la taille courante (dimensions négatives ramenées à 0).
    /// @note `resize(int _wh)` redimensionne en carré `_wh x _wh` (compatibilité ASCII) ;
    ///       `resize(int width, int height)` redimensionne explicitement.
    rem::code resize(int _wh);
    rem::code resize(int _width, int _height);
    std::pair<rem::code,painter&> new_painter(rect _dims);
    rem::code   release_painter(painter& _painter);
    tcell::iterator operator [](point _pt);
    std::pair<rem::code,tcell::iterator> to(point _pt);
    std::vector<rect> dirty_areas{};

};
} // namespace sl::tui
