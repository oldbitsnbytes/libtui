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
#include <sl/tui/tcio/console.h>
namespace sl::input {
struct mouse {

        ///////////////////////////////////////////////////////////////////////////////////////
    /// \brief BUTTON_UP
    /// ex.: button.left == mouse::BUTTON_UP;
    static constexpr u8 BUTTON_UP = 0;
    ///////////////////////////////////////////////////////////////////////////////////////
    /// \brief BUTTON_PRESSED
    /// ex.: button.left == BUTTON_PRESSED;
    static constexpr u8 BUTTON_PRESSED = 3;
    ///////////////////////////////////////////////////////////////////////////////////////
    /// \brief BUTTON_DOWN
    /// ex.: button.left == mouse::BUTTON_DOWN;
    static constexpr u8 BUTTON_DOWN = 1;
    ///////////////////////////////////////////////////////////////////////////////////////
    /// \brief BUTTON_RELEASE
    /// ex : button.left == BUTTON_RELEASE;
    static constexpr u8 BUTTON_RELEASE = 2;

    enum class wheel : u8
    {
        none,
        up,
        down,
        left,
        right
    };

    //mouse(){}
    //~mouse(){}

    // mouse(const mouse&);
    // mouse(mouse&&) noexcept;
    //
    // mouse& operator=(const mouse& aMouse);
    // mouse& operator=(mouse&& aMouse) noexcept;

    struct Buttons
    {
        u8 Left  : 2; // 0 = up; 1 = down; 2 = pressed event; 3 = released event;
        u8 Mid   : 2; // 0 = up; 1 = down; 2 = pressed event; 3 = released event;
        u8 Right : 2; // 0 = up; 1 = down; 2 = pressed event; 3 = released event;
        u8 B4    : 2;
        u8 B5    : 2;
        u8 B6    : 2;
        u8 St    : 2; // 0: noevent; 1: pressed; 2: released;
    }Button{0,0,0};

    struct
    {
        u8 Shift :1;
        u8 Alt   :1;
        u8 Win   :1;
    }State{0,0,0};

    point Pos;
    point DXY;

    [[nodiscard]] bool Left   () const {return Button.Left;}
    [[nodiscard]] bool Middle () const {return Button.Mid;}
    [[nodiscard]] bool Right  () const {return Button.Right;}
    [[nodiscard]] bool has_button() const { return Left() || Middle() || Right(); }
    [[nodiscard]] bool is_wheel() const { return Wheel != wheel::none; }

    mouse& operator & (const mouse& mev);
    static std::pair<rem::code, mouse> parse(tui::console::cin& _bytes);
    static mouse Mev;
    operator bool();
    std::string operator()() const;
    static std::string DirectionArrow(point xy);
    bool Pressed = false;
    bool Moved = false;
    wheel Wheel{wheel::none};
private:
    static std::pair<rem::code, mouse>  parse(bool arel, std::vector<int> args_);
};
} // namespace sl::input


