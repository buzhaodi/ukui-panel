#include "show-desktop.h"

#include <KWindowSystem>

namespace UkuiPanel {

ShowDesktop::ShowDesktop(QObject *parent) : QObject(parent)
{

}

void ShowDesktop::showDesktop()
{
    KWindowSystem::setShowingDesktop(!KWindowSystem::showingDesktop());
}

} // UkuiPanel
