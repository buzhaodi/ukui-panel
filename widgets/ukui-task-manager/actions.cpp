//
// Created by zpf on 2023/7/3.
//

#include "actions.h"
namespace TaskManager {
class ActionPrivate
{
public:
    QString m_name;
    QString m_displayName;
    QIcon m_icon;
    Action::Type m_type =  Action::Type::Invalid;
    bool m_enable = true;
};

Action::Action(const QString &name, const QString &displayName, const QIcon &icon, Type type): d(new ActionPrivate)
{
    d->m_name = name;
    d->m_displayName = displayName;
    d->m_icon = icon;
    d->m_type = type;
}

Action::Action(const Action &other): d(new ActionPrivate(*other.d))
{
}

Action::~Action()
{
    if(d) {
        delete d;
        d = nullptr;
    }
}

Action &Action::operator=(const Action &other)
{
    *d = *other.d;
    return *this;
}

Action &Action::operator=(Action &&other) Q_DECL_NOEXCEPT
{
    d = other.d;
    other.d = nullptr;
    return *this;
}

QString Action::name() const
{
    return d->m_name;
}

QString Action::displayName() const
{
    return d->m_displayName;
}

QIcon Action::icon() const
{
    return d->m_icon;
}

Action::Type Action::type() const
{
    return d->m_type;
}

void Action::setName(const QString &name)
{
    d->m_name = name;
}

void Action::setDisplayName(const QString &displayName)
{
   d->m_displayName = displayName;
}

void Action::setIcon(const QIcon &icon)
{
    d->m_icon = icon;
}

void Action::setType(const Action::Type &type)
{
    d->m_type = type;
}

bool Action::operator==(const Action &other) const
{
    return(d->m_name == other.name()
    && d->m_type == other.type());
}

bool Action::enable()
{
    return d->m_enable;
}

void Action::setEnable(bool enable)
{
    d->m_enable = enable;
}
}