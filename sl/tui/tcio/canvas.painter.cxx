//
// Created by bretzelus on 2026-07-15.
//


#include <sl/tui/tcio/canvas.h>


namespace sl::tui {


canvas::painter & canvas::painter::clear() {
    auto [c, i] = dc->to(geometry.a);
    if (c != rem::Ready) {
        log::error << c << log::eol;
        return *this;
    }
    ptr = i;
    for (int y = 0; y < geometry.height; ++y)
        std::fill_n(ptr, geometry.width, tcell(' ') << colors);
   home();
    return *this;
}

canvas::painter & canvas::painter::home() {
    geometry.cursor = {0,0};
    ptr = (*dc)[geometry.a];
    return *this;
}

canvas::painter & canvas::painter::operator<<(const tcell &_cell) {
    *ptr = _cell;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(const tcell::string &_str) {
    log::warning << rem::this_location() << " - is not supported by canvas::painter" << log::eol;
    return *this;
}

canvas::painter & canvas::painter::operator<<(const char *_str) {
    auto ln = std::min(std::strlen(_str), static_cast<size_t>(geometry.width-geometry.cursor.x));
    if (ln <=0 )
        return *this;

    auto p = _str;
    for (auto i = 0; i < ln; ++i) {
        *ptr << *p++ << colors;
        if (!++(*this))
            return *this;
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(const std::string &_str) {
    return (*this) << _str.c_str();
}

canvas::painter & canvas::painter::operator<<(const std::string_view &_str) {
    return (*this) << _str.data();
}

canvas::painter & canvas::painter::operator<<(color::value _color) {
    if (_color == color::R)
        _color = dc->colors.Fg;

    ptr->set_fg(_color);
    colors.Fg = _color;
    return *this;
}

canvas::painter & canvas::painter::operator<<(color::pair _colors) {
    if (_colors.Fg == color::R)
        _colors.Fg = dc->colors.Fg;
    if (_colors.Bg == color::R)
        _colors.Bg = dc->colors.Bg;

    *ptr << _colors;
    colors = _colors;
    return *this;
}

canvas::painter & canvas::painter::operator<<(grapheme::value _tag) {
    (*ptr) << _tag << colors;
    if (glyph::table[_tag].width > 1) {
        ++(*this);
        ptr->d |= tcell::Skip; ///< Ghost cell; Cellule fant&ocirc;me.
    }
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(border_glyphes_set::index _frame) {
    (*ptr) << _frame << colors;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(point _pt) {
    auto pt = _pt + geometry.a;
    if (!geometry[_pt])
        return *this;

    ptr = (*dc)[pt];
    geometry.cursor = pt;
    return *this;
}


canvas::painter & canvas::painter::operator<<(rect _rect) {
    cellattr = *ptr;
    if (!_rect) _rect = {0,0,geometry.width,geometry.height};
    home();
    *this << sl::border_glyphes_set::TopLeft;
    to({_rect.b.x,0});
    *this << sl::border_glyphes_set::TopRight;
    to({_rect.b.x,_rect.b.y});
    *this << sl::border_glyphes_set::BottomRight;
    to({0,_rect.b.y});
    *this << sl::border_glyphes_set::BottomLeft;
    for (int x=1; x < _rect.width-1; ++x) {
        to({x,_rect.a.y});
        *this << border_glyphes_set::Horizontal;
        to({x,_rect.b.y});
        *this << border_glyphes_set::Horizontal;
    }

    for (int y=1; y < _rect.height-1; ++y) {
        to({_rect.a.x,y});
        *this << border_glyphes_set::Vertical;
        to({_rect.b.x,y});
        *this << border_glyphes_set::Vertical;
    }

    return *this;
}

std::pair<rem::code, tcell::iterator> canvas::painter::operator[](point _pt) {
    if (!geometry.Local()[_pt]) {
        return {rem::code::Oob, dc->buffer.end()};
    }
    return {rem::code::Ok, (*dc)[_pt+geometry.a]};
}


/**
 * Advances the painter's current position within the canvas.
 *
 * This operator increments the geometry's position and updates the painter's
 * internal iterator to point to the next pixel within the canvas, based
 * on the updated position. If the geometry advancement remains within bounds,
 * the painter's pointer updates to the new position. If the new position is
 * out of bounds, the iterator points to the end of the canvas buffer.
 *
 * @return True if the updated position is within the bounds of the canvas's
 *         buffer, allowing the painter to continue drawing. Returns false if
 *         the new position exceeds the canvas's boundaries.
 */
bool canvas::painter::operator++() {
    auto p=dc->buffer.end();
    if (++geometry)
        p = ptr = (*dc)[geometry.cursor+geometry.a];
    return p!=dc->buffer.end();
}


bool canvas::painter::operator++(int) {
    auto p=dc->buffer.end();
    if (geometry++)
        p = ptr = (*dc)[geometry.cursor+geometry.a];
    return p!=dc->buffer.end();
}


bool canvas::painter::operator--() {
    auto p=dc->buffer.end();
    if (--geometry)
        p = ptr = (*dc)[geometry.cursor+geometry.a];
    return p!=dc->buffer.end();
}

bool canvas::painter::operator--(int) {
    auto p=dc->buffer.end();
    if (geometry--)
        p = ptr = (*dc)[geometry.cursor+geometry.a];
    return p!=dc->buffer.end();
}


std::pair<rem::code, tcell::iterator> canvas::painter::to(point pt)
{
    if (!geometry.Local()[pt])
        return {rem::Rejected, dc->buffer.end()};
    ptr = (*dc)[pt+geometry.a];
    return {rem::Ready, ptr};
}


}

