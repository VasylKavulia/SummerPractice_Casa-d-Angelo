#include "clientdialog.h"
#include "ui_clientdialog.h"
#include "database/databasemanager.h"
#include "models/modelsutils.h"   // ModelUtils::findClientByEdrpou (std::find_if + лямбда)

#include <QMessageBox>
#include <QRegularExpression>

ClientDialog::ClientDialog(DatabaseManager *db, int editId, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ClientDialog)
    , m_db(db)
    , m_editId(editId)
{
    ui->setupUi(this);
    setWindowTitle(editId < 0 ? "Додати клієнта" : "Редагувати клієнта");

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ClientDialog::onAccepted);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &ClientDialog::reject);

    ui->editCompanyName->setToolTip("Офіційна назва компанії або ФОП (обов'язкове поле)");
    ui->editEdrpou->setToolTip("Код ЄДРПОУ: 8 цифр для юридичної особи, 10 — для ФОП");
    ui->editContactPerson->setToolTip("ПІБ відповідальної особи з боку клієнта");
    ui->editPhone->setToolTip("Контактний телефон у довільному форматі");
    ui->editEmail->setToolTip("Електронна адреса (наприклад: info@company.ua)");
    ui->editAddress->setToolTip("Юридична або фактична адреса клієнта");
    ui->comboBusinessType->setToolTip("Основна сфера діяльності підприємства");

    if (m_editId > 0) populate();
}

ClientDialog::~ClientDialog() { delete ui; }

void ClientDialog::populate()
{
    const auto row = m_db->getClientById(m_editId);
    if (row.isEmpty()) return;

    ui->editCompanyName->setText(row["company_name"].toString());
    ui->editEdrpou->setText(row["edrpou"].toString());
    ui->editContactPerson->setText(row["contact_person"].toString());
    ui->editPhone->setText(row["phone"].toString());
    ui->editEmail->setText(row["email"].toString());
    ui->editAddress->setText(row["address"].toString());

    const QString bt = row["business_type"].toString();
    for (int i = 0; i < ui->comboBusinessType->count(); ++i) {
        if (ui->comboBusinessType->itemText(i) == bt) {
            ui->comboBusinessType->setCurrentIndex(i);
            break;
        }
    }
}

bool ClientDialog::validate()
{
    ui->lblError->clear();

    if (ui->editCompanyName->text().trimmed().isEmpty()) {
        showError("Назва компанії є обов'язковим полем.");
        ui->editCompanyName->setFocus();
        return false;
    }

    const QString edrpou = ui->editEdrpou->text().trimmed();
    if (!edrpou.isEmpty()) {
        const QRegularExpression re(R"(^\d{8,10}$)");
        if (!re.match(edrpou).hasMatch()) {
            showError("ЄДРПОУ має містити 8–10 цифр (8 для юр. особи, 10 для ФОП).");
            ui->editEdrpou->setFocus();
            return false;
        }
        // Унікальність ЄДРПОУ: пошук серед наявних клієнтів через
        // ModelUtils::findClientByEdrpou (std::find_if з лямбдою).
        const QVector<Client> clients = m_db->getClients();
        const Client *dup = ModelUtils::findClientByEdrpou(clients, edrpou);
        if (dup && dup->id() != m_editId) {
            showError(QString("Клієнт із ЄДРПОУ %1 уже існує: %2.")
                          .arg(edrpou, dup->companyName()));
            ui->editEdrpou->setFocus();
            return false;
        }
    }

    const QString email = ui->editEmail->text().trimmed();
    if (!email.isEmpty()) {
        const QRegularExpression re(R"(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)");
        if (!re.match(email).hasMatch()) {
            showError("Некоректний формат електронної адреси.");
            ui->editEmail->setFocus();
            return false;
        }
    }

    return true;
}

void ClientDialog::showError(const QString &msg)
{
    ui->lblError->setText(msg);
}

void ClientDialog::onAccepted()
{
    if (!validate()) return;

    const QString companyName   = ui->editCompanyName->text().trimmed();
    const QString edrpou        = ui->editEdrpou->text().trimmed();
    const QString contactPerson = ui->editContactPerson->text().trimmed();
    const QString phone         = ui->editPhone->text().trimmed();
    const QString email         = ui->editEmail->text().trimmed();
    const QString address       = ui->editAddress->text().trimmed();
    const QString businessType  = ui->comboBusinessType->currentText();

    bool ok = (m_editId < 0)
        ? m_db->insertClient(companyName, edrpou, contactPerson, phone, email, address, businessType)
        : m_db->updateClient(m_editId, companyName, edrpou, contactPerson, phone, email, address, businessType);

    if (ok) {
        accept();
    } else {
        QMessageBox::critical(this, "Помилка збереження",
            "Не вдалося зберегти дані клієнта:\n" + m_db->lastError());
    }
}
