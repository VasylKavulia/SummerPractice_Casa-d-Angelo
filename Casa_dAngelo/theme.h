#ifndef THEME_H
#define THEME_H

#include <QString>
#include <QColor>
#include <QSettings>

// Theme — єдине джерело візуального стилю застосунку «Casa d'Angelo».
//
// Основна тема — «біле + золото»: світле, чисте, преміальне обличчя страхової
// компанії (заокруглення, м'які тіні-рамки, золоті акценти). Акцентний колір
// параметризований: користувач може змінити його (меню «Вигляд → Змінити тему»),
// і весь стиль перегенеровується узгоджено. Колір зберігається у QSettings.
//
// Прихований режим Casa Nostra має власний «чорний + золото» стиль у mafiadialog.
namespace Theme {

// Золото Родини — акцент за замовчуванням (золотий чебурек дона Чебуріні).
inline QColor defaultAccent() { return QColor("#C9A227"); }

// Поточний акцент із налаштувань (або золото за замовчуванням).
inline QColor savedAccent()
{
    QSettings s("CasaDAngelo", "CasaDAngelo");
    const QColor c(s.value("accentColor", defaultAccent().name()).toString());
    return c.isValid() ? c : defaultAccent();
}

// Повний таблицю-стилів застосунку для заданого акцентного кольору.
inline QString buildAppStyle(const QColor &accent)
{
    const QString A   = accent.name();                 // акцент (золото)
    const QString AHi = accent.lighter(118).name();    // світліший — hover/градієнт
    const QString ALo = accent.darker(120).name();     // темніший — pressed/рамка
    const QString rgb = QString("%1, %2, %3")
                            .arg(accent.red()).arg(accent.green()).arg(accent.blue());
    // Темний контрастний текст на золотій кнопці
    const QString onAccent = (accent.lightnessF() > 0.55) ? "#33290A" : "#FFFFFF";

    return QString(R"QSS(
* { font-family: "Segoe UI", "Inter", "Roboto", sans-serif; }
QWidget { background: #F4F1E9; color: #21242E; font-size: 10pt; }
QMainWindow, QDialog { background: #F4F1E9; }
QLabel { background: transparent; color: #21242E; }

/* Кнопки */
QPushButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %2, stop:1 %1);
    color: %5; border: 1px solid %3; border-radius: 9px;
    padding: 7px 16px; font-weight: 600; min-height: 16px; outline: none;
}
QPushButton:focus { outline: none; }
QPushButton:hover   { background: %2; border-color: %1; }
QPushButton:pressed { background: %3; }
QPushButton:disabled { background: #E7E3D6; color: #ADA995; border-color: #E0DBCC; }

/* Поля вводу */
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QDateTimeEdit,
QTextEdit, QPlainTextEdit {
    background: #FFFFFF; border: 1px solid #E1DBC9; border-radius: 8px;
    padding: 6px 10px; selection-background-color: %1; selection-color: %5;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QDateEdit:focus, QDateTimeEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
    border: 1px solid %1;
}
QComboBox::drop-down { border: 0; width: 22px; }
QComboBox QAbstractItemView {
    background: #FFFFFF; border: 1px solid #E1DBC9; border-radius: 8px;
    selection-background-color: rgba(%4, 0.18); selection-color: #21242E; outline: 0;
}
QSpinBox::up-button, QSpinBox::down-button,
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width: 18px; border: 0; }

/* Вкладки */
QTabWidget::pane { border: 1px solid #E6E1D2; border-radius: 12px; background: #FFFFFF; top: -1px; }
QTabBar::tab {
    background: transparent; color: #5B6072; padding: 9px 20px; margin-right: 4px;
    border: 0; border-bottom: 2px solid transparent; font-weight: 600; outline: none;
}
QTabBar::tab:selected { color: #1C2030; border-bottom: 2px solid %1; }
QTabBar::tab:hover:!selected { color: #21242E; }

/* Таблиці */
QTableWidget, QTableView {
    background: #FFFFFF; border: 1px solid #E6E1D2; border-radius: 12px;
    gridline-color: #F0ECDF; alternate-background-color: #FBFAF3;
    selection-background-color: rgba(%4, 0.22); selection-color: #21242E;
}
QHeaderView::section {
    background: #FAF6EC; color: #6C6A5B; padding: 9px; border: 0;
    border-bottom: 1px solid #E6E1D2; font-weight: 700;
}
QTableView::item { padding: 4px; }
QTableCornerButton::section { background: #FAF6EC; border: 0; }

/* GroupBox / Frame */
QGroupBox {
    background: #FFFFFF; border: 1px solid #E6E1D2; border-radius: 12px;
    margin-top: 24px; padding: 18px 14px 14px 14px;
}
QGroupBox::title {
    subcontrol-origin: margin; subcontrol-position: top left; left: 14px;
    padding: 3px 10px; color: %3; font-weight: 700;
}
QFrame[frameShape="4"], QFrame[frameShape="5"] { color: #E6E1D2; }

/* Меню */
QMenuBar { background: #FFFFFF; border-bottom: 1px solid #E6E1D2; }
QMenuBar::item { padding: 6px 12px; background: transparent; border-radius: 6px; }
QMenuBar::item:selected { background: rgba(%4, 0.16); }
QMenu { background: #FFFFFF; border: 1px solid #E6E1D2; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 7px 24px; border-radius: 6px; }
QMenu::item:selected { background: rgba(%4, 0.16); color: #21242E; }
QMenu::separator { height: 1px; background: #ECE7DA; margin: 5px 8px; }

/* Тулбар */
QToolBar { background: #FFFFFF; border: 0; border-bottom: 1px solid #E6E1D2; spacing: 6px; padding: 5px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 8px; padding: 6px 10px; outline: none; }
QToolButton:hover { background: rgba(%4, 0.14); border-color: rgba(%4, 0.30); }
QToolButton:pressed, QToolButton:checked { background: rgba(%4, 0.22); }

/* Статусбар */
QStatusBar { background: #FFFFFF; border-top: 1px solid #E6E1D2; color: #5B6072; }
QStatusBar::item { border: 0; }

/* Смуги прокрутки */
QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }
QScrollBar::handle:vertical { background: #D8D2C0; border-radius: 5px; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: %1; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
QScrollBar::handle:horizontal { background: #D8D2C0; border-radius: 5px; min-width: 32px; }
QScrollBar::handle:horizontal:hover { background: %1; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

/* Прогрес */
QProgressBar {
    background: #EFEADB; border: 0; border-radius: 8px; height: 16px;
    text-align: center; color: #21242E;
}
QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 %2, stop:1 %1);
    border-radius: 8px;
}

/* Прапорці / перемикачі */
QCheckBox, QRadioButton { spacing: 8px; background: transparent; }
QCheckBox::indicator, QRadioButton::indicator {
    width: 18px; height: 18px; border: 1px solid #CFC8B4; background: #FFFFFF;
}
QCheckBox::indicator { border-radius: 5px; }
QRadioButton::indicator { border-radius: 9px; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked {
    background: %1; border-color: %3;
}

/* Підказки */
QToolTip {
    background: #21242E; color: #F4F1E9; border: 1px solid %1;
    border-radius: 6px; padding: 6px 9px;
}
)QSS")
        .arg(A, AHi, ALo, rgb, onAccent);
}

} // namespace Theme

#endif // THEME_H
