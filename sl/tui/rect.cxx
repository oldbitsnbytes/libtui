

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

rect rect::operator&(const rect &rhs) const {
    auto pa = a.max(rhs.a);
    auto pb = b.min(rhs.b);
    rect r;
    r.a.x = pa.x;
    r.a.y = pa.y;
    r.b.x = pb.x;
    r.b.y = pb.y;
    r.width = pb.x - pa.x + 1;
    r.height = pb.y - pa.y + 1;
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

rect rect::Local()
{
    return {{0,0}, dim{width, height}};
}

rem::code rect::Goto(const point& Pt)
{
    if (Pt.x < 0 || Pt.y < 0 || Pt.x >= width || Pt.y >= height)
        return rem::Rejected;

    cursor = Pt;
    return rem::Accepted;
}

bool rect::operator++()
{
    if (cursor.x < width)
        return ( cursor.x++, true);
    cursor.x=0;
    return (*this)++;
}

bool rect::operator++(int)
{
    if (cursor.y < height) return ( cursor.y++, true);
    cursor.y = height-1;
    return false;
}

bool rect::operator--()
{
    if (cursor.x > 0) return ( cursor.x--, true);
    cursor.x=width-1;
    return (*this)--;
}

bool rect::operator--(int)
{
    if (cursor.y > 0) return ( cursor.y--, true);
    cursor.y = 0;
    return false;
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
