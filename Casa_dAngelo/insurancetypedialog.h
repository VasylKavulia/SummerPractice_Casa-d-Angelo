#ifndef INSURANCETYPEDIALOG_H
#define INSURANCETYPEDIALOG_H

#include <QDialog>

namespace Ui { class InsuranceTypeDialog; }
class DatabaseManager;

// InsuranceTypeDialog -- діалог додавання / редагування виду страхування.
class InsuranceTypeDialog : public QDialog
{
    Q_OBJECT
public:
    explicit InsuranceTypeDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~InsuranceTypeDialog() override;

private slots:
    void onAccepted();

private:
    Ui::InsuranceTypeDialog *ui;
    DatabaseManager         *m_db;
    int                      m_editId;

    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // INSURANCETYPEDIALOG_H
