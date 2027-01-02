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
#include <map>
#include <sl/tui/tcio/console.h>

namespace sl::input {
struct keymap {
        enum key : Integers::u8
    {
        ARROW_UP              ,
        ARROW_DOWN            ,
        ARROW_LEFT            ,
        ARROW_RIGHT           ,
        ENTER                 ,
        ESCAPE                ,
        BACKSPACE             ,
        HOME                  ,
        END                   ,
        PAGE_UP               ,
        PAGE_DOWN             ,
        INSERT                ,
        DELETE                ,
        TAB                   ,
        F1                    ,
        F2                    ,
        F3                    ,
        F4                    ,
        F5                    ,
        F6                    ,
        F7                    ,
        F8                    ,
        F9                    ,
        F10                   ,
        F11                   ,
        F12                   ,
        SHIFT_ARROW_UP        ,
        SHIFT_ARROW_DOWN      ,
        SHIFT_ARROW_LEFT      ,
        SHIFT_ARROW_RIGHT     ,
        SHIFT_END             ,
        SHIFT_HOME            ,
        SHIFT_PAGE_UP         ,
        SHIFT_PAGE_DOWN       ,
        SHIFT_F1              ,
        SHIFT_F2              ,
        SHIFT_F3              ,
        SHIFT_F4              ,
        SHIFT_F5              ,
        SHIFT_F6              ,
        SHIFT_F7              ,
        SHIFT_F8              ,
        SHIFT_F9              ,
        SHIFT_F10             ,
        SHIFT_F11             ,
        SHIFT_F12             ,
        SHIFT_TAB             ,
        SHIFT_ENTER           ,
        CTRL_PAGE_UP          ,
        CTRL_PAGE_DOWN        ,
        CTRL_DELETE           ,
        CTRL_END              ,
        CTRL_ARROW_LEFT       ,
        CTRL_ARROW_RIGHT      ,
        CTRL_ARROW_UP         ,
        CTRL_ARROW_DOWN       ,
        CTRL_HOME             ,
        CTRL_INSERT           ,
        CTRL_Q                ,
        CTRL_S                ,
        CTRL_V                ,
        CTRL_BACKSPACE        ,
        CTRL_F8               ,
        ALT_ARROW_LEFT        ,
        ALT_ARROW_RIGHT       ,
        ALT_ARROW_UP          ,
        ALT_ARROW_DOWN        ,
        SHIFT_CTRL_ARROW_LEFT ,
        SHIFT_CTRL_ARROW_RIGHT,
        SHIFT_CTRL_ARROW_UP   ,
        SHIFT_CTRL_ARROW_DOWN ,
        SHIFT_CTRL_DEL        ,
        SHIFT_CTRL_HOME       ,
        SHIFT_ALT_ARROW_LEFT  ,
        SHIFT_ALT_ARROW_RIGHT ,
        SHIFT_ALT_ARROW_UP    ,
        SHIFT_ALT_ARROW_DOWN  ,
        SHIFT_ALT_END         ,
        SHIFT_ALT_HOME        ,
        SHIFT_ALT_PAGE_UP     ,
        SHIFT_ALT_PAGE_DOWN   ,
        CTRL_ALT_ARROW_LEFT   ,
        CTRL_ALT_ARROW_RIGHT  ,
        CTRL_ALT_ARROW_UP     ,
        CTRL_ALT_ARROW_DOWN   ,
        CHARACTER             ,
        NO_KEY,
    };
    struct bits
    {
        u8 shift : 1;
        u8 ctrl  : 1;
        u8 alt   : 1;
        u8 sup   : 1;
    }state{0,0,0,0};

    keymap::key mnemonic{keymap::NO_KEY};
    u64 kcode{0};
    static std::string name(keymap::key k);

    keymap() = default;
    ~keymap(){ ; }

    keymap(keymap::key k,  u64 c);
    std::string operator()() const;
    explicit operator bool() const{ return mnemonic != keymap::NO_KEY;};

    /// Vrai pour une saisie de caractère imprimable ou de contrôle issu du
    /// flux UTF-8 (par opposition aux touches spéciales encodées en CSI).
    [[nodiscard]] bool is_character() const noexcept { return mnemonic == keymap::CHARACTER; }
    /// Point de code Unicode associé à une touche `CHARACTER` (0 sinon).
    [[nodiscard]] u32 codepoint() const noexcept {
        return mnemonic == keymap::CHARACTER ? static_cast<u32>(kcode) : 0;
    }
    /// Encodage UTF-8 du caractère pour une touche `CHARACTER`, chaîne vide
    /// pour une touche spéciale. Un point de code invalide devient U+FFFD.
    [[nodiscard]] std::string utf8() const;

    //using database_map = std::map<keymap::key, keymap>;
    using names_db = std::map<u64,const char*>;

    using key_group = std::vector<keymap>;
    static key_group KDB;

    static keymap query(u64 Bytes);
    static keymap query(std::string_view KName);
    //rem::code assemble(cin& in); ///< cin::signal's slot/delegate.
    static std::pair<rem::code, keymap> parse(tui::console::cin& Bytes);

    static keymap none;

};

} // namespace sl::input

