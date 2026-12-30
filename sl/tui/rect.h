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


#include <sl/tui/point.h>
#include <sl/rem.h>
//#include <sl/log.h>

namespace sl {
struct dim {
    int width{0};
    int height{0};
};

struct rect
{

    point a{}; ///< Top Left point (coordonnée absolue/inclusive)
    point b{}; ///< Bottom Right point (coordonnée absolue/inclusive)
    /// Curseur de dessin LOCAL au rect : 0 <= cursor.x < width, 0 <= cursor.y < height.
    point cursor{0, 0};

    int width {0};
    int height{0};

    rect() = default;
    rect(int AX, int AY, int AW, int AH) : a{AX,AY}, b{AX+AW-1,AY+AH-1}, width{AW}, height{AH} {}
    rect(const point& PA,const dim wh );
    rect(const point& PA,const point& PB );
    rect(rect& R) = default;
    rect(rect&& R) noexcept = default;
    rect(const rect&) = default;
    ~rect() = default;

    rect& operator=(const rect&) = default;
    rect& operator=(rect&& R) noexcept = default;
    std::string operator *() {return infos();}
    [[nodiscard]] int Area() const { return width * height; }
    /// Inclusion inclusive de @p Pt. Un rect de dimension nulle (ou inversé) ne contient aucun point.
    [[nodiscard]] bool Contains(const point& Pt) const {
        return width > 0 && height > 0
            && Pt.x >= a.x && Pt.x <= b.x
            && Pt.y >= a.y && Pt.y <= b.y;
    }
    [[nodiscard]] bool operator==(const rect& rhs) const {
        return a == rhs.a && b == rhs.b && width == rhs.width && height == rhs.height;
    }
    [[nodiscard]] bool operator!=(const rect& rhs) const { return !((*this) == rhs); }

    // Relational Assign operations :
    // Toutes ces opérations synchronisent width/height avec a/b via normalize().
    rect& operator |= (const rect& rhs) { a = a.min(rhs.a); b = b.max(rhs.b); return normalize(); }
    rect& operator &= (const rect& rhs) { a = a.max(rhs.a); b = b.min(rhs.b); return normalize(); }
    rect& operator += (const rect& rhs) { a += rhs.a; b += rhs.b; return normalize(); }
    rect& operator -= (const rect& rhs) { a -= rhs.a; b -= rhs.b; return normalize(); }
    rect& operator += (point Pt)
    {
        a += Pt;
        b += Pt;
        return *this;
    }
    rect& operator -= (point Pt)
    {
        a -= Pt;
        b -= Pt;
        return *this;
    }


    // Relational operations :
    [[nodiscard]] bool operator<(const rect& rhs) const { return Area() < rhs.Area(); }
    [[nodiscard]] bool operator>(const rect& rhs) const { return Area() > rhs.Area(); }
    [[nodiscard]] bool operator[](const point Pt) const {return Contains(Pt);}
    [[nodiscard]] bool operator[](const rect& rhs) const {return Contains(rhs.a) && Contains(rhs.b);}

    // Arithmetic & logic operations:
    [[nodiscard]] rect operator+(const point& Pt) const { return {a+Pt,b+Pt}; }
    [[nodiscard]] rect operator-(const point& Pt) const { return {a-Pt,b-Pt}; }
    [[nodiscard]] rect operator|(const rect& rhs) const { return {a.min(rhs.a),b.max(rhs.b)}; }
    [[nodiscard]] rect operator&(const rect& rhs) const;
    [[nodiscard]] rect operator/(const rect& rhs) const;
    [[nodiscard]] rect operator+(const rect& rhs) const { return {a+rhs.a,b+rhs.b}; }
    [[nodiscard]] rect operator-(const rect& rhs) const { return {a-rhs.a,b-rhs.b}; }

    // Reports :
    [[nodiscard]] std::string ToString() const;
    [[nodiscard]] std::string operator*()const;
    [[nodiscard]] Integers::I32 Size() const { return width * height; }

    // Internal Public operations :
    /// Copie locale du rect, ancrée en (0,0) avec les mêmes dimensions.
    [[nodiscard]] rect Local() const;
    /// Vrai si le rect ne couvre aucune cellule (dimension nulle ou négative).
    [[nodiscard]] bool empty() const { return width <= 0 || height <= 0; }
    /// Recalcule width/height depuis a/b et canonicalise les intersections vides
    /// (a > b) en rect vide cohérent : width = height = 0, b = a - 1.
    rect& normalize();
    rem::code Goto(const point& Pt);
    void    Home() { cursor = point{0,0}; }
    explicit operator bool() const { return width > 0 && height > 0; }
    bool operator++();
    bool operator++(int);
    bool operator--();
    bool operator--(int);

    //Predict operations:
    rem::code can_push(point& Pt) const;
    rem::code CanPull(point& Pt);
    [[nodiscard]] point     BottomLeft() const { return {a.x,b.y}; }
    [[nodiscard]] point     TopRight() const { return {b.x,a.y}; }
    [[nodiscard]] point     Center() const { return {a.x + width/2,a.y + height/2}; }
    [[nodiscard]] point     TopLeft() const { return {a.x,a.y}; }
    [[nodiscard]] point     BottomRight() const { return {b.x,b.y}; }

    std::string infos();
};
}//namespace sl