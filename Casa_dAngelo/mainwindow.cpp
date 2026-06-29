#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "aboutdialog.h"
#include "database/databasemanager.h"
#include "sessioncontext.h"
#include "theme.h"

#include <QMessageBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QMenu>
#include <QAction>
#include <QHeaderView>
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <QSettings>
#include <QToolButton>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QDebug>
#include <algorithm>

#include "clientdialog.h"
#include "insurancetypedialog.h"
#include "policydialog.h"
#include "paymentdialog.h"
#include "claimdialog.h"
#include "userdialog.h"
#include "statsdialog.h"
#include "mafiadialog.h"

// ════════════════════════════════════════════════════════════════
//  Конструктор / деструктор
// ════════════════════════════════════════════════════════════════

MainWindow::MainWindow(DatabaseManager *db, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_db(db)
{
    ui->setupUi(this);

    setupConnections();
    setupSearchCombos();
    setupRoleVisibility();
    setupSessionUi();
    setupToolTips();
    applyThemeFromSettings();
    refreshAll();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ════════════════════════════════════════════════════════════════
//  Прихована пасхалка — Casa Nostra
// ════════════════════════════════════════════════════════════════

void MainWindow::openMafiaPage()
{
    auto &ctx = SessionContext::instance();
    const MafiaDialog::Role role = ctx.isDon()   ? MafiaDialog::Role::Don
                                 : ctx.isAdmin() ? MafiaDialog::Role::Admin
                                                 : MafiaDialog::Role::Agent;
    MafiaDialog dlg(m_db, role, this);
    dlg.exec();
}

// ════════════════════════════════════════════════════════════════
//  Ініціалізація
// ════════════════════════════════════════════════════════════════

void MainWindow::setupConnections()
{
    // ── Пошук ─────────────────────────────────────────────────
    connect(ui->editSearchClients,  &QLineEdit::textChanged,
            this, &MainWindow::onSearchClientsChanged);
    connect(ui->editSearchPolicies, &QLineEdit::textChanged,
            this, &MainWindow::onSearchPoliciesChanged);
    connect(ui->editSearchPayments, &QLineEdit::textChanged,
            this, &MainWindow::onSearchPaymentsChanged);
    connect(ui->editSearchClaims,   &QLineEdit::textChanged,
            this, &MainWindow::onSearchClaimsChanged);
    connect(ui->editSearchInsTypes, &QLineEdit::textChanged,
            this, &MainWindow::onSearchInsTypesChanged);
    connect(ui->editSearchUsers,    &QLineEdit::textChanged,
            this, &MainWindow::onSearchUsersChanged);

    // ── Прихована пасхалка: «cheburek» у будь-якому полі пошуку + Enter ──
    const QList<QLineEdit *> searchFields = {
        ui->editSearchClients, ui->editSearchPolicies, ui->editSearchPayments,
        ui->editSearchClaims,  ui->editSearchInsTypes, ui->editSearchUsers
    };
    for (QLineEdit *field : searchFields) {
        connect(field, &QLineEdit::returnPressed, this, [this, field]{
            if (field->text().trimmed().compare(QLatin1String("cheburek"),
                                                Qt::CaseInsensitive) == 0) {
                field->clear();
                openMafiaPage();
            }
        });
    }

    // ── Критерій пошуку (combo) ────────────────────────────────
    connect(ui->comboSearchClients,  QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchClientsChanged(ui->editSearchClients->text()); });
    connect(ui->comboSearchPolicies, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchPoliciesChanged(ui->editSearchPolicies->text()); });
    connect(ui->comboSearchPayments, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchPaymentsChanged(ui->editSearchPayments->text()); });
    connect(ui->comboSearchClaims,   QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchClaimsChanged(ui->editSearchClaims->text()); });
    connect(ui->comboSearchInsTypes, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchInsTypesChanged(ui->editSearchInsTypes->text()); });
    connect(ui->comboSearchUsers,    QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int){ onSearchUsersChanged(ui->editSearchUsers->text()); });

    // ── Кнопки Клієнти ────────────────────────────────────────
    connect(ui->btnAddClient,    &QPushButton::clicked, this, &MainWindow::onAddClientClicked);
    connect(ui->btnEditClient,   &QPushButton::clicked, this, &MainWindow::onEditClientClicked);
    connect(ui->btnDeleteClient, &QPushButton::clicked, this, &MainWindow::onDeleteClientClicked);
    connect(ui->tableClients, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onClientsContextMenu);

    // ── Кнопки Поліси ─────────────────────────────────────────
    connect(ui->btnAddPolicy,    &QPushButton::clicked, this, &MainWindow::onAddPolicyClicked);
    connect(ui->btnEditPolicy,   &QPushButton::clicked, this, &MainWindow::onEditPolicyClicked);
    connect(ui->btnDeletePolicy, &QPushButton::clicked, this, &MainWindow::onDeletePolicyClicked);
    connect(ui->tablePolicies, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onPoliciesContextMenu);

    // ── Кнопки Платежі ────────────────────────────────────────
    connect(ui->btnAddPayment,    &QPushButton::clicked, this, &MainWindow::onAddPaymentClicked);
    connect(ui->btnEditPayment,   &QPushButton::clicked, this, &MainWindow::onEditPaymentClicked);
    connect(ui->btnDeletePayment, &QPushButton::clicked, this, &MainWindow::onDeletePaymentClicked);
    connect(ui->tablePayments, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onPaymentsContextMenu);

    // ── Кнопки Виплати ────────────────────────────────────────
    connect(ui->btnAddClaim,    &QPushButton::clicked, this, &MainWindow::onAddClaimClicked);
    connect(ui->btnEditClaim,   &QPushButton::clicked, this, &MainWindow::onEditClaimClicked);
    connect(ui->btnDeleteClaim, &QPushButton::clicked, this, &MainWindow::onDeleteClaimClicked);
    connect(ui->tableClaims, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onClaimsContextMenu);

    // ── Кнопки Страхування ────────────────────────────────────
    connect(ui->btnAddInsType,    &QPushButton::clicked, this, &MainWindow::onAddInsTypeClicked);
    connect(ui->btnEditInsType,   &QPushButton::clicked, this, &MainWindow::onEditInsTypeClicked);
    connect(ui->btnDeleteInsType, &QPushButton::clicked, this, &MainWindow::onDeleteInsTypeClicked);
    connect(ui->tableInsTypes, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onInsTypesContextMenu);

    // ── Кнопки Користувачі ────────────────────────────────────
    connect(ui->btnAddUser,    &QPushButton::clicked, this, &MainWindow::onAddUserClicked);
    connect(ui->btnEditUser,   &QPushButton::clicked, this, &MainWindow::onEditUserClicked);
    connect(ui->btnDeleteUser, &QPushButton::clicked, this, &MainWindow::onDeleteUserClicked);
    connect(ui->tableUsers, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onUsersContextMenu);

    // ── Меню / тулбар ─────────────────────────────────────────
    connect(ui->actionExportCsv,    &QAction::triggered, this, &MainWindow::onActionExportCsv);
    connect(ui->actionImportCsv,    &QAction::triggered, this, &MainWindow::onActionImportCsv);
    connect(ui->actionExit,         &QAction::triggered, this, &MainWindow::onActionExit);
    connect(ui->actionRefresh,      &QAction::triggered, this, &MainWindow::onActionRefresh);
    connect(ui->actionStats,        &QAction::triggered, this, &MainWindow::onActionStats);
    connect(ui->actionChangeTheme,  &QAction::triggered, this, &MainWindow::onActionChangeTheme);
    connect(ui->actionAbout,        &QAction::triggered, this, &MainWindow::onActionAbout);
    connect(ui->actionAdd,          &QAction::triggered, this, &MainWindow::onActionAdd);

    // ── Зміна вкладки ─────────────────────────────────────────
    connect(ui->tabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::onTabChanged);

    // ── QToolButton: скинути всі поля пошуку ──────────────────
    connect(ui->toolBtnClearSearch, &QToolButton::clicked, this, [this]() {
        ui->editSearchClients->clear();
        ui->editSearchPolicies->clear();
        ui->editSearchPayments->clear();
        ui->editSearchClaims->clear();
        ui->editSearchInsTypes->clear();
        ui->editSearchUsers->clear();
        statusBar()->showMessage("Пошук скинуто.", 2000);
    });
}

void MainWindow::setupSearchCombos()
{
    // Клієнти
    ui->comboSearchClients->addItems({
        "Всі поля", "Назва компанії", "ЄДРПОУ", "Контактна особа",
        "Телефон", "Email", "Адреса", "Сфера"
    });

    // Поліси (порядок пунктів збігається з порядком стовпців таблиці)
    ui->comboSearchPolicies->addItems({
        "Всі поля", "Номер поліса", "Клієнт", "Вид страхування",
        "Агент", "Початок", "Закінчення", "Страхова сума", "Премія", "Статус"
    });

    // Платежі
    ui->comboSearchPayments->addItems({
        "Всі поля", "Поліс", "Сума", "Дата", "Метод", "Статус"
    });

    // Виплати (порядок пунктів збігається з порядком стовпців таблиці)
    ui->comboSearchClaims->addItems({
        "Всі поля", "Поліс", "Дата події", "Опис", "Сума збитку", "Виплата", "Статус"
    });

    // Страхування
    ui->comboSearchInsTypes->addItems({
        "Всі поля", "Назва", "Опис", "Тариф", "Франшиза"
    });

    // Користувачі
    ui->comboSearchUsers->addItems({
        "Всі поля", "Логін", "Роль", "ПІБ"
    });

    // Підлаштувати ширину всіх combo пошуку під найдовший пункт,
    // щоб текст («Контактна особа», «Вид страхування» тощо) не обрізався.
    const QList<QComboBox *> searchCombos = {
        ui->comboSearchClients,  ui->comboSearchPolicies, ui->comboSearchPayments,
        ui->comboSearchClaims,   ui->comboSearchInsTypes, ui->comboSearchUsers
    };
    for (QComboBox *combo : searchCombos) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        combo->setMinimumContentsLength(14);
    }
}

void MainWindow::setupRoleVisibility()
{
    // Вкладка «Користувачі» — для адміністратора або Дона (повний доступ)
    auto &ctx = SessionContext::instance();
    const bool fullAccess = ctx.isAdmin() || ctx.isDon();
    const int usersTabIndex = ui->tabWidget->indexOf(ui->tabUsers);
    if (usersTabIndex >= 0) {
        ui->tabWidget->setTabVisible(usersTabIndex, fullAccess);
    }
}

void MainWindow::setupSessionUi()
{
    auto &ctx = SessionContext::instance();
    const auto &user = ctx.currentUser();

    // ── Постійний підпис із поточним користувачем ─────────────
    // Додається як permanent-widget статусбару, тому його НЕ стирають
    // тимчасові повідомлення showMessage() (на відміну від попередньої версії).
    const QString roleText = ctx.isDon()   ? "Голова Родини"
                           : ctx.isAdmin() ? "Адміністратор"
                                           : "Агент";
    m_userLabel = new QLabel(QString("👤  %1  ·  %2").arg(user.fullName(), roleText), this);
    m_userLabel->setStyleSheet("padding: 0 12px; font-weight: bold;");
    m_userLabel->setToolTip("Поточний авторизований користувач і його роль");
    statusBar()->addPermanentWidget(m_userLabel);

    // ── Дія «Вийти з акаунта» — меню «Файл» (перед «Вихід») і тулбар ──
    m_actionLogout = new QAction("Вийти з акаунта", this);
    m_actionLogout->setToolTip("Завершити сеанс і повернутися до вікна входу");
    connect(m_actionLogout, &QAction::triggered, this, &MainWindow::onActionLogout);
    ui->menuFile->insertAction(ui->actionExit, m_actionLogout);
    ui->menuFile->insertSeparator(ui->actionExit);
    ui->mainToolBar->addSeparator();
    ui->mainToolBar->addAction(m_actionLogout);
}

void MainWindow::setupToolTips()
{
    // ── Пошук ─────────────────────────────────────────────────
    ui->editSearchClients->setToolTip("Введіть текст для пошуку серед клієнтів");
    ui->editSearchPolicies->setToolTip("Введіть текст для пошуку серед полісів");
    ui->editSearchPayments->setToolTip("Введіть текст для пошуку серед платежів");
    ui->editSearchClaims->setToolTip("Введіть текст для пошуку серед страхових випадків");
    ui->editSearchInsTypes->setToolTip("Введіть текст для пошуку серед видів страхування");
    ui->editSearchUsers->setToolTip("Введіть текст для пошуку серед користувачів");

    ui->comboSearchClients->setToolTip("Поле, за яким виконується пошук клієнтів");
    ui->comboSearchPolicies->setToolTip("Поле, за яким виконується пошук полісів");
    ui->comboSearchPayments->setToolTip("Поле, за яким виконується пошук платежів");
    ui->comboSearchClaims->setToolTip("Поле, за яким виконується пошук страхових випадків");
    ui->comboSearchInsTypes->setToolTip("Поле, за яким виконується пошук видів страхування");
    ui->comboSearchUsers->setToolTip("Поле, за яким виконується пошук користувачів");

    // ── Клієнти ─────────────────────────────────────────────────
    ui->btnAddClient->setToolTip("Додати нового клієнта-бізнес");
    ui->btnEditClient->setToolTip("Редагувати обраного клієнта");
    ui->btnDeleteClient->setToolTip("Видалити обраного клієнта (лише без прив'язаних полісів)");
    ui->tableClients->setToolTip("Подвійний клік або контекстне меню — редагувати/видалити");

    // ── Поліси ──────────────────────────────────────────────────
    ui->btnAddPolicy->setToolTip("Оформити новий страховий поліс");
    ui->btnEditPolicy->setToolTip("Редагувати обраний поліс");
    ui->btnDeletePolicy->setToolTip("Видалити обраний поліс");
    ui->tablePolicies->setToolTip("Список усіх страхових полісів. ПКМ — контекстне меню");

    // ── Платежі ─────────────────────────────────────────────────
    ui->btnAddPayment->setToolTip("Зареєструвати страховий платіж");
    ui->btnEditPayment->setToolTip("Редагувати обраний платіж");
    ui->btnDeletePayment->setToolTip("Видалити обраний платіж");
    ui->tablePayments->setToolTip("Список платежів за полісами. ПКМ — контекстне меню");

    // ── Виплати (claims) ────────────────────────────────────────
    ui->btnAddClaim->setToolTip("Зареєструвати новий страховий випадок");
    ui->btnEditClaim->setToolTip("Редагувати обраний страховий випадок");
    ui->btnDeleteClaim->setToolTip("Видалити обраний страховий випадок");
    ui->tableClaims->setToolTip("Список страхових випадків. ПКМ — контекстне меню");

    // ── Страхування ─────────────────────────────────────────────
    ui->btnAddInsType->setToolTip("Додати новий вид страхування");
    ui->btnEditInsType->setToolTip("Редагувати обраний вид страхування");
    ui->btnDeleteInsType->setToolTip("Видалити вид страхування (не повинен мати пов'язаних полісів)");
    ui->tableInsTypes->setToolTip("Довідник видів страхування з тарифами");

    // ── Користувачі ─────────────────────────────────────────────
    ui->btnAddUser->setToolTip("Додати нового користувача системи");
    ui->btnEditUser->setToolTip("Редагувати обраного користувача");
    ui->btnDeleteUser->setToolTip("Видалити обраного користувача (крім поточного)");
    ui->tableUsers->setToolTip("Список облікових записів. Доступно лише адміністратору");
}

// ════════════════════════════════════════════════════════════════
//  Завантаження даних
// ════════════════════════════════════════════════════════════════

void MainWindow::refreshAll()
{
    loadClients();
    loadPolicies();
    loadPayments();
    loadClaims();
    loadInsuranceTypes();
    // Вкладка «Користувачі» доступна адміністратору та Дону — для обох вантажимо дані
    auto &ctx = SessionContext::instance();
    if (ctx.isAdmin() || ctx.isDon()) {
        loadUsers();
    }
}

void MainWindow::loadClients()
{
    QTableWidget *t = ui->tableClients;
    // Тимчасово вимкнути сортування під час заповнення
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllClients();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["company_name"].toString(),
            r["edrpou"].toString(),
            r["contact_person"].toString(),
            r["phone"].toString(),
            r["email"].toString(),
            r["address"].toString(),
            r["business_type"].toString()
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Клієнти завантажено: %1 записів").arg(rows.size()), 3000);
}

void MainWindow::loadPolicies()
{
    QTableWidget *t = ui->tablePolicies;
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllPolicies();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["policy_number"].toString(),
            r["company_name"].toString(),
            r["insurance_type_name"].toString(),
            r["agent_name"].toString(),
            r["start_date"].toString(),
            r["end_date"].toString(),
            QString::number(r["insured_sum"].toDouble(), 'f', 2),
            QString::number(r["premium"].toDouble(), 'f', 2),
            r["status"].toString()
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Поліси завантажено: %1 записів").arg(rows.size()), 3000);
}

void MainWindow::loadPayments()
{
    QTableWidget *t = ui->tablePayments;
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllPayments();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["policy_number"].toString(),
            QString::number(r["amount"].toDouble(), 'f', 2),
            r["payment_date"].toString(),
            r["method"].toString(),
            r["status"].toString()
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Платежі завантажено: %1 записів").arg(rows.size()), 3000);
}

void MainWindow::loadClaims()
{
    QTableWidget *t = ui->tableClaims;
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllClaims();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["policy_number"].toString(),
            r["claim_date"].toString(),
            r["description"].toString(),
            QString::number(r["claim_amount"].toDouble(), 'f', 2),
            QString::number(r["payout_amount"].toDouble(), 'f', 2),
            r["status"].toString()
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Виплати завантажено: %1 записів").arg(rows.size()), 3000);
}

void MainWindow::loadInsuranceTypes()
{
    QTableWidget *t = ui->tableInsTypes;
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllInsuranceTypes();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["name"].toString(),
            r["description"].toString(),
            QString::number(r["base_rate"].toDouble(), 'f', 2),
            QString::number(r["franchise"].toDouble(), 'f', 2)
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Страхування завантажено: %1 записів").arg(rows.size()), 3000);
}

void MainWindow::loadUsers()
{
    QTableWidget *t = ui->tableUsers;
    t->setSortingEnabled(false);
    t->setRowCount(0);

    const auto rows = m_db->getAllUsers();
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows[i];
        fillRow(t, i, {
            r["id"].toString(),
            r["username"].toString(),
            r["role"].toString(),
            r["full_name"].toString()
        });
    }
    finalizeTable(t);

    statusBar()->showMessage(
        QString("Користувачі завантажено: %1 записів").arg(rows.size()), 3000);
}

// ════════════════════════════════════════════════════════════════
//  Утиліти таблиць
// ════════════════════════════════════════════════════════════════

void MainWindow::fillRow(QTableWidget *table, int row, const QStringList &values)
{
    for (int col = 0; col < values.size() && col < table->columnCount(); ++col) {
        auto *item = new QTableWidgetItem(values[col]);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        table->setItem(row, col, item);
    }
}

void MainWindow::finalizeTable(QTableWidget *table)
{
    // Приховати стовпець ID (залишається для отримання id при редагуванні)
    table->setColumnHidden(0, true);
    // Розтягнути останній стовпець на весь залишковий простір
    table->horizontalHeader()->setStretchLastSection(true);
    // Встановити оптимальну ширину видимих стовпців
    table->resizeColumnsToContents();
    // Увімкнути сортування після заповнення
    table->setSortingEnabled(true);
}

void MainWindow::filterTable(QTableWidget *table, const QString &text, int col)
{
    // col == 0 означає «Всі поля» (combo index 0)
    const bool allCols = (col == 0);
    for (int r = 0; r < table->rowCount(); ++r) {
        bool match = false;
        if (text.isEmpty()) {
            match = true;
        } else if (allCols) {
            // Шукаємо у всіх видимих стовпцях (починаємо з 1, бо 0 — прихований ID)
            for (int c = 1; c < table->columnCount(); ++c) {
                auto *item = table->item(r, c);
                if (item && item->text().contains(text, Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }
        } else {
            // col == comboIndex, але стовпець 0 прихований, тому реальний стовпець == col
            auto *item = table->item(r, col);
            match = item && item->text().contains(text, Qt::CaseInsensitive);
        }
        table->setRowHidden(r, !match);
    }
}

int MainWindow::selectedRowId(QTableWidget *table)
{
    const auto selected = table->selectedItems();
    if (selected.isEmpty()) return -1;
    int row = table->row(selected.first());
    auto *idItem = table->item(row, 0);
    return idItem ? idItem->text().toInt() : -1;
}

MainWindow::CtxAction MainWindow::showContextMenu(QTableWidget *table, const QPoint &globalPos)
{
    if (table->selectedItems().isEmpty()) return CtxAction::None;

    QMenu menu;
    QAction *editAct   = menu.addAction("Редагувати");
    QAction *deleteAct = menu.addAction("Видалити");
    QAction *chosen    = menu.exec(globalPos);

    if (chosen == editAct)   return CtxAction::Edit;
    if (chosen == deleteAct) return CtxAction::Delete;
    return CtxAction::None;
}

// ════════════════════════════════════════════════════════════════
//  Слоти пошуку
// ════════════════════════════════════════════════════════════════

void MainWindow::onSearchClientsChanged(const QString &text)
{
    filterTable(ui->tableClients, text, ui->comboSearchClients->currentIndex());
}

void MainWindow::onSearchPoliciesChanged(const QString &text)
{
    // Індекс пункту combo збігається з номером стовпця таблиці
    // (0 — «Всі поля»; стовпець 0 з id прихований і в пошуку участі не бере)
    filterTable(ui->tablePolicies, text, ui->comboSearchPolicies->currentIndex());
}

void MainWindow::onSearchPaymentsChanged(const QString &text)
{
    filterTable(ui->tablePayments, text, ui->comboSearchPayments->currentIndex());
}

void MainWindow::onSearchClaimsChanged(const QString &text)
{
    filterTable(ui->tableClaims, text, ui->comboSearchClaims->currentIndex());
}

void MainWindow::onSearchInsTypesChanged(const QString &text)
{
    filterTable(ui->tableInsTypes, text, ui->comboSearchInsTypes->currentIndex());
}

void MainWindow::onSearchUsersChanged(const QString &text)
{
    filterTable(ui->tableUsers, text, ui->comboSearchUsers->currentIndex());
}

// ════════════════════════════════════════════════════════════════
//  Слоти кнопок (заготовки — CRUD-діалоги реалізуються в Stage 5)
// ════════════════════════════════════════════════════════════════

// ── Клієнти ─────────────────────────────────────────────────────

void MainWindow::onAddClientClicked()
{
    ClientDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadClients();
        statusBar()->showMessage("Клієнта успішно додано.", 3000);
    }
}

void MainWindow::onEditClientClicked()
{
    const int id = selectedRowId(ui->tableClients);
    if (id < 0) {
        statusBar()->showMessage("Оберіть клієнта для редагування.", 3000);
        return;
    }
    ClientDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadClients();
        statusBar()->showMessage("Дані клієнта оновлено.", 3000);
    }
}

void MainWindow::onDeleteClientClicked()
{
    const int id = selectedRowId(ui->tableClients);
    if (id < 0) {
        statusBar()->showMessage("Оберіть клієнта для видалення.", 3000);
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити клієнта ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deleteClient(id)) {
            loadClients();
            statusBar()->showMessage("Клієнта видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити клієнта: " + m_db->lastError());
        }
    }
}

void MainWindow::onClientsContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tableClients,
                                        ui->tableClients->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditClientClicked();
    if (action == CtxAction::Delete) onDeleteClientClicked();
}

// ── Поліси ──────────────────────────────────────────────────────

void MainWindow::onAddPolicyClicked()
{
    PolicyDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadPolicies();
        statusBar()->showMessage("Поліс успішно оформлено.", 3000);
    }
}

void MainWindow::onEditPolicyClicked()
{
    const int id = selectedRowId(ui->tablePolicies);
    if (id < 0) {
        statusBar()->showMessage("Оберіть поліс для редагування.", 3000);
        return;
    }
    PolicyDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadPolicies();
        statusBar()->showMessage("Поліс оновлено.", 3000);
    }
}

void MainWindow::onDeletePolicyClicked()
{
    const int id = selectedRowId(ui->tablePolicies);
    if (id < 0) {
        statusBar()->showMessage("Оберіть поліс для видалення.", 3000);
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити поліс ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deletePolicy(id)) {
            loadPolicies();
            statusBar()->showMessage("Поліс видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити поліс: " + m_db->lastError());
        }
    }
}

void MainWindow::onPoliciesContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tablePolicies,
                                        ui->tablePolicies->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditPolicyClicked();
    if (action == CtxAction::Delete) onDeletePolicyClicked();
}

// ── Платежі ─────────────────────────────────────────────────────

void MainWindow::onAddPaymentClicked()
{
    PaymentDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadPayments();
        statusBar()->showMessage("Платіж зареєстровано.", 3000);
    }
}

void MainWindow::onEditPaymentClicked()
{
    const int id = selectedRowId(ui->tablePayments);
    if (id < 0) {
        statusBar()->showMessage("Оберіть платіж для редагування.", 3000);
        return;
    }
    PaymentDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadPayments();
        statusBar()->showMessage("Платіж оновлено.", 3000);
    }
}

void MainWindow::onDeletePaymentClicked()
{
    const int id = selectedRowId(ui->tablePayments);
    if (id < 0) {
        statusBar()->showMessage("Оберіть платіж для видалення.", 3000);
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити платіж ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deletePayment(id)) {
            loadPayments();
            statusBar()->showMessage("Платіж видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити платіж: " + m_db->lastError());
        }
    }
}

void MainWindow::onPaymentsContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tablePayments,
                                        ui->tablePayments->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditPaymentClicked();
    if (action == CtxAction::Delete) onDeletePaymentClicked();
}

// ── Виплати (claims) ────────────────────────────────────────────

void MainWindow::onAddClaimClicked()
{
    ClaimDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadClaims();
        statusBar()->showMessage("Страховий випадок зареєстровано.", 3000);
    }
}

void MainWindow::onEditClaimClicked()
{
    const int id = selectedRowId(ui->tableClaims);
    if (id < 0) {
        statusBar()->showMessage("Оберіть запис виплати для редагування.", 3000);
        return;
    }
    ClaimDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadClaims();
        statusBar()->showMessage("Страховий випадок оновлено.", 3000);
    }
}

void MainWindow::onDeleteClaimClicked()
{
    const int id = selectedRowId(ui->tableClaims);
    if (id < 0) {
        statusBar()->showMessage("Оберіть запис виплати для видалення.", 3000);
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити запис виплати ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deleteClaim(id)) {
            loadClaims();
            statusBar()->showMessage("Запис виплати видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити виплату: " + m_db->lastError());
        }
    }
}

void MainWindow::onClaimsContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tableClaims,
                                        ui->tableClaims->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditClaimClicked();
    if (action == CtxAction::Delete) onDeleteClaimClicked();
}

// ── Страхування ─────────────────────────────────────────────────

void MainWindow::onAddInsTypeClicked()
{
    InsuranceTypeDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadInsuranceTypes();
        statusBar()->showMessage("Вид страхування додано.", 3000);
    }
}

void MainWindow::onEditInsTypeClicked()
{
    const int id = selectedRowId(ui->tableInsTypes);
    if (id < 0) {
        statusBar()->showMessage("Оберіть вид страхування для редагування.", 3000);
        return;
    }
    InsuranceTypeDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadInsuranceTypes();
        statusBar()->showMessage("Вид страхування оновлено.", 3000);
    }
}

void MainWindow::onDeleteInsTypeClicked()
{
    const int id = selectedRowId(ui->tableInsTypes);
    if (id < 0) {
        statusBar()->showMessage("Оберіть вид страхування для видалення.", 3000);
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити вид страхування ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deleteInsuranceType(id)) {
            loadInsuranceTypes();
            statusBar()->showMessage("Вид страхування видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити вид страхування: " + m_db->lastError());
        }
    }
}

void MainWindow::onInsTypesContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tableInsTypes,
                                        ui->tableInsTypes->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditInsTypeClicked();
    if (action == CtxAction::Delete) onDeleteInsTypeClicked();
}

// ── Користувачі ─────────────────────────────────────────────────

void MainWindow::onAddUserClicked()
{
    UserDialog dlg(m_db, -1, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadUsers();
        statusBar()->showMessage("Користувача додано.", 3000);
    }
}

void MainWindow::onEditUserClicked()
{
    const int id = selectedRowId(ui->tableUsers);
    if (id < 0) {
        statusBar()->showMessage("Оберіть користувача для редагування.", 3000);
        return;
    }
    UserDialog dlg(m_db, id, this);
    if (dlg.exec() == QDialog::Accepted) {
        loadUsers();
        statusBar()->showMessage("Дані користувача оновлено.", 3000);
    }
}

void MainWindow::onDeleteUserClicked()
{
    const int id = selectedRowId(ui->tableUsers);
    if (id < 0) {
        statusBar()->showMessage("Оберіть користувача для видалення.", 3000);
        return;
    }
    // Захист: не видаляти поточного користувача
    if (id == SessionContext::instance().currentUser().id()) {
        QMessageBox::warning(this, "Попередження",
            "Неможливо видалити обліковий запис поточного користувача.");
        return;
    }
    const auto reply = QMessageBox::question(this, "Підтвердження",
        QString("Видалити користувача ID=%1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (m_db->deleteUser(id)) {
            loadUsers();
            statusBar()->showMessage("Користувача видалено.", 3000);
        } else {
            QMessageBox::critical(this, "Помилка",
                "Неможливо видалити користувача: " + m_db->lastError());
        }
    }
}

void MainWindow::onUsersContextMenu(const QPoint &pos)
{
    const auto action = showContextMenu(ui->tableUsers,
                                        ui->tableUsers->viewport()->mapToGlobal(pos));
    if (action == CtxAction::Edit)   onEditUserClicked();
    if (action == CtxAction::Delete) onDeleteUserClicked();
}

// ════════════════════════════════════════════════════════════════
//  Слоти меню / тулбар
// ════════════════════════════════════════════════════════════════

void MainWindow::onActionExportCsv()
{
    // Визначаємо активну таблицю
    QTableWidget *activeTable = nullptr;
    const int idx = ui->tabWidget->currentIndex();
    switch (idx) {
    case 0: activeTable = ui->tableClients;    break;
    case 1: activeTable = ui->tablePolicies;   break;
    case 2: activeTable = ui->tablePayments;   break;
    case 3: activeTable = ui->tableClaims;     break;
    case 4: activeTable = ui->tableInsTypes;   break;
    case 5: activeTable = ui->tableUsers;      break;
    default: break;
    }
    if (!activeTable) return;

    const QString path = QFileDialog::getSaveFileName(this,
        "Експорт CSV", "", "CSV-файли (*.csv)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Помилка", "Не вдалося відкрити файл для запису.");
        return;
    }

    // UTF-8 BOM — Excel розпізнає кирилицю; роздільник — кома (стандартний CSV)
    file.write("\xEF\xBB\xBF");

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // Заголовки
    QStringList headers;
    for (int c = 0; c < activeTable->columnCount(); ++c) {
        QString h = activeTable->horizontalHeaderItem(c)->text();
        h.replace("\"", "\"\"");
        h = "\"" + h + "\"";
        headers << h;
    }
    out << headers.join(",") << "\n";

    // Дані (лише видимі рядки)
    for (int r = 0; r < activeTable->rowCount(); ++r) {
        if (activeTable->isRowHidden(r)) continue;
        QStringList rowData;
        for (int c = 0; c < activeTable->columnCount(); ++c) {
            auto *item = activeTable->item(r, c);
            QString val = item ? item->text() : "";
            val.replace("\"", "\"\"");
            // Таб-префікс для значень з '+': Excel інакше конвертує їх у числа
            // (напр. +380... → 3.8E+11). При імпорті .trimmed() таб знімає.
            if (val.startsWith("+"))
                val.prepend("\t");
            val = "\"" + val + "\"";  // завжди в лапках → Excel читає як текст
            rowData << val;
        }
        out << rowData.join(",") << "\n";
    }
    file.close();

    statusBar()->showMessage(QString("Дані експортовано у %1").arg(path), 5000);
    QMessageBox::information(this, "Експорт CSV",
        QString("Файл успішно збережено:\n%1").arg(path));
}

void MainWindow::onActionImportCsv()
{
    // Імпорт підтримується лише для вкладки «Клієнти» (без зовнішніх ключів)
    const int idx = ui->tabWidget->currentIndex();
    if (idx != 0) {
        QMessageBox::information(this, "Імпорт CSV",
            "Імпорт CSV доступний лише для вкладки «Клієнти».\n"
            "Перейдіть на вкладку «Клієнти» і спробуйте знову.");
        return;
    }

    const QString path = QFileDialog::getOpenFileName(this,
        "Імпорт клієнтів з CSV", "", "CSV-файли (*.csv);;Усі файли (*)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Помилка",
            "Не вдалося відкрити файл:\n" + path);
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    // Очікуваний формат (як у експорті, роздільник — кома, RFC 4180):
    // ID,Назва компанії,ЄДРПОУ,Контактна особа,Телефон,Email,Адреса,Сфера
    // Перший рядок — заголовок, пропускаємо
    if (!in.atEnd()) in.readLine();

    int added   = 0;
    int skipped = 0;
    QStringList errors;

    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        // Розбір CSV з урахуванням лапок (роздільник — кома, RFC 4180)
        QStringList fields;
        QString current;
        bool inQuotes = false;
        for (int i = 0; i < line.size(); ++i) {
            const QChar c = line[i];
            if (c == '"') {
                if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    inQuotes = !inQuotes;
                }
            } else if (c == ',' && !inQuotes) {
                fields << current;
                current.clear();
            } else {
                current += c;
            }
        }
        fields << current;

        // Очікуємо 8 стовпців (з ID) або 7 (без ID)
        if (fields.size() < 7) {
            ++skipped;
            errors << QString("Рядок пропущено (недостатньо стовпців): %1")
                          .arg(line.left(60));
            continue;
        }

        // Якщо є 8 полів (з ID — як у нашому експорті), беремо з 1 по 7
        // Якщо є 7 полів (без ID), беремо з 0 по 6
        const int offset = (fields.size() >= 8) ? 1 : 0;
        const QString companyName   = fields[offset + 0].trimmed();
        const QString edrpou        = fields[offset + 1].trimmed();
        const QString contactPerson = fields[offset + 2].trimmed();
        const QString phone         = fields[offset + 3].trimmed();
        const QString email         = fields[offset + 4].trimmed();
        const QString address       = fields[offset + 5].trimmed();
        const QString businessType  = fields[offset + 6].trimmed();

        if (companyName.isEmpty()) {
            ++skipped;
            errors << QString("Рядок пропущено (порожня назва компанії): %1")
                          .arg(line.left(60));
            continue;
        }

        if (m_db->insertClient(companyName, edrpou, contactPerson,
                               phone, email, address, businessType)) {
            ++added;
        } else {
            ++skipped;
            errors << QString("Помилка вставки «%1»: %2")
                          .arg(companyName, m_db->lastError());
        }
    }
    file.close();

    if (added > 0) loadClients();

    QString report = QString("Імпорт завершено:\n"
                             "  Додано: %1\n"
                             "  Пропущено/помилки: %2")
                         .arg(added).arg(skipped);
    if (!errors.isEmpty()) {
        report += "\n\nДетальний звіт:\n" + errors.join("\n");
    }

    statusBar()->showMessage(
        QString("Імпортовано %1 клієнтів, %2 помилок.").arg(added).arg(skipped), 5000);
    QMessageBox::information(this, "Результат імпорту", report);
}

void MainWindow::onActionExit()
{
    close();
}

void MainWindow::onActionLogout()
{
    const auto reply = QMessageBox::question(this, "Вихід з акаунта",
        "Завершити поточний сеанс і повернутися до вікна входу?",
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        m_logoutRequested = true;
        close();
    }
}

void MainWindow::onActionRefresh()
{
    refreshAll();
    statusBar()->showMessage("Дані оновлено.", 3000);
}

void MainWindow::onActionStats()
{
    StatsDialog dlg(m_db, this);
    dlg.exec();
}

void MainWindow::onActionChangeTheme()
{
    const QColor color = QColorDialog::getColor(
        Theme::savedAccent(), this, "Оберіть акцентний колір");
    if (!color.isValid()) return;

    // Перегенеровуємо повний стиль «біле + золото» з новим акцентом
    qApp->setStyleSheet(Theme::buildAppStyle(color));

    // Зберігаємо вибір — відновиться при наступному запуску
    QSettings settings("CasaDAngelo", "CasaDAngelo");
    settings.setValue("accentColor", color.name());

    statusBar()->showMessage(
        QString("Акцентний колір змінено: %1").arg(color.name()), 4000);
}

void MainWindow::applyThemeFromSettings()
{
    // Застосовуємо тему зі збереженим акцентом (або золотом за замовчуванням).
    qApp->setStyleSheet(Theme::buildAppStyle(Theme::savedAccent()));
}

void MainWindow::onActionAbout()
{
    AboutDialog dlg(this);
    dlg.exec();
}

void MainWindow::onActionAdd()
{
    // Делегуємо до відповідної кнопки залежно від активної вкладки
    switch (ui->tabWidget->currentIndex()) {
    case 0: onAddClientClicked();    break;
    case 1: onAddPolicyClicked();    break;
    case 2: onAddPaymentClicked();   break;
    case 3: onAddClaimClicked();     break;
    case 4: onAddInsTypeClicked();   break;
    case 5: onAddUserClicked();      break;
    default: break;
    }
}

void MainWindow::onTabChanged(int index)
{
    static const QStringList tabNames = {
        "Клієнти", "Поліси", "Платежі", "Виплати",
        "Страхування", "Користувачі"
    };
    if (index >= 0 && index < tabNames.size()) {
        statusBar()->showMessage(
            QString("Активна вкладка: %1").arg(tabNames[index]), 2000);
    }
}
