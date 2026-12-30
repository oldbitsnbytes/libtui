//
// Created by bretzelus on 2026-07-15.
//

#include <sl/tui/tcio/canvas.h>

#include <algorithm>
#include <cstddef>

namespace sl::tui {

namespace {

// Le curseur de geometry est LOCAL au rect ; geometry.a est l'origine ABSOLUE
// du rect dans le canvas. Ces deux helpers centralisent cette convention.

bool local_in_rect(const rect& g, point p) {
    return g.width > 0 && g.height > 0
        && p.x >= 0 && p.y >= 0
        && p.x < g.width && p.y < g.height;
}

bool absolute_in_canvas(const canvas* dc, point p) {
    return dc != nullptr
        && p.x >= 0 && p.y >= 0
        && p.x < dc->width && p.y < dc->height;
}

// Recale l'itérateur ptr sur geometry.cursor + geometry.a. Si la position est
// hors du rect ou du canvas, ptr pointe sur buffer.end() (sentinelle d'écriture).
void sync_cursor(canvas::painter& p) {
    if (!p.dc) {
        p.ptr = {};
        return;
    }
    const point abs{
        p.geometry.a.x + p.geometry.cursor.x,
        p.geometry.a.y + p.geometry.cursor.y
    };
    if (local_in_rect(p.geometry, p.geometry.cursor) && absolute_in_canvas(p.dc, abs)) {
        p.ptr = p.dc->buffer.begin()
            + static_cast<std::ptrdiff_t>(abs.y) * p.dc->width
            + abs.x;
    } else {
        p.ptr = p.dc->buffer.end();
    }
}

bool can_write(const canvas::painter& p) {
    return p.dc != nullptr && p.ptr != p.dc->buffer.end();
}

} // namespace


canvas::painter & canvas::painter::clear() {
    if (!dc || geometry.width <= 0 || geometry.height <= 0) {
        return *this;
    }

    tcell blank{};
    blank = ' ';
    blank.set_colors(colors);

    // Le rect n'est pas un bloc contigu dans le canvas : chaque ligne du rect
    // commence à geometry.a.x et le stride reste dc->width. On remplit donc
    // ligne par ligne en recalculant le départ (l'ancien code réutilisait le
    // même pointeur sans l'avancer entre les lignes).
    for (int y = 0; y < geometry.height; ++y) {
        const int abs_y = geometry.a.y + y;
        if (abs_y < 0 || abs_y >= dc->height
            || geometry.a.x < 0 || geometry.a.x >= dc->width) {
            break;
        }
        const int row_width = std::min(geometry.width, dc->width - geometry.a.x);
        if (row_width <= 0) {
            break;
        }
        auto row = dc->buffer.begin()
            + static_cast<std::ptrdiff_t>(abs_y) * dc->width
            + geometry.a.x;
        std::fill_n(row, row_width, blank);
    }

    home();
    return *this;
}

canvas::painter & canvas::painter::home() {
    geometry.cursor = {0, 0};
    sync_cursor(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(const tcell &_cell) {
    if (!can_write(*this)) {
        return *this;
    }
    *ptr = _cell;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(const tcell::string &_str) {
    (void)_str;
    log::warning << rem::this_location() << " - is not supported by canvas::painter" << log::eol;
    return *this;
}

canvas::painter & canvas::painter::operator<<(const char *_str) {
    if (!_str || !dc) {
        return *this;
    }
    // Écriture caractère par caractère : l'avancement row-major du painter
    // gère le retour à la ligne et le clip en fin de rect.
    for (const char* ch = _str; *ch != '\0'; ++ch) {
        if (ptr == dc->buffer.end()) {
            break;
        }
        *ptr << *ch << colors;
        if (!++(*this)) {
            break;
        }
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(const std::string &_str) {
    return (*this) << _str.c_str();
}

canvas::painter & canvas::painter::operator<<(const std::string_view &_str) {
    // string_view n'est pas forcément NUL-terminé : écrire via des tcell.
    if (!dc) {
        return *this;
    }
    for (char ch : _str) {
        if (ptr == dc->buffer.end()) {
            break;
        }
        *ptr << ch << colors;
        if (!++(*this)) {
            break;
        }
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(color::value _color) {
    if (_color == color::R && dc) {
        _color = dc->colors.Fg;
    }
    colors.Fg = _color;
    if (can_write(*this)) {
        ptr->set_fg(_color);
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(color::pair _colors) {
    if (_colors.Fg == color::R && dc) {
        _colors.Fg = dc->colors.Fg;
    }
    if (_colors.Bg == color::R && dc) {
        _colors.Bg = dc->colors.Bg;
    }
    colors = _colors;
    if (can_write(*this)) {
        *ptr << _colors;
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(grapheme::value _tag) {
    if (!can_write(*this)) {
        return *this;
    }

    const auto index = static_cast<std::size_t>(_tag);
    if (index >= glyph::table.size()) {
        // Glyphe inconnu : rester synchronisé avec le flux de caractères.
        *ptr << ' ' << colors;
        ++(*this);
        return *this;
    }

    (*ptr) << _tag << colors;
    const bool wide = glyph::table[index].width > 1;
    // Une cellule fantôme (Skip) n'est possible que si une colonne existe
    // encore à droite DANS le rect ; sinon elle est clippée et l'on évite de
    // poser Skip sur la première cellule de la ligne suivante après un wrap.
    const bool has_right_cell = geometry.cursor.x + 1 < geometry.width;

    if (!++(*this)) {
        return *this;
    }
    if (wide && has_right_cell && ptr != dc->buffer.end()) {
        ptr->d |= tcell::Skip; ///< Ghost cell; Cellule fantôme.
        ++(*this);
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(border_glyphes_set::index _frame) {
    if (!can_write(*this)) {
        return *this;
    }
    (*ptr) << _frame << colors;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(point _pt) {
    // _pt est LOCAL au rect (voir la doc du header). L'ancien code ajoutait
    // geometry.a puis stockait le résultat absolu dans geometry.cursor, ce qui
    // faisait ajouter geometry.a une seconde fois dans operator++/to().
    if (!dc || !local_in_rect(geometry, _pt)) {
        return *this;
    }
    geometry.cursor = _pt;
    sync_cursor(*this);
    return *this;
}


canvas::painter & canvas::painter::operator<<(rect _rect) {
    if (!can_write(*this)) {
        return *this;
    }

    // Le cadre est exprimé en coordonnées locales au painter ; le ramener à
    // l'intérieur du rect courant pour ne jamais dessiner hors zone.
    if (!_rect) {
        _rect = geometry.Local();
    } else {
        _rect = _rect & geometry.Local();
    }
    if (!_rect) {
        return *this;
    }

    cellattr = *ptr;
    home();

    to({_rect.a.x, _rect.a.y});
    *this << sl::border_glyphes_set::TopLeft;
    to({_rect.b.x, _rect.a.y});
    *this << sl::border_glyphes_set::TopRight;
    to({_rect.b.x, _rect.b.y});
    *this << sl::border_glyphes_set::BottomRight;
    to({_rect.a.x, _rect.b.y});
    *this << sl::border_glyphes_set::BottomLeft;

    for (int x = _rect.a.x + 1; x <= _rect.b.x - 1; ++x) {
        to({x, _rect.a.y});
        *this << border_glyphes_set::Horizontal;
        to({x, _rect.b.y});
        *this << border_glyphes_set::Horizontal;
    }

    for (int y = _rect.a.y + 1; y <= _rect.b.y - 1; ++y) {
        to({_rect.a.x, y});
        *this << border_glyphes_set::Vertical;
        to({_rect.b.x, y});
        *this << border_glyphes_set::Vertical;
    }

    return *this;
}

std::pair<rem::code, tcell::iterator> canvas::painter::operator[](point _pt) {
    if (!dc || !local_in_rect(geometry, _pt)) {
        return {rem::code::Oob, dc ? dc->buffer.end() : tcell::iterator{}};
    }
    const point abs = _pt + geometry.a;
    if (!absolute_in_canvas(dc, abs)) {
        return {rem::code::Oob, dc->buffer.end()};
    }
    return {
        rem::code::Ok,
        dc->buffer.begin()
            + static_cast<std::ptrdiff_t>(abs.y) * dc->width
            + abs.x
    };
}


/**
 * Advances the painter's current position within the canvas.
 *
 * Le curseur de rect wrappe en row-major et reste borné ; sync_cursor recalcule
 * l'itérateur. En fin de rect, l'itérateur est positionné sur buffer.end() pour
 * que les écritures suivantes soient ignorées plutôt que de déborder.
 *
 * @return True si la nouvelle position reste dans les limites du rect.
 */
bool canvas::painter::operator++() {
    if (!dc) {
        return false;
    }
    const bool in_rect = ++geometry;
    if (in_rect) {
        sync_cursor(*this);
    } else {
        ptr = dc->buffer.end();
    }
    return ptr != dc->buffer.end();
}


bool canvas::painter::operator++(int) {
    return ++(*this);
}


bool canvas::painter::operator--() {
    if (!dc) {
        return false;
    }
    (void)--geometry;
    sync_cursor(*this);
    return ptr != dc->buffer.end();
}


bool canvas::painter::operator--(int) {
    return --(*this);
}


std::pair<rem::code, tcell::iterator> canvas::painter::to(point pt)
{
    if (!dc || !local_in_rect(geometry, pt)) {
        return {rem::code::Rejected, dc ? dc->buffer.end() : tcell::iterator{}};
    }
    geometry.cursor = pt;
    sync_cursor(*this);
    if (ptr == dc->buffer.end()) {
        return {rem::code::Rejected, ptr};
    }
    return {rem::code::Ready, ptr};
}


} // namespace sl::tui
