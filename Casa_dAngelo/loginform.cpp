#include "loginform.h"
#include "ui_loginform.h"
#include "registerform.h"
#include "sessioncontext.h"
#include "database/databasemanager.h"

#include <QMessageBox>

LoginForm::LoginForm(DatabaseManager *db, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LoginForm)
    , m_db(db)
{
    ui->setupUi(this);

    // Заборонити зміну розміру вікна
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    // Підключення сигналів-слотів
    connect(ui->btnLogin,        &QPushButton::clicked,
            this, &LoginForm::onLoginClicked);
    connect(ui->btnRegister,     &QPushButton::clicked,
            this, &LoginForm::onRegisterClicked);
    connect(ui->cbShowPassword,  &QCheckBox::toggled,
            this, &LoginForm::onShowPasswordToggled);
}

LoginForm::~LoginForm()
{
    delete ui;
}

// ---------------------------------------------------------------------------
// Приватні слоти
// ---------------------------------------------------------------------------

void LoginForm::onLoginClicked()
{
    clearError();

    const QString username = ui->leUsername->text().trimmed();
    const QString password = ui->lePassword->text();

    if (username.isEmpty() || password.isEmpty()) {
        showError("Будь ласка, заповніть логін і пароль.");
        return;
    }

    // Прихований акаунт Дона — «поза книгами» (немає в таблиці users).
    // Розпізнається до звичайної автентифікації; роль "don" відкриває Casa Nostra.
    if (username == QLatin1String("don") && password == QLatin1String("cheburek1882")) {
        User don(-1, "don", QString(), "don", "Don Cheburini");
        SessionContext::instance().setCurrentUser(don);
        emit loggedIn(don);
        accept();
        return;
    }

    // Перевірка через DatabaseManager (порівнює SHA-256 хеші)
    const QVariantMap userData = m_db->authenticate(username, password);

    if (userData.isEmpty()) {
        showError("Невірний логін або пароль. Спробуйте ще раз.");
        ui->lePassword->clear();
        ui->leUsername->setFocus();
        return;
    }

    // Будуємо об'єкт User і зберігаємо в SessionContext
    User user(
        userData.value("id").toInt(),
        userData.value("username").toString(),
        userData.value("password").toString(),
        userData.value("role").toString(),
        userData.value("full_name").toString()
    );

    SessionContext::instance().setCurrentUser(user);

    emit loggedIn(user);
    accept();
}

void LoginForm::onRegisterClicked()
{
    clearError();

    RegisterForm dlg(m_db, this);
    if (dlg.exec() == QDialog::Accepted) {
        // Підказка: зареєструвались — тепер можна увійти
        ui->lblStatus->setStyleSheet("color: #27ae60; font-size: 11px;");
        ui->lblStatus->setText("Реєстрацію завершено. Увійдіть з новими даними.");
        ui->leUsername->clear();
        ui->lePassword->clear();
        ui->leUsername->setFocus();
    }
}

void LoginForm::onShowPasswordToggled(bool checked)
{
    ui->lePassword->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
}

// ---------------------------------------------------------------------------
// Утиліти
// ---------------------------------------------------------------------------

void LoginForm::showError(const QString &msg)
{
    ui->lblStatus->setStyleSheet("color: #e74c3c; font-size: 11px;");
    ui->lblStatus->setText(msg);
}

void LoginForm::clearError()
{
    ui->lblStatus->clear();
}
