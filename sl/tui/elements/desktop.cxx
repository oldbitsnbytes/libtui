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

#include <sl/tui/elements/desktop.h>
#include <sl/tui/event.h>
#include <sl/tui/event_loop.h>
#include <sl/tui/renderer.h>
#include <sl/tui/tcio/console.h>
#include <algorithm>
#include <cstddef>
#include <utility>

namespace sl::tui {

desktop::desktop() : widget() {
    apply_desktop_flags();
}

desktop::desktop(std::string id) : widget(std::move(id)) {
    apply_desktop_flags();
}

desktop::desktop(const dim& size, std::string id) : widget(std::move(id)) {
    apply_desktop_flags();
    if (size.width > 0 && size.height > 0) {
        (void)widget::set_geometry(rect{0, 0, size.width, size.height});
        ensure_surface();
    }
}

desktop::~desktop() {
    // Children (windows, widgets) are deleted by sl::object's destructor.
    m_focused = nullptr;
    m_active = nullptr;
    m_surface.reset();
    m_presented.clear();
}

void desktop::apply_desktop_flags() {
    m_flags - bits::Class::Child;
    m_flags + bits::Class::Widget;
    m_flags + bits::Class::TopLevel;
    m_flags + bits::Class::Desktop;
}

rem::code desktop::set_geometry(const rect& r) {
    if (!r) {
        return rem::code::Rejected;
    }
    const rect normalized{0, 0, r.width, r.height};
    const auto geometry_rc = widget::set_geometry(normalized);
    if (geometry_rc == rem::code::Rejected) {
        return geometry_rc;
    }

    const auto surface_rc = ensure_surface();
    // Le bureau peut avoir rétréci (resize terminal) : garder les fenêtres
    // accessibles (barre de titre + quelques colonnes) plutôt que perdues.
    clamp_windows_to_bounds();
    m_needs_compose = true;
    if (surface_rc == rem::code::Accepted) {
        return rem::code::Accepted;
    }
    return geometry_rc;
}

rem::code desktop::resize(const dim& size) {
    if (size.width <= 0 || size.height <= 0) {
        return rem::code::Rejected;
    }
    const auto rc = set_geometry(rect{0, 0, size.width, size.height});
    if (rc == rem::code::Rejected) {
        return rc;
    }
    (void)layout(rect{0, 0, size.width, size.height});
    return rc;
}

rem::code desktop::sync_geometry(const console& con) {
    const int w = con.width();
    const int h = con.height();
    if (w <= 0 || h <= 0) {
        return rem::code::Rejected;
    }
    return resize(dim{w, h});
}

rem::code desktop::ensure_surface() {
    const int w = std::max(0, m_geometry.width);
    const int h = std::max(0, m_geometry.height);
    if (!m_surface || m_surface->width != w || m_surface->height != h) {
        m_surface = std::make_unique<canvas>(point{w, h}, colors());
        m_surface->dirty_areas.clear();
        m_presented.clear();
        m_presented_width = 0;
        m_presented_height = 0;
        m_needs_compose = true;
        return (w > 0 && h > 0) ? rem::code::Accepted : rem::code::Empty;
    }
    return rem::code::Ok;
}

canvas& desktop::surface() {
    (void)ensure_surface();
    return *m_surface;
}

const canvas& desktop::surface() const {
    (void)const_cast<desktop*>(this)->ensure_surface();
    return *m_surface;
}

window* desktop::create_window(std::string id, const rect& bounds) {
    if (!bounds) {
        return nullptr;
    }
    auto* win = new window(std::move(id));
    if (win->set_geometry(bounds) == rem::code::Rejected) {
        delete win;
        return nullptr;
    }
    const auto rc = add_window(win);
    if (rc != rem::code::Accepted && rc != rem::code::Ok) {
        delete win;
        return nullptr;
    }
    return win;
}

rem::code desktop::add_window(window* win) {
    if (!win) {
        return rem::code::Rejected;
    }
    if (win->parent_object() == this) {
        return raise_window(win);
    }

    const auto rc = win->attach(this);
    if (rc != rem::code::Accepted && rc != rem::code::Ok) {
        return rc;
    }

    invalidate();
    if (!m_active) {
        m_active = win;
    }
    return rem::code::Accepted;
}

void desktop::forget_widget_refs(const widget* subtree_root) {
    if (m_focused) {
        bool inside = false;
        for (const object* p = m_focused; p; p = p->parent_object()) {
            if (p == subtree_root) {
                inside = true;
                break;
            }
        }
        if (inside) {
            widget* old = m_focused;
            m_focused = nullptr;
            old->set_focused(false);
        }
    }

    if (m_active) {
        bool inside = false;
        for (const object* p = m_active; p; p = p->parent_object()) {
            if (p == subtree_root) {
                inside = true;
                break;
            }
        }
        if (inside) {
            m_active = nullptr;
        }
    }
}

rem::code desktop::detach_window(window* win) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    forget_widget_refs(win);
    const auto rc = win->detach();
    if (rc != rem::code::Accepted && rc != rem::code::Ok) {
        return rc;
    }
    if (!m_active) {
        m_active = top_window();
    }
    invalidate();
    return rem::code::Accepted;
}

rem::code desktop::destroy_window(window* win) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    forget_widget_refs(win);
    delete win; // sl::object detaches it from this desktop.
    if (!m_active) {
        m_active = top_window();
    }
    invalidate();
    return rem::code::Accepted;
}

rem::code desktop::raise_window(window* win) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    auto& kids = children();
    const auto it = std::find(kids.begin(), kids.end(), static_cast<object*>(win));
    if (it == kids.end()) {
        return rem::code::NotExist;
    }
    if ((it + 1) == kids.end()) {
        return rem::code::Ok;
    }
    kids.erase(it);
    kids.push_back(win);
    invalidate();
    return rem::code::Accepted;
}

rem::code desktop::lower_window(window* win) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    auto& kids = children();
    const auto it = std::find(kids.begin(), kids.end(), static_cast<object*>(win));
    if (it == kids.end()) {
        return rem::code::NotExist;
    }
    if (it == kids.begin()) {
        return rem::code::Ok;
    }
    kids.erase(it);
    kids.insert(kids.begin(), win);
    invalidate();
    return rem::code::Accepted;
}

point desktop::clamp_window_position(const point& position, const dim& size) const {
    if (!m_geometry || size.width <= 0 || size.height <= 0) {
        return position;
    }
    const int bx = m_geometry.a.x;
    const int by = m_geometry.a.y;
    const int W = m_geometry.width;
    const int H = m_geometry.height;

    int x = position.x;
    int y = position.y;

    if (size.width <= W) {
        // La fenêtre tient en largeur : la garder entièrement visible.
        x = std::clamp(x, bx, bx + W - size.width);
    } else {
        // Plus large que le bureau : garantir quelques colonnes accessibles.
        //   lo : le bord droit atteint bx + min_cols - 1
        //   hi : le bord gauche laisse min_cols colonnes à droite
        const int min_cols = std::min(kClampMinVisibleColumns, W);
        const int lo_x = bx + min_cols - size.width;
        const int hi_x = bx + W - min_cols;
        x = std::clamp(x, lo_x, hi_x);
    }

    if (size.height <= H) {
        // La fenêtre tient en hauteur : confinement complet.
        y = std::clamp(y, by, by + H - size.height);
    } else {
        // Plus haute que le bureau : garder au moins la barre de titre (1re ligne).
        y = std::clamp(y, by, by + H - 1);
    }

    return point{x, y};
}

dim desktop::clamp_window_size(const dim& size) const {
    if (!m_geometry) {
        return size;
    }
    const int max_w = std::max(kClampMinWindowWidth, m_geometry.width);
    const int max_h = std::max(kClampMinWindowHeight, m_geometry.height);
    return dim{
        std::clamp(size.width, kClampMinWindowWidth, max_w),
        std::clamp(size.height, kClampMinWindowHeight, max_h)
    };
}

void desktop::clamp_windows_to_bounds() {
    if (!m_geometry) {
        return;
    }
    for (object* obj : children()) {
        auto* win = dynamic_cast<window*>(obj);
        if (!win) {
            continue;
        }
        const rect& g = win->geometry();
        if (!g) {
            continue;
        }
        const point wanted = clamp_window_position(g.a, dim{g.width, g.height});
        if (!(wanted == g.a)) {
            (void)win->set_position(wanted);
        }
    }
}

rem::code desktop::move_window(window* win, const point& position) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    const rect& g = win->geometry();
    const point clamped = clamp_window_position(position, dim{g.width, g.height});
    return win->set_position(clamped);
}

rem::code desktop::resize_window(window* win, const dim& size) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    const dim clamped_size = clamp_window_size(size);
    // Conserver le coin haut-gauche courant, puis re-clamper la position pour
    // la nouvelle taille : une fenêtre agrandie près d'un bord reste accessible.
    const point origin = clamp_window_position(win->geometry().a, clamped_size);
    return win->set_geometry(
        rect{origin.x, origin.y, clamped_size.width, clamped_size.height});
}

std::vector<window*> desktop::windows() const {
    std::vector<window*> out;
    for (const object* obj : children()) {
        if (auto* win = dynamic_cast<const window*>(obj)) {
            out.push_back(const_cast<window*>(win));
        }
    }
    return out;
}

window* desktop::window_at(const point& p) const {
    const auto& kids = children();
    for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
        auto* win = dynamic_cast<window*>(*it);
        if (!win || !win->is_visible()) {
            continue;
        }
        if (win->absolute_rect().Contains(p)) {
            return win;
        }
    }
    return nullptr;
}

window* desktop::top_window() const {
    const auto& kids = children();
    for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
        auto* win = dynamic_cast<window*>(*it);
        if (win && win->is_visible()) {
            return win;
        }
    }
    return nullptr;
}

window* desktop::window_of(widget* w) const {
    for (object* obj = w; obj; obj = obj->parent_object()) {
        if (auto* win = dynamic_cast<window*>(obj)) {
            return win;
        }
    }
    return nullptr;
}

const window* desktop::window_of(const widget* w) const {
    for (const object* obj = w; obj; obj = obj->parent_object()) {
        if (const auto* win = dynamic_cast<const window*>(obj)) {
            return win;
        }
    }
    return nullptr;
}

bool desktop::is_descendant(const widget* w) const {
    for (const object* obj = w; obj; obj = obj->parent_object()) {
        if (obj == this) {
            return true;
        }
    }
    return false;
}

bool desktop::is_effectively_visible_enabled(const widget* w) const {
    for (const object* obj = w; obj; obj = obj->parent_object()) {
        const auto* widget_obj = dynamic_cast<const widget*>(obj);
        if (!widget_obj) {
            continue;
        }
        if (!widget_obj->is_visible() || !widget_obj->is_enabled()) {
            return false;
        }
    }
    return true;
}

void desktop::collect_focusable(widget* w, std::vector<widget*>& out) const {
    if (!w || !w->is_visible() || !w->is_enabled()) {
        return;
    }
    if (w->is_focusable()) {
        out.push_back(w);
    }
    for (object* obj : w->children()) {
        if (auto* child = dynamic_cast<widget*>(obj)) {
            collect_focusable(child, out);
        }
    }
}

rem::code desktop::focus(widget* w) {
    if (!w || !is_descendant(w)) {
        return rem::code::Rejected;
    }
    if (!w->is_focusable() || !is_effectively_visible_enabled(w)) {
        return rem::code::Rejected;
    }

    bool changed = false;
    if (m_focused != w) {
        if (m_focused) {
            m_focused->set_focused(false);
        }
        m_focused = w;
        w->set_focused(true);
        changed = true;
    }

    if (auto* win = window_of(w)) {
        if (m_active != win) {
            m_active = win;
            changed = true;
        }
    }

    if (changed) {
        invalidate();
    }
    return changed ? rem::code::Accepted : rem::code::Ok;
}

void desktop::clear_focus() {
    if (!m_focused) {
        return;
    }
    widget* old = m_focused;
    m_focused = nullptr;
    old->set_focused(false);
    invalidate();
}

bool desktop::is_focus_within(const widget* w) const {
    if (!w || !m_focused) {
        return false;
    }
    for (const object* obj = m_focused; obj; obj = obj->parent_object()) {
        if (obj == w) {
            return true;
        }
    }
    return false;
}

bool desktop::focus_next() {
    std::vector<widget*> list;
    collect_focusable(this, list);
    if (list.empty()) {
        return false;
    }
    auto it = std::find(list.begin(), list.end(), m_focused);
    const std::size_t next = (it == list.end())
        ? 0
        : (static_cast<std::size_t>(it - list.begin()) + 1) % list.size();
    const auto rc = focus(list[next]);
    return rc == rem::code::Accepted || rc == rem::code::Ok;
}

bool desktop::focus_previous() {
    std::vector<widget*> list;
    collect_focusable(this, list);
    if (list.empty()) {
        return false;
    }
    auto it = std::find(list.begin(), list.end(), m_focused);
    std::size_t previous = 0;
    if (it == list.end()) {
        previous = list.size() - 1;
    } else {
        const auto idx = static_cast<std::size_t>(it - list.begin());
        previous = (idx == 0) ? list.size() - 1 : idx - 1;
    }
    const auto rc = focus(list[previous]);
    return rc == rem::code::Accepted || rc == rem::code::Ok;
}

rem::code desktop::activate_window(window* win, bool raise) {
    if (!win || win->parent_object() != this) {
        return rem::code::Rejected;
    }
    if (!win->is_visible() || !win->is_enabled()) {
        return rem::code::Rejected;
    }

    bool changed = false;
    if (m_focused) {
        if (window_of(m_focused) != win) {
            widget* old = m_focused;
            m_focused = nullptr;
            old->set_focused(false);
            changed = true;
        }
    }
    if (m_active != win) {
        m_active = win;
        changed = true;
    }
    if (raise) {
        if (raise_window(win) == rem::code::Accepted) {
            changed = true;
        }
    }
    if (!m_focused && win->is_focusable() && is_effectively_visible_enabled(win)) {
        if (focus(win) == rem::code::Accepted) {
            changed = true;
        }
    }
    if (changed) {
        invalidate();
    }
    return changed ? rem::code::Accepted : rem::code::Ok;
}

bool desktop::handle_resize(event& ev) {
    auto [code, rz] = ev.get_resize_data();
    if (code != rem::code::Ready) {
        return false;
    }
    if (rz.width > 0 && rz.height > 0) {
        const auto rc = resize(dim{rz.width, rz.height});
        return rc == rem::code::Accepted || rc == rem::code::Ok;
    }
    invalidate();
    return true;
}

void desktop::begin_window_drag(window* win, const point& absolute) {
    if (!win) {
        return;
    }
    m_drag.win = win;
    m_drag.grab_offset = absolute - win->absolute_origin();
    m_drag.active = true;
    (void)activate_window(win, true);
}

void desktop::update_window_drag(const point& absolute) {
    if (!m_drag.active || !m_drag.win) {
        return;
    }
    // move_window() applique le clamp du bureau ; le décalage de saisie reste
    // constant, la fenêtre suit donc la souris 1:1 jusqu'aux bords.
    (void)move_window(m_drag.win, absolute - m_drag.grab_offset);
}

void desktop::end_window_drag() {
    m_drag.active = false;
    m_drag.win = nullptr;
    m_drag.grab_offset = point{0, 0};
}

bool desktop::is_interactive_caption_press(widget* target, const window* win) const {
    if (!target || !win) {
        return false;
    }
    const auto* win_widget = static_cast<const widget*>(win);
    for (widget* w = target; w != nullptr;
         w = dynamic_cast<widget*>(w->parent_object())) {
        if (static_cast<const widget*>(w) == win_widget) {
            return false; // atteint la fenêtre : aucun contrôle enfant
        }
        if (w->is_focusable() && is_effectively_visible_enabled(w)) {
            return true;
        }
    }
    return false;
}

bool desktop::handle_mouse(event& ev) {
    auto [code, mev] = ev.get_mouse_data();
    if (code != rem::code::Ready) {
        return false;
    }

    // Le parseur souris distingue presse/motion (Pressed == true, trame 'M')
    // et relâchement (Pressed == false, trame 'm') ; les bits Button restent
    // positionnés dans les deux cas, donc Pressed est le discriminant.
    // La molette (Wheel != none) n'est jamais un bouton appuyé : elle est
    // simplement propagée au widget sous le curseur.
    const bool wheel_event = mev.is_wheel();
    const bool left_down = !wheel_event && mev.Pressed && mev.Button.Left == 1;
    const bool any_button_down = !wheel_event && mev.Pressed
        && (mev.Button.Left == 1 || mev.Button.Mid == 1 || mev.Button.Right == 1);

    // Un déplacement en cours est prioritaire : la souris peut sortir des
    // limites de la fenêtre pendant le drag. La molette ne l'interrompt pas.
    if (m_drag.active) {
        if (wheel_event) {
            return true;
        }
        if (left_down) {
            update_window_drag(mev.Pos);
            return true;
        }
        end_window_drag();
        return true;
    }

    widget* target = hit_test(mev.Pos);
    if (!target) {
        return false;
    }

    if (any_button_down) {
        if (auto* win = window_of(target)) {
            (void)activate_window(win, true);
        }

        widget* focusable = nullptr;
        for (widget* w = target; w; w = dynamic_cast<widget*>(w->parent_object())) {
            if (w->is_focusable() && is_effectively_visible_enabled(w)) {
                focusable = w;
                break;
            }
            if (w == this) {
                break;
            }
        }
        if (focusable) {
            (void)focus(focusable);
        } else if (target == this) {
            clear_focus();
        }
    }

    bool consumed = false;
    for (widget* w = target; w; w = dynamic_cast<widget*>(w->parent_object())) {
        if (w->on_event(ev)) {
            consumed = true;
            break;
        }
        if (w == this) {
            break;
        }
    }

    // Démarrage du drag de fenêtre : presse gauche non consommé par un widget,
    // situé sur la zone de titre de la fenêtre, sans contrôle interactif enfant
    // (boutons de barre de titre) sous le curseur.
    if (!consumed && left_down) {
        if (window* win = window_of(target)) {
            if (win->caption_hit(mev.Pos)
                && !is_interactive_caption_press(target, win)) {
                begin_window_drag(win, mev.Pos);
                return true;
            }
        }
    }

    return consumed;
}

bool desktop::handle_key(event& ev) {
    widget* start = m_focused;
    if (!start) {
        start = m_active ? static_cast<widget*>(m_active) : static_cast<widget*>(this);
    }

    for (widget* w = start; w; w = dynamic_cast<widget*>(w->parent_object())) {
        if (w->on_event(ev)) {
            return true;
        }
        if (w == this) {
            break;
        }
    }

    // Traversal focus par défaut si aucun widget n'a consommé la touche.
    // (La démo fournit déjà son propre Tab dans on_event, qui consomme avant
    // d'atteindre ce repli ; ce comportement sert aux applications par défaut.)
    auto [key_code, key] = ev.get_key_data();
    if (key_code == rem::code::Ready) {
        if (key.mnemonic == input::keymap::TAB) {
            return focus_next();
        }
        if (key.mnemonic == input::keymap::SHIFT_TAB) {
            return focus_previous();
        }
    }
    return false;
}

bool desktop::dispatch_event(event& ev) {
    if (!ev) {
        return false;
    }
    if (ev.is_resize()) {
        return handle_resize(ev);
    }
    if (ev.is_mouse()) {
        return handle_mouse(ev);
    }
    if (ev.is_kbhit() || ev.is_command() || ev.is_message()) {
        return handle_key(ev);
    }
    return false;
}

rem::code desktop::layout(const rect& available) {
    (void)available;
    for (object* obj : children()) {
        auto* child = dynamic_cast<widget*>(obj);
        if (!child || !child->is_visible() || !child->geometry()) {
            continue;
        }
        (void)child->layout(child->content_local_rect());
    }
    return rem::code::Ok;
}

rem::code desktop::layout() {
    if (!m_geometry) {
        return rem::code::Empty;
    }
    return layout(rect{0, 0, m_geometry.width, m_geometry.height});
}

void desktop::invalidate() {
    m_needs_compose = true;
    widget::invalidate();
}

void desktop::clear_surface() {
    if (!m_surface) {
        return;
    }
    m_surface->colors = colors();
    tcell blank{};
    blank = ' ';
    blank.set_colors(colors());
    for (auto& cell : m_surface->buffer) {
        cell.d = blank.d;
    }
    m_surface->dirty_areas.clear();
}

void desktop::composite_children() {
    if (!m_surface) {
        return;
    }
    const point desktop_origin = absolute_origin();
    const rect content = content_local_rect();
    const point content_origin{content.a.x, content.a.y};

    for (object* obj : children()) {
        auto* child = dynamic_cast<widget*>(obj);
        if (!child || !child->is_visible() || !child->geometry()) {
            continue;
        }

        if (auto* win = dynamic_cast<window*>(child)) {
            point origin = win->absolute_origin();
            origin.x -= desktop_origin.x;
            origin.y -= desktop_origin.y;
            (void)win->composite(*m_surface, origin);
        } else {
            const rect& g = child->geometry();
            const rect area{
                content_origin.x + g.a.x,
                content_origin.y + g.a.y,
                g.width,
                g.height
            };
            child->paint_tree(*m_surface, area);
        }
    }
}

void desktop::compute_dirty() {
    if (!m_surface) {
        return;
    }
    auto& surface_buffer = m_surface->buffer;
    const int w = m_surface->width;
    const int h = m_surface->height;
    m_surface->dirty_areas.clear();

    const bool same_dimensions = m_presented_width == w
        && m_presented_height == h
        && m_presented.size() == surface_buffer.size();

    if (!same_dimensions) {
        const rect full{0, 0, w, h};
        if (full) {
            m_surface->dirty_areas.push_back(full);
        }
    } else {
        for (int y = 0; y < h; ++y) {
            int run_start = -1;
            const auto row_offset = static_cast<std::size_t>(y) * static_cast<std::size_t>(w);
            for (int x = 0; x <= w; ++x) {
                bool changed = false;
                if (x < w) {
                    const auto index = row_offset + static_cast<std::size_t>(x);
                    changed = m_presented[index] != surface_buffer[index].d;
                }
                if (changed) {
                    if (run_start < 0) {
                        run_start = x;
                    }
                } else if (run_start >= 0) {
                    m_surface->dirty_areas.push_back(rect{run_start, y, x - run_start, 1});
                    run_start = -1;
                }
            }
        }
    }

    m_presented.resize(surface_buffer.size());
    for (std::size_t i = 0; i < surface_buffer.size(); ++i) {
        m_presented[i] = surface_buffer[i].d;
    }
    m_presented_width = w;
    m_presented_height = h;
}

rem::code desktop::compose() {
    const auto rc = ensure_surface();
    if (!m_surface || m_surface->width <= 0 || m_surface->height <= 0) {
        (void)rc;
        m_needs_compose = false;
        return rem::code::Empty;
    }

    const rect full{0, 0, m_surface->width, m_surface->height};
    clear_surface();
    paint(*m_surface, full, full);
    composite_children();
    compute_dirty();

    m_needs_compose = false;
    clear_dirty();
    return rem::code::Ok;
}

rem::code desktop::render(renderer& r) {
    if (m_needs_compose) {
        const auto rc = compose();
        if (rc != rem::code::Ok && rc != rem::code::Empty) {
            return rc;
        }
    }
    if (!m_surface || m_surface->dirty_areas.empty()) {
        return rem::code::Empty;
    }
    return r.render_dirty(*m_surface);
}

rem::code desktop::render_full(renderer& r) {
    if (m_needs_compose) {
        const auto rc = compose();
        if (rc != rem::code::Ok && rc != rem::code::Empty) {
            return rc;
        }
    }
    if (!m_surface || m_surface->width <= 0 || m_surface->height <= 0) {
        return rem::code::Empty;
    }
    const auto rc = r.render_full(*m_surface);
    if (rc == rem::code::Ok) {
        m_surface->dirty_areas.clear();
    }
    return rc;
}

rem::code desktop::run(event_loop& loop, renderer& r) {
    const auto initial = render(r);
    if (initial != rem::code::Ok && initial != rem::code::Empty) {
        return initial;
    }
    return loop.run([this, &r](event& ev) {
        (void)dispatch_event(ev);
        const auto rc = render(r);
        return rc != rem::code::Failed;
    });
}

} // namespace sl::tui
