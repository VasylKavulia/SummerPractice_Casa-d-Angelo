#ifndef PAYMENTDIALOG_H
#define PAYMENTDIALOG_H

#include <QDialog>
#include <QVector>
#include <QVariantMap>

namespace Ui { class PaymentDialog; }
class DatabaseManager;

// PaymentDialog -- діалог реєстрації / редагування страхового платежу.
class PaymentDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PaymentDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~PaymentDialog() override;

private slots:
    void onAccepted();

private:
    Ui::PaymentDialog    *ui;
    DatabaseManager      *m_db;
    int                   m_editId;
    QVector<QVariantMap>  m_policies;

    void loadPoliciesCombo();
    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // PAYMENTDIALOG_H
