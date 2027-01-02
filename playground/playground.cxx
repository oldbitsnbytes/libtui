#include "playground.h"

#include <sl/log.h>
#include <sl/tui/elements/input_field.h>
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

    /// Affiche un message arbitraire (ex. la valeur soumise par l'input_field).
    void show_message(std::string message) {
        auto _ = log::enter("playground_widget::show_message");
        m_text = std::move(message);
        invalidate();
        log::info << "playground_widget: message (" << m_text << ")" << log::eol;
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
    const auto rc = m_widget->set_geometry(rect{4, 2, 40, 6});
    log::info << "playground: widget created geometry=" << m_widget->geometry().ToString()
              << " rc=" << rc << log::eol;

    // Palier input_field : un champ de saisie mono-ligne en coexistence avec
    // le widget de démonstration. Il démarre non focalisé : Tab ou un clic
    // gauche lui donne le focus, Entrée soumet la valeur, Échap le retire.
    m_input = new input_field(&desktop(), "playground_input");
    const auto input_rc = m_input->set_geometry(rect{4, 9, 70, 1});
    m_input->set_placeholder("Tab: focus | tapez votre texte | Entree: soumettre | Echap: annuler");
    m_input->set_max_length(120);
    m_input->set_on_submit([this](input_field& field) {
        log::info << "playground: input submit: " << field.text() << log::eol;
        if (m_widget) {
            m_widget->show_message(std::format("submit: {}", field.text()));
        }
    });
    m_input->set_on_cancel([this](input_field&) {
        desktop().clear_focus();
        log::info << "playground: input cancel -> focus cleared" << log::eol;
    });
    log::info << "playground: input_field created geometry="
              << m_input->geometry().ToString() << " rc=" << input_rc << log::eol;

    // Second champ : mot de passe masqué. Tab fait naviguer entre les deux
    // contrôles focusables (le widget de démo ne l'est pas).
    m_password = new input_field(&desktop(), "playground_password");
    const auto password_rc = m_password->set_geometry(rect{4, 11, 34, 1});
    m_password->set_placeholder("Mot de passe (Tab pour changer)");
    m_password->set_password(true);
    m_password->set_max_length(64);
    m_password->set_on_submit([this](input_field& field) {
        // Ne pas journaliser/afficher le secret : seulement sa longueur.
        log::info << "playground: password submitted (" << field.length()
                  << " chars)" << log::eol;
        if (m_widget) {
            m_widget->show_message(
                std::format("password: {} chars", field.length()));
        }
    });
    m_password->set_on_cancel([this](input_field&) {
        desktop().clear_focus();
        log::info << "playground: password cancel -> focus cleared" << log::eol;
    });
    log::info << "playground: password input_field created geometry="
              << m_password->geometry().ToString() << " rc=" << password_rc
              << log::eol;

    return rc == rem::code::Rejected ? rc : rem::code::Ok;
}

bool playground::on_event(sl::tui::event& ev) {
    auto _ = log::enter("playground::on_event");
    if (ev.is_kbhit()) {
        const auto [code, key] = ev.get_key_data();
        if (code == rem::code::Ready) {
            log::info << "playground: key pressed: " << key() << log::eol;

            // Ctrl+Q reste le raccourci de sortie global, même pendant la saisie.
            if (key.mnemonic == input::keymap::CTRL_Q) {
                request_quit();
                return true;
            }

            // q reste saisissable dans n'importe quel champ de saisie focalisé
            // (texte ou mot de passe) ; hors champ, q quitte l'application.
            const bool input_focused =
                dynamic_cast<input_field*>(desktop().focused_widget()) != nullptr;

            // 'q' ne quitte que lorsque le champ de saisie ne capture pas les
            // frappes : ainsi la lettre 'q' reste saisissable dans le champ.
            if (!input_focused
                && key.mnemonic == input::keymap::CHARACTER
                && key.kcode == 'q') {
                request_quit();
                return true;
            }

            // Route la touche vers le desktop : champ focalisé (édition),
            // Tab/Shift+Tab (focus), ou bubbling vers les parents.
            const bool consumed = sl::tui::application::on_event(ev);

            // Comportement du palier précédent : quand aucun contrôle
            // interactif n'a consommé la touche, le widget de démo réagit.
            if (!consumed && m_widget) {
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
