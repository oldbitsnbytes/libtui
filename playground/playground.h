#pragma once

#include <sl/tui/application.h>

class playground_widget;

/// Bac à sable de développement libtui.
///
/// Seul exécutable du projet : playground est l'application elle-même et son
/// moteur. Les fonctionnalités y sont ajoutées palier par palier, un nouveau
/// palier n'étant ajouté qu'après correction des bugs du précédent.
class playground : public sl::tui::application {
public:
    playground();

protected:
    rem::code setup() override;
    bool on_event(sl::tui::event& ev) override;

private:
    playground_widget* m_widget{nullptr};
};
