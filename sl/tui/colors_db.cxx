//
// Created by bretzelus on 29/08/2026.
//

#include <sl/tui/colors_db.h>
#include <sl/log.h>
#include <optional>
#include <string>
#include <string_view>

namespace sl::tui {

rem::code colors_db::init() {
    log::debug << rem::this_location() << log::eol;

    if (!m_initialized) {
        m_initialized = true;
        m_data = themes{
                {
                    "default"        , elements{
                        {
                            "element"   , states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},

                            }
                        },
                        {
                            "label", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "button", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "edit", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "combobox", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "listbox", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "scrollbar", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "progress", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "slider", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "treeview", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "frame", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                    }
                },
                {
                    "C64", elements{
                        {
                            "element", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::DarkSeaGreen}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "label", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "button", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "edit", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "combobox", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "listbox", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "scrollbar", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "progress", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "slider", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "treeview", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }
                        },
                        {
                            "frame", states{
                                {bits::State::Focused, {.Fg = sl::color::Black, .Bg = sl::color::White}},
                                {bits::State::Disabled, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Selected, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Pressed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Released, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOn, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::ToggledOff, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Active, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Inactive, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Opened, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::Closed, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragBegin, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnd, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragOver, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragLeave, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                                {bits::State::DragEnter, {.Fg = sl::color::White, .Bg = sl::color::Black}},
                            }},
                    }
                }
            };
        log::write << sl::color::Lime << "Colors database loaded." << log::eol;
        return rem::code::Ok;
    }
    log::warning << rem::this_location() << log::eol;
    log::write << sl::color::Yellow << " Database Already created." << log::eol;
    return rem::code::Exist;
}

void colors_db::ensure_initialized() const {
    if (!m_initialized) {
        const_cast<colors_db*>(this)->init();
    }
}

std::string_view colors_db::effective_theme(std::string_view theme) const noexcept {
    if (!theme.empty()) {
        return theme;
    }
    if (!m_theme.empty()) {
        return m_theme;
    }
    return "default";
}

void colors_db::set_theme(std::string_view theme) {
    ensure_initialized();
    if (theme.empty() || m_data.find(std::string{theme}) == m_data.end()) {
        log::warning << rem::this_location() << log::eol;
        log::write << sl::color::Yellow << " Unknown theme " << sl::color::Red
                   << std::string{theme} << log::eol;
        return;
    }
    m_theme = std::string{theme};
}

std::string_view colors_db::theme() const noexcept {
    return m_theme;
}

std::optional<sl::color::pair> colors_db::find(std::string_view element,
                                           bits::State state,
                                           std::string_view theme) const {
    ensure_initialized();
    const auto tname = effective_theme(theme);
    const auto tit = m_data.find(std::string{tname});
    if (tit == m_data.end()) {
        return std::nullopt;
    }
    const auto eit = tit->second.find(std::string{element});
    if (eit == tit->second.end()) {
        return std::nullopt;
    }
    const auto sit = eit->second.find(state);
    if (sit == eit->second.end()) {
        return std::nullopt;
    }
    return sit->second;
}

sl::color::pair colors_db::color(std::string_view element,
                             bits::State state) const {
    if (const auto found = find(element, state)) {
        return *found;
    }
    return sl::color::pair{};
}

void colors_db::set_color(std::string_view theme,
                          std::string_view element,
                          bits::State state,
                          sl::color::pair colors) {
    ensure_initialized();
    const auto tname = effective_theme(theme);
    m_data[std::string{tname}][std::string{element}][state] = colors;
}

bool colors_db::has_theme(std::string_view name) const {
    ensure_initialized();
    return m_data.find(std::string{name}) != m_data.end();
}

bool colors_db::has_element(std::string_view element,
                            std::string_view theme) const {
    ensure_initialized();
    const auto tname = effective_theme(theme);
    const auto tit = m_data.find(std::string{tname});
    if (tit == m_data.end()) {
        return false;
    }
    return tit->second.find(std::string{element}) != tit->second.end();
}

} // namespace sl::tui
