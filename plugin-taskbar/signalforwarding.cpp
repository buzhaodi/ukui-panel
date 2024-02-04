//
// Created by hxf on 9/21/23.
//
#include "signalforwarding.h"

#include <QVariant>
#include "windowmanager/windowmanager.h"

#ifdef EXPAND_MACRO
#undef EXPAND_MACRO
#endif
#define EXPAND_MACRO(signalName) connect(kdk::WindowManager::self(), &kdk::WindowManager::signalName, this, &SignalForwarding::signalName##TypeConvert);

SignalForwarding::SignalForwarding(QObject *parent) : QDBusAbstractAdaptor(parent) {
    ARGS(windowAdded, windowRemoved, titleChanged, iconChanged, onAllDesktopsChanged, demandsAttentionChanged, skipTaskbarChanged)
}
