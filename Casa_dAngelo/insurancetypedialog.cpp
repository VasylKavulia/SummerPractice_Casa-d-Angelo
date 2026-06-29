#include "insurancetypedialog.h"
#include "ui_insurancetypedialog.h"
#include "database/databasemanager.h"

#include <QMessageBox>

InsuranceTypeDialog::InsuranceTypeDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::InsuranceTypeDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Додати вид страхування" : "Редагувати вид страхування");

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &InsuranceTypeDialog::onAccepted);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &InsuranceTypeDialog::reject);

    ui->editName->setToolTip("Назва виду страхування (обов'язкове поле)");
    ui->editDescription->setToolTip("Детальний опис покриття та умов страхування");
    ui->spinBaseRate->setToolTip("Базовий тариф у відсотках від страхової суми (наприклад: 0.35%)");
    ui->spinFranchise->setToolTip("Франшиза у відсотках від страхової суми (0 — без франшизи)");

    if (m_editId > 0) populate();
}

InsuranceTypeDialog::~InsuranceTypeDialog() { delete ui; }

void InsuranceTypeDialog::populate()
{
    const auto row = m_db->getInsuranceTypeById(m_editId);
    if (row.isEmpty()) return;

    ui->editName->setText(row["name"].toString());
    ui->editDescription->setPlainText(row["description"].toString());
    ui->spinBaseRate->setValue(row["base_rate"].toDouble());
    ui->spinFranchise->setValue(row["franchise"].toDouble());
}

bool InsuranceTypeDialog::validate()
{
    ui->lblError->clear();

    if (ui->editName->text().trimmed().isEmpty()) {
        showError("Назва виду страхування є обов'язковим полем.");
        ui->editName->setFocus();
        return false;
    }

    if (ui->spinBaseRate->value() <= 0.0) {
        showError("Базовий тариф має бути більшим за нуль.");
        ui->spinBaseRate->setFocus();
        return false;
    }

    return true;
}

void InsuranceTypeDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void InsuranceTypeDialog::onAccepted()
{
    if (!validate()) return;

    const QString name        = ui->editName->text().trimmed();
    const QString description = ui->editDescription->toPlainText().trimmed();
    const double  baseRate    = ui->spinBaseRate->value();
    const double  franchise   = ui->spinFranchise->value();

    bool ok = (m_editId < 0)
        ? m_db->insertInsuranceType(name, description, baseRate, franchise)
        : m_db->updateInsuranceType(m_editId, name, description, baseRate, franchise);

    if (ok) {
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти вид страхування:\n" + m_db->lastError());
    }
}
