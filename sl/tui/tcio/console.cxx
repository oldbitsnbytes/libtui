//
// Created by bretzelus on 2026-07-22.
//

#include <sl/tui/tcio/console.h>




namespace sl::tui {
rem::code console::save_screen() {
    ::write(STDOUT_FILENO, console::SaveScreen, std::strlen(console::SaveScreen));
    return rem::Complete;
}

rem::code console::restore_screen() {
    ::write(STDOUT_FILENO, console::RestoreScreen, std::strlen(console::RestoreScreen));
    return rem::code::Ok;
}

// console::terminal(int w, int h) {
//     resize(w, h);
// }

console::~console() {
    restore_screen();
    mouse(false);


}

rem::code console::begin() {

    tcgetattr(STDIN_FILENO, &original_settings);
    log::debug << rem::this_location() << log::eol;
    new_settings = original_settings;

    new_settings.c_iflag &= ~(BRKINT | PARMRK | ISTRIP | IGNCR | IXON );
    new_settings.c_oflag &= ~OPOST;
    new_settings.c_cflag |= (CS8);
    new_settings.c_cflag &= ~PARENB;
    new_settings.c_lflag &= ~(ICANON | ECHO | IEXTEN | TOSTOP | ECHONL);
    new_settings.c_cc[VMIN] = 0;
    new_settings.c_cc[VTIME] = 1;
    new_settings.c_cc[VSTART] = 0;
    new_settings.c_cc[VSTOP] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_settings);

    //    ::signal(SIGWINCH, &winch_signal); // --> Must be Handled in the thread/proc/ env

    set_cursor_visibility(cursor_visibility::invisible);
    sync_geometry();
    mouse();
    //save_screen();

    return rem::code::Complete;
}


// void console::resize(int w, int h) {
//     log::fatal << rem::Loc << log::eol;
//     log::write << "This instance of terminal is not resizable." << log::eol;
// }

void console::clear() {
    ::write(STDOUT_FILENO, console::Cls, std::strlen(console::Cls));
}

void console::home() {
    write(STDOUT_FILENO, "\x1b[H", 3);
}


rem::code console::set_cursor(point _pt) {
    auto str = std::format(console::CursorXY, _pt.x, _pt.y);
    ::write(STDOUT_FILENO, str.c_str(), str.length());
    return rem::code::Accepted;
}

rem::code console::set_cursor_shape(caret_shapes _shape) {
    auto str = std::format(console::SetCursorShape, (int)_shape);
    ::write(STDOUT_FILENO, str.c_str(), str.length());
    return rem::code::Complete;
}

rem::code console::set_cursor_visibility(cursor_visibility _visibility) {
    auto str=std::vector{console::CaretON, console::CaretOFF}[_visibility];
    ::write(STDOUT_FILENO, str, std::strlen(str));
    return rem::code::Complete;
}


// rem::code console::set_viewport(rect _rect) {
// }

rem::code console::sync_geometry() {
    auto _ = log::enter("console::sync_geometry");
    winsize win{};
    ioctl(fileno(stdout), TIOCGWINSZ, &win);
    if((!win.ws_col)||(!win.ws_row)) {
        log::error << "console::sync_geometry : " << color::Hotpink3 << "termina has no geometry!?" << color::R << log::eol;
        return rem::Invalid;
    }

    // Le constructeur rect(point, point) est inclusif (b = ws_col) et ajoutait
    // donc une colonne/ligne fantôme : le renderer écrivait hors du terminal.
    cwindow = rect{0, 0, static_cast<int>(win.ws_col), static_cast<int>(win.ws_row)};

    // debug or info:
    log::info << rem::this_location() << log::eol;
    log::write << color::Lime << *cwindow << color::R << log::eol;

    return rem::Complete;
}

rem::code console::set_title(std::string _title) {
    auto title = std::format(console::SetTitle, _title);
    ::write(STDOUT_FILENO, title.c_str(), title.length());
    return rem::code::Done;
}

void console::mouse(bool _enable) {
    if (_enable) {
        write(STDOUT_FILENO, console::MouseON, std::strlen(console::MouseON));
        return;
    }
    write(STDOUT_FILENO, console::MouseOFF, std::strlen(console::MouseOFF));
}


rem::code console::end() {
    log::info << rem::Loc  << log::eol;
    //restore_screen();
    mouse(false);
    set_cursor_visibility(cursor_visibility::visible);

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_settings);

    return rem::code::Complete;
}
} // namespace sl::tui
