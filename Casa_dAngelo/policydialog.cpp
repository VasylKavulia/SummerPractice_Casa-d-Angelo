#include "policydialog.h"
#include "ui_policydialog.h"
#include "database/databasemanager.h"
#include "models/policy.h"
#include "models/insurancetype.h"

#include <QMessageBox>
#include <QDate>
#include <QRegularExpression>
#include <QDebug>

PolicyDialog::PolicyDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PolicyDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Оформити поліс" : "Редагувати поліс");

    // Встановити поточну дату за замовчуванням
    ui->editStartDate->setDate(QDate::currentDate());
    ui->editEndDate->setDate(QDate::currentDate().addYears(1));

    connect(ui->buttonBox,      &QDialogButtonBox::accepted, this, &PolicyDialog::onAccepted);
    connect(ui->buttonBox,      &QDialogButtonBox::rejected, this, &PolicyDialog::reject);
    connect(ui->btnCalcPremium, &QPushButton::clicked,       this, &PolicyDialog::onCalcPremiumClicked);

    ui->editPolicyNumber->setToolTip("Унікальний номер поліса у форматі CA-РРРР-XXXX");
    ui->comboClient->setToolTip("Клієнт-страхувальник (компанія або ФОП)");
    ui->comboInsType->setToolTip("Вид страхування (визначає тариф і умови)");
    ui->comboAgent->setToolTip("Страховий агент, що оформив поліс");
    ui->editStartDate->setToolTip("Дата початку дії страхового договору");
    ui->editEndDate->setToolTip("Дата закінчення дії договору (не раніше дати початку)");
    ui->spinInsuredSum->setToolTip("Страхова сума — максимальний розмір відшкодування, грн");
    ui->spinPremium->setToolTip("Страхова премія — плата за страхування, грн");
    ui->btnCalcPremium->setToolTip("Розрахувати премію автоматично: Страхова сума × Тариф / 100");
    ui->comboStatus->setToolTip("Поточний статус поліса: активний / завершений / розірваний");

    loadCombos();
    if (m_editId > 0) populate();
}

PolicyDialog::~PolicyDialog() { delete ui; }

void PolicyDialog::loadCombos()
{
    // Клієнти
    m_clients = m_db->getAllClients();
    ui->comboClient->clear();
    for (const auto &r : m_clients)
        ui->comboClient->addItem(r["company_name"].toString());

    // Страхування
    m_insTypes = m_db->getAllInsuranceTypes();
    ui->comboInsType->clear();
    for (const auto &r : m_insTypes)
        ui->comboInsType->addItem(r["name"].toString());

    // Агенти (всі користувачі)
    m_agents = m_db->getAllUsers();
    ui->comboAgent->clear();
    for (const auto &r : m_agents) {
        ui->comboAgent->addItem(
            r["full_name"].toString() + " (" + r["role"].toString() + ")");
    }
}

void PolicyDialog::populate()
{
    const auto row = m_db->getPolicyById(m_editId);
    if (row.isEmpty()) return;

    ui->editPolicyNumber->setText(row["policy_number"].toString());

    // Вибрати клієнта
    const int clientId = row["client_id"].toInt();
    for (int i = 0; i < static_cast<int>(m_clients.size()); ++i) {
        if (m_clients[i]["id"].toInt() == clientId) {
            ui->comboClient->setCurrentIndex(i); break;
        }
    }

    // Вибрати вид страхування
    const int typeId = row["insurance_type_id"].toInt();
    for (int i = 0; i < static_cast<int>(m_insTypes.size()); ++i) {
        if (m_insTypes[i]["id"].toInt() == typeId) {
            ui->comboInsType->setCurrentIndex(i); break;
        }
    }

    // Вибрати агента
    const int agentId = row["agent_id"].toInt();
    for (int i = 0; i < static_cast<int>(m_agents.size()); ++i) {
        if (m_agents[i]["id"].toInt() == agentId) {
            ui->comboAgent->setCurrentIndex(i); break;
        }
    }

    ui->editStartDate->setDate(QDate::fromString(row["start_date"].toString(), "yyyy-MM-dd"));
    ui->editEndDate->setDate(QDate::fromString(row["end_date"].toString(), "yyyy-MM-dd"));
    ui->spinInsuredSum->setValue(row["insured_sum"].toDouble());
    ui->spinPremium->setValue(row["premium"].toDouble());

    const QString status = row["status"].toString();
    for (int i = 0; i < ui->comboStatus->count(); ++i) {
        if (ui->comboStatus->itemText(i) == status) {
            ui->comboStatus->setCurrentIndex(i); break;
        }
    }
}

bool PolicyDialog::validate()
{
    ui->lblError->clear();

    const QString num = ui->editPolicyNumber->text().trimmed();
    if (num.isEmpty()) {
        showError("Номер полісу є обов'язковим полем.");
        ui->editPolicyNumber->setFocus();
        return false;
    }
    static const QRegularExpression re(R"(^[A-Z]{2}-\d{4}-\d{4}$)");
    if (!re.match(num).hasMatch()) {
        showError("Номер полісу має відповідати формату XX-РРРР-НННН (наприклад CA-2026-0001).");
        ui->editPolicyNumber->setFocus();
        return false;
    }

    if (ui->comboClient->count() == 0) {
        showError("Немає жодного клієнта. Спочатку додайте клієнта.");
        return false;
    }
    if (ui->comboInsType->count() == 0) {
        showError("Немає жодного виду страхування. Спочатку додайте вид страхування.");
        return false;
    }

    if (ui->editStartDate->date() >= ui->editEndDate->date()) {
        showError("Дата початку дії полісу має бути раніше дати закінчення.");
        ui->editEndDate->setFocus();
        return false;
    }

    if (ui->spinInsuredSum->value() <= 0.0) {
        showError("Страхова сума має бути більшою за нуль.");
        ui->spinInsuredSum->setFocus();
        return false;
    }

    if (ui->spinPremium->value() <= 0.0) {
        showError("Страховий платіж має бути більшим за нуль. Натисніть «Розрахувати» або введіть вручну.");
        ui->spinPremium->setFocus();
        return false;
    }

    return true;
}

void PolicyDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void PolicyDialog::onCalcPremiumClicked()
{
    const int idx = ui->comboInsType->currentIndex();
    if (idx < 0 || idx >= static_cast<int>(m_insTypes.size())) return;

    // Розрахунок через дружню функцію calcPremium(Policy, InsuranceType),
    // що має доступ до приватних полів обох доменних об'єктів.
    const auto &t = m_insTypes[idx];
    InsuranceType type(t["id"].toInt(), t["name"].toString(), t["description"].toString(),
                       t["base_rate"].toDouble(), t["franchise"].toDouble());
    Policy policy;
    policy.setInsuredSum(ui->spinInsuredSum->value());

    ui->spinPremium->setValue(calcPremium(policy, type));
    ui->lblError->clear();
}

void PolicyDialog::onAccepted()
{
    if (!validate()) return;

    const int clientIdx = ui->comboClient->currentIndex();
    const int typeIdx   = ui->comboInsType->currentIndex();
    const int agentIdx  = ui->comboAgent->currentIndex();

    if (clientIdx < 0 || clientIdx >= static_cast<int>(m_clients.size()) ||
        typeIdx   < 0 || typeIdx   >= static_cast<int>(m_insTypes.size()) ||
        agentIdx  < 0 || agentIdx  >= static_cast<int>(m_agents.size()))
    {
        showError("Будь ласка, вкажіть клієнта, вид страхування та агента.");
        return;
    }

    const int     clientId     = m_clients[clientIdx]["id"].toInt();
    const int     typeId       = m_insTypes[typeIdx]["id"].toInt();
    const int     agentId      = m_agents[agentIdx]["id"].toInt();
    const QString policyNumber = ui->editPolicyNumber->text().trimmed();
    const QString startDate    = ui->editStartDate->date().toString("yyyy-MM-dd");
    const QString endDate      = ui->editEndDate->date().toString("yyyy-MM-dd");
    const double  insuredSum   = ui->spinInsuredSum->value();
    const double  premium      = ui->spinPremium->value();
    const QString status       = ui->comboStatus->currentText();

    const bool ok = (m_editId < 0)
        ? m_db->insertPolicy(policyNumber, clientId, typeId, agentId,
                             startDate, endDate, insuredSum, premium, status)
        : m_db->updatePolicy(m_editId, policyNumber, clientId, typeId, agentId,
                             startDate, endDate, insuredSum, premium, status);

    if (ok) {
        // Логування збереженого поліса через дружній operator<<(QDebug, const Policy&)
        Policy saved(m_editId < 0 ? 0 : m_editId, policyNumber, clientId, typeId,
                     agentId, startDate, endDate, insuredSum, premium, status);
        qDebug() << "[PolicyDialog] Збережено поліс:" << saved;
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти поліс:\n" + m_db->lastError());
    }
}
