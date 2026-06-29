#include "user.h"

User::User()
    : m_id(0)
{}

User::User(int id, const QString &username, const QString &passwordHash,
           const QString &role, const QString &fullName)
    : m_id(id)
    , m_username(username)
    , m_passwordHash(passwordHash)
    , m_role(role)
    , m_fullName(fullName)
{}

QString User::summary() const
{
    return QString("Користувач: %1 | Роль: %2 | ПІБ: %3")
        .arg(m_username, m_role, m_fullName);
}

bool User::validate(QString &err) const
{
    if (m_username.trimmed().isEmpty()) {
        err = "Логін користувача не може бути порожнім.";
        return false;
    }
    if (m_username.contains(' ')) {
        err = "Логін не може містити пробіли.";
        return false;
    }
    if (m_role != QLatin1String("admin") && m_role != QLatin1String("agent")) {
        err = "Роль має бути 'admin' або 'agent'.";
        return false;
    }
    return true;
}
