#include "playground.h"

#include <iostream>

int main()
{
    playground pg;

    auto started = pg.start_log_thread();
    std::cout << started << std::endl;

    auto stopped = pg.end_log_thread();
    std::cout << stopped << std::endl;

    return (started == rem::Ready && stopped == rem::Done) ? 0 : 1;
}
