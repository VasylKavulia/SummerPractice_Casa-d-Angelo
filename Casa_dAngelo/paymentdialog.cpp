#include "paymentdialog.h"
#include "ui_paymentdialog.h"
#include "database/databasemanager.h"

#include <QMessageBox>
#include <QDate>

PaymentDialog::PaymentDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PaymentDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Зареєструвати платіж" : "Редагувати платіж");

    ui->editPaymentDate->setDate(QDate::currentDate());

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &PaymentDialog::onAccepted);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &PaymentDialog::reject);

    ui->comboPolicy->setToolTip("Поліс, за яким здійснюється платіж");
    ui->spinAmount->setToolTip("Сума платежу в гривнях (більше нуля)");
    ui->editPaymentDate->setToolTip("Дата здійснення платежу");
    ui->radioBank->setToolTip("Безготівковий переказ через банк");
    ui->radioCard->setToolTip("Оплата банківською карткою");
    ui->radioCash->setToolTip("Оплата готівкою");
    ui->comboStatus->setToolTip("Статус платежу: оплачено / очікує оплати");

    loadPoliciesCombo();
    if (m_editId > 0) populate();
}

PaymentDialog::~PaymentDialog() { delete ui; }

void PaymentDialog::loadPoliciesCombo()
{
    m_policies = m_db->getAllPolicies();
    ui->comboPolicy->clear();
    for (const auto &r : m_policies) {
        ui->comboPolicy->addItem(
            r["policy_number"].toString() + "  |  " + r["company_name"].toString());
    }
}

void PaymentDialog::populate()
{
    // Знаходимо платіж через getAllPayments() та фільтруємо за id
    const auto all = m_db->getAllPayments();
    QVariantMap row;
    for (const auto &r : all) {
        if (r["id"].toInt() == m_editId) { row = r; break; }
    }
    if (row.isEmpty()) return;

    // Вибрати поліс
    const int policyId = row["policy_id"].toInt();
    for (int i = 0; i < static_cast<int>(m_policies.size()); ++i) {
        if (m_policies[i]["id"].toInt() == policyId) { ui->comboPolicy->setCurrentIndex(i); break; }
    }

    ui->spinAmount->setValue(row["amount"].toDouble());
    ui->editPaymentDate->setDate(QDate::fromString(row["payment_date"].toString(), "yyyy-MM-dd"));

    const QString method = row["method"].toString();
    if (method == "bank")      ui->radioBank->setChecked(true);
    else if (method == "card") ui->radioCard->setChecked(true);
    else if (method == "cash") ui->radioCash->setChecked(true);

    const QString status = row["status"].toString();
    for (int i = 0; i < ui->comboStatus->count(); ++i) {
        if (ui->comboStatus->itemText(i) == status) { ui->comboStatus->setCurrentIndex(i); break; }
    }
}

bool PaymentDialog::validate()
{
    ui->lblError->clear();

    if (ui->comboPolicy->count() == 0) {
        showError("Немає жодного полісу. Спочатку оформіть поліс.");
        return false;
    }

    if (ui->spinAmount->value() <= 0.0) {
        showError("Сума платежу має бути більшою за нуль.");
        ui->spinAmount->setFocus();
        return false;
    }

    if (ui->editPaymentDate->date() > QDate::currentDate()) {
        showError("Дата платежу не може бути в майбутньому.");
        ui->editPaymentDate->setFocus();
        return false;
    }

    return true;
}

void PaymentDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void PaymentDialog::onAccepted()
{
    if (!validate()) return;

    const int idx = ui->comboPolicy->currentIndex();
    if (idx < 0 || idx >= static_cast<int>(m_policies.size())) {
        showError("Оберіть поліс.");
        return;
    }
    const int policyId = m_policies[idx]["id"].toInt();

    const double  amount      = ui->spinAmount->value();
    const QString paymentDate = ui->editPaymentDate->date().toString("yyyy-MM-dd");
    const QString method      = ui->radioCard->isChecked() ? "card"
                              : ui->radioCash->isChecked() ? "cash" : "bank";
    const QString status      = ui->comboStatus->currentText();

    bool ok = (m_editId < 0)
        ? m_db->insertPayment(policyId, amount, paymentDate, method, status)
        : m_db->updatePayment(m_editId, policyId, amount, paymentDate, method, status);

    if (ok) {
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти платіж:\n" + m_db->lastError());
    }
}
