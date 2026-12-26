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
#include <sl/tui/elements/bitflags.h>
#include <sl/colors.h>
#include <sl/rem.h>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace sl::tui {
class colors_db {
public:
    colors_db() = default;

    /// Construit la base de thèmes (idempotent : Ok puis Exist).
    rem::code init();

    /// Définit le thème actif (ignoré s'il n'existe pas).
    void set_theme(std::string_view theme);

    /// Thème actif (par défaut "default").
    [[nodiscard]] std::string_view theme() const noexcept;

    /// Couleur de `element` dans l'état `state` (thème actif),
    /// ou la couleur par défaut si absente.
    [[nodiscard]] sl::color::pair color(std::string_view element,
                                    bits::State state) const;

    /// Recherche sans valeur de secours ; `theme` vide = thème actif.
    [[nodiscard]] std::optional<sl::color::pair> find(std::string_view element,
                                                  bits::State state,
                                                  std::string_view theme = {}) const;

    /// Accès en écriture : crée thème/élément/état si nécessaire.
    void set_color(std::string_view theme,
                   std::string_view element,
                   bits::State state,
                   sl::color::pair colors);

    [[nodiscard]] bool has_theme(std::string_view name) const;
    [[nodiscard]] bool has_element(std::string_view element,
                                   std::string_view theme = {}) const;

private:
    using states   = std::map<bits::State, sl::color::pair>; ///< State -> Color::Pair
    using elements = std::map<std::string, states>;      ///< Element name -> states
    using themes   = std::map<std::string, elements>;    ///< Theme name -> elements

    void ensure_initialized() const;
    [[nodiscard]] std::string_view effective_theme(std::string_view theme) const noexcept;

    themes      m_data{};
    std::string m_theme{"default"};
    mutable bool m_initialized{false};
};
} // namespace sl::tui
