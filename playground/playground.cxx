#include "playground.h"

#include <sl/log.h>

playground::playground()
    : sl::tui::application("playground", {}, {}) {}

bool playground::on_event(sl::tui::event& ev) {
    auto _ = log::enter("playground::on_event");
    if (ev.is_kbhit()) {
        const auto [code, key] = ev.get_key_data();
        if (code == rem::code::Ready) {
            log::info << "playground: key pressed: " << key() << log::eol;
            request_quit();
            return true;
        }
    }

    return sl::tui::application::on_event(ev);
}
