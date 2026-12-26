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
#include <vector>
#include <string>

namespace sl {
struct point {

    int x = -1;
    int y = -1;

    using list = std::vector<point>;
    using iterator = point::list::iterator;
    using const_iterator = point::list::const_iterator;

    point() = default;
    point(point &&) noexcept = default;
    ~point() = default;
    point(int aX, int aY) : x(aX), y(aY){}
    point(const point&) = default;
    point &operator=(const point &) = default;
    point &operator-=(const point &dxy);
    point &operator+=(const point &dxy);
    bool operator==(point Pt) const;
    bool operator>(point  Pt) const;
    bool operator<(point  Pt) const;
    bool operator<=(point Pt) const;
    bool operator>=(point Pt) const;

    point operator+(const point &Pt) const;
    point operator-(const point& Pt) const;

    point operator+(int Dx) const { return {Dx + x, y}; }
    point operator-(int Dx) const { return {x - Dx, y}; }

    [[nodiscard]] point max(const point &rhs) const;
    [[nodiscard]] point min(const point &rhs) const;

    [[nodiscard]] point lesser(point rhs) const;
    [[nodiscard]] point greater(point rhs) const;
    // TPoint operator<<(TPoint rhs) const;
    // TPoint operator>>(TPoint rhs) const;
    point &operator++();
    point &operator++(int);
    point &operator--();
    point &operator--(int);
    point &operator()(int aX, int aY);
    operator std::string() const; // NOLINT(*-explicit-constructor)
    std::string operator*() const;
    [[nodiscard]] std::string to_string() const;
    [[nodiscard]] std::string str() const;  // "(x,y)"
};
} // sl


