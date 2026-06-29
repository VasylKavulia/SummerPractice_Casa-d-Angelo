#ifndef REGISTERFORM_H
#define REGISTERFORM_H

#include <QDialog>

namespace Ui {
class RegisterForm;
}

class DatabaseManager;

// RegisterForm — діалог реєстрації нового користувача системи Casa d'Angelo.
// Перевіряє заповненість полів, збіг паролів, унікальність логіна,
// а потім записує нового користувача у таблицю users.
class RegisterForm : public QDialog
{
    Q_OBJECT

public:
    explicit RegisterForm(DatabaseManager *db, QWidget *parent = nullptr);
    ~RegisterForm() override;

private slots:
    void onRegisterClicked();
    void onCancelClicked();

private:
    Ui::RegisterForm *ui;
    DatabaseManager  *m_db;

    void showError(const QString &msg);
    void clearError();

    // Повертає "agent" або "admin" залежно від вибору у cbRole
    QString selectedRole() const;
};

#endif // REGISTERFORM_H
