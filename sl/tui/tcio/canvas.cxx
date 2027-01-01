//
// Created by bretzelus on 2026-07-15.
//

#include <sl/tui/tcio/canvas.h>

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace sl::tui {

namespace {

/// Unicode Braille bit index for a dot in a 2x4 cell.
constexpr int kBrailleDotBit[2][4] = {
    {0, 1, 2, 6},
    {3, 4, 5, 7},
};

/// Une cellule est une tête de glyphe large si elle porte un grapheme `Img`
/// valide dont la largeur est supérieure à 1 (hors cellule fantôme `Skip`).
bool is_wide_head(const tcell& _cell) {
    if (_cell.is_skip() || _cell.source_tag() != tcell::Img) {
        return false;
    }
    const auto index = static_cast<std::size_t>(_cell.d & tcell::CharMask);
    return index < glyph::table.size() && glyph::table[index].width > 1;
}

/// Texte affiché par une cellule en conservant systématiquement une colonne
/// terminal : une cellule invalide/vide devient un espace pour ne pas décaler
/// le reste de la ligne.
std::string display_text(const tcell& _cell) {
    std::string text = *_cell;
    if (text.empty()) {
        text = " ";
    }
    return text;
}

std::size_t cell_count_for(int _width, int _height) {
    if (_width <= 0 || _height <= 0) {
        return 0;
    }
    return static_cast<std::size_t>(_width) * static_cast<std::size_t>(_height);
}

// Rendu ANSI d'une plage inclusive [x0, x1] de la ligne y. Accès indexés et
// bornés. Les glyphes larges occupent deux colonnes : la cellule `Skip` qui
// suit une tête large valide n'émet rien, tandis qu'une cellule `Skip`
// orpheline (plage commençant au milieu d'un glyphe large ou donnée
// malformée) émet un espace pour préserver l'alignement des colonnes. Une tête
// large dont la seconde moitié n'est pas dans la plage est également rendue
// par un espace (pas de débordement hors du clip).
std::string render_line_range(const canvas& cv, int y, int x0, int x1) {
    std::string out;
    if (cv.width <= 0 || cv.height <= 0 || y < 0 || y >= cv.height
        || x0 < 0 || x1 < x0 || x1 >= cv.width) {
        return out;
    }

    const auto row = static_cast<std::size_t>(y) * static_cast<std::size_t>(cv.width);
    bool have_color = false;
    color::pair current{};

    const auto apply_colors = [&](color::pair _colors) {
        if (!have_color) {
            out += color::ansi::pair(_colors);
            current = _colors;
            have_color = true;
            return;
        }
        if (_colors == current) {
            return;
        }
        if (current.Fg != _colors.Fg) {
            out += color::ansi::fg(_colors.Fg);
        }
        if (current.Bg != _colors.Bg) {
            out += color::ansi::bg(_colors.Bg);
        }
        current = _colors;
    };

    for (int x = x0; x <= x1; ++x) {
        const tcell& cell = cv.buffer[row + static_cast<std::size_t>(x)];
        if (cell.is_skip()) {
            const bool consumed_by_wide =
                x > x0 && is_wide_head(cv.buffer[row + static_cast<std::size_t>(x - 1)]);
            if (consumed_by_wide) {
                continue;
            }
            apply_colors(cell.colors());
            out += ' ';
            continue;
        }

        if (is_wide_head(cell)) {
            const bool fits = x + 1 <= x1
                && x + 1 < cv.width
                && cv.buffer[row + static_cast<std::size_t>(x + 1)].is_skip();
            apply_colors(cell.colors());
            out += fits ? display_text(cell) : std::string(" ");
            continue;
        }

        apply_colors(cell.colors());
        out += display_text(cell);
    }
    out += "\x1b[0m";
    return out;
}

} // namespace

canvas::~canvas() {
    buffer.clear();
}

canvas::canvas(point _dimensions, color::pair _colors)
    : width(std::max(0, _dimensions.x))
    , height(std::max(0, _dimensions.y))
    , colors(_colors) {
    (void)init();
}

std::string canvas::line(int _line) {
    auto _ = log::enter("canvas::line");
    if (_line < 0 || _line >= height) {
        log::error << rem::this_location() << " - line number " << color::HotPink4 << _line << color::R << " is out of range" << log::eol;
        return "";
    }
    if (width <= 0) {
        return {};
    }
    return render_line_range(*this, _line, 0, width - 1);
}

std::string canvas::line(int _line, int _start_offset, int _end_offset)  {
    auto _ = log::enter("canvas::line range");
    if (_line < 0 || _line >= height) {
        log::error << rem::this_location() << " - line number " << color::HotPink4 << _line << color::R << " is out of range" << log::eol;
        return "";
    }
    if (width <= 0) {
        return {};
    }
    if (_start_offset < 0 || _start_offset >= width) {
        log::error << rem::this_location() << " - start offset " << color::HotPink4 << _start_offset << color::R << " is out of range" << log::eol;
        return "";
    }
    if (_end_offset < 0 || _end_offset >= width) {
        log::error << rem::this_location() << " - end offset " << color::HotPink4 << _end_offset << color::R << " is out of range" << log::eol;
        return "";
    }
    if (_start_offset > _end_offset) {
        log::error << rem::this_location() << " - start offset " << color::HotPink4 << _start_offset << color::R << " is greater than end offset " << color::HotPink4 << _end_offset << color::R << log::eol;
        return "";
    }
    return render_line_range(*this, _line, _start_offset, _end_offset);
}


bool canvas::get_pixel(int _x, int _y) const noexcept {
    if (width <= 0 || height <= 0
        || _x < 0 || _y < 0 || _x >= width * 2 || _y >= height * 4) {
        return false;
    }

    const auto index = static_cast<std::size_t>(_y / 4)
        * static_cast<std::size_t>(width)
        + static_cast<std::size_t>(_x / 2);
    if (index >= buffer.size()) {
        return false;
    }

    const tcell& cell = buffer[index];
    if (cell.source_tag() != tcell::Braille) {
        return false;
    }

    const u32 bit = 1u << kBrailleDotBit[_x % 2][_y % 4];
    return (cell.d & bit) != 0;
}

rem::code canvas::set_pixel(int _x, int _y, bool _on) noexcept {
    if (width <= 0 || height <= 0
        || _x < 0 || _y < 0 || _x >= width * 2 || _y >= height * 4) {
        return rem::code::Oob;
    }

    const auto index = static_cast<std::size_t>(_y / 4)
        * static_cast<std::size_t>(width)
        + static_cast<std::size_t>(_x / 2);
    if (index >= buffer.size()) {
        return rem::code::Oob;
    }

    tcell& cell = buffer[index];
    const u32 bit = 1u << kBrailleDotBit[_x % 2][_y % 4];

    if (_on) {
        // Une cellule Braille affichée ne doit jamais rester fantôme.
        cell.d &= ~tcell::Skip;
        if (cell.source_tag() != tcell::Braille) {
            cell.d = (cell.d & ~(tcell::TagMask | tcell::CharMask))
                | tcell::Braille | bit;
        } else {
            cell.d |= bit;
        }
    } else if (cell.source_tag() == tcell::Braille) {
        cell.d &= ~bit;
    }

    return rem::code::Ok;
}


rem::code canvas::init() {
    if (width < 0) {
        width = 0;
    }
    if (height < 0) {
        height = 0;
    }

    const auto count = cell_count_for(width, height);
    tcell blank{' '};
    blank << colors;
    buffer.assign(count, blank);
    dirty_areas.clear();
    return rem::code::Ok;
}


rem::code canvas::resize(int _wh) {
    if (_wh < 0) {
        return rem::code::Rejected;
    }
    return resize(_wh, _wh);
}

rem::code canvas::resize(int _width, int _height) {
    if (_width < 0 || _height < 0) {
        return rem::code::Rejected;
    }
    width = _width;
    height = _height;
    return init();
}


/**
 * Creates a new `painter` object for a canvas with the specified dimensions, and
 * returns a pair consisting of a status code and a reference to the created painter.
 * If the provided dimensions are out of bounds, they are clipped to the canvas
 * bounds when they overlap it; a non-empty rect that does not overlap the canvas
 * yields an inactive (empty) painter with `rem::code::Oob`.
 *
 * @param _dims A `rect` object representing the desired dimensions for the painter.
 *              An empty/invalid rect requests the whole surface.
 * @return A pair containing:
 *         - A status code of type `rem::code` indicating the outcome of the operation.
 *           `Accepted` if the exact requested rect is used, `Oob` if it was clipped,
 *           empty, malformed or does not overlap the canvas.
 *         - A reference to the newly created `painter` object.
 */
std::pair<rem::code,canvas::painter &>  canvas::new_painter(rect _dims) {
    const rect bounds{0, 0, width, height};
    const auto empty_painter = [&]() -> painter& {
        auto* p = new painter(this, rect{0, 0, 0, 0}, colors);
        return *p;
    };

    if (!bounds) {
        return {rem::code::Oob, empty_painter()};
    }

    // Compatibilité documentée : un rect demandé vide (dimension nulle ou
    // invalide) couvre toute la surface.
    if (!_dims) {
        auto* p = new painter(this, bounds, colors);
        return {rem::code::Accepted, *p};
    }

    const rect target = bounds & _dims;
    if (!target) {
        return {rem::code::Oob, empty_painter()};
    }

    const bool exact = target.a == _dims.a
        && target.width == _dims.width
        && target.height == _dims.height;
    auto* p = new painter(this, target, colors);
    return {exact ? rem::code::Accepted : rem::code::Oob, *p};
}

/**
 * Releases a `painter` object that is no longer needed and updates the canvas's
 * list of dirty areas to include the geometry of the released painter object.
 * The geometry of the painter is added to the dirty areas, which represent
 * portions of the canvas that have been modified and may require
 * further processing or refreshing. Finally, the painter object is deallocated.
 *
 * @param _painter A reference to the `painter` object to be released. The geometry
 *             of this painter is added to the list of dirty areas and the painter
 *             is subsequently deallocated.
 * @return A status code of type `rem::code` indicating the success of the operation.
 *         This method typically returns `rem::code::Ok`.
 */
rem::code canvas::release_painter(painter &_painter) {
    //@todo Union dirty_areas.back() with _painter's geometry if the distance is enough small between the two.
    //...
    if (_painter.geometry) {
        dirty_areas.push_back(_painter.geometry);
    }
    delete &_painter; // Yeah, new + delete heap overloaded operations.
    return rem::code::Ok;
}

tcell::iterator canvas::operator[](point _pt) {
    if (_pt.x < 0 || _pt.y < 0 || _pt.x >= width || _pt.y >= height)
        return buffer.end();
    return buffer.begin()
        + static_cast<std::ptrdiff_t>(_pt.y) * width + _pt.x;
}



std::pair<rem::code, tcell::iterator> canvas::to(point _pt) {
    if (!rect{0,0,width,height}[_pt])
        return {rem::Rejected,buffer.end()};
    ptr = (*this)[_pt];
    return {rem::Ready, ptr};
}


}// namespace sl::tui
