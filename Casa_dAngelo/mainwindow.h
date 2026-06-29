#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QVariantMap>
#include <QTableWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class DatabaseManager;
class QLabel;
class QAction;

// MainWindow — головне вікно застосунку Casa d'Angelo.
// Відображає всі сутності у вкладках, забезпечує пошук/фільтрацію,
// головне і контекстне меню, тулбар і статусбар.
// Роль поточного користувача (admin/agent) визначає видимість вкладки «Користувачі».
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager *db, QWidget *parent = nullptr);
    ~MainWindow() override;

    // Перезавантажити всі вкладки з БД
    void refreshAll();

    // Чи користувач запросив вихід з акаунта (а не закриття застосунку).
    // Перевіряється у main() після закриття вікна, щоб повернутися до входу.
    bool isLogoutRequested() const { return m_logoutRequested; }

private slots:
    // -- Пошук --
    void onSearchClientsChanged(const QString &text);
    void onSearchPoliciesChanged(const QString &text);
    void onSearchPaymentsChanged(const QString &text);
    void onSearchClaimsChanged(const QString &text);
    void onSearchInsTypesChanged(const QString &text);
    void onSearchUsersChanged(const QString &text);

    // -- Клієнти --
    void onAddClientClicked();
    void onEditClientClicked();
    void onDeleteClientClicked();
    void onClientsContextMenu(const QPoint &pos);

    // -- Поліси --
    void onAddPolicyClicked();
    void onEditPolicyClicked();
    void onDeletePolicyClicked();
    void onPoliciesContextMenu(const QPoint &pos);

    // -- Платежі --
    void onAddPaymentClicked();
    void onEditPaymentClicked();
    void onDeletePaymentClicked();
    void onPaymentsContextMenu(const QPoint &pos);

    // -- Виплати --
    void onAddClaimClicked();
    void onEditClaimClicked();
    void onDeleteClaimClicked();
    void onClaimsContextMenu(const QPoint &pos);

    // -- Страхування --
    void onAddInsTypeClicked();
    void onEditInsTypeClicked();
    void onDeleteInsTypeClicked();
    void onInsTypesContextMenu(const QPoint &pos);

    // -- Користувачі --
    void onAddUserClicked();
    void onEditUserClicked();
    void onDeleteUserClicked();
    void onUsersContextMenu(const QPoint &pos);

    // -- Меню / тулбар --
    void onActionExportCsv();
    void onActionImportCsv();
    void onActionExit();
    void onActionLogout();
    void onActionRefresh();
    void onActionStats();
    void onActionChangeTheme();
    void onActionAbout();
    void onActionAdd();

    // -- Зміна вкладки --
    void onTabChanged(int index);

private:
    Ui::MainWindow *ui;
    DatabaseManager *m_db;

    // Прихована пасхалка: відкриття реєстру Родини
    // (тригер — слово «cheburek» у будь-якому полі пошуку + Enter)
    void openMafiaPage();

    // -- Ініціалізація --
    void setupConnections();
    void setupSearchCombos();
    void setupRoleVisibility();
    void setupSessionUi();
    void setupToolTips();
    void applyThemeFromSettings();

    // Підпис поточного користувача (постійний віджет статусбару) і дія виходу
    QLabel  *m_userLabel    = nullptr;
    QAction *m_actionLogout = nullptr;
    bool     m_logoutRequested = false;

    // -- Завантаження даних --
    void loadClients();
    void loadPolicies();
    void loadPayments();
    void loadClaims();
    void loadInsuranceTypes();
    void loadUsers();

    // -- Утиліти таблиць --
    // Приховати рядки, що не відповідають text у стовпці col (0 = всі поля)
    static void filterTable(QTableWidget *table, const QString &text, int col);

    // Повернути id із стовпця 0 вибраного рядка (-1 якщо нічого не вибрано)
    static int selectedRowId(QTableWidget *table);

    // Заповнити рядок row значеннями values
    static void fillRow(QTableWidget *table, int row, const QStringList &values);

    // Заборонити редагування і розтягнути стовпці
    static void finalizeTable(QTableWidget *table);

    // Контекстне меню Редагувати / Видалити
    enum class CtxAction { None, Edit, Delete };
    static CtxAction showContextMenu(QTableWidget *table, const QPoint &globalPos);
};

#endif // MAINWINDOW_H
