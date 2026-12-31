#include "playground.h"

#include <sl/log.h>

rem::code playground::start_log_thread()
{
    m_log.open(std::ios_base::out|std::ios_base::trunc);
    log::info << rem::this_location() << log::eol;
    log::write << "Started logbook thread." << log::eol;
    return rem::Ready;
}

rem::code playground::end_log_thread()
{
    log::info << rem::this_location() << log::eol;
    m_log.stop(); // waits for  the log::file::run to gracefully terminates.
    return rem::Done;
}
