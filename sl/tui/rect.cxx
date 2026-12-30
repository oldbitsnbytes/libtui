

#include <sl/tui/rect.h>
#include <sl/string.h>

namespace sl {
rect::rect(const point &PA, const dim wh):a(PA){
    b.x = PA.x + wh.width-1;
    width = wh.width;
    b.y = PA.y + wh.height-1;
    height = wh.height;
}

rect::rect(const point &PA, const point &PB) {
    a = PA;
    b = PB;
    width = PB.x - PA.x + 1;
    height = PB.y - PA.y + 1;
}

rect& rect::normalize() {
    if (a.x > b.x || a.y > b.y) {
        // Intersection (ou composition) vide : ancrer en a et aligner b sur le
        // motif des constructeurs rect{x,y,0,0} => b = a - 1. Contains() reste faux.
        width = 0;
        height = 0;
        b = point{a.x - 1, a.y - 1};
    } else {
        width = b.x - a.x + 1;
        height = b.y - a.y + 1;
    }
    return *this;
}

rect rect::operator&(const rect &rhs) const {
    rect r;
    r.a = a.max(rhs.a);
    r.b = b.min(rhs.b);
    r.normalize();
    return r;
}

rect rect::operator/(const rect &rhs) const {

    return {a.max(rhs.a),b.min(rhs.b)};
}

std::string rect::ToString() const
{
    std::string str = "rect{" + *a + ", " + *b + "}";
    sl::string Txt = str;
    Txt << "[" << width << "x" << height << "]";
    return *Txt;
}

std::string rect::operator*() const {
    std::string str = "rect{" + *a + ", " + *b + "}";
    sl::string Txt = str;
    Txt << "[" << width << "x" << height << "]";
    return *Txt;
}

rect rect::Local() const
{
    return rect{0, 0, width, height};
}

rem::code rect::Goto(const point& Pt)
{
    if (Pt.x < 0 || Pt.y < 0 || Pt.x >= width || Pt.y >= height)
        return rem::Rejected;

    cursor = Pt;
    return rem::Accepted;
}

// Avancement row-major du curseur LOCAL. Le curseur reste borné à
// [0,width) x [0,height) ; un dépassement laisse le curseur sur la dernière
// cellule valide et retourne false (le painter pose alors son itérateur en fin).
bool rect::operator++()
{
    if (width <= 0 || height <= 0)
        return false;

    if (cursor.x + 1 < width) {
        ++cursor.x;
        return true;
    }
    cursor.x = 0;
    if (cursor.y + 1 < height) {
        ++cursor.y;
        return true;
    }
    cursor.x = width - 1;
    cursor.y = height - 1;
    return false;
}

bool rect::operator++(int)
{
    return ++(*this);
}

bool rect::operator--()
{
    if (width <= 0 || height <= 0)
        return false;

    if (cursor.x > 0) {
        --cursor.x;
        return true;
    }
    if (cursor.y > 0) {
        cursor.x = width - 1;
        --cursor.y;
        return true;
    }
    cursor.x = 0;
    cursor.y = 0;
    return false;
}

bool rect::operator--(int)
{
    return --(*this);
}

rem::code rect::can_push(point& Pt) const
{
    if (((cursor.x + cursor.y*width) + (Pt.x + Pt.y*width)) > width*height) return rem::Oob;

    Pt.x = cursor.x+Pt.x % width;
    Pt.y = cursor.y+Pt.y % height;
    return rem::Done;
}



rem::code rect::CanPull(point& Pt)
{
    if (((cursor.x + cursor.y*width) - (Pt.x + Pt.y*width)) < 0) return rem::Oob;
    Pt.x = cursor.x-Pt.x;
    Pt.y = cursor.y-Pt.y;
    return rem::Reimplement;
}

std::string rect::infos()
{
    return std::format("crect: ({},{})-({},{})[{}x{}]:{}", a.x, a.y, b.x, b.y, width, height, Area());
}
}
