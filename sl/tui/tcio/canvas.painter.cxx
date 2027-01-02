//
// Created by bretzelus on 2026-07-15.
//

#include <sl/tui/tcio/canvas.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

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

bool is_wide_head(const tcell& cell) {
    if (cell.is_skip() || cell.source_tag() != tcell::Img) {
        return false;
    }
    const auto index = static_cast<std::size_t>(cell.d & tcell::CharMask);
    return index < glyph::table.size() && glyph::table[index].width > 1;
}

tcell blank_cell(color::pair colors) {
    tcell blank{' '};
    blank << colors;
    blank.d &= ~tcell::Skip;
    return blank;
}

// Écrit une cellule « normale » (non fantôme) à la position courante.
// Les setters de tcell préservent l'attribut Skip ; un painter qui dessine un
// glyphe réel doit donc retirer explicitement ce drapeau d'une ancienne cellule
// fantôme réutilisée.
void write_source_cell(canvas::painter& p, char ch) {
    p.ptr->d &= ~tcell::Skip;
    *p.ptr << ch << p.colors;
}

// Détache les paires de glyphes larges qui chevauchent la cellule courante
// avant de la réécrire : sans cela, écraser la moitié d'un glyphe large laisse
// une tête large orpheline ou une cellule Skip fantôme orpheline.
void prepare_overwrite(canvas::painter& p) {
    if (!can_write(p)) {
        return;
    }
    const int abs_x = p.geometry.a.x + p.geometry.cursor.x;

    // La cellule voisine peut appartenir à une paire large qui déborde du
    // rect du painter (clip partiel) : la neutraliser aussi pour ne jamais
    // laisser de tête ou de fantôme orphelin dans le canvas.
    if (abs_x > 0) {
        auto prev = p.ptr - 1;
        if (is_wide_head(*prev)) {
            // La cellule fantôme qui suivait cette tête va être réécrite.
            *prev = blank_cell(prev->colors());
        }
    }

    if (abs_x + 1 < p.dc->width && p.ptr + 1 != p.dc->buffer.end()) {
        auto next = p.ptr + 1;
        if (is_wide_head(*p.ptr) && next->is_skip()) {
            *next = blank_cell(next->colors());
        }
    }
}

// Vrai si la cellule courante peut accueillir la moitié gauche d'un glyphe
// large (deux colonnes contiguës dans le rect et dans le canvas).
bool wide_fits(const canvas::painter& p) {
    const int cx = p.geometry.cursor.x;
    const int abs_x = p.geometry.a.x + cx;
    return cx + 1 < p.geometry.width
        && abs_x + 1 < p.dc->width
        && p.ptr + 1 != p.dc->buffer.end();
}

} // namespace


canvas::painter & canvas::painter::clear() {
    if (!dc || geometry.width <= 0 || geometry.height <= 0) {
        return *this;
    }

    const tcell blank = blank_cell(colors);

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
        // Une paire large à cheval sur le bord du rect perdrait une moitié :
        // détacher l'autre moitié avant de l'effacer.
        if (geometry.a.x > 0 && is_wide_head(*(row - 1))) {
            *(row - 1) = blank_cell((row - 1)->colors());
        }
        if (geometry.a.x + row_width < dc->width
            && (row + row_width)->is_skip()) {
            *(row + row_width) = blank_cell((row + row_width)->colors());
        }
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

    prepare_overwrite(*this);

    if (is_wide_head(_cell)) {
        if (!wide_fits(*this)) {
            write_source_cell(*this, ' ');
            ++(*this);
            return *this;
        }
        *ptr = _cell;
        ptr->d &= ~tcell::Skip;
        if (!++(*this)) {
            return *this;
        }
        if (can_write(*this)) {
            const int abs_x = geometry.a.x + geometry.cursor.x;
            if (is_wide_head(*ptr)
                && abs_x + 1 < dc->width
                && ptr + 1 != dc->buffer.end()
                && (ptr + 1)->is_skip()) {
                *(ptr + 1) = blank_cell((ptr + 1)->colors());
            }
            tcell ghost = blank_cell(_cell.colors());
            ghost.d |= tcell::Skip;
            *ptr = ghost;
            (void)++(*this);
        }
        return *this;
    }

    *ptr = _cell;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(char _ch) {
    if (!can_write(*this)) {
        return *this;
    }
    prepare_overwrite(*this);
    write_source_cell(*this, _ch);
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(const tcell::string &_str) {
    auto _ = log::enter("canvas::painter::operator<<(tcell::string)");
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
        prepare_overwrite(*this);
        write_source_cell(*this, *ch);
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
        prepare_overwrite(*this);
        write_source_cell(*this, ch);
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
    const bool valid = index < glyph::table.size();
    const bool wide = valid && glyph::table[index].width > 1;

    prepare_overwrite(*this);

    if (!valid) {
        // Glyphe inconnu : rester synchronisé avec le flux de caractères.
        write_source_cell(*this, ' ');
        ++(*this);
        return *this;
    }

    // Tête large sans place pour la cellule fantôme dans le rect courant :
    // dessiner un espace plutôt qu'un glyphe large qui déborderait du clip.
    if (wide && !wide_fits(*this)) {
        write_source_cell(*this, ' ');
        ++(*this);
        return *this;
    }

    ptr->d &= ~tcell::Skip;
    (*ptr) << _tag << colors;

    if (!wide) {
        ++(*this);
        return *this;
    }

    // Avance sur la colonne fantôme, puis la marque `Skip` (effacée du flux).
    if (!++(*this)) {
        return *this;
    }
    if (can_write(*this)) {
        // La cellule fantôme peut recouvrir une tête large existante : détacher
        // sa propre cellule fantôme avant de l'écraser.
        const int abs_x = geometry.a.x + geometry.cursor.x;
        if (is_wide_head(*ptr)
            && abs_x + 1 < dc->width
            && ptr + 1 != dc->buffer.end()
            && (ptr + 1)->is_skip()) {
            *(ptr + 1) = blank_cell((ptr + 1)->colors());
        }
        tcell ghost = blank_cell(colors);
        ghost.d |= tcell::Skip;
        *ptr = ghost;
        (void)++(*this);
    }
    return *this;
}

canvas::painter & canvas::painter::operator<<(accent_fr::index _accent) {
    if (!can_write(*this)) {
        return *this;
    }

    const auto index = static_cast<accent_fr::index_t>(_accent);
    if (index >= accent_fr::count()) {
        // Index invalide : rester synchronisé avec le flux de cellules.
        write_source_cell(*this, ' ');
        ++(*this);
        return *this;
    }

    prepare_overwrite(*this);
    ptr->d &= ~tcell::Skip;
    (*ptr) << _accent << colors;
    ++(*this);
    return *this;
}

canvas::painter & canvas::painter::operator<<(border_glyphes_set::index _frame) {
    if (!can_write(*this)) {
        return *this;
    }

    const int index = static_cast<int>(_frame);
    prepare_overwrite(*this);

    if (index < 0
        || index > static_cast<int>(border_glyphes_set::DownTowardsUp)) {
        // Index invalide : ne jamais poser une cellule qui ferait lever au rendu.
        write_source_cell(*this, ' ');
        ++(*this);
        return *this;
    }

    ptr->d &= ~tcell::Skip;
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
    if (!dc || !geometry) {
        return *this;
    }

    if (!_rect) {
        _rect = geometry.Local();
    }

    // Le cadre est dessiné dans les coordonnées locales du painter, mais le
    // clipping ne doit pas « inventer » de nouveaux bords : on clippe les
    // primitives (lignes/colonnes) contre le rect du painter sans remplacer
    // `_rect` par son intersection. Une portion de cadre hors clip disparaît
    // simplement au lieu d'attirer un coin/une bordure sur la limite du clip.
    const point saved_cursor = geometry.cursor;
    const auto saved_ptr = ptr;

    const auto put = [&](int x, int y, border_glyphes_set::index glyph) {
        if (x < 0 || y < 0 || x >= geometry.width || y >= geometry.height) {
            return;
        }
        if (!absolute_in_canvas(dc, point{geometry.a.x + x, geometry.a.y + y})) {
            return;
        }
        if (to(point{x, y}).first != rem::Ready) {
            return;
        }
        *this << glyph;
    };

    const int ax = _rect.a.x;
    const int ay = _rect.a.y;
    const int bx = _rect.b.x;
    const int by = _rect.b.y;
    const int w = _rect.width;
    const int h = _rect.height;

    if (w <= 0 || h <= 0) {
        geometry.cursor = saved_cursor;
        ptr = saved_ptr;
        return *this;
    }

    if (w == 1 && h == 1) {
        put(ax, ay, border_glyphes_set::Cross);
    } else if (h == 1) {
        if (ay >= 0 && ay < geometry.height) {
            const int x0 = std::max(ax, 0);
            const int x1 = std::min(bx, geometry.width - 1);
            for (int x = x0; x <= x1; ++x) {
                const auto glyph = (x == ax) ? border_glyphes_set::TopLeft
                    : (x == bx) ? border_glyphes_set::TopRight
                    : border_glyphes_set::Horizontal;
                put(x, ay, glyph);
            }
        }
    } else if (w == 1) {
        if (ax >= 0 && ax < geometry.width) {
            const int y0 = std::max(ay, 0);
            const int y1 = std::min(by, geometry.height - 1);
            for (int y = y0; y <= y1; ++y) {
                const auto glyph = (y == ay) ? border_glyphes_set::TopLeft
                    : (y == by) ? border_glyphes_set::BottomLeft
                    : border_glyphes_set::Vertical;
                put(ax, y, glyph);
            }
        }
    } else {
        // Ligne haute.
        if (ay >= 0 && ay < geometry.height) {
            const int x0 = std::max(ax, 0);
            const int x1 = std::min(bx, geometry.width - 1);
            for (int x = x0; x <= x1; ++x) {
                const auto glyph = (x == ax) ? border_glyphes_set::TopLeft
                    : (x == bx) ? border_glyphes_set::TopRight
                    : border_glyphes_set::Horizontal;
                put(x, ay, glyph);
            }
        }
        // Ligne basse.
        if (by >= 0 && by < geometry.height) {
            const int x0 = std::max(ax, 0);
            const int x1 = std::min(bx, geometry.width - 1);
            for (int x = x0; x <= x1; ++x) {
                const auto glyph = (x == ax) ? border_glyphes_set::BottomLeft
                    : (x == bx) ? border_glyphes_set::BottomRight
                    : border_glyphes_set::Horizontal;
                put(x, by, glyph);
            }
        }
        // Colonnes verticales intérieures.
        const int y0 = std::max(ay + 1, 0);
        const int y1 = std::min(by - 1, geometry.height - 1);
        for (int y = y0; y <= y1; ++y) {
            put(ax, y, border_glyphes_set::Vertical);
            put(bx, y, border_glyphes_set::Vertical);
        }
    }

    geometry.cursor = saved_cursor;
    ptr = saved_ptr;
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
