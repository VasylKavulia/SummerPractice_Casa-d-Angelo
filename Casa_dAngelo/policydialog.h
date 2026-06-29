#ifndef POLICYDIALOG_H
#define POLICYDIALOG_H

#include <QDialog>
#include <QVector>
#include <QVariantMap>

namespace Ui { class PolicyDialog; }
class DatabaseManager;

// PolicyDialog -- діалог оформлення / редагування страхового полісу.
// Комбобокси клієнта, виду страхування та агента заповнюються з БД.
class PolicyDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PolicyDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~PolicyDialog() override;

private slots:
    void onAccepted();
    void onCalcPremiumClicked();

private:
    Ui::PolicyDialog       *ui;
    DatabaseManager        *m_db;
    int                     m_editId;

    // Кешовані дані для комбобоксів
    QVector<QVariantMap> m_clients;
    QVector<QVariantMap> m_insTypes;
    QVector<QVariantMap> m_agents;

    void loadCombos();
    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // POLICYDIALOG_H
