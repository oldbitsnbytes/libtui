//
// Created by bretzelus on 2026-07-15.
//

#include <sl/tui/tcio/canvas.h>

#include <algorithm>


namespace sl::tui {

namespace {

/// Unicode Braille bit index for a dot in a 2x4 cell.
constexpr int kBrailleDotBit[2][4] = {
    {0, 1, 2, 6},
    {3, 4, 5, 7},
};

} // namespace

canvas::~canvas() {
    buffer.clear();
}

canvas::canvas(point _dimensions, color::pair _colors): width(_dimensions.x), height(_dimensions.y), colors(_colors) {
    buffer.resize(width * height);
    std::fill(buffer.begin(), buffer.end(), tcell{' '} << colors);
}

std::string canvas::line(int _line) {
    if (_line < 0 || _line >= height) {
        log::error << rem::this_location() << " - line number " << color::HotPink4 << _line << color::R << " is out of range" << log::eol;
        return "";
    }

    std::string s;
    auto [c,i] = to({0,_line});
    if (c != rem::Ready) return {};
    auto current_colors = i->colors();
    s += color::ansi::pair(current_colors);
    for (int x = 0; x < width; ++x) {
        auto cell_colors = i->colors();
        if (cell_colors != current_colors) {
            if (current_colors.Fg != cell_colors.Fg) {
                s+= color::ansi::fg(cell_colors.Fg);
            }
            if (current_colors.Bg != cell_colors.Bg) {
                s+= color::ansi::bg(cell_colors.Bg);
            }
            current_colors = cell_colors;
        }
        s += **i++;
        if (i->is_skip()) { ++i; ++x; continue; }
    }
    s += "\x1b[0m";
    return s;
}

std::string canvas::line(int _line, int _start_offset, int _end_offset)  {
    if (_line < 0 || _line >= height) {
        log::error << rem::this_location() << " - line number " << color::HotPink4 << _line << color::R << " is out of range" << log::eol;
        return "";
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
    if (_end_offset > width) {
        log::error << rem::this_location() << " - end offset " << color::HotPink4 << _end_offset << color::R << " is greater than width " << color::HotPink4 << width << color::R << log::eol;
        return "";
    }
    auto [c,p] = to({_start_offset,_line});
    if (c != rem::Ready) return {};
    auto current_colors = p->colors();
    std::string s;
    s += color::ansi::pair(current_colors);
    for (int x = _start_offset; x <= _end_offset; ++x) {
        auto cell_colors = p->colors();
        if (cell_colors != current_colors) {
            if (current_colors.Fg != cell_colors.Fg) {
                s+= color::ansi::fg(cell_colors.Fg);
            }
            if (current_colors.Bg != cell_colors.Bg) {
                s+= color::ansi::bg(cell_colors.Bg);
            }
            current_colors = cell_colors;
        }
        s += **p++;
        if (p->is_skip()) { ++p; ++x; continue; }
    }
    s += "\x1b[0m";
    return s;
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
    buffer.resize(width * height);
    std::ranges::fill(buffer, tcell{' '} << colors);

    return rem::code::Ok;
}


rem::code canvas::resize(int _wh) {
    buffer.resize(width * height);
    std::fill(buffer.begin(), buffer.end(), tcell{' '} << colors);
    return rem::code::Ok;
}


/**
 * Creates a new `painter` object for a canvas with the specified dimensions, and
 * returns a pair consisting of a status code and a reference to the created painter.
 * If the provided dimensions are out of bounds, they are adjusted to fit within
 * the bounds of the canvas, and the corresponding status code is updated accordingly.
 *
 * @param _dims A `rect` object representing the desired dimensions for the painter.
 *              If the dimensions are invalid or out of bounds, they will be adjusted
 *              to fit within the canvas's dimensions.
 * @return A pair containing:
 *         - A status code of type `rem::code` indicating the outcome of the operation.
 *           This can be `rem::code::Accepted` if the operation is successful, or
 *           `rem::code::Oob` if the provided dimensions were out of bounds and adjusted.
 *         - A reference to the newly created `painter` object.
 */
std::pair<rem::code,canvas::painter &>  canvas::new_painter(rect _dims) {
    const rect bounds{0, 0, width, height};
    rem::code c = rem::code::Accepted;
    rect target;

    if (!_dims) {
        // Rect demandé invalide/vide : le painter couvre toute la surface.
        target = bounds;
    } else {
        target = bounds & _dims;
        if (!target) {
            // Aucune intersection : revenir à la surface entière mais signaler
            // que la zone demandée était hors limites.
            target = bounds;
            c = rem::code::Oob;
        } else {
            const bool exact = target.a == _dims.a
                && target.width == _dims.width
                && target.height == _dims.height;
            // Clip partiel => dimensions ajustées (Oob), comme documenté.
            c = exact ? rem::code::Accepted : rem::code::Oob;
        }
    }

    auto* p = new painter(this, target, colors);
    return {c, *p};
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
    dirty_areas.push_back(_painter.geometry);
    delete &_painter; // Yeah, new + delete heap overloaded operations.
    return rem::code::Ok;
}

tcell::iterator canvas::operator[](point _pt) {
    if (_pt.x < 0 || _pt.y < 0 || _pt.x >= width || _pt.y >= height)
        return buffer.end();
    return buffer.begin() + (_pt.y * width + _pt.x);
}



std::pair<rem::code, tcell::iterator> canvas::to(point _pt) {
    if (!rect{0,0,width,height}[_pt])
        return {rem::Rejected,buffer.end()};
    ptr = (*this)[_pt];
    return {rem::Ready, ptr};
}


}// namespace sl::tui
