#include "playground.h"

#include <iostream>

int main()
{
    auto r = playground::run();
    std::cout << r << std::endl;
    return r == rem::code::Ok ? 0 : 1;
}
