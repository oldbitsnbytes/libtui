#include "playground.h"

#include <sl/log.h>
#include <sl/tui/elements/widget.h>
#include <sl/tui/event.h>
#include <sl/tui/tcio/canvas.h>
#include <sl/tui/tcio/keymap.h>

#include <format>
#include <string>
#include <string_view>
#include <utility>

using namespace sl;
using namespace sl::tui;

namespace {

const char* wheel_name(input::mouse::wheel wheel) noexcept {
    switch (wheel) {
        case input::mouse::wheel::up:    return "up";
        case input::mouse::wheel::down:  return "down";
        case input::mouse::wheel::left:  return "left";
        case input::mouse::wheel::right: return "right";
        case input::mouse::wheel::none:  break;
    }
    return "none";
}

} // namespace

/// Widget de démonstration du palier : création, dessin via canvas::painter,
/// mise à jour par invalidation et rendu à travers la chaîne application.
class playground_widget : public sl::tui::widget {
public:
    playground_widget(object* parent, std::string id, std::string text)
        : widget(parent, std::move(id)), m_text(std::move(text)) {
        set_colors({color::Black, color::Cyan});
    }

    void update() {
        auto _ = log::enter("playground_widget::update");
        ++m_count;
        m_text = std::format("playground widget - update #{}", m_count);
        invalidate();
        log::info << "playground_widget: invalidated (" << m_text << ")" << log::eol;
    }

    void paint(canvas& target, const rect& area, const rect& clip) override {
        auto _ = log::enter("playground_widget::paint");
        if (!clip) {
            log::debug << "playground_widget: empty clip, nothing to paint" << log::eol;
            return;
        }

        auto [rc, painter] = target.new_painter(clip);
        (void)rc;
        painter << m_colors;
        painter.clear();

        // Le painter est ancré sur `clip` : convertir la géométrie du widget
        // (exprimée dans le canvas cible) en coordonnées locales au clip, sans
        // quoi le cadre et le texte se décaleraient dès que le widget est
        // partiellement clippé.
        const point clip_origin{clip.a.x, clip.a.y};
        painter << rect{
            area.a.x - clip_origin.x,
            area.a.y - clip_origin.y,
            area.width,
            area.height
        };

        const point text_abs{area.a.x + 1, area.a.y + 1};
        int text_x = text_abs.x - clip_origin.x;
        const int text_y = text_abs.y - clip_origin.y;
        std::size_t skip = 0;
        if (text_x < 0) {
            skip = static_cast<std::size_t>(-text_x);
            text_x = 0;
        }
        if (text_y >= 0 && text_y < painter.geometry.height
            && text_x < painter.geometry.width
            && skip < m_text.size()) {
            // Ne pas laisser l'écriture row-major déborder sur la ligne
            // suivante lorsque le clip coupe le texte à droite.
            const auto available = static_cast<std::size_t>(
                painter.geometry.width - text_x);
            painter << point{text_x, text_y};
            painter << std::string_view(m_text).substr(skip, available);
        }
        target.release_painter(painter);

        log::debug << "playground_widget: painted area=" << area.ToString()
                   << " clip=" << clip.ToString() << log::eol;
    }

private:
    std::string m_text;
    int m_count{0};
};

playground::playground()
    : sl::tui::application("playground", {}, {}) {}

rem::code playground::setup() {
    auto _ = log::enter("playground::setup");
    m_widget = new playground_widget(&desktop(), "playground_widget", "playground widget - created");
    const auto rc = m_widget->set_geometry(rect{4, 2, 34, 6});
    log::info << "playground: widget created geometry=" << m_widget->geometry().ToString()
              << " rc=" << rc << log::eol;
    return rc == rem::code::Rejected ? rc : rem::code::Ok;
}

bool playground::on_event(sl::tui::event& ev) {
    auto _ = log::enter("playground::on_event");
    if (ev.is_kbhit()) {
        const auto [code, key] = ev.get_key_data();
        if (code == rem::code::Ready) {
            log::info << "playground: key pressed: " << key() << log::eol;
            if (key.mnemonic == input::keymap::CHARACTER && key.kcode == 'q') {
                request_quit();
                return true;
            }
            if (m_widget) {
                m_widget->update();
            }
            return true;
        }
    }

    if (ev.is_mouse()) {
        const auto [code, mev] = ev.get_mouse_data();
        if (code == rem::code::Ready) {
            log::info << "playground: mouse event: pos=" << mev.Pos.str()
                      << " dxy=" << mev.DXY.str()
                      << " buttons=L" << static_cast<int>(mev.Button.Left)
                      << " M" << static_cast<int>(mev.Button.Mid)
                      << " R" << static_cast<int>(mev.Button.Right)
                      << " pressed=" << (mev.Pressed ? "true" : "false")
                      << " motion=" << (mev.Moved ? "true" : "false")
                      << " wheel=" << wheel_name(mev.Wheel)
                      << " state=S" << static_cast<int>(mev.State.Shift)
                      << " A" << static_cast<int>(mev.State.Alt)
                      << " W" << static_cast<int>(mev.State.Win)
                      << log::eol;
        }
    }

    return sl::tui::application::on_event(ev);
}
