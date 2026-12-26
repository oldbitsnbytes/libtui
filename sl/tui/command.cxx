#include <sl/tui/command.h>



namespace sl::tui {

command::list command::commands = {
    {None, "None"},
    {EXIT, "EXIT"},
    {OPEN, "OPEN"},
    {CLOSE, "CLOSE"},
    {SAVE, "SAVE"},
    {CANCEL, "CANCEL"},
    {DISMISS, "DISMISS"},
    {CONTEXT_MENU, "CONTEXT_MENU"},
    {BEGIN, "BEGIN"},
    {END, "END"},
    {SHOW, "SHOW"},
    {OK, "OK"},
    {COPY, "COPY"},
    {CUT, "CUT"},
    {PASTE, "PASTE"},
    {SELECT_ALL, "SELECT_ALL"},
    {UNDO, "UNDO"},
    {REDO, "REDO"},
    {SEARCH, "SEARCH"},
    {FIND, "FIND"},
    {REPLACE, "REPLACE"},
    {HIDE, "HIDE"},
    {ACCEPT, "ACCEPT"},
    {REJECT, "REJECT"},
    {START, "START"},
    {REFRESH, "REFRESH"},
    {MINIMIZE, "MINIMIZE"},
    {MAXIMIZE, "MAXIMIZE"},
    {FULLSCREEN, "FULLSCREEN"},
    {UNDOCK, "UNDOCK"},
    {RESTORE, "RESTORE"},
    {TOGGLE_FULLSCREEN, "TOGGLE_FULLSCREEN"},
    {TOGGLE_MINIMIZE, "TOGGLE_MINIMIZE"},
    {TOGGLE_MAXIMIZE, "TOGGLE_MAXIMIZE"},
    {TOGGLE_RESTORE, "TOGGLE_RESTORE"},
    {TOGGLE_TRAY, "TOGGLE_TRAY"},
    {TOGGLE_ALWAYS_ON_TOP, "TOGGLE_ALWAYS_ON_TOP"},
    {TOGGLE_TOPMOST, "TOGGLE_TOPMOST"},
    {TOGGLE_SHOW_GLYPHS, "TOGGLE_SHOW_GLYPHS"},
    {TOGGLE_SHOW_TITLE, "TOGGLE_SHOW_TITLE"},
    {TOGGLE_SHOW_STATUS, "TOGGLE_SHOW_STATUS"},
    {TOGGLE_SHOW_TOOLBAR, "TOGGLE_SHOW_TOOLBAR"},
    {TOGGLE_SHOW_NAVIGATION, "TOGGLE_SHOW_NAVIGATION"},
    {TOGGLE_SHOW_SIDEBAR, "TOGGLE_SHOW_SIDEBAR"},
    {TOGGLE_SHOW_MESSAGES, "TOGGLE_SHOW_MESSAGES"},
    {TOGGLE_SHOW_TASKBAR, "TOGGLE_SHOW_TASKBAR"},
    {TOGGLE_SHOW_BORDERS, "TOGGLE_SHOW_BORDERS"},
    {TOGGLE_SHOW_SCROLLBARS, "TOGGLE_SHOW_SCROLLBARS"},
    {TOGGLE_SHOW_PINNED, "TOGGLE_SHOW_PINNED"},
    };

command * command::find(value val) {
    if (val < commands.size()) {
        return &commands[val];
    }
    return nullptr;
}


std::string_view command::command_name(value val) { return commands[val].name; }

rem::code command::register_command(command &&cmd) {
    if (cmd.cmd < commands.size()) {
        return rem::Rejected;
    }
    command::commands.emplace_back(std::move(cmd));
    return rem::Accepted;
}
} // namespace sl::tui