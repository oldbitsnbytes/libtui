#pragma once

#include <sl/log.h>
#include <sl/rem.h>

/// Bac à sable de développement libtui.
///
/// La démo `examples/demo.cxx` reste un aperçu figé de la fondation ; le
/// playground est le lieu de la réécriture progressive, en commençant par le
/// démarrage et l'arrêt du logger.
class playground {
public:
    rem::code start_log_thread();
    rem::code end_log_thread();

private:
    class log m_log{"playground"};
};
