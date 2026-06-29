#ifndef CLIENTDIALOG_H
#define CLIENTDIALOG_H

#include <QDialog>

namespace Ui { class ClientDialog; }
class DatabaseManager;

// ClientDialog -- діалог додавання / редагування клієнта.
// editId == -1 : режим «Додати»; editId > 0 : режим «Редагувати».
class ClientDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ClientDialog(DatabaseManager *db, int editId = -1, QWidget *parent = nullptr);
    ~ClientDialog() override;

private slots:
    void onAccepted();

private:
    Ui::ClientDialog *ui;
    DatabaseManager  *m_db;
    int               m_editId;

    void populate();
    bool validate();
    void showError(const QString &msg);
};

#endif // CLIENTDIALOG_H
