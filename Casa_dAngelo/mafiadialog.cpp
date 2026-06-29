#include "mafiadialog.h"
#include "database/databasemanager.h"
#include "sessioncontext.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>
#include <QFont>
#include <QColor>
#include <QLineEdit>
#include <QStringList>

namespace {
// Усі можливі статуси у фіксованому порядку (для циклічного перемикання Доном)
const QStringList kStatuses = {
    "під кришею", "ціль", "відмовник", "ліквідовано", "втік"
};
const char *kOrg = "CasaDAngelo";
const char *kApp = "CasaDAngelo";
}

MafiaDialog::MafiaDialog(DatabaseManager *db, Role role, QWidget *parent)
    : QDialog(parent)
    , m_db(db)
    , m_role(role)
{
    setWindowTitle("Casa Nostra");
    resize(880, 620);
    loadDossier();
    buildUi();
    if (isAgent())
        populateContracts();
    else
        populateDossier();
    refreshSummary();
}

// ── Побудова інтерфейсу ──────────────────────────────────────────
void MafiaDialog::buildUi()
{
    // Casa Nostra — «чорне + золото»: преміальний нуарний стиль Родини.
    setStyleSheet(R"(
        QDialog { background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                    stop:0 #131115, stop:1 #0a090c); }
        QLabel  { color: #ece6d8; background: transparent; }
        QTableWidget {
            background: #15131a; alternate-background-color: #1a1822;
            color: #ddd6c8; gridline-color: #2a2730;
            border: 1px solid #3a2f12; border-radius: 10px; padding: 2px;
            selection-background-color: #4a3c14; selection-color: #f6d873;
            font-size: 13px;
        }
        QTableWidget::item { padding: 4px; }
        QHeaderView::section {
            background: #1c1a14; color: #d8b43a; border: 0;
            border-bottom: 1px solid #4a3c14; padding: 9px; font-weight: bold;
        }
        QTableCornerButton::section { background: #1c1a14; border: 0; }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                          stop:0 #221d12, stop:1 #18140d);
            color: #e8dcc0; border: 1px solid #6b5410;
            border-radius: 8px; padding: 8px 16px; font-weight: 600;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                          stop:0 #3a3016, stop:1 #2a2412);
            border-color: #c9a227; color: #f6d873;
        }
        QPushButton:pressed { background: #15110a; }
        QPushButton:disabled { color: #5a564e; border-color: #2a2730; background: #141218; }
        QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }
        QScrollBar::handle:vertical { background: #4a3f1e; border-radius: 5px; min-height: 30px; }
        QScrollBar::handle:vertical:hover { background: #c9a227; }
        QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
        QScrollBar::handle:horizontal { background: #4a3f1e; border-radius: 5px; min-width: 30px; }
        QScrollBar::handle:horizontal:hover { background: #c9a227; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
        QToolTip { background: #0a090c; color: #f0c94a; border: 1px solid #6b5410;
                   border-radius: 6px; padding: 5px 8px; }
    )");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    // Заголовок
    auto *title = new QLabel("🥟  C A S A   N O S T R A");
    QFont tf = title->font(); tf.setPointSize(22); tf.setBold(true); title->setFont(tf);
    title->setStyleSheet("color: #c9a227; letter-spacing: 2px;");
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);

    auto *subtitle = new QLabel(isAgent()
        ? "Дошка контрактів  ·  «Casa d'Angelo»  ·  КОНФІДЕНЦІЙНО"
        : "Реєстр Родини  ·  «Casa d'Angelo»  ·  КОНФІДЕНЦІЙНО");
    subtitle->setStyleSheet("color: #8a8378; font-style: italic;");
    subtitle->setAlignment(Qt::AlignCenter);
    root->addWidget(subtitle);

    // Банер режиму
    QString modeText, modeStyle;
    if (isDon()) {
        modeText = "👑  РЕЖИМ ДОНА — повний доступ до Родини";
        modeStyle = "color:#f0c94a; background:#241d09; border:1px solid #6b5410;"
                    " border-radius:5px; padding:7px; font-weight:bold;";
    } else if (isAdmin()) {
        modeText = "🗂  РЕЖИМ АДМІНІСТРАТОРА — перегляд книг Родини та цін";
        modeStyle = "color:#cfa84a; background:#1c1810; border:1px solid #4a3c14;"
                    " border-radius:5px; padding:7px;";
    } else {
        modeText = "🔪  РЕЖИМ АГЕНТА — доступні контракти на виконання";
        modeStyle = "color:#d98b6a; background:#1a1210; border:1px solid #5a2f1f;"
                    " border-radius:5px; padding:7px; font-weight:bold;";
    }
    auto *mode = new QLabel(modeText);
    mode->setAlignment(Qt::AlignCenter);
    mode->setStyleSheet(modeStyle);
    root->addWidget(mode);

    // Таблиця
    m_table = new QTableWidget(this);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);

    if (isAgent()) {
        m_table->setColumnCount(4);
        m_table->setHorizontalHeaderLabels(
            {"Ціль", "Тип роботи", "Винагорода", "Статус роботи"});
    } else {
        m_table->setColumnCount(7);
        m_table->setHorizontalHeaderLabels(
            {"Компанія", "Сфера", "Статус", "Доля %", "Винагорода", "Ліквідував", "Нотатка"});
    }
    root->addWidget(m_table, 1);

    // Зведення
    m_summary = new QLabel(this);
    m_summary->setStyleSheet("color:#c9a227; font-weight:bold;");
    m_summary->setAlignment(Qt::AlignCenter);
    m_summary->setWordWrap(true);
    root->addWidget(m_summary);

    // Панель дій
    if (isDon()) {
        auto *bar = new QHBoxLayout();
        auto addBtn = [&](const QString &text, const QString &status) {
            auto *b = new QPushButton(text);
            connect(b, &QPushButton::clicked, this, [this, status]{ setSelectedStatus(status); });
            bar->addWidget(b);
        };
        addBtn("🛡 Криша", "під кришею");
        addBtn("🎯 Ціль", "ціль");
        addBtn("✖ Відмовник", "відмовник");
        addBtn("💀 Ліквідувати", "ліквідовано");
        root->addLayout(bar);

        auto *hint = new QLabel("Подвійний клік: статус — цикл · доля / винагорода / ліквідував / нотатка — редагування");
        hint->setStyleSheet("color:#6f6a60; font-style:italic; font-size:11px;");
        hint->setAlignment(Qt::AlignCenter);
        root->addWidget(hint);

        connect(m_table, &QTableWidget::cellDoubleClicked,
                this, &MafiaDialog::onDossierDoubleClicked);
    } else if (isAgent()) {
        m_acceptBtn = new QPushButton("✋ Прийняти роботу");
        connect(m_acceptBtn, &QPushButton::clicked, this, &MafiaDialog::onAcceptJob);
        auto *bar = new QHBoxLayout();
        bar->addStretch();
        bar->addWidget(m_acceptBtn);
        bar->addStretch();
        root->addLayout(bar);

        auto *hint = new QLabel("Оберіть контракт і прийміть його. Прийняту роботу можна зняти повторним натисканням.");
        hint->setStyleSheet("color:#6f6a60; font-style:italic; font-size:11px;");
        hint->setAlignment(Qt::AlignCenter);
        root->addWidget(hint);
    }

    // Кнопка закриття
    auto *closeRow = new QHBoxLayout();
    closeRow->addStretch();
    auto *closeBtn = new QPushButton("Закрити");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    closeRow->addWidget(closeBtn);
    root->addLayout(closeRow);
}

// ── Завантаження реєстру ─────────────────────────────────────────
void MafiaDialog::loadDossier()
{
    m_rows.clear();
    QSettings s(kOrg, kApp);
    s.beginGroup("dossier");

    auto loadRow = [&](DossierRow &r, const QString &defStatus, int defShare, int defBounty,
                       const QString &defNote, const QString &defKilledBy = QString()) {
        r.status   = s.value(r.key + "/status",   defStatus).toString();
        r.share    = s.value(r.key + "/share",    defShare).toInt();
        r.bounty   = s.value(r.key + "/bounty",   defBounty).toInt();
        r.note     = s.value(r.key + "/note",     defNote).toString();
        r.takenBy  = s.value(r.key + "/taken",    QString()).toString();
        r.killedBy = s.value(r.key + "/killedby", defKilledBy).toString();
        m_rows.append(r);
    };

    // 1) Реальні клієнти — портфель кришування Родини
    const auto clients = m_db->getAllClients();
    for (const auto &c : clients) {
        const int id = c.value("id").toInt();
        DossierRow r;
        r.key     = QString("client:%1").arg(id);
        r.company = c.value("company_name").toString();
        r.sphere  = c.value("business_type").toString();
        r.lore    = false;
        int defShare = 0;
        const QString defStatus = defaultStatusFor(id, defShare);
        loadRow(r, defStatus, defShare, defaultBounty(defStatus, id), QString());
    }

    // 2) Лор-досьє з фотороману
    auto addLore = [&](const QString &key, const QString &company, const QString &sphere,
                       const QString &status, int bounty, const QString &note,
                       const QString &killedBy = QString()) {
        DossierRow r;
        r.key = key; r.company = company; r.sphere = sphere; r.lore = true;
        loadRow(r, status, 0, bounty, note, killedBy);
    };
    addLore("lore:bookwise", "BookWise (Андрій)", "Книгарня / петрушка",
            "втік", 2000000, "Пережив чебуреки. Розшук Родини.");
    addLore("lore:chistylyst", "Чистий Лист (Любомир)", "Книгарня / документи",
            "ліквідовано", 500000, "Чебуречний луч. Справу закрито.", "Василь");

    s.endGroup();
}

// ── Дон / Адмін: повний реєстр ───────────────────────────────────
void MafiaDialog::populateDossier()
{
    m_table->setRowCount(m_rows.size());
    for (int i = 0; i < m_rows.size(); ++i) {
        const DossierRow &r = m_rows[i];

        auto *company = new QTableWidgetItem(r.company);
        if (r.lore) {
            QFont f = company->font(); f.setItalic(true); company->setFont(f);
            company->setForeground(QColor("#b89a4a"));
        }
        m_table->setItem(i, 0, company);
        m_table->setItem(i, 1, new QTableWidgetItem(r.sphere));

        auto *status = new QTableWidgetItem("  " + r.status.toUpper());
        QFont sf = status->font(); sf.setBold(true); status->setFont(sf);
        status->setForeground(QColor(statusColor(r.status)));
        m_table->setItem(i, 2, status);

        auto *share = new QTableWidgetItem(r.share > 0 ? QString::number(r.share) + " %" : "—");
        share->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(i, 3, share);

        // Винагорода: відкритий контракт або виплата за виконану ліквідацію
        const bool showBounty = r.bounty > 0 &&
                                (hasContract(r.status) || r.status == "ліквідовано");
        auto *bounty = new QTableWidgetItem(showBounty ? money(r.bounty) : "—");
        bounty->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (showBounty)
            bounty->setForeground(QColor("#e0b84a"));
        m_table->setItem(i, 4, bounty);

        auto *killer = new QTableWidgetItem(r.killedBy.isEmpty() ? "—" : r.killedBy);
        killer->setTextAlignment(Qt::AlignCenter);
        if (!r.killedBy.isEmpty()) {
            QFont kf = killer->font(); kf.setBold(true); killer->setFont(kf);
            killer->setForeground(QColor("#d98b6a"));
        }
        m_table->setItem(i, 5, killer);

        m_table->setItem(i, 6, new QTableWidgetItem(r.note));
    }
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setStretchLastSection(true);
}

// ── Агент: дошка контрактів ──────────────────────────────────────
void MafiaDialog::populateContracts()
{
    const QString me = SessionContext::instance().currentUser().username();
    m_contractIndex.clear();
    for (int i = 0; i < m_rows.size(); ++i)
        if (hasContract(m_rows[i].status))
            m_contractIndex.append(i);

    m_table->setRowCount(m_contractIndex.size());
    for (int row = 0; row < m_contractIndex.size(); ++row) {
        const DossierRow &r = m_rows[m_contractIndex[row]];

        auto *target = new QTableWidgetItem(r.company);
        if (r.lore) {
            QFont f = target->font(); f.setItalic(true); target->setFont(f);
            target->setForeground(QColor("#b89a4a"));
        }
        m_table->setItem(row, 0, target);

        auto *type = new QTableWidgetItem(jobType(r.status));
        type->setForeground(QColor(statusColor(r.status)));
        QFont tf = type->font(); tf.setBold(true); type->setFont(tf);
        m_table->setItem(row, 1, type);

        auto *pay = new QTableWidgetItem(money(r.bounty));
        pay->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        pay->setForeground(QColor("#e0b84a"));
        m_table->setItem(row, 2, pay);

        QString st; QColor stColor;
        if (r.takenBy.isEmpty())      { st = "вільна";            stColor = QColor("#2ecc71"); }
        else if (r.takenBy == me)     { st = "прийнято вами";     stColor = QColor("#f0c94a"); }
        else                          { st = "виконує: " + r.takenBy; stColor = QColor("#e74c3c"); }
        auto *status = new QTableWidgetItem(st);
        status->setForeground(stColor);
        m_table->setItem(row, 3, status);
    }
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setStretchLastSection(true);
}

// ── Дії Дона ─────────────────────────────────────────────────────
void MafiaDialog::onDossierDoubleClicked(int row, int col)
{
    if (!isDon() || row < 0 || row >= m_rows.size())
        return;
    DossierRow &r = m_rows[row];

    if (col == 2) {
        r.status = nextStatus(r.status);
        if (!hasContract(r.status)) r.takenBy.clear();   // контракт зник — знімаємо виконавця
    } else if (col == 3) {
        bool ok = false;
        const int v = QInputDialog::getInt(this, "Доля Родини",
            QString("Доля для «%1», %:").arg(r.company), r.share, 0, 100, 5, &ok);
        if (!ok) return;
        r.share = v;
    } else if (col == 4) {
        bool ok = false;
        const int v = QInputDialog::getInt(this, "Винагорода",
            QString("Винагорода за «%1», грн:").arg(r.company), r.bounty, 0, 100000000, 5000, &ok);
        if (!ok) return;
        r.bounty = v;
    } else if (col == 5) {
        bool ok = false;
        const QString v = QInputDialog::getText(this, "Виконавець ліквідації",
            QString("Хто ліквідував «%1»?").arg(r.company), QLineEdit::Normal, r.killedBy, &ok);
        if (!ok) return;
        r.killedBy = v.trimmed();
    } else if (col == 6) {
        bool ok = false;
        const QString v = QInputDialog::getText(this, "Нотатка Родини",
            QString("Нотатка для «%1»:").arg(r.company), QLineEdit::Normal, r.note, &ok);
        if (!ok) return;
        r.note = v;
    } else {
        return;
    }
    saveRow(r);
    populateDossier();
    refreshSummary();
    m_table->selectRow(row);
}

void MafiaDialog::setSelectedStatus(const QString &status)
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_rows.size())
        return;
    DossierRow &r = m_rows[row];
    r.status = status;
    if (status == "під кришею") {
        if (r.share == 0) r.share = 15;     // данину платять ті, хто під кришею
        r.bounty = 0; r.takenBy.clear(); r.killedBy.clear();
    } else if (status == "ліквідовано") {
        r.share = 0; r.takenBy.clear();     // контракт закрито виконанням
        bool okWho = false;
        const QString killer = QInputDialog::getText(this, "Виконавець ліквідації",
            QString("Хто ліквідував «%1»?").arg(r.company),
            QLineEdit::Normal, r.killedBy, &okWho);
        if (okWho) r.killedBy = killer.trimmed();
        bool okPay = false;
        const int pay = QInputDialog::getInt(this, "Винагорода за ліквідацію",
            QString("Винагорода виконавцю за «%1», грн:").arg(r.company),
            r.bounty > 0 ? r.bounty : 500000, 0, 100000000, 50000, &okPay);
        if (okPay) r.bounty = pay;
    } else {
        r.share = 0;
        if (hasContract(status) && r.bounty == 0)
            r.bounty = defaultBounty(status, 1);
        if (!hasContract(status)) r.takenBy.clear();
    }
    saveRow(r);
    populateDossier();
    refreshSummary();
    m_table->selectRow(row);
}

// ── Дія Агента: прийняти / зняти роботу ──────────────────────────
void MafiaDialog::onAcceptJob()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_contractIndex.size()) {
        QMessageBox::information(this, "Casa Nostra", "Оберіть контракт зі списку.");
        return;
    }
    DossierRow &r = m_rows[m_contractIndex[row]];
    const QString me = SessionContext::instance().currentUser().username();

    if (r.takenBy.isEmpty()) {
        r.takenBy = me;
        QMessageBox::information(this, "Контракт прийнято",
            QString("Ви взяли контракт: %1 (%2).\nВинагорода: %3.")
                .arg(r.company, jobType(r.status), money(r.bounty)));
    } else if (r.takenBy == me) {
        r.takenBy.clear();
        QMessageBox::information(this, "Контракт знято",
            QString("Ви відмовились від контракту: %1.").arg(r.company));
    } else {
        QMessageBox::warning(this, "Зайнято",
            QString("Контракт «%1» уже виконує %2.").arg(r.company, r.takenBy));
        return;
    }
    saveRow(r);
    populateContracts();
    refreshSummary();
    m_table->selectRow(row);
}

// ── Збереження у QSettings ───────────────────────────────────────
void MafiaDialog::saveRow(const DossierRow &r)
{
    QSettings s(kOrg, kApp);
    s.beginGroup("dossier");
    s.setValue(r.key + "/status", r.status);
    s.setValue(r.key + "/share",  r.share);
    s.setValue(r.key + "/bounty", r.bounty);
    s.setValue(r.key + "/note",   r.note);
    s.setValue(r.key + "/taken",  r.takenBy);
    s.setValue(r.key + "/killedby", r.killedBy);
    s.endGroup();
}

// ── Зведення внизу ───────────────────────────────────────────────
void MafiaDialog::refreshSummary()
{
    if (isAgent()) {
        const QString me = SessionContext::instance().currentUser().username();
        int free = 0, mine = 0; long long potential = 0;
        for (const auto &r : m_rows) {
            if (!hasContract(r.status)) continue;
            if (r.takenBy.isEmpty())  { ++free; potential += r.bounty; }
            else if (r.takenBy == me) ++mine;
        }
        m_summary->setText(QString(
            "Вільних контрактів: %1   ·   Прийнято вами: %2   ·   "
            "Потенційний заробіток: %3")
            .arg(free).arg(mine).arg(money(int(potential))));
    } else {
        int prot = 0, target = 0, refuse = 0, elim = 0, fled = 0, tribute = 0;
        for (const auto &r : m_rows) {
            if (r.status == "під кришею")      { ++prot; tribute += r.share; }
            else if (r.status == "ціль")        ++target;
            else if (r.status == "відмовник")   ++refuse;
            else if (r.status == "ліквідовано") ++elim;
            else if (r.status == "втік")        ++fled;
        }
        m_summary->setText(QString(
            "Під кришею: %1   ·   Данина: %2 %   ·   Цілей: %3   ·   "
            "Відмовників: %4   ·   Ліквідовано: %5   ·   Втекло: %6")
            .arg(prot).arg(tribute).arg(target).arg(refuse).arg(elim).arg(fled));
    }
}

// ── Допоміжні ────────────────────────────────────────────────────
QString MafiaDialog::statusColor(const QString &status)
{
    if (status == "під кришею")   return "#2ecc71";
    if (status == "ціль")          return "#f1c40f";
    if (status == "відмовник")     return "#e67e22";
    if (status == "ліквідовано")   return "#7f8c8d";
    if (status == "втік")          return "#3498db";
    return "#cccccc";
}

QString MafiaDialog::nextStatus(const QString &status)
{
    const int i = kStatuses.indexOf(status);
    return kStatuses.at((i < 0 ? 0 : (i + 1) % kStatuses.size()));
}

QString MafiaDialog::defaultStatusFor(int id, int &shareOut)
{
    if (id % 4 == 0)      { shareOut = 0;  return "ціль"; }
    if (id % 5 == 0)      { shareOut = 0;  return "відмовник"; }
    shareOut = 10 + (id * 7) % 21;        // 10..30 %
    return "під кришею";
}

bool MafiaDialog::hasContract(const QString &status)
{
    return status == "ціль" || status == "відмовник" || status == "втік";
}

QString MafiaDialog::jobType(const QString &status)
{
    if (status == "ціль")      return "Ліквідація (за голову)";
    if (status == "відмовник") return "Переговори (примусити до згоди)";
    if (status == "втік")      return "Розшук (втікач)";
    return "—";
}

int MafiaDialog::defaultBounty(const QString &status, int id)
{
    if (status == "ціль")      return 60000 + (id * 7 % 9) * 5000;   // 60k..100k
    if (status == "відмовник") return 25000 + (id * 5 % 6) * 5000;   // 25k..50k
    if (status == "втік")      return 150000;                        // розшук
    return 0;
}

QString MafiaDialog::money(int v)
{
    QString s = QString::number(v);
    QString out;
    int c = 0;
    for (int i = s.size() - 1; i >= 0; --i) {
        out.prepend(s.at(i));
        if (++c % 3 == 0 && i > 0)
            out.prepend(QChar(0x202F));   // вузький нерозривний пробіл
    }
    return out + " грн";
}
