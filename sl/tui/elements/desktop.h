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

#include <sl/tui/elements/widget.h>
#include <sl/tui/elements/window.h>
#include <memory>
#include <string>
#include <vector>

namespace sl::tui {

struct console;
class event;
class event_loop;
class renderer;

/// Root compositor of a libtui application.
///
/// A desktop is the root widget of the UI tree. It owns the main surface (a
/// canvas sized to the console/desktop geometry), the ordered list of top-level
/// windows (z-order is the object children order, back to front), the keyboard
/// focus and the active window.
///
/// Unlike the old ncurses "screen", desktop is completely standalone and only
/// relies on libsl/std. Main thread owns all UI state: compose()/render()/event
/// dispatch must be called from that thread. Worker threads (renderer pool) only
/// encode rows into private buffers and never touch the widget tree.
///
/// Typical use:
/// @code
///   desktop dt({80, 24});
///   auto* win = dt.create_window("main", rect{2, 1, 40, 12});
///   ...
///   dt.dispatch_event(ev);
///   dt.render(renderer);
/// @endcode
class desktop : public widget {
    CLASSNAME_DERIVED(desktop)
public:
    desktop();
    explicit desktop(std::string id);
    desktop(const dim& size, std::string id = "desktop");
    ~desktop() override;

    // ----- root surface / geometry ----------------------------------------
    /// Resizes the desktop and its root surface to @p size (origin is always 0,0).
    rem::code resize(const dim& size);
    /// Uses the current dimensions of @p con (does not call con.sync_geometry()).
    rem::code sync_geometry(const console& con);
    /// Desktop coordinates are always rooted at (0,0); x/y of @p r are ignored.
    rem::code set_geometry(const rect& r) override;
    [[nodiscard]] const rect& bounds() const noexcept { return geometry(); }

    [[nodiscard]] canvas& surface();
    [[nodiscard]] const canvas& surface() const;
    [[nodiscard]] bool has_surface() const noexcept { return m_surface != nullptr; }

    // ----- window management (direct children of the desktop) --------------
    /// Allocates a window owned by the desktop and appends it on top of the z-order.
    [[nodiscard]] window* create_window(std::string id, const rect& bounds);
    /// Attaches @p win to this desktop (re-parenting if needed) and puts it on top.
    /// The desktop becomes owner of @p win; on failure ownership is unchanged.
    rem::code add_window(window* win);
    /// Removes @p win from the tree without deleting it (ownership returned to caller).
    rem::code detach_window(window* win);
    /// Detaches and deletes an owned window, updating focus/active references.
    rem::code destroy_window(window* win);
    /// Brings a direct child window to the top of the z-order.
    rem::code raise_window(window* win);
    /// Sends a direct child window to the back of the z-order.
    rem::code lower_window(window* win);
    /// Politique de bornage interactive des fenêtres : au moins ce nombre de
    /// colonnes de la fenêtre restent visibles sur le bureau lors d'un déplacement.
    static constexpr int kClampMinVisibleColumns = 8;
    /// Dimensions minimales autorisées pour une fenêtre redimensionnée.
    static constexpr int kClampMinWindowWidth = 1;
    static constexpr int kClampMinWindowHeight = 1;

    /// Clampe la position du coin haut-gauche d'une fenêtre de @p size.
    /// Quand la fenêtre tient dans le bureau, elle est entièrement contenue.
    /// Si elle est surdimensionnée (ou le bureau rétréci), le clamp garantit
    /// que sa première ligne (barre de titre future) et au moins
    /// kClampMinVisibleColumns colonnes restent accessibles. Méthode pure.
    [[nodiscard]] point clamp_window_position(const point& position, const dim& size) const;
    /// Clampe une taille de fenêtre dans [minimum, dimensions du bureau].
    [[nodiscard]] dim   clamp_window_size(const dim& size) const;

    rem::code move_window(window* win, const point& position);
    rem::code resize_window(window* win, const dim& size);

    /// Direct child windows in z-order (back to front).
    [[nodiscard]] std::vector<window*> windows() const;
    /// Topmost visible window containing the absolute point @p p, or nullptr.
    [[nodiscard]] window* window_at(const point& p) const;
    /// Topmost visible window, or nullptr.
    [[nodiscard]] window* top_window() const;
    /// Enclosing window of @p w (walks parents), or nullptr.
    [[nodiscard]] window* window_of(widget* w) const;
    [[nodiscard]] const window* window_of(const widget* w) const;
    [[nodiscard]] window* active_window() const noexcept { return m_active; }

    // ----- focus / activation ---------------------------------------------
    /// Focuses @p w. @p w must be a visible, enabled, focusable descendant of
    /// the desktop; focusing a widget also makes its window active.
    rem::code focus(widget* w);
    void clear_focus();
    [[nodiscard]] widget* focused_widget() const noexcept { return m_focused; }
    [[nodiscard]] bool is_focus_within(const widget* w) const;
    /// Cycles focus through visible/enabled/focusable descendants.
    [[nodiscard]] bool focus_next();
    [[nodiscard]] bool focus_previous();
    /// Activates @p win (clears focus if it belonged to another window).
    rem::code activate_window(window* win, bool raise = true);

    // ----- events ----------------------------------------------------------
    /// Dispatches an event: resize -> desktop; mouse -> hit-test + activation +
    /// focus + bubbling; keyboard/command/message -> focused chain.
    /// Returns true if consumed.
    bool dispatch_event(event& ev);
    bool handle_mouse(event& ev);
    bool handle_key(event& ev);
    bool handle_resize(event& ev);

    // ----- layout / composition / rendering --------------------------------
    rem::code layout(const rect& available) override;
    rem::code layout();

    /// Repaints the desktop background and composites all children into the
    /// root surface in z-order, then computes minimal dirty rectangles.
    rem::code compose();

    /// Composes if needed, then renders dirty areas via @p r (consuming them).
    rem::code render(renderer& r);
    /// Composes if needed, then renders the whole surface via @p r.
    rem::code render_full(renderer& r);

    /// Runs @p loop on the main thread: dispatches events and renders dirty
    /// areas after each event. Stops when the loop ends or rendering fails.
    rem::code run(event_loop& loop, renderer& r);

    void invalidate() override;
    [[nodiscard]] bool needs_compose() const noexcept { return m_needs_compose; }

private:
    void apply_desktop_flags();
    rem::code ensure_surface();
    void clear_surface();
    void composite_children();
    void compute_dirty();
    /// Re-clampe la position de toutes les fenêtres directes après un changement
    /// de dimensions du bureau (un terminal rétréci peut les rendre inaccessibles).
    void clamp_windows_to_bounds();
    void forget_widget_refs(const widget* subtree_root);
    void collect_focusable(widget* w, std::vector<widget*>& out) const;
    [[nodiscard]] bool is_descendant(const widget* w) const;
    [[nodiscard]] bool is_effectively_visible_enabled(const widget* w) const;

    // ----- déplacement interactif des fenêtres (souris) --------------------
    /// Démarre un drag de @p win avec le décalage curseur/origine courante.
    void begin_window_drag(window* win, const point& absolute);
    /// Déplace la fenêtre draguée jusqu'à @p absolute (position clampée).
    void update_window_drag(const point& absolute);
    /// Termine le drag en cours (la position reste celle du dernier update).
    void end_window_drag();
    /// Vrai si un widget focusable (contrôle interactif) se trouve entre la
    /// cible @p target et sa fenêtre @p win (ex. boutons de barre de titre) :
    /// dans ce cas le clic ne doit pas démarrer un déplacement de fenêtre.
    [[nodiscard]] bool is_interactive_caption_press(widget* target, const window* win) const;

    std::unique_ptr<canvas> m_surface{};
    /// Snapshot of the last presented cell bits (tcell::d), used to compute
    /// minimal dirty rectangles without copying tcell objects (their copy
    /// assignment mutates attributes).
    std::vector<u32> m_presented{};
    int m_presented_width{0};
    int m_presented_height{0};
    bool m_needs_compose{true};
    window* m_active{nullptr};
    widget* m_focused{nullptr};

    /// État du déplacement souris d'une fenêtre (presse barre de titre).
    struct window_drag_state {
        window* win{nullptr};
        point grab_offset{0, 0};
        bool active{false};
    } m_drag{};
};

} // namespace sl::tui
