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

#include <cstdint>
#include <optional>
#include <string_view>

namespace sl::tui::accent_fr {

/// Index d'une entrée du catalogue `accent_fr`. L'octet bas d'une cellule
/// `tcell` taguée `Accent` porte cette valeur (0..255).
using index_t = std::uint8_t;

/// Source unique de vérité du catalogue français : `X(code_point, utf8, nom)`.
/// L'ordre des entrées est l'index de cellule ; les énumérateurs et la table
/// UTF-8 sont générés depuis cette liste pour éviter toute désynchronisation.
///
/// Le catalogue couvre les voyelles accentuées (minuscules/majuscules), les
/// ligatures `æ/œ`, la cédille et la ponctuation typographique française.
#define SL_ACCENT_FR_TABLE(X)                                                              \
    X(0x00C0, "À", A_GRAVE)                                                                \
    X(0x00C2, "Â", A_CIRC)                                                                 \
    X(0x00C4, "Ä", A_DIAERESIS)                                                            \
    X(0x00C6, "Æ", AE_LIGATURE)                                                            \
    X(0x00C7, "Ç", C_CEDILLA)                                                              \
    X(0x00C9, "É", E_ACUTE)                                                                \
    X(0x00C8, "È", E_GRAVE)                                                                \
    X(0x00CA, "Ê", E_CIRC)                                                                 \
    X(0x00CB, "Ë", E_DIAERESIS)                                                            \
    X(0x00CE, "Î", I_CIRC)                                                                 \
    X(0x00CF, "Ï", I_DIAERESIS)                                                            \
    X(0x00D4, "Ô", O_CIRC)                                                                 \
    X(0x0152, "Œ", OE_LIGATURE)                                                            \
    X(0x00D9, "Ù", U_GRAVE)                                                                \
    X(0x00DB, "Û", U_CIRC)                                                                 \
    X(0x00DC, "Ü", U_DIAERESIS)                                                            \
    X(0x0178, "Ÿ", Y_DIAERESIS)                                                            \
    X(0x00E0, "à", A_GRAVE_LOWER)                                                          \
    X(0x00E2, "â", A_CIRC_LOWER)                                                           \
    X(0x00E4, "ä", A_DIAERESIS_LOWER)                                                      \
    X(0x00E6, "æ", AE_LIGATURE_LOWER)                                                      \
    X(0x00E7, "ç", C_CEDILLA_LOWER)                                                        \
    X(0x00E9, "é", E_ACUTE_LOWER)                                                          \
    X(0x00E8, "è", E_GRAVE_LOWER)                                                          \
    X(0x00EA, "ê", E_CIRC_LOWER)                                                           \
    X(0x00EB, "ë", E_DIAERESIS_LOWER)                                                      \
    X(0x00EE, "î", I_CIRC_LOWER)                                                           \
    X(0x00EF, "ï", I_DIAERESIS_LOWER)                                                      \
    X(0x00F4, "ô", O_CIRC_LOWER)                                                           \
    X(0x0153, "œ", OE_LIGATURE_LOWER)                                                      \
    X(0x00F9, "ù", U_GRAVE_LOWER)                                                          \
    X(0x00FB, "û", U_CIRC_LOWER)                                                           \
    X(0x00FC, "ü", U_DIAERESIS_LOWER)                                                      \
    X(0x00FF, "ÿ", Y_DIAERESIS_LOWER)                                                      \
    X(0x00AB, "«", GUILLEMET_LEFT)                                                         \
    X(0x00BB, "»", GUILLEMET_RIGHT)                                                        \
    X(0x2039, "‹", SINGLE_GUILLEMET_LEFT)                                                  \
    X(0x203A, "›", SINGLE_GUILLEMET_RIGHT)                                                 \
    X(0x00B0, "°", DEGREE)                                                                 \
    X(0x00A7, "§", SECTION)                                                                \
    X(0x20AC, "€", EURO)                                                                   \
    X(0x2018, "‘", QUOTE_LEFT)                                                             \
    X(0x2019, "’", QUOTE_RIGHT)                                                            \
    X(0x201C, "“", DQUOTE_LEFT)                                                            \
    X(0x201D, "”", DQUOTE_RIGHT)                                                           \
    X(0x2013, "–", EN_DASH)                                                                \
    X(0x2014, "—", EM_DASH)                                                                \
    X(0x2026, "…", ELLIPSIS)                                                               \
    X(0x2022, "•", BULLET)

enum class index : index_t {
#define SL_ACCENT_FR_ENUM(cp, str, name) name,
    SL_ACCENT_FR_TABLE(SL_ACCENT_FR_ENUM)
#undef SL_ACCENT_FR_ENUM
    COUNT
};

/// Une entrée du catalogue : point de code Unicode, séquence UTF-8 et nom.
struct entry {
    char32_t codepoint;
    std::string_view utf8;
    std::string_view name;
};

/// Table complète, indicée par `accent_fr::index`.
[[nodiscard]] const entry* entries() noexcept;
/// Nombre d'entrées (<= 256).
[[nodiscard]] index_t count() noexcept;
/// Séquence UTF-8 de l'entrée @p i, ou une vue vide si l'index est invalide.
[[nodiscard]] std::string_view utf8(index_t i) noexcept;
/// Retrouve l'index d'un point de code, ou `std::nullopt` s'il n'est pas au
/// catalogue. La recherche est linéaire sur un catalogue volontairement petit.
[[nodiscard]] std::optional<index> index_of(char32_t codepoint) noexcept;

} // namespace sl::tui::accent_fr
