#ifndef MAFIADIALOG_H
#define MAFIADIALOG_H

#include <QDialog>
#include <QVector>
#include <QString>

class DatabaseManager;
class QTableWidget;
class QLabel;
class QPushButton;

// MafiaDialog — прихований «реєстр Родини» (пасхалка Casa Nostra).
// Відкривається секретним словом «cheburek» у полі пошуку. Має 3 рівні доступу:
//   • Дон   — повне редагування реєстру (статуси, долі, ціни, нотатки);
//   • Адмін — перегляд усього реєстру та цін (тільки читання);
//   • Агент — дошка контрактів (ліквідація/переговори/розшук) з винагородами
//             та можливістю прийняти роботу; портфель кришування агент не бачить.
// Дані статусів/цін/виконавців зберігаються у QSettings — БД casa.db незмінна.
class MafiaDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Role { Don, Admin, Agent };

    explicit MafiaDialog(DatabaseManager *db, Role role, QWidget *parent = nullptr);

private:
    // Один запис реєстру Родини
    struct DossierRow {
        QString key;      // стабільний ключ для QSettings (client:<id> / lore:<name>)
        QString company;  // назва компанії
        QString sphere;   // сфера діяльності
        QString status;   // під кришею / ціль / відмовник / ліквідовано / втік
        int     share  = 0;   // доля Родини, %
        int     bounty = 0;   // винагорода за контракт/ліквідацію, грн (0 якщо немає)
        QString takenBy;      // агент, що прийняв контракт
        QString killedBy;     // виконавець ліквідації (хто вбив ціль)
        QString note;
        bool    lore = false; // лор-запис (BookWise / Чистий Лист)
    };

    DatabaseManager *m_db;
    Role             m_role;
    QTableWidget    *m_table     = nullptr;
    QLabel          *m_summary   = nullptr;
    QPushButton     *m_acceptBtn = nullptr;   // лише для агента
    QVector<DossierRow> m_rows;
    QVector<int>        m_contractIndex;       // рядок таблиці агента → індекс m_rows

    bool isDon()   const { return m_role == Role::Don; }
    bool isAdmin() const { return m_role == Role::Admin; }
    bool isAgent() const { return m_role == Role::Agent; }

    void buildUi();
    void loadDossier();                    // зібрати з клієнтів + лор + QSettings
    void saveRow(const DossierRow &r);
    void refreshSummary();

    // Дон / Адмін — повний реєстр
    void populateDossier();
    void onDossierDoubleClicked(int row, int col);   // редагування Дона
    void setSelectedStatus(const QString &status);    // дія Дона

    // Агент — дошка контрактів
    void populateContracts();
    void onAcceptJob();

    static QString statusColor(const QString &status);
    static QString nextStatus(const QString &status);
    static QString defaultStatusFor(int id, int &shareOut);
    static bool    hasContract(const QString &status);
    static QString jobType(const QString &status);
    static int     defaultBounty(const QString &status, int id);
    static QString money(int v);
};

#endif // MAFIADIALOG_H
