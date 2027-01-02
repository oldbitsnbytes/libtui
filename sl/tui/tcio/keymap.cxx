//
// Created by bretzelus on 24/08/2026.
//

#include <sl/tui/tcio/keymap.h>

#include <format>

namespace sl::input {

namespace {

std::string encode_utf8(u32 cp) {
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        cp = 0xFFFD;
    }
    std::string out;
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return out;
}

} // namespace


keymap keymap::none{keymap::NO_KEY, 0};




keymap::keymap(keymap::key e, u64 c): mnemonic(e), kcode(c){}


keymap::key_group keymap::KDB
{
    {keymap::ARROW_UP              ,0x00000000001b5b41},
    {keymap::ARROW_DOWN            ,0x00000000001b5b42},
    {keymap::ARROW_LEFT            ,0x00000000001b5b44},
    {keymap::ARROW_RIGHT           ,0x00000000001b5b43},
    {keymap::ENTER                 ,0x000000000000000a},
    {keymap::ESCAPE                ,0x000000000000001b},
    {keymap::BACKSPACE             ,0x000000000000007f},
    {keymap::HOME                  ,0x00000000001b5b48},
    {keymap::END                   ,0x00000000001b5b46},
    {keymap::PAGE_UP               ,0x000000001b5b357e},
    {keymap::PAGE_DOWN             ,0x000000001b5b367e},
    {keymap::INSERT                ,0x000000001b5b327e},
    {keymap::DELETE                ,0x000000001b5b337e},
    {keymap::TAB                   ,0x0000000000000009},
    {keymap::F1                    ,0x00000000001b4f50},
    {keymap::F2                    ,0x00000000001b4f51},
    {keymap::F3                    ,0x00000000001b4f52},
    {keymap::F4                    ,0x00000000001b4f53},
    {keymap::F5                    ,0x0000001b5b31357e},
    {keymap::F6                    ,0x0000001b5b31377e},
    {keymap::F7                    ,0x0000001b5b31387e},
    {keymap::F8                    ,0x0000001b5b31397e},
    {keymap::F9                    ,0x0000001b5b32307e},
    {keymap::F10                   ,0x0000001b5b32317e},
    {keymap::F11                   ,0x0000001b5b32337e},
    {keymap::F12                   ,0x0000001b5b32347e},
    {keymap::SHIFT_ARROW_UP        ,0x00001b5b313b3241},
    {keymap::SHIFT_ARROW_DOWN      ,0x00001b5b313b3242},
    {keymap::SHIFT_ARROW_LEFT      ,0x00001b5b313b3244},
    {keymap::SHIFT_ARROW_RIGHT     ,0x00001b5b313b3243},
    {keymap::SHIFT_END             ,0x00001b5b313b3246},
    {keymap::SHIFT_HOME            ,0x00001b5b313b3248},
    {keymap::SHIFT_PAGE_UP         ,0x00001b5b353b327e},
    {keymap::SHIFT_PAGE_DOWN       ,0x00001b5b363b327e},
    {keymap::SHIFT_F1              ,0x000000001b4f3250},
    {keymap::SHIFT_F2              ,0x000000001b4f3251},
    {keymap::SHIFT_F3              ,0x000000001b4f3252},
    {keymap::SHIFT_F4              ,0x000000001b4f3253},
    {keymap::SHIFT_F5              ,0x001b5b31353b327e},
    {keymap::SHIFT_F6              ,0x001b5b31373b327e},
    {keymap::SHIFT_F7              ,0x001b5b31383b327e},
    {keymap::SHIFT_F8              ,0x001b5b31393b327e},
    {keymap::SHIFT_F9              ,0x001b5b32303b327e},
    {keymap::SHIFT_F10             ,0x001b5b32313b327e},
    {keymap::SHIFT_F11             ,0x001b5b32333b327e},
    {keymap::SHIFT_F12             ,0x001b5b32343b327e},
    {keymap::SHIFT_TAB             ,0x00000000001b5b5a},
    {keymap::SHIFT_ENTER           ,0x00000000001b4f4d},
    {keymap::CTRL_PAGE_UP          ,0x00001b5b353b357e},
    {keymap::CTRL_PAGE_DOWN        ,0x00001b5b363b357e},
    {keymap::CTRL_DELETE           ,0x00001b5b333b357e},
    {keymap::CTRL_END              ,0x00001b5b313b3546},
    {keymap::CTRL_ARROW_LEFT       ,0x00001b5b313b3544},
    {keymap::CTRL_ARROW_RIGHT      ,0x00001b5b313b3543},
    {keymap::CTRL_ARROW_UP         ,0x00001b5b313b3541},
    {keymap::CTRL_ARROW_DOWN       ,0x00001b5b313b3542},
    {keymap::CTRL_HOME             ,0x00001b5b313b3548},
    {keymap::CTRL_INSERT           ,0x00001b5b323b357e},
    {keymap::CTRL_Q                ,0x0000000000000011},
    {keymap::CTRL_S                ,0x0000000000000013},
    {keymap::CTRL_V                ,0x0000000000000016},
    {keymap::CTRL_BACKSPACE        ,0x0000000000000008},
    {keymap::CTRL_F8               ,0x001b5b31393b357e},
    {keymap::ALT_ARROW_LEFT        ,0x00001b5b313b3344},
    {keymap::ALT_ARROW_RIGHT       ,0x00001b5b313b3343},
    {keymap::ALT_ARROW_UP          ,0x00001b5b313b3341},
    {keymap::ALT_ARROW_DOWN        ,0x00001b5b313b3342},
    {keymap::SHIFT_CTRL_ARROW_LEFT ,0x00001b5b313b3644},
    {keymap::SHIFT_CTRL_ARROW_RIGHT,0x00001b5b313b3643},
    {keymap::SHIFT_CTRL_ARROW_UP   ,0x00001b5b313b3641},
    {keymap::SHIFT_CTRL_ARROW_DOWN ,0x00001b5b313b3642},
    {keymap::SHIFT_CTRL_DEL        ,0x00001b5b313b3646},
    {keymap::SHIFT_CTRL_HOME       ,0x00001b5b313b3648},
    {keymap::SHIFT_ALT_ARROW_LEFT  ,0x00001b5b313b3444},
    {keymap::SHIFT_ALT_ARROW_RIGHT ,0x00001b5b313b3443},
    {keymap::SHIFT_ALT_ARROW_UP    ,0x00001b5b313b3441},
    {keymap::SHIFT_ALT_ARROW_DOWN  ,0x00001b5b313b3442},
    {keymap::SHIFT_ALT_END         ,0x00001b5b313b3446},
    {keymap::SHIFT_ALT_HOME        ,0x00001b5b313b3448},
    {keymap::SHIFT_ALT_PAGE_UP     ,0x00001b5b353b347e},
    {keymap::SHIFT_ALT_PAGE_DOWN   ,0x00001b5b363b347e},
    {keymap::CTRL_ALT_ARROW_LEFT   ,0x00001b5b313b3744},
    {keymap::CTRL_ALT_ARROW_RIGHT  ,0x00001b5b313b3743},
    {keymap::CTRL_ALT_ARROW_UP     ,0x00001b5b313b3741},
    {keymap::CTRL_ALT_ARROW_DOWN   ,0x00001b5b313b3742},
    {keymap::CHARACTER             ,0x0000000000000000}, ///< never hit.


    //...
};


namespace {
keymap::names_db  KNamesDBs={
    {keymap::ARROW_UP              ,"ArrowUp"               },
    {keymap::ARROW_DOWN            ,"ArrowDown"             },
    {keymap::ARROW_LEFT            ,"ArrowLeft"             },
    {keymap::ARROW_RIGHT           ,"ArrowRight"            },
    {keymap::ENTER                 ,"Enter"                 },
    {keymap::ESCAPE                ,"ESC" },
    {keymap::BACKSPACE             ,"Backspace"             },
    {keymap::HOME                  ,"Home"                  },
    {keymap::END                   ,"End"                   },
    {keymap::PAGE_UP               ,"PageUp"                },
    {keymap::PAGE_DOWN             ,"PageDown"              },
    {keymap::INSERT                ,"Insert"                },
    {keymap::DELETE                ,"Delete"                },
    {keymap::TAB                   ,"Tab"                   },
    {keymap::F1                    ,"F1"                    },
    {keymap::F2                    ,"F2"                    },
    {keymap::F3                    ,"F3"                    },
    {keymap::F4                    ,"F4"                    },
    {keymap::F5                    ,"F5"                    },
    {keymap::F6                    ,"F6"                    },
    {keymap::F7                    ,"F7"                    },
    {keymap::F8                    ,"F8"                    },
    {keymap::F9                    ,"F9"                    },
    {keymap::F10                   ,"F10"                   },
    {keymap::F11                   ,"F11"                   },
    {keymap::F12                   ,"F12"                   },
    {keymap::SHIFT_ARROW_UP        ,"Shift+ArrowUp"         },
    {keymap::SHIFT_ARROW_DOWN      ,"Shift+ArrowDown"       },
    {keymap::SHIFT_ARROW_LEFT      ,"Shift+ArrowLeft"       },
    {keymap::SHIFT_ARROW_RIGHT     ,"Shift+ArrowRight"      },
    {keymap::SHIFT_END             ,"Shift+End"             },
    {keymap::SHIFT_HOME            ,"Shift+Home"            },
    {keymap::SHIFT_PAGE_UP         ,"Shift+PageUp"          },
    {keymap::SHIFT_PAGE_DOWN       ,"Shift+PageDown"        },
    {keymap::SHIFT_F1              ,"Shift+F1"              },
    {keymap::SHIFT_F2              ,"Shift+F2"              },
    {keymap::SHIFT_F3              ,"Shift+F3"              },
    {keymap::SHIFT_F4              ,"Shift+F4"              },
    {keymap::SHIFT_F5              ,"Shift+F5"              },
    {keymap::SHIFT_F6              ,"Shift+F6"              },
    {keymap::SHIFT_F7              ,"Shift+F7"              },
    {keymap::SHIFT_F8              ,"Shift+F8"              },
    {keymap::SHIFT_F9              ,"Shift+F9"              },
    {keymap::SHIFT_F10             ,"Shift+F10"             },
    {keymap::SHIFT_F11             ,"Shift+F11"             },
    {keymap::SHIFT_F12             ,"Shift+F12"             },
    {keymap::SHIFT_TAB             ,"Shift+Tab"             },
    {keymap::SHIFT_ENTER           ,"Shift+Enter"           },
    {keymap::CTRL_PAGE_UP          ,"Ctrl+PageUp"           },
    {keymap::CTRL_PAGE_DOWN        ,"Ctrl+PageDown"         },
    {keymap::CTRL_DELETE           ,"Ctrl+Delete"           },
    {keymap::CTRL_END              ,"Ctrl+End"              },
    {keymap::CTRL_ARROW_LEFT       ,"Ctrl+ArrowLeft"        },
    {keymap::CTRL_ARROW_RIGHT      ,"Ctrl+ArrowRight"       },
    {keymap::CTRL_ARROW_UP         ,"Ctrl+ArrowUp"          },
    {keymap::CTRL_ARROW_DOWN       ,"Ctrl+ArrowDown"        },
    {keymap::CTRL_HOME             ,"Ctrl+Home"             },
    {keymap::CTRL_INSERT           ,"Ctrl+Insert"           },
    {keymap::CTRL_Q                ,"Ctrl+Q"                },
    {keymap::CTRL_S                ,"Ctrl+S"                },
    {keymap::CTRL_V                ,"Ctrl+V"                },
    {keymap::CTRL_BACKSPACE        ,"Ctrl+Backspace"        },
    {keymap::CTRL_F8               ,"Ctrl+F8"               },
    {keymap::ALT_ARROW_LEFT        ,"Alt+ArrowLeft"         },
    {keymap::ALT_ARROW_RIGHT       ,"Alt+ArrowRight"        },
    {keymap::ALT_ARROW_UP          ,"Alt+ArrowUp"           },
    {keymap::ALT_ARROW_DOWN        ,"Alt+ArrowDown"         },
    {keymap::SHIFT_CTRL_ARROW_LEFT ,"Shift+Ctrl+ArrowLeft"  },
    {keymap::SHIFT_CTRL_ARROW_RIGHT,"Shift+Ctrl+ArrowRight" },
    {keymap::SHIFT_CTRL_ARROW_UP   ,"Shift+Ctrl+ArrowUp"    },
    {keymap::SHIFT_CTRL_ARROW_DOWN ,"Shift+Ctrl+ArrowDown"  },
    {keymap::SHIFT_CTRL_DEL        ,"Shift+Ctrl+Del"        },
    {keymap::SHIFT_CTRL_HOME       ,"Shift+Ctrl+Home"       },
    {keymap::SHIFT_ALT_ARROW_LEFT  ,"Shift+Alt+ArrowLeft"   },
    {keymap::SHIFT_ALT_ARROW_RIGHT ,"Shift+Alt+ArrowRight"  },
    {keymap::SHIFT_ALT_ARROW_UP    ,"Shift+Alt+ArrowUp"     },
    {keymap::SHIFT_ALT_ARROW_DOWN  ,"Shift+Alt+ArrowDown"   },
    {keymap::SHIFT_ALT_END         ,"Shift+Alt+End"         },
    {keymap::SHIFT_ALT_HOME        ,"Shift+Alt+Home"        },
    {keymap::SHIFT_ALT_PAGE_UP     ,"Shift+Alt+PageUp"      },
    {keymap::SHIFT_ALT_PAGE_DOWN   ,"Shift+Alt+PageDown"    },
    {keymap::CTRL_ALT_ARROW_LEFT   ,"Ctrl+Alt+ArrowLeft"    },
    {keymap::CTRL_ALT_ARROW_RIGHT  ,"Ctrl+Alt+ArrowRight"   },
    {keymap::CTRL_ALT_ARROW_UP     ,"Ctrl+Alt+ArrowUp"      },
    {keymap::CTRL_ALT_ARROW_DOWN   ,"Ctrl+Alt+ArrowDown"    },
    {keymap::CHARACTER             ,"Char"                  }
};
}


keymap keymap::query(u64 input)
{
    for (auto const &K : keymap::KDB)
        if (K.kcode == input) return K;
    return none;
}


keymap keymap::query(std::string_view KName)
{
    for (auto [K,V] : KNamesDBs)
        if ( V == KName)
                return KDB[K];
    return none;
}



std::pair<rem::code, keymap>  keymap::parse(tui::console::cin& cinput)
{
    auto _ = log::enter("keymap::parse");
    auto w = cinput.size;
    cinput.drop();
    if (!w)
    {
        //Log::Info() << Rem::Fn::Loc << Rem::Fn::Eol << Color::White << "    Buffer size(" << input.Size() << ") is a none keymap CSI." << Log::End;
        return {rem::code::Rejected,none};
    }

    char byte;
    u64 code=0;
    keymap kb{};

    // Plain (non-escape) input is decoded one character at a time: ASCII is
    // looked up as before, while non-ASCII characters follow strict UTF-8.
    if (static_cast<u8>(cinput[0]) != 0x1b)
    {
        const u8 first = static_cast<u8>(cinput[0]);
        if (first < 0x80) {
            cinput >> byte;
            const u8 value = static_cast<u8>(byte);
            if (kb = keymap::query(value); !kb) {
                kb.mnemonic = keymap::CHARACTER;
                kb.kcode = value;
            }
            return {rem::code::Ready, kb};
        }

        const auto decoded = cinput.read_utf8();
        if (decoded.status == rem::code::Ready) {
            return {rem::code::Ready, keymap{keymap::CHARACTER, decoded.codepoint}};
        }
        if (decoded.status == rem::code::Rejected) {
            log::warning << "keymap::parse: invalid UTF-8 input replaced by U+FFFD"
                         << log::eol;
            return {rem::code::Ready, keymap{keymap::CHARACTER, 0xFFFD}};
        }
        // Préfixe UTF-8 incomplet : conserver les octets pour la prochaine
        // lecture (l'appelant fera un rollback / attendra la suite).
        return {decoded.status, none};
    }

    cinput >> byte;
    code = code << 8 | byte;
    if(byte==0x1b) // csi start
    {
        // Lone ESC byte: emit ESCAPE.
        if (cinput.size == 0) {
            return {rem::code::Ready, keymap{keymap::ESCAPE, 0x1b}};
        }
        auto n = std::min(static_cast<u64>(7),static_cast<u64>(cinput.size));

        //Log::Info() << Rem::Fn::Loc << " CSI Hit. Buffer size(" << input.Size() << ";" << n << ")" << Log::End;
        // csi
        do{
            cinput >> byte;
            code = code << 8 | byte; // Aggregate input buffer and test for hit in the table.
            //Log::Debug() << "    " << Text::Hex(code) << Log::End;
            if(kb = keymap::query(code); kb.mnemonic != keymap::NO_KEY)
                return {rem::code::Ready,kb};
            --n;
        }while(cinput.size &&  n);
    }
    log::status <<  color::DeepSkyBlue7  << " Not a keyboard input." << log::eol;
    cinput.rollback();
    return {rem::code::Rejected,none};
}

std::string keymap::name(keymap::key en)
{
    //std::string str;
    return KNamesDBs[en];
}

std::string keymap::utf8() const {
    if (mnemonic != keymap::CHARACTER) {
        return {};
    }
    return encode_utf8(static_cast<u32>(kcode));
}

std::string keymap::operator()() const {
    if (mnemonic == keymap::CHARACTER) {
        if (kcode <= 0x7F) {
            return name(mnemonic) + " (" + sl::string::Hex(kcode) + ")";
        }
        const auto cp = static_cast<u32>(kcode);
        const bool printable = cp >= 0x20
            && cp != 0x7F
            && !(cp >= 0x80 && cp <= 0x9F)
            && cp <= 0x10FFFF
            && !(cp >= 0xD800 && cp <= 0xDFFF);
        if (printable) {
            return std::format("Char (U+{:04X} '{}')", cp, utf8());
        }
        return std::format("Char (U+{:04X})", cp);
    }

    std::string str = name(mnemonic);
    if(kcode) str += " (" + sl::string::Hex(kcode) + ")";
    return str;
}

} // namespace sl::input