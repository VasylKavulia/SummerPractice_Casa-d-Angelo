#ifndef LOGINFORM_H
#define LOGINFORM_H

#include <QDialog>
#include "models/user.h"

namespace Ui {
class LoginForm;
}

class DatabaseManager;

// LoginForm — діалог входу до системи Casa d'Angelo.
// Перевіряє логін/пароль через DatabaseManager; при успіху
// зберігає користувача у SessionContext та емітує сигнал loggedIn.
class LoginForm : public QDialog
{
    Q_OBJECT

public:
    explicit LoginForm(DatabaseManager *db, QWidget *parent = nullptr);
    ~LoginForm() override;

signals:
    // Емітується після успішного входу; передає авторизованого користувача
    void loggedIn(const User &user);

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onShowPasswordToggled(bool checked);

private:
    Ui::LoginForm *ui;
    DatabaseManager *m_db;

    void showError(const QString &msg);
    void clearError();
};

#endif // LOGINFORM_H
