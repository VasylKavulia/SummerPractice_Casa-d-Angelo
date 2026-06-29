#include "userdialog.h"
#include "ui_userdialog.h"
#include "database/databasemanager.h"

#include <QMessageBox>
#include <QRegularExpression>

UserDialog::UserDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::UserDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Додати користувача" : "Редагувати користувача");

    if (m_editId > 0) {
        // У режимі редагування — пароль обов'язковий (нового хешу немає в пам'яті)
        ui->editPassword->setPlaceholderText("Введіть новий пароль (мін. 6 символів)");
    }

    connect(ui->buttonBox,         &QDialogButtonBox::accepted, this, &UserDialog::onAccepted);
    connect(ui->buttonBox,         &QDialogButtonBox::rejected, this, &UserDialog::reject);
    connect(ui->checkShowPassword, &QCheckBox::toggled,         this, &UserDialog::onShowPasswordToggled);

    ui->editFullName->setToolTip("Прізвище, ім'я та по батькові співробітника");
    ui->editUsername->setToolTip("Логін для входу в систему (лише латиниця та цифри)");
    ui->editPassword->setToolTip("Пароль (мінімум 6 символів). Зберігається у вигляді SHA-256 хешу");
    ui->checkShowPassword->setToolTip("Показати/сховати введений пароль");
    ui->comboRole->setToolTip("Роль: admin — повний доступ, agent — без управління користувачами");

    if (m_editId > 0) populate();
}

UserDialog::~UserDialog() { delete ui; }

void UserDialog::populate()
{
    // Шукаємо запис у загальному списку за id
    const auto all = m_db->getAllUsers();
    QVariantMap found;
    for (const auto &r : all) {
        if (r["id"].toInt() == m_editId) { found = r; break; }
    }
    if (found.isEmpty()) return;

    ui->editFullName->setText(found["full_name"].toString());
    ui->editUsername->setText(found["username"].toString());
    // Пароль не відображаємо — хеш не передається через getAllUsers()

    const QString role = found["role"].toString();
    for (int i = 0; i < ui->comboRole->count(); ++i) {
        if (ui->comboRole->itemText(i) == role) {
            ui->comboRole->setCurrentIndex(i);
            break;
        }
    }
}

bool UserDialog::validate()
{
    ui->lblError->clear();

    if (ui->editFullName->text().trimmed().isEmpty()) {
        showError("ПІБ є обов'язковим полем.");
        ui->editFullName->setFocus();
        return false;
    }

    const QString username = ui->editUsername->text().trimmed();
    if (username.isEmpty()) {
        showError("Логін є обов'язковим полем.");
        ui->editUsername->setFocus();
        return false;
    }
    static const QRegularExpression reLogin(R"(^[A-Za-z0-9_]{3,32}$)");
    if (!reLogin.match(username).hasMatch()) {
        showError("Логін може містити лише латинські літери, цифри та підкреслення (3–32 символи).");
        ui->editUsername->setFocus();
        return false;
    }

    const QString password = ui->editPassword->text();
    if (password.isEmpty()) {
        showError(m_editId < 0
            ? "Пароль є обов'язковим при створенні нового користувача."
            : "Введіть новий пароль для збереження змін.");
        ui->editPassword->setFocus();
        return false;
    }
    if (password.length() < 6) {
        showError("Пароль має містити щонайменше 6 символів.");
        ui->editPassword->setFocus();
        return false;
    }

    return true;
}

void UserDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void UserDialog::onShowPasswordToggled(bool checked)
{
    ui->editPassword->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
}

void UserDialog::onAccepted()
{
    if (!validate()) return;

    const QString fullName = ui->editFullName->text().trimmed();
    const QString username = ui->editUsername->text().trimmed();
    const QString hash     = DatabaseManager::hashPassword(ui->editPassword->text());
    const QString role     = ui->comboRole->currentText();

    const bool ok = (m_editId < 0)
        ? m_db->insertUser(username, hash, role, fullName)
        : m_db->updateUser(m_editId, username, hash, role, fullName);

    if (ok) {
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти дані користувача:\n" + m_db->lastError());
    }
}
