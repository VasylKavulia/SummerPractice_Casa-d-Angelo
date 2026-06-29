#include "mainwindow.h"
#include "loginform.h"
#include "sessioncontext.h"
#include "theme.h"
#include "database/databasemanager.h"

#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Глобальна тема «біле + золото» (із збереженим акцентом або золотом за
    // замовчуванням). Застосовується до всіх вікон, включно з формою входу.
    a.setStyleSheet(Theme::buildAppStyle(Theme::savedAccent()));

    // Шлях до БД — поряд із виконуваним файлом застосунку
    const QString dbPath = QDir(QCoreApplication::applicationDirPath()).filePath("casa.db");
    qInfo() << "Шлях до бази даних:" << dbPath;

    // Ініціалізація бази даних
    DatabaseManager db(dbPath);

    if (!db.isOpen()) {
        QMessageBox::critical(nullptr,
            "Помилка запуску",
            QString("Не вдалося відкрити базу даних:\n%1\n\nПрограма буде закрита.")
                .arg(db.lastError()));
        return 1;
    }

    if (!db.initSchema()) {
        QMessageBox::critical(nullptr,
            "Помилка бази даних",
            QString("Не вдалося ініціалізувати схему БД:\n%1\n\nПрограма буде закрита.")
                .arg(db.lastError()));
        return 1;
    }

    if (!db.seedIfEmpty()) {
        QMessageBox::warning(nullptr,
            "Попередження",
            QString("Помилка при заповненні тестовими даними:\n%1")
                .arg(db.lastError()));
    }

    // Гарантуємо наявність обов'язкових акаунтів (зокрема агента Василя)
    // також у БД, що була заповнена попередніми запусками.
    db.ensureSeedAccounts();

    // -----------------------------------------------------------------------
    // Цикл «вхід → головне вікно». Після виходу з акаунта (а не закриття
    // застосунку) повертаємося до вікна входу для авторизації іншим користувачем.
    // -----------------------------------------------------------------------
    for (;;) {
        LoginForm loginForm(&db);

        bool loggedIn = false;
        QObject::connect(&loginForm, &LoginForm::loggedIn,
                         [&loggedIn](const User &) { loggedIn = true; });

        if (loginForm.exec() != QDialog::Accepted || !loggedIn) {
            // Користувач закрив вікно входу без авторизації — завершуємо
            return 0;
        }

        // Головне вікно живе до закриття; подальша гілка залежить від причини
        bool logout = false;
        {
            MainWindow w(&db);
            w.show();
            QApplication::exec();          // повертається після закриття вікна
            logout = w.isLogoutRequested();
        }

        if (!logout) {
            // Звичайне закриття застосунку
            return 0;
        }

        // Вихід з акаунта — очищаємо сесію і знову показуємо вікно входу
        SessionContext::instance().clear();
    }
}
