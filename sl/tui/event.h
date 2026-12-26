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
#include <sl/exports.h>
#include <sl/tui/tcio/keymap.h>
#include <sl/tui/tcio/mouse.h>
#include <sl/tui/command.h>
#include <any>

namespace sl::tui {


class event {

public:
    using value    = Integers::u32;
    using list     = std::vector<event>;
    using iterator = list::iterator;

    enum  type_enum : value { ev_kbhit, ev_mouse, ev_command, ev_message, ev_resize, ev_none } type{event::ev_none};


    struct message{};
    struct resize{ int width{0}; int height{0}; };
    struct nul{};
    explicit event(input::keymap const& key);
    explicit event(input::mouse m);
    explicit event(command::value cmd);
    explicit event(resize rz);

    event() = default;
    ~event() = default;

    explicit operator bool() const { return type != event::ev_none; }
    std::pair<rem::code, input::keymap>   get_key_data();
    std::pair<rem::code, input::mouse>   get_mouse_data();
    std::pair<rem::code, command> get_command_data();
    std::pair<rem::code, message> get_message_data();
    std::pair<rem::code, resize>  get_resize_data();

    [[nodiscard]] bool is_kbhit() const { return type   == event::ev_kbhit; }
    [[nodiscard]] bool is_mouse() const { return   type == event::ev_mouse; }
    [[nodiscard]] bool is_command() const { return type == event::ev_command; }
    [[nodiscard]] bool is_message() const { return type == event::ev_message; }
    [[nodiscard]] bool is_resize() const { return  type == event::ev_resize; }



    void    clear();

    template <typename T> [[nodiscard]] bool is() const {
        if constexpr (std::is_same_v<T, input::keymap>) return is_kbhit();
        if constexpr (std::is_same_v<T, input::mouse>) return is_mouse();
        //if constexpr (std::is_same_v<T, command>) return is_command();
        if constexpr (std::is_same_v<T, message>) return is_message();
        if constexpr (std::is_same_v<T, resize>) return is_resize();
        return false;
    }

    static std::string type_name(event::type_enum event_type);
    //private:
    std::any    event_data{};
    static std::pair<rem::code, event> parse_input(tui::console::cin& cinput);

    static std::pair<rem::code, event> parse_key_input(tui::console::cin& cinput);
    static std::pair<rem::code, event> parse_mouse_input(tui::console::cin& cinput);

private:
};

} // namespace sl::tui


