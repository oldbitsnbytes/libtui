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

#include <sl/tui/tcio/accent_fr.h>

namespace sl::tui::accent_fr {

namespace {

const entry kTable[] = {
#define SL_ACCENT_FR_ROW(cp, str, name) entry{static_cast<char32_t>(cp), str, #name},
    SL_ACCENT_FR_TABLE(SL_ACCENT_FR_ROW)
#undef SL_ACCENT_FR_ROW
};

} // namespace

const entry* entries() noexcept {
    return kTable;
}

index_t count() noexcept {
    return static_cast<index_t>(sizeof(kTable) / sizeof(kTable[0]));
}

std::string_view utf8(index_t i) noexcept {
    if (i >= count()) {
        return {};
    }
    return kTable[i].utf8;
}

std::optional<index> index_of(char32_t codepoint) noexcept {
    const index_t n = count();
    for (index_t i = 0; i < n; ++i) {
        if (kTable[i].codepoint == codepoint) {
            return static_cast<index>(i);
        }
    }
    return std::nullopt;
}

} // namespace sl::tui::accent_fr
