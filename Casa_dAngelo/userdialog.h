#ifndef USERDIALOG_H
#define USERDIALOG_H

#include <QDialog>

namespace Ui { class UserDialog; }
class DatabaseManager;

// UserDialog -- діалог додавання / редагування облікового запису (тільки для admin).
class UserDialog : public QDialog
{
    Q_OBJECT
public:
    explicit UserDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~UserDialog() override;

private slots:
    void onAccepted();
    void onShowPasswordToggled(bool checked);

private:
    Ui::UserDialog  *ui;
    DatabaseManager *m_db;
    int              m_editId;

    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // USERDIALOG_H
