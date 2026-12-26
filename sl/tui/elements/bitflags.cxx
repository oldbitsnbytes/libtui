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
#include <sl/tui/elements/bitflags.h>
#include <sl/string.h>
#include <map>
namespace sl::tui::bits {


const std::map<bits::Direction, std::string> direction_db =
{
    {bits::Direction::Down, "Down"},
    {bits::Direction::Left, "Left"},
    {bits::Direction::Right, "Right"},
    {bits::Direction::Up, "Up"},
    {bits::Direction::None, "None"}
};

const std::map<bits::Justify, std::string> justify_db =
{
    {bits::Justify::None, "None"},
    {bits::Justify::Left, "Left"},
    {bits::Justify::Right, "Right"},
    {bits::Justify::Bottom, "Bottom"},
    {bits::Justify::Top, "Top"},
    {bits::Justify::Center, "Center"},
    {bits::Justify::Wrap, "Wrap"},
    {bits::Justify::Fill, "Fill"}
};

const std::map<bits::Anchor, std::string> anchor_db =
{
    {bits::Anchor::None, "None"},
    {bits::Anchor::Left, "Left"},
    {bits::Anchor::Right, "Right"},
    {bits::Anchor::Bottom, "Bottom"},
    {bits::Anchor::Top, "Top"},
    {bits::Anchor::Center, "Center"},
    {bits::Anchor::Width, "Width"},
    {bits::Anchor::Height, "Height"}
};


const std::map<bits::State, std::string> states_db =
{
    {bits::State::Null, "Null"},
    {bits::State::Visible, "Visible"},
    {bits::State::Hidden, "Hidden"},
    {bits::State::Enabled, "Enabled"},
    {bits::State::Disabled, "Disabled"},
    {bits::State::Focused, "Focused"},
    {bits::State::UnFocused, "UnFocused"},
    {bits::State::Selected, "Selected"},
    {bits::State::UnSelected, "UnSelected"},
    {bits::State::Checked, "Checked"},
    {bits::State::UnChecked, "UnChecked"},
    {bits::State::Pressed, "Pressed"},
    {bits::State::Released, "Released"},
    {bits::State::Toggled, "Toggled"},
    {bits::State::ToggledOn, "ToggledOn"},
    {bits::State::ToggledOff, "ToggledOff"},
    {bits::State::Opened, "Opened"},
    {bits::State::Closed, "Closed"},
    {bits::State::Active, "Active"},
    {bits::State::Inactive, "Inactive"},
    {bits::State::DragBegin, "DragBegin"},
    {bits::State::DragEnd, "DragEnd"},
    {bits::State::DragOver, "DragOver"},
    {bits::State::DragLeave, "DragLeave"},
    {bits::State::DragDrop, "DragDrop"},
    {bits::State::DragCancel, "DragCancel"},
    {bits::State::DragEnter, "DragEnter"}
};





const std::map<bits::Class, std::string> classes_db =
{
    {bits::Class::None, "None"},
    {bits::Class::Child, "Child"},
    {bits::Class::TopLevel, "TopLevel"},
    {bits::Class::Window, "Window"},
    {bits::Class::Dialog, "Dialog"},
    {bits::Class::Menu, "Menu"},
    {bits::Class::ToolBar, "ToolBar"},
    {bits::Class::StatusBar, "StatusBar"},
    {bits::Class::Dock, "Dock"},
    {bits::Class::ToolTip, "ToolTip"},
    {bits::Class::Separator, "Separator"},
    {bits::Class::GroupBox, "GroupBox"},
    {bits::Class::Tab, "Tab"},
    {bits::Class::Button, "Button"},
    {bits::Class::CheckBox, "CheckBox"},
    {bits::Class::Radio, "Radio"},
    {bits::Class::Edit, "Edit"},
    {bits::Class::ComboBox, "ComboBox"},
    {bits::Class::ListBox, "ListBox"},
    {bits::Class::ScrollBar, "ScrollBar"},
    {bits::Class::ProgressBar, "ProgressBar"},
    {bits::Class::Slider, "Slider"},
    {bits::Class::TreeView, "TreeView"},
    {bits::Class::TableView, "TableView"},
    {bits::Class::Canvas, "Canvas"},
    {bits::Class::Label, "Label"},
    {bits::Class::Image, "Image"},
    {bits::Class::Progress,"Progress"},
    {bits::Class::TitleBar,"TitleBar"},
    {bits::Class::CloseButton,"CloseButton"},
    {bits::Class::MaximizeButton,"MaximizeButton"},
    {bits::Class::MinimizeButton,"MinimizeButton"},
    {bits::Class::Boxed,"Boxed"},
    {bits::Class::Widget         ,"Widget"},
    {bits::Class::BorderBottom   ,"BorderBottom"},
    {bits::Class::BorderTop      ,"BorderTop"},
    {bits::Class::BorderLeft     ,"BorderLeft"},
    {bits::Class::BorderRight    ,"BorderRight"},
    {bits::Class::Desktop        ,"Desktop"}
    //...
};

bool bitflags::operator&&(enum State st) const
{
    return static_cast<u32>(StateBits) & static_cast<u32>(st);
}

bool bitflags::operator&&(enum Anchor ank) const
{
    return static_cast<u32>(AnchorBits) & static_cast<u32>(ank);
}

bool bitflags::operator&&(enum Class uc) const
{
    return static_cast<u64>(ClassBits) & static_cast<u64>(uc);
}

bool bitflags::operator&&(enum Direction dir) const
{
    return static_cast<u32>(DirectionBits) & static_cast<u32>(dir);
}

bool bitflags::operator&&(enum Justify j) const
{
    return static_cast<u32>(JustifyBits) & static_cast<u32>(j);
}

bool bitflags::operator!=(enum State st) const
{
    return !(static_cast<u32>(StateBits) & static_cast<u32>(st));
}

bool bitflags::operator!=(enum Anchor ank) const
{
    return !(static_cast<u32>(AnchorBits) & static_cast<u32>(ank));
}

bool bitflags::operator!=(enum Class uc) const
{
    return !(static_cast<u64>(ClassBits) & static_cast<u64>(uc));
}

bool bitflags::operator!=(enum Direction dir) const
{
    return !(static_cast<u32>(DirectionBits) & static_cast<u32>(dir));
}

bool bitflags::operator!=(enum Justify j) const
{
    return !(static_cast<u32>(JustifyBits) & static_cast<u32>(j));
}

std::string bitflags::text(enum State st)
{
    std::string ret = "[ ";
    for (int b = 0; b < 32; ++b)
    {
        const u32 bit = u32{1} << b;
        if (!(bit & static_cast<u32>(st))) continue;
        if (const auto it = states_db.find(static_cast<State>(bit)); it != states_db.end())
            ret += it->second + ' ';
    }

    ret += ']';
    return ret;
}

std::string bitflags::text(enum Anchor ank)
{
    sl::string ret = "[ ";
    for (int b = 0; b < 32; ++b)
    {
        const u32 bit = u32{1} << b;
        if (!(bit & static_cast<u32>(ank))) continue;
        if (const auto it = anchor_db.find(static_cast<Anchor>(bit)); it != anchor_db.end())
            ret << it->second << ' ';
    }

    ret << "]";
    return *ret;
}

std::string bitflags::text(enum Class uc)
{
    sl::string ret = "[ ";
    for (int b = 0; b < 64; ++b)
    {
        const u64 bit = u64{1} << b;
        if (!(bit & static_cast<u64>(uc))) continue;
        if (const auto it = classes_db.find(static_cast<Class>(bit)); it != classes_db.end())
            ret << it->second << ' ';
    }

    ret << "]";
    return *ret;
}

std::string bitflags::text(enum Direction dir)
{
    sl::string ret = "[";
    for (int b = 0; b < 32; ++b)
    {
        const u32 bit = u32{1} << b;
        if (!(bit & static_cast<u32>(dir))) continue;
        if (const auto it = direction_db.find(static_cast<Direction>(bit)); it != direction_db.end())
            ret << it->second << ' ';
    }

    ret << "]";
    return *ret;
}

std::string bitflags::text(enum Justify j)
{
    sl::string ret = "[";
    for (int b = 0; b < 32; ++b)
    {
        const u32 bit = u32{1} << b;
        if (!(bit & static_cast<u32>(j))) continue;
        if (const auto it = justify_db.find(static_cast<Justify>(bit)); it != justify_db.end())
            ret << it->second << ' ';
    }

    ret << "]";
    return *ret;
}

} // namespace sl::tui::bits
