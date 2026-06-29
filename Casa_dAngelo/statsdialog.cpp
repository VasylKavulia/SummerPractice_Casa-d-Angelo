#include "statsdialog.h"
#include "ui_statsdialog.h"
#include "database/databasemanager.h"
#include "models/modelsutils.h"   // ModelUtils + Entity* (поліморфізм, лямбди STL)

#include <QDebug>

#include <QtCharts/QChart>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QLegendMarker>
#include <QtCharts/QPieLegendMarker>
#include <QTableWidgetItem>
#include <QListWidgetItem>
#include <QHeaderView>
#include <QPainter>
#include <QMap>
#include <algorithm>

// Відстань «виїзду» сектора кругової діаграми для кожного стану
static constexpr qreal kExplodeHover    = 0.07;  // наведення — трохи виїхав
static constexpr qreal kExplodeSelected = 0.18;  // вибір кліком — виїхав повністю

// ════════════════════════════════════════════════════════════════
//  Конструктор / деструктор
// ════════════════════════════════════════════════════════════════

StatsDialog::StatsDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::StatsDialog)
    , m_db(db)
{
    ui->setupUi(this);

    // Початковий звітний період: останні 12 місяців
    ui->dateTo->setDate(QDate::currentDate());
    ui->dateFrom->setDate(QDate::currentDate().addMonths(-12));

    connect(ui->buttonBox,      &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(ui->btnApplyPeriod, &QPushButton::clicked,       this, &StatsDialog::onApplyPeriod);

    loadPoliciesByType();
    loadRevenueByPeriod(ui->dateFrom->date(), ui->dateTo->date());
    loadSummary();
    loadRecentEvents();
}

StatsDialog::~StatsDialog()
{
    delete ui;
}

// ════════════════════════════════════════════════════════════════
//  Слот «Застосувати» (оновлює стовпчикову діаграму)
// ════════════════════════════════════════════════════════════════

void StatsDialog::onApplyPeriod()
{
    if (ui->dateFrom->date() > ui->dateTo->date()) {
        ui->dateFrom->setDate(ui->dateTo->date().addMonths(-1));
    }
    loadRevenueByPeriod(ui->dateFrom->date(), ui->dateTo->date());
}

// ════════════════════════════════════════════════════════════════
//  Вкладка 1: Кругова діаграма — поліси за видами страхування
// ════════════════════════════════════════════════════════════════

void StatsDialog::loadPoliciesByType()
{
    auto *series = new QPieSeries();
    m_pieSeries     = series;
    m_selectedSlice = nullptr;
    clearSliceDetails();

    // Зовнішні підписи потребують вільного поля по краях: інакше підпис
    // довгої назви («Страхування вантажів») після виїзду сектора обрізається
    // і текст зникає. Зменшуємо відносний розмір кола, лишаючи місце на підписи.
    series->setPieSize(0.62);

    const auto rows = m_db->statsPoliciesByType();
    for (const auto &row : rows) {
        const int count = row["count"].toInt();
        if (count > 0) {
            const QString typeName = row["insurance_type_name"].toString();
            auto *slice = series->append(typeName, static_cast<qreal>(count));
            slice->setLabelVisible(true);
            slice->setLabel(QString("%1: %2 пол.").arg(typeName).arg(count));
            slice->setLabelPosition(QPieSlice::LabelOutside);
            slice->setExplodeDistanceFactor(kExplodeHover);
            // Зберігаємо чисту назву виду — для панелі деталізації
            slice->setProperty("typeName", typeName);

            QFont f = slice->labelFont();
            f.setPointSize(9);
            slice->setLabelFont(f);
        }
    }

    // Клік — вибір/зняття вибору (повний виїзд + деталізація);
    // наведення — проміжний стан (трохи виїхав).
    for (auto *s : series->slices()) {
        connect(s, &QPieSlice::clicked, this, [this, s]() { selectPieSlice(s); });
        connect(s, &QPieSlice::hovered, this, [this, s](bool on) { hoverPieSlice(s, on); });
    }

    auto *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Розподіл полісів за видами страхування");
    chart->legend()->setAlignment(Qt::AlignRight);
    chart->setAnimationOptions(QChart::SeriesAnimations);

    // Клік на елементі легенди — вибирає відповідний сектор
    const auto markers = chart->legend()->markers(series);
    for (auto *marker : markers) {
        connect(marker, &QLegendMarker::clicked, this, [this, marker]() {
            if (auto *pm = qobject_cast<QPieLegendMarker *>(marker))
                selectPieSlice(pm->slice());
        });
    }

    ui->chartViewPolicies->setChart(chart);
    ui->chartViewPolicies->setRenderHint(QPainter::Antialiasing);
}

// ── Вибір сектора кліком: третій (повний) стан + панель деталізації ──
void StatsDialog::selectPieSlice(QPieSlice *slice)
{
    if (!slice) return;

    auto resetToIdle = [](QPieSlice *s) {
        s->setExploded(false);
        QFont f = s->labelFont();
        f.setBold(false);
        f.setPointSize(9);
        s->setLabelFont(f);
    };

    // Повторний клік по вибраному — зняти вибір
    if (slice == m_selectedSlice) {
        resetToIdle(slice);
        m_selectedSlice = nullptr;
        clearSliceDetails();
        return;
    }

    if (m_selectedSlice) resetToIdle(m_selectedSlice);

    // Повний виїзд + жирний крупніший підпис
    slice->setExplodeDistanceFactor(kExplodeSelected);
    slice->setExploded(true);
    QFont f = slice->labelFont();
    f.setBold(true);
    f.setPointSize(10);
    slice->setLabelFont(f);

    m_selectedSlice = slice;
    showSliceDetails(slice->property("typeName").toString());
}

// ── Наведення: проміжний стан (трохи виїхав), вибраний не реагує ──
void StatsDialog::hoverPieSlice(QPieSlice *slice, bool on)
{
    if (!slice || slice == m_selectedSlice) return;

    if (on) {
        slice->setExplodeDistanceFactor(kExplodeHover);
        slice->setExploded(true);
    } else {
        slice->setExploded(false);
    }
    QFont f = slice->labelFont();
    f.setBold(on);
    slice->setLabelFont(f);
}

// ── Розгорнута аналітика обраного виду страхування ──
void StatsDialog::showSliceDetails(const QString &typeName)
{
    int    count    = 0;
    int    totalAll = 0;
    double insured  = 0.0;
    double premium  = 0.0;
    QMap<QString, int> byStatus;

    for (const auto &r : m_db->getAllPolicies()) {
        ++totalAll;
        if (r["insurance_type_name"].toString() != typeName) continue;
        ++count;
        insured += r["insured_sum"].toDouble();
        premium += r["premium"].toDouble();
        ++byStatus[r["status"].toString()];
    }

    if (count == 0) { clearSliceDetails(); return; }

    const double share      = (totalAll > 0) ? 100.0 * count / totalAll : 0.0;
    const double avgPremium = premium / count;

    QStringList statusParts;
    for (auto it = byStatus.cbegin(); it != byStatus.cend(); ++it)
        statusParts << QString("%1 — %2").arg(it.key()).arg(it.value());

    ui->lblSliceDetails->setText(QString(
        "<p style='margin:0 0 9px 0; font-size:12pt;'><b>%1</b></p>"
        "<p style='margin:0 0 6px 0;'>Полісів: <b>%2</b> (%3% від усіх)</p>"
        "<p style='margin:0 0 6px 0;'>Сукупна страхова сума: <b>%4 грн</b></p>"
        "<p style='margin:0 0 6px 0;'>Нарахована премія: <b>%5 грн</b> "
        "(у середньому %6 грн/поліс)</p>"
        "<p style='margin:0;'>За статусом: %7</p>")
        .arg(typeName)
        .arg(count)
        .arg(share, 0, 'f', 1)
        .arg(insured, 0, 'f', 2)
        .arg(premium, 0, 'f', 2)
        .arg(avgPremium, 0, 'f', 2)
        .arg(statusParts.isEmpty() ? QStringLiteral("—") : statusParts.join(", ")));
}

void StatsDialog::clearSliceDetails()
{
    ui->lblSliceDetails->setText(
        "Натисніть на сектор діаграми, щоб побачити докладну аналітику обраного виду страхування.");
}

// ════════════════════════════════════════════════════════════════
//  Вкладка 2: Стовпчикова діаграма — дохід за місяцями
// ════════════════════════════════════════════════════════════════

void StatsDialog::loadRevenueByPeriod(const QDate &from, const QDate &to)
{
    const QString fromYM = from.toString("yyyy-MM");
    const QString toYM   = to.toString("yyyy-MM");

    // Беремо все зі statRevenueByMonth() і фільтруємо по YYYY-MM
    const auto allRows = m_db->statsRevenueByMonth();

    QStringList months;
    QList<double> values;
    for (const auto &row : allRows) {
        const QString month = row["month"].toString();
        if (month >= fromYM && month <= toYM) {
            months << month;
            values << row["total_premium"].toDouble();
        }
    }

    auto *barSet = new QBarSet("Сплачені премії (грн)");
    for (double v : values) *barSet << v;

    auto *series = new QBarSeries();
    series->append(barSet);

    auto *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(QString("Дохід від страхових платежів: %1 — %2")
                        .arg(fromYM, toYM));
    chart->setAnimationOptions(QChart::SeriesAnimations);

    auto *axisX = new QBarCategoryAxis();
    axisX->append(months);
    axisX->setLabelsAngle(-45);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto *axisY = new QValueAxis();
    axisY->setTitleText("Сума, грн");
    axisY->setLabelFormat("%.0f");
    if (!values.isEmpty()) {
        double maxVal = *std::max_element(values.cbegin(), values.cend());
        axisY->setRange(0, maxVal * 1.15);
    }
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chart->legend()->setAlignment(Qt::AlignBottom);

    ui->chartViewRevenue->setChart(chart);
    ui->chartViewRevenue->setRenderHint(QPainter::Antialiasing);
}

// ════════════════════════════════════════════════════════════════
//  Вкладка 3: Загальна статистика — показники + топ-клієнти
// ════════════════════════════════════════════════════════════════

void StatsDialog::loadSummary()
{
    // Типізована вибірка полісів — доменні об'єкти Policy замість QVariantMap.
    // Саме на цій колекції демонструються алгоритми ModelUtils (лямбди STL)
    // та поліморфне опрацювання сутностей через базовий вказівник Entity*.
    QVector<Policy> policies = m_db->getPolicies();

    double totalInsuredSum = 0.0;
    double totalPremium    = 0.0;
    for (const Policy &p : policies) {        // інкапсуляція — доступ через гетери
        totalInsuredSum += p.insuredSum();
        totalPremium    += p.premium();
    }
    const int totalPolicies = policies.size();

    // Поліморфізм: збираємо QVector<Entity*> і викликаємо virtual validate()/summary()
    // через базовий вказівник (ModelUtils::validateAll / summarizeAll).
    QVector<Entity *> entities;
    entities.reserve(policies.size());
    for (Policy &p : policies)
        entities.append(&p);
    QStringList valErrors;
    if (!ModelUtils::validateAll(entities, valErrors))
        qWarning() << "[Stats] Невалідні поліси у вибірці:" << valErrors;
    qDebug() << "[Stats] Опрацьовано полісів через Entity*:"
             << ModelUtils::summarizeAll(entities).size();

    // Аналітика через алгоритми STL у ModelUtils (лямбди) + дружню sameClient():
    const QVector<Policy> activePolicies =
        ModelUtils::filterPoliciesByStatus(policies, "active");
    const Policy *biggest = ModelUtils::maxInsuredSumPolicy(policies);
    QVector<Policy> byDate = policies;
    ModelUtils::sortPoliciesByDate(byDate);   // std::sort з лямбдою
    int linkedPolicies = 0;                   // поліси клієнтів, що мають >1 поліса
    for (int i = 0; i < policies.size(); ++i)
        for (int j = 0; j < policies.size(); ++j)
            if (i != j && sameClient(policies[i], policies[j])) { ++linkedPolicies; break; }

    double totalPayout = 0.0;
    for (const auto &row : m_db->getAllClaims()) {
        totalPayout += row["payout_amount"].toDouble();
    }

    int paidCount     = 0;
    int totalPayments = 0;
    for (const auto &row : m_db->getAllPayments()) {
        ++totalPayments;
        if (row["status"].toString() == "paid") ++paidCount;
    }

    ui->lblTotalPolicies->setText(QString::number(totalPolicies));
    ui->lblTotalPolicies->setToolTip(QString(
        "Активних полісів: %1\n"
        "Найбільший поліс: %2 (%3 грн)\n"
        "Період дії портфеля: %4 — %5\n"
        "Полісів у постійних клієнтів: %6")
        .arg(activePolicies.size())
        .arg(biggest ? biggest->policyNumber() : "—")
        .arg(biggest ? QString::number(biggest->insuredSum(), 'f', 2) : "0.00")
        .arg(byDate.isEmpty() ? "—" : byDate.first().startDate())
        .arg(byDate.isEmpty() ? "—" : byDate.last().startDate())
        .arg(linkedPolicies));
    ui->lblTotalInsuredSum->setText(
        QString("%1 грн").arg(totalInsuredSum, 0, 'f', 2));
    ui->lblTotalPremium->setText(
        QString("%1 грн").arg(totalPremium, 0, 'f', 2));
    ui->lblTotalPayouts->setText(
        QString("%1 грн").arg(totalPayout, 0, 'f', 2));

    const int ratio = (totalPayments > 0)
                          ? qRound(100.0 * paidCount / totalPayments)
                          : 0;
    ui->progressPaid->setValue(ratio);

    // Топ-5 клієнтів за виплатами
    const auto topClients = m_db->statsTopClientsByPayout();
    ui->tableTopClients->setRowCount(topClients.size());
    for (int i = 0; i < topClients.size(); ++i) {
        auto *nameItem   = new QTableWidgetItem(topClients[i]["company_name"].toString());
        auto *amountItem = new QTableWidgetItem(
            QString::number(topClients[i]["total_payout"].toDouble(), 'f', 2));
        amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        amountItem->setFlags(amountItem->flags() & ~Qt::ItemIsEditable);
        ui->tableTopClients->setItem(i, 0, nameItem);
        ui->tableTopClients->setItem(i, 1, amountItem);
    }
    ui->tableTopClients->horizontalHeader()->setStretchLastSection(true);
    ui->tableTopClients->resizeColumnsToContents();
}

// ════════════════════════════════════════════════════════════════
//  Вкладка 3: QListWidget — журнал останніх подій
// ════════════════════════════════════════════════════════════════

void StatsDialog::loadRecentEvents()
{
    ui->listRecentEvents->clear();

    // Останні 5 платежів (від кінця списку — найновіші)
    const auto payments = m_db->getAllPayments();
    const int pFrom = qMax(0, payments.size() - 5);
    for (int i = payments.size() - 1; i >= pFrom; --i) {
        const auto &r = payments[i];
        const QString statusStr = (r["status"].toString() == "paid")
                                      ? "✓ сплачено" : r["status"].toString();
        auto *item = new QListWidgetItem(
            QString("💳  Платіж  %1 грн  ·  %2  ·  %3")
                .arg(r["amount"].toDouble(), 0, 'f', 2)
                .arg(r["payment_date"].toString())
                .arg(statusStr));
        item->setForeground(QColor(0x0D, 0x47, 0xA1));
        ui->listRecentEvents->addItem(item);
    }

    // Останні 5 страхових виплат
    const auto claims = m_db->getAllClaims();
    const int cFrom = qMax(0, claims.size() - 5);
    for (int i = claims.size() - 1; i >= cFrom; --i) {
        const auto &r = claims[i];
        auto *item = new QListWidgetItem(
            QString("📋  Виплата  %1 грн  ·  %2  ·  %3")
                .arg(r["payout_amount"].toDouble(), 0, 'f', 2)
                .arg(r["claim_date"].toString())
                .arg(r["status"].toString()));
        item->setForeground(QColor(0x6A, 0x1B, 0x9A));
        ui->listRecentEvents->addItem(item);
    }

    if (ui->listRecentEvents->count() == 0) {
        ui->listRecentEvents->addItem("(Немає записів)");
    }
}
