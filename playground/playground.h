#pragma once

#include <sl/log.h>
#include <sl/rem.h>
#include <sl/tui/application.h>

/// Bac à sable de développement libtui.
///
/// Seul exécutable du projet : les fonctionnalités y sont ajoutées palier par
/// palier, un nouveau palier n'étant ajouté qu'après correction des bugs du
/// précédent.
class playground {
public:
    rem::code start_log_thread();
    rem::code end_log_thread();

private:
    class log m_log{"playground"};
    sl::tui::application m_application{"playground", {}, {}};
};
