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
#include <type_traits>

namespace sl::tui::bits {


enum class State: u32
{
    Null       = 0x00000000,
    Visible    = 0x00000001,
    Hidden     = 0x00000002,
    Enabled    = 0x00000004,
    Disabled   = 0x00000008,
    Focused    = 0x00000010,
    UnFocused  = 0x00000020,
    Selected   = 0x00000040,
    UnSelected = 0x00000080,
    Checked    = 0x00000100,
    UnChecked  = 0x00000200,
    Pressed    = 0x00000400,
    Released   = 0x00000800,
    Toggled    = 0x00001000,
    ToggledOn  = 0x00002000,
    ToggledOff = 0x00004000,
    Opened     = 0x00008000,
    Closed     = 0x00010000,
    Active     = 0x00020000,
    Inactive   = 0x00040000,
    DragBegin  = 0x00080000,
    DragEnd    = 0x00100000,
    DragOver   = 0x00200000,
    DragLeave  = 0x00400000,
    DragDrop   = 0x00800000,
    DragCancel = 0x01000000,
    DragEnter  = 0x02000000,
    // to be continued ...
};


enum class Justify: u32
{
    None,
    Left,
    Center,
    Right,
    Fill,
    Wrap,
    Top,
    Bottom,
};


enum class Anchor: u32
{
    None   = 0x00000000,
    Left   = 0x00000001,
    Right  = 0x00000002,
    Top    = 0x00000004,
    Bottom = 0x00000008,
    Center = 0x00000010,
    Width  = 0x00000020,
    Height = 0x00000040
    // to be continued ...
};


enum class Class:u64
{
    None           = 0x00000000,
    Child          = 0x00000001,
    TopLevel       = 0x00000002,
    Window         = 0x00000004,
    Dialog         = 0x00000008,
    Menu           = 0x00000010,
    ToolBar        = 0x00000020,
    StatusBar      = 0x00000040,
    Dock           = 0x00000080,
    ToolTip        = 0x00000100,
    Separator      = 0x00000200,
    GroupBox       = 0x00000400,
    Tab            = 0x00000800,
    Button         = 0x00001000,
    CheckBox       = 0x00002000,
    Radio          = 0x00004000,
    Edit           = 0x00008000,
    ComboBox       = 0x00010000,
    ListBox        = 0x00020000,
    ScrollBar      = 0x00040000,
    ProgressBar    = 0x00080000,
    Slider         = 0x00100000,
    TreeView       = 0x00200000,
    TableView      = 0x00400000,
    Canvas         = 0x00800000,
    Label          = 0x01000000,
    Image          = 0x02000000,
    Progress       = 0x04000000,
    TitleBar       = 0x08000000,
    ScrollArea     = 0x10000000,
    ScrollView     = 0x20000000,
    ScrollHBar     = 0x40000000,
    ScrollVBar     = 0x80000000,
    CloseButton    = 0x100000000,
    MinimizeButton = 0x200000000,
    MaximizeButton = 0x400000000,
    Boxed          = 0x800000000,
    Widget         = 0x1000000000,
    BorderBottom   = 0x2000000000,
    BorderTop      = 0x4000000000,
    BorderLeft     = 0x8000000000,
    BorderRight    = 0x10000000000,
    Desktop        = 0x20000000000

    // to be continued ...
};


enum class Direction : u32
{
    None  = 0x00000000,
    Up    = 0x00000001,
    Down  = 0x00000002,
    Left  = 0x00000004,
    Right = 0x00000008,
};

struct bitflags
{
    enum State     StateBits{0};
    enum Anchor    AnchorBits{0};
    enum Class     ClassBits{0};
    enum Direction DirectionBits{0};
    enum Justify   JustifyBits{0};

    bitflags() = default;

    bitflags& operator +(enum State st)
    {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) | static_cast<u32>(st));
        return *this;
    }


    bitflags& operator +(enum Justify j)
    {
        JustifyBits = static_cast<Justify>(static_cast<u32>(j) | static_cast<u32>(JustifyBits));
        return *this;
    }


    bitflags& operator +(enum Anchor ank)
    {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(ank) | static_cast<u32>(AnchorBits));
        return *this;
    }


    bitflags& operator +(enum Class uc)
    {
        ClassBits = static_cast<Class>(static_cast<u64>(uc) | static_cast<u64>(ClassBits));
        return *this;
    }

    bitflags& operator +(enum Direction dir)
    {
        DirectionBits = static_cast<Direction>(static_cast<u32>(dir) | static_cast<u32>(DirectionBits));
        return *this;
    }

    bitflags& operator -(enum State st)
    {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) & ~static_cast<u32>(st));
        return *this;
    }

    bitflags& operator -(enum Justify j)
    {
        JustifyBits = static_cast<Justify>(static_cast<u32>(JustifyBits) & ~static_cast<u32>(j));
        return *this;
    }

    bitflags& operator -(enum Anchor ank)
    {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(AnchorBits) & ~static_cast<u32>(ank));
        return *this;
    }

    bitflags& operator -(enum Class uc)
    {
        ClassBits = static_cast<Class>(static_cast<u64>(ClassBits) & ~static_cast<u64>(uc));
        return *this;
    }

    bitflags& operator -(enum Direction dir)
    {
        DirectionBits = static_cast<Direction>(static_cast<u32>(DirectionBits) & ~static_cast<u32>(dir));
        return *this;
    }

    bitflags& operator|(bits::Anchor a) {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(AnchorBits) | static_cast<u32>(a));
        return *this;
    }

    bitflags& operator|(bits::Class c) {
        ClassBits = static_cast<Class>(static_cast<u64>(ClassBits) | static_cast<u64>(c));
        return *this;
    }

    bitflags& operator|(bits::Direction d) {
        DirectionBits = static_cast<Direction>(static_cast<u32>(DirectionBits) | static_cast<u32>(d));
        return *this;
    }

    bitflags& operator|(bits::Justify j) {
        JustifyBits = static_cast<Justify>(static_cast<u32>(JustifyBits) | static_cast<u32>(j));
        return *this;
    }

    bitflags& operator|(bits::State s) {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) | static_cast<u32>(s));
        return *this;
    }

    bitflags& operator |= (bits::Anchor a) {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(AnchorBits) | static_cast<u32>(a));
        return *this;
    }
    bitflags& operator |= (bits::Class c) {
        ClassBits = static_cast<Class>(static_cast<u64>(ClassBits) | static_cast<u64>(c));
        return *this;
    }
    bitflags& operator |= (bits::Direction d) {
        DirectionBits = static_cast<Direction>(static_cast<u32>(DirectionBits) | static_cast<u32>(d));
        return *this;
    }
    bitflags& operator |= (bits::Justify j) {
        JustifyBits = static_cast<Justify>(static_cast<u32>(JustifyBits) | static_cast<u32>(j));
        return *this;
    }
    bitflags& operator |= (bits::State s) {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) | static_cast<u32>(s));
        return *this;
    }
    bitflags& operator &= (bits::Anchor a) {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(AnchorBits) & static_cast<u32>(a));
        return *this;
    }
    bitflags& operator &= (bits::Class c) {
        ClassBits = static_cast<Class>(static_cast<u64>(ClassBits) & static_cast<u64>(c));
        return *this;
    }
    bitflags& operator &= (bits::Direction d) {
        DirectionBits = static_cast<Direction>(static_cast<u32>(DirectionBits) & static_cast<u32>(d));
        return *this;
    }
    bitflags& operator &= (bits::Justify j) {
        JustifyBits = static_cast<Justify>(static_cast<u32>(JustifyBits) & static_cast<u32>(j));
        return *this;
    }
    bitflags& operator &= (bits::State s) {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) & static_cast<u32>(s));
        return *this;
    }
    bitflags& operator ^= (bits::Anchor a) {
        AnchorBits = static_cast<Anchor>(static_cast<u32>(AnchorBits) ^ static_cast<u32>(a));
        return *this;
    }
    bitflags& operator ^= (bits::Class c) {
        ClassBits = static_cast<Class>(static_cast<u64>(ClassBits) ^ static_cast<u64>(c));
        return *this;
    }
    bitflags& operator ^= (bits::Direction d) {
        DirectionBits = static_cast<Direction>(static_cast<u32>(DirectionBits) ^ static_cast<u32>(d));
        return *this;
    }
    bitflags& operator ^= (bits::Justify j) {
        JustifyBits = static_cast<Justify>(static_cast<u32>(JustifyBits) ^ static_cast<u32>(j));
        return *this;
    }
    bitflags& operator ^= (bits::State s) {
        StateBits = static_cast<State>(static_cast<u32>(StateBits) ^ static_cast<u32>(s));
        return *this;
    }
    bitflags& operator~() {
        StateBits = static_cast<State>(~static_cast<u32>(StateBits));
        AnchorBits = static_cast<Anchor>(~static_cast<u32>(AnchorBits));
        ClassBits = static_cast<Class>(~static_cast<u64>(ClassBits));
        DirectionBits = static_cast<Direction>(~static_cast<u32>(DirectionBits));
        JustifyBits = static_cast<Justify>(~static_cast<u32>(JustifyBits));
        return *this;
    }
    [[nodiscard]] bool operator&&(enum State st) const;
    [[nodiscard]] bool operator&&(enum Anchor ank) const;
    [[nodiscard]] bool operator&&(enum Class uc) const;
    [[nodiscard]] bool operator&&(enum Direction dir) const;
    [[nodiscard]] bool operator&&(enum Justify j) const;
    [[nodiscard]] bool operator!=(enum State st) const;
    [[nodiscard]] bool operator!=(enum Anchor ank) const;
    [[nodiscard]] bool operator!=(enum Class uc) const;
    [[nodiscard]] bool operator!=(enum Direction dir) const;
    [[nodiscard]] bool operator!=(enum Justify j) const;

    [[nodiscard]] bool has_anchor() const { return static_cast<u32>(AnchorBits) != 0; }
    [[nodiscard]] bool has_justify() const { return JustifyBits != Justify::None; }
    [[nodiscard]] bool has_state() const { return static_cast<u32>(StateBits) != 0; }
    [[nodiscard]] bool has_class() const { return ClassBits != Class::None; }
    [[nodiscard]] bool has_direction() const { return DirectionBits != Direction::None; }
    static std::string text(enum State st);
    static std::string text(enum Anchor ank);
    static std::string text(enum Class uc);
    static std::string text(enum Direction dir);
    static std::string text(enum Justify j);

    template <typename T>
    [[nodiscard]] std::string str(T = T{}) const
    {
        if constexpr (std::is_same_v<T, State>) return bitflags::text(StateBits);
        else if constexpr (std::is_same_v<T, Anchor>) return bitflags::text(AnchorBits);
        else if constexpr (std::is_same_v<T, Class>) return bitflags::text(ClassBits);
        else if constexpr (std::is_same_v<T, Direction>) return bitflags::text(DirectionBits);
        else if constexpr (std::is_same_v<T, Justify>) return bitflags::text(JustifyBits);
        else return "";
    }
};
} // namespace sl::tui::bits


