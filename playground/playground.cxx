#include "playground.h"

#include <sl/log.h>
#include <sl/tui/elements/widget.h>
#include <sl/tui/event.h>
#include <sl/tui/tcio/canvas.h>
#include <sl/tui/tcio/keymap.h>

#include <format>
#include <string>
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
        painter << rect{0, 0, area.width, area.height};
        painter << point{1, 1};
        painter << m_text;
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
