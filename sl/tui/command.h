//
// Created by bretzelus on 25/08/2026.
//

////////////////////////////////////////////////////////////////////////////////////////////
//   Copyright (C) ...,2025,... by Serge Lussier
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

#include <sl/log.h>

namespace sl::tui {
class command {
public:
    enum value : u32 {
        None,
        EXIT,
        OPEN,
        CLOSE,
        SAVE,
        CANCEL,
        DISMISS,
        CONTEXT_MENU,
        BEGIN,
        END,
        SHOW,
        OK,
        COPY,
        CUT,
        PASTE,
        SELECT_ALL,
        UNDO,
        REDO,
        SEARCH,
        FIND,
        REPLACE,
        HIDE,
        ACCEPT,
        REJECT,
        START,
        REFRESH,
        MINIMIZE,
        MAXIMIZE,
        FULLSCREEN,
        UNDOCK,
        RESTORE,
        TOGGLE_FULLSCREEN,
        TOGGLE_MINIMIZE,
        TOGGLE_MAXIMIZE,
        TOGGLE_RESTORE,
        TOGGLE_TRAY,
        TOGGLE_ALWAYS_ON_TOP,
        TOGGLE_TOPMOST,
        TOGGLE_SHOW_GLYPHS,
        TOGGLE_SHOW_TITLE,
        TOGGLE_SHOW_STATUS,
        TOGGLE_SHOW_TOOLBAR,
        TOGGLE_SHOW_NAVIGATION,
        TOGGLE_SHOW_SIDEBAR,
        TOGGLE_SHOW_MESSAGES,
        TOGGLE_SHOW_TASKBAR,
        TOGGLE_SHOW_BORDERS,
        TOGGLE_SHOW_SCROLLBARS,
        TOGGLE_SHOW_PINNED,
        //...
    }cmd{command::None};
    value val{command::None};
    std::string name{};
    command() = default;
    command(value val) : cmd(val){}
    command(value val, std::string cname) : cmd(val), name(std::move(cname)){}
    static std::string_view command_name(value val);

    static rem::code register_command(command&& cmd);
    using list = std::vector<command>;

    static list commands;
    static command* find(value val);

};
} // namespace sl::tui

