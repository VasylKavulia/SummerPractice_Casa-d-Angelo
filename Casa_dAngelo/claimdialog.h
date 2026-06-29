#ifndef CLAIMDIALOG_H
#define CLAIMDIALOG_H

#include <QDialog>
#include <QVector>
#include <QVariantMap>

namespace Ui { class ClaimDialog; }
class DatabaseManager;

// ClaimDialog -- діалог реєстрації / редагування страхового випадку (виплати).
class ClaimDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ClaimDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~ClaimDialog() override;

private slots:
    void onAccepted();

private:
    Ui::ClaimDialog      *ui;
    DatabaseManager      *m_db;
    int                   m_editId;
    QVector<QVariantMap>  m_policies;

    void loadPoliciesCombo();
    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // CLAIMDIALOG_H
