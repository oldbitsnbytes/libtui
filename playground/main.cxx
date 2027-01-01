#include "playground.h"

#include <iostream>

int main()
{
    playground pg;

    const auto started = pg.start_log_thread();
    const auto result = pg.run();
    const auto stopped = pg.end_log_thread();

    std::cout << started << std::endl;
    std::cout << result << std::endl;
    std::cout << stopped << std::endl;

    return (started == rem::Ready && result == rem::code::Ok && stopped == rem::Done) ? 0 : 1;
}
