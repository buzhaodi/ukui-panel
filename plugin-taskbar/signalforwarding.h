//
// Created by hxf on 9/21/23.
//
#pragma once
#include <QtCore/QObject>
#include <QtDBus/QDBusAbstractAdaptor>
#include <QtDBus/QDBusVariant>

#define SYMBOL_CATENATE(arg1, arg2) arg1 ## arg2
#define SYMBOL_CATENATE_WITH_MACRO(arg1, arg2) SYMBOL_CATENATE(arg1, arg2)

#define ATTR(args) args
#define ARG_1(arg) EXPAND_MACRO(arg)
#define ARG_2(arg, ...) ARG_1(arg) ATTR(ARG_1(__VA_ARGS__))
#define ARG_3(arg, ...) ARG_1(arg) ATTR(ARG_2(__VA_ARGS__))
#define ARG_4(arg, ...) ARG_1(arg) ATTR(ARG_3(__VA_ARGS__))
#define ARG_5(arg, ...) ARG_1(arg) ATTR(ARG_4(__VA_ARGS__))
#define ARG_6(arg, ...) ARG_1(arg) ATTR(ARG_5(__VA_ARGS__))
#define ARG_7(arg, ...) ARG_1(arg) ATTR(ARG_6(__VA_ARGS__))
#define ARG_8(arg, ...) ARG_1(arg) ATTR(ARG_7(__VA_ARGS__))
#define ARG_9(arg, ...) ARG_1(arg) ATTR(ARG_8(__VA_ARGS__))
#define ARG_10(arg, ...) ARG_1(arg) ATTR(ARG_9(__VA_ARGS__))
#define ARG_11(arg, ...) ARG_1(arg) ATTR(ARG_10(__VA_ARGS__))
#define ARG_12(arg, ...) ARG_1(arg) ATTR(ARG_11(__VA_ARGS__))
#define ARG_13(arg, ...) ARG_1(arg) ATTR(ARG_12(__VA_ARGS__))
#define ARG_14(arg, ...) ARG_1(arg) ATTR(ARG_13(__VA_ARGS__))
#define ARG_15(arg, ...) ARG_1(arg) ATTR(ARG_14(__VA_ARGS__))
#define ARG_16(arg, ...) ARG_1(arg) ATTR(ARG_15(__VA_ARGS__))

#define COUNT_PARMS_IMP(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, NUM, ...) NUM
#define COUNT_PARMS(...) \
    ATTR(COUNT_PARMS_IMP(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0))

#define ARGS(...) \
    ATTR(SYMBOL_CATENATE_WITH_MACRO(ARG_, ATTR(COUNT_PARMS(__VA_ARGS__)))(__VA_ARGS__))

class SignalForwarding : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.ukui.panel.signalforwarding")
public:
    SignalForwarding(QObject *parent = nullptr);

#ifdef EXPAND_MACRO
#undef EXPAND_MACRO
#endif
#define EXPAND_MACRO(signalName) Q_SIGNALS: \
                                 void signalName(QDBusVariant winId); \
                                 public Q_SLOTS: \
                                 void signalName##TypeConvert(const QVariant& winId) { \
                                 emit signalName(QDBusVariant(winId));}
    ARGS(windowAdded, windowRemoved, titleChanged, iconChanged, onAllDesktopsChanged, demandsAttentionChanged, skipTaskbarChanged)
};
