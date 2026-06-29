#ifndef SESSIONCONTEXT_H
#define SESSIONCONTEXT_H

#include "models/user.h"

// SessionContext — синглтон, що зберігає поточного авторизованого користувача.
// Доступний з будь-якого місця застосунку через SessionContext::instance().
class SessionContext
{
public:
    // Повертає єдиний екземпляр
    static SessionContext &instance()
    {
        static SessionContext ctx;
        return ctx;
    }

    // Зберегти користувача після успішного входу
    void setCurrentUser(const User &user) { m_user = user; m_loggedIn = true; }

    // Очистити сесію (вихід)
    void clear() { m_user = User(); m_loggedIn = false; }

    // Чи є активна сесія
    bool isLoggedIn() const { return m_loggedIn; }

    // Поточний користувач
    const User &currentUser() const { return m_user; }

    // Зручні предикати
    bool isAdmin() const { return m_loggedIn && m_user.isAdmin(); }
    bool isAgent() const { return m_loggedIn && m_user.role() == QLatin1String("agent"); }
    // Прихований режим Дона (вхід «поза книгами» — не з таблиці users)
    bool isDon() const { return m_loggedIn && m_user.role() == QLatin1String("don"); }

private:
    SessionContext() : m_loggedIn(false) {}
    SessionContext(const SessionContext &) = delete;
    SessionContext &operator=(const SessionContext &) = delete;

    User m_user;
    bool m_loggedIn;
};

#endif // SESSIONCONTEXT_H
