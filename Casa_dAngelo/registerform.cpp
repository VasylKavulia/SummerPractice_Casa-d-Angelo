#include "registerform.h"
#include "ui_registerform.h"
#include "database/databasemanager.h"

#include <QMessageBox>

RegisterForm::RegisterForm(DatabaseManager *db, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::RegisterForm)
    , m_db(db)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    connect(ui->btnRegister, &QPushButton::clicked,
            this, &RegisterForm::onRegisterClicked);
    connect(ui->btnCancel, &QPushButton::clicked,
            this, &RegisterForm::onCancelClicked);
}

RegisterForm::~RegisterForm()
{
    delete ui;
}

// ---------------------------------------------------------------------------
// Приватні слоти
// ---------------------------------------------------------------------------

void RegisterForm::onRegisterClicked()
{
    clearError();

    const QString username = ui->leUsername->text().trimmed();
    const QString password = ui->lePassword->text();
    const QString confirm  = ui->leConfirm->text();
    const QString fullName = ui->leFullName->text().trimmed();
    const QString role     = selectedRole();

    // --- Валідація ---
    if (username.isEmpty() || password.isEmpty() || confirm.isEmpty() || fullName.isEmpty()) {
        showError("Усі поля обов'язкові для заповнення.");
        return;
    }
    if (username.length() < 3) {
        showError("Логін має містити щонайменше 3 символи.");
        return;
    }
    if (password.length() < 6) {
        showError("Пароль має містити щонайменше 6 символів.");
        return;
    }
    if (password != confirm) {
        showError("Паролі не збігаються. Перевірте введені дані.");
        ui->leConfirm->clear();
        ui->leConfirm->setFocus();
        return;
    }

    // Перевірка унікальності логіна
    const QVariantMap existing = m_db->getUserByUsername(username);
    if (!existing.isEmpty()) {
        showError(QString("Логін «%1» вже зайнятий. Оберіть інший.").arg(username));
        ui->leUsername->setFocus();
        return;
    }

    // --- Збереження ---
    const QString hash = DatabaseManager::hashPassword(password);
    const bool ok = m_db->insertUser(username, hash, role, fullName);

    if (!ok) {
        showError("Помилка при збереженні. Спробуйте пізніше.");
        return;
    }

    QMessageBox::information(this,
        "Реєстрацію завершено",
        QString("Обліковий запис «%1» успішно створено.\n"
                "Тепер ви можете увійти до системи.").arg(username));
    accept();
}

void RegisterForm::onCancelClicked()
{
    reject();
}

// ---------------------------------------------------------------------------
// Утиліти
// ---------------------------------------------------------------------------

void RegisterForm::showError(const QString &msg)
{
    ui->lblStatus->setStyleSheet("color: #e74c3c; font-size: 11px;");
    ui->lblStatus->setText(msg);
}

void RegisterForm::clearError()
{
    ui->lblStatus->clear();
}

QString RegisterForm::selectedRole() const
{
    // Самостійна реєстрація завжди створює агента. Підвищити роль до
    // адміністратора може лише чинний адміністратор через керування користувачами.
    return QStringLiteral("agent");
}
