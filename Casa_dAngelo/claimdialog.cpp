#include "claimdialog.h"
#include "ui_claimdialog.h"
#include "database/databasemanager.h"

#include <QMessageBox>
#include <QDate>

ClaimDialog::ClaimDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ClaimDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Зареєструвати страховий випадок" : "Редагувати страховий випадок");

    ui->editClaimDate->setDate(QDate::currentDate());

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ClaimDialog::onAccepted);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &ClaimDialog::reject);

    ui->comboPolicy->setToolTip("Поліс, за яким настав страховий випадок");
    ui->editClaimDate->setToolTip("Дата настання страхової події");
    ui->editDescription->setToolTip("Детальний опис страхового випадку та понесених збитків");
    ui->spinClaimAmount->setToolTip("Заявлений розмір збитку страхувальником, грн");
    ui->spinPayoutAmount->setToolTip("Фактична сума страхового відшкодування, грн (0 якщо ще не виплачено)");
    ui->comboStatus->setToolTip("Статус опрацювання: зареєстровано / на розгляді / виплачено / відмовлено");

    loadPoliciesCombo();
    if (m_editId > 0) populate();
}

ClaimDialog::~ClaimDialog() { delete ui; }

void ClaimDialog::loadPoliciesCombo()
{
    m_policies = m_db->getAllPolicies();
    ui->comboPolicy->clear();
    for (const auto &r : m_policies) {
        ui->comboPolicy->addItem(
            r["policy_number"].toString() + "  |  " + r["company_name"].toString());
    }
}

void ClaimDialog::populate()
{
    const auto all = m_db->getAllClaims();
    QVariantMap row;
    for (const auto &r : all) {
        if (r["id"].toInt() == m_editId) { row = r; break; }
    }
    if (row.isEmpty()) return;

    const int policyId = row["policy_id"].toInt();
    for (int i = 0; i < static_cast<int>(m_policies.size()); ++i) {
        if (m_policies[i]["id"].toInt() == policyId) { ui->comboPolicy->setCurrentIndex(i); break; }
    }

    ui->editClaimDate->setDate(QDate::fromString(row["claim_date"].toString(), "yyyy-MM-dd"));
    ui->editDescription->setPlainText(row["description"].toString());
    ui->spinClaimAmount->setValue(row["claim_amount"].toDouble());
    ui->spinPayoutAmount->setValue(row["payout_amount"].toDouble());

    const QString status = row["status"].toString();
    for (int i = 0; i < ui->comboStatus->count(); ++i) {
        if (ui->comboStatus->itemText(i) == status) { ui->comboStatus->setCurrentIndex(i); break; }
    }
}

bool ClaimDialog::validate()
{
    ui->lblError->clear();

    if (ui->comboPolicy->count() == 0) {
        showError("Немає жодного полісу. Спочатку оформіть поліс.");
        return false;
    }

    if (ui->editDescription->toPlainText().trimmed().isEmpty()) {
        showError("Опис страхового випадку є обов'язковим полем.");
        ui->editDescription->setFocus();
        return false;
    }

    if (ui->spinClaimAmount->value() <= 0.0) {
        showError("Заявлений збиток має бути більшим за нуль.");
        ui->spinClaimAmount->setFocus();
        return false;
    }

    if (ui->spinPayoutAmount->value() > ui->spinClaimAmount->value()) {
        showError("Сума виплати не може перевищувати заявлений збиток.");
        ui->spinPayoutAmount->setFocus();
        return false;
    }

    return true;
}

void ClaimDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void ClaimDialog::onAccepted()
{
    if (!validate()) return;

    const int idx = ui->comboPolicy->currentIndex();
    if (idx < 0 || idx >= static_cast<int>(m_policies.size())) {
        showError("Оберіть поліс.");
        return;
    }
    const int policyId = m_policies[idx]["id"].toInt();

    const QString claimDate    = ui->editClaimDate->date().toString("yyyy-MM-dd");
    const QString description  = ui->editDescription->toPlainText().trimmed();
    const double  claimAmount  = ui->spinClaimAmount->value();
    const double  payoutAmount = ui->spinPayoutAmount->value();
    const QString status       = ui->comboStatus->currentText();

    bool ok = (m_editId < 0)
        ? m_db->insertClaim(policyId, claimDate, description, claimAmount, payoutAmount, status)
        : m_db->updateClaim(m_editId, policyId, claimDate, description, claimAmount, payoutAmount, status);

    if (ok) {
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти страховий випадок:\n" + m_db->lastError());
    }
}
