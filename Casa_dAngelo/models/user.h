#ifndef USER_H
#define USER_H

#include "entity.h"

// User — користувач застосунку (адміністратор або страховий агент).
// Відповідає таблиці users у БД.
class User : public Entity
{
public:
    User();
    User(int id, const QString &username, const QString &passwordHash,
         const QString &role, const QString &fullName);
    ~User() override = default;

    // Гетери
    int     id()           const { return m_id; }
    QString username()     const { return m_username; }
    QString passwordHash() const { return m_passwordHash; }
    QString role()         const { return m_role; }
    QString fullName()     const { return m_fullName; }

    // Зручний предикат для перевірки ролі
    bool isAdmin() const { return m_role == QLatin1String("admin"); }

    // Сетери
    void setId(int v)                      { m_id = v; }
    void setUsername(const QString &v)        { m_username = v; }
    void setPasswordHash(const QString &v)    { m_passwordHash = v; }
    void setRole(const QString &v)            { m_role = v; }
    void setFullName(const QString &v)        { m_fullName = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

private:
    int     m_id;
    QString m_username;
    QString m_passwordHash;
    QString m_role;      // admin або agent
    QString m_fullName;
};

#endif // USER_H
