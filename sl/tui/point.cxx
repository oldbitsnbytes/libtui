

#include <sl/tui/point.h>
#include <format>



namespace sl {
point& point::operator-=(const point& dxy)
{
    x -= dxy.x;
    y -= dxy.y;
    return *this;
}

point& point::operator+=(const point& dxy)
{
    x += dxy.x;
    y += dxy.y;
    return *this;
}

bool point::operator==(point Pt) const
{
    return Pt.x == x && Pt.y == y;
}

bool point::operator>(point Pt) const
{
    return Pt.x > x && Pt.y > y;
}

bool point::operator<(point Pt) const
{
    return Pt.x < x && Pt.y < y;
}

bool point::operator<=(point Pt) const
{
    return Pt.x <= x && Pt.y <= y;
}

bool point::operator>=(point Pt) const
{
    return Pt.x >= x && Pt.y >= y;
}

point point::operator+(const point& Pt) const
{
    return {x+Pt.x, y+Pt.y};
}

point point::operator-(const point& Pt) const
{
    return {x-Pt.x, y-Pt.y};
}

point point::max(const point& Pt) const
{
    return {x > Pt.x ? x:Pt.x, y > Pt.y ? y:Pt.y};
}

point point::min(const point& Pt) const
{
    return {x < Pt.x ? x:Pt.x, y < Pt.y ? y:Pt.y};
}


point& point::operator++()
{
    ++x;
    return *this;
}

point& point::operator++(int)
{
    ++y;
    return *this;
}

point& point::operator--()
{
    --x;
    return *this;
}

point& point::operator--(int)
{
    --y;
    return *this;
}

point& point::operator()(int aX, int aY)
{
    x = aX;
    y = aY;
    return *this;
}

point::operator std::string() const
{
    return std::format("({},{})", x,y);
}

std::string point::operator*() const {
    return std::format("({},{})", x,y);
}

std::string point::to_string() const
{
    return std::format("{},{}", x,y);
}

std::string point::str() const
{
    return std::format("({},{})", x,y);
}
} // namespace sl
