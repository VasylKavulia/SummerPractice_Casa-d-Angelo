#ifndef STATSDIALOG_H
#define STATSDIALOG_H

#include <QDialog>
#include <QDate>

// Qt 6: класи Charts — у глобальному просторі імен (namespace QtCharts прибрано)
class QPieSeries;
class QPieSlice;

namespace Ui { class StatsDialog; }
class DatabaseManager;

// StatsDialog — вікно статистики Casa d'Angelo.
// Показує три вкладки:
//   1) Кругова діаграма — розподіл полісів за видами страхування (QPieSeries).
//   2) Стовпчикова діаграма — дохід від сплачених премій по місяцях (QBarSeries).
//   3) Загальна статистика — фінансові показники, QProgressBar частки сплачених
//      платежів і таблиця топ-5 клієнтів за виплатами.
class StatsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit StatsDialog(DatabaseManager *db, QWidget *parent = nullptr);
    ~StatsDialog() override;

private slots:
    void onApplyPeriod();

private:
    void loadPoliciesByType();
    void loadRevenueByPeriod(const QDate &from, const QDate &to);
    void loadSummary();
    void loadRecentEvents();

    // -- Інтерактивність кругової діаграми (поліси за видами) --
    // Три стани сектора: спокій (втоплений) → наведення (трохи виїхав)
    // → вибір кліком (виїхав повністю + панель деталізації).
    void selectPieSlice(QPieSlice *slice);
    void hoverPieSlice(QPieSlice *slice, bool on);
    void showSliceDetails(const QString &typeName);
    void clearSliceDetails();

    Ui::StatsDialog *ui;
    DatabaseManager *m_db;

    QPieSeries *m_pieSeries     = nullptr;  // активна кругова серія
    QPieSlice  *m_selectedSlice = nullptr;  // вибраний (повністю виїхав) сектор
};

#endif // STATSDIALOG_H
