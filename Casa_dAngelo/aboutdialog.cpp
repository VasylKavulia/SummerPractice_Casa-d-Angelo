#include "aboutdialog.h"
#include "ui_aboutdialog.h"
#include "theme.h"

#include <QPainter>
#include <QPixmap>
#include <QFont>
#include <QLinearGradient>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AboutDialog)
{
    ui->setupUi(this);

    // Програмно малюємо монограму «Cd'A» у фірмовому стилі «біле + золото».
    // Колір збігається з акцентом теми, тож логотип лишається узгодженим навіть
    // після зміни акценту. Задовольняє вимогу «використання зображень».
    const QColor accent = Theme::savedAccent();
    // Контрастний колір тексту — як на золотих кнопках теми.
    const QColor ink = (accent.lightnessF() > 0.55) ? QColor("#33290A") : QColor("#FFFFFF");

    QPixmap logo(80, 80);
    logo.fill(Qt::transparent);
    {
        QPainter p(&logo);
        p.setRenderHint(QPainter::Antialiasing);

        // Золоте коло-фон із м'яким вертикальним градієнтом
        QLinearGradient g(0, 0, 0, 80);
        g.setColorAt(0.0, accent.lighter(118));
        g.setColorAt(1.0, accent.darker(110));
        p.setBrush(g);
        p.setPen(Qt::NoPen);
        p.drawEllipse(2, 2, 76, 76);

        // Тонке темно-золоте кільце — преміальний акцент
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(accent.darker(135), 2));
        p.drawEllipse(6, 6, 68, 68);

        // Монограма «Cd'A» (Casa d'Angelo) — серифний шрифт для класичного вигляду
        p.setPen(ink);
        QFont f("Georgia", 18, QFont::Bold);
        f.setStyleStrategy(QFont::PreferAntialias);
        p.setFont(f);
        p.drawText(QRect(0, 0, 80, 80), Qt::AlignCenter, "Cd'A");
    }
    ui->lblLogo->setPixmap(logo);

    // Розмір фіксований — вміст не змінюється
    setFixedSize(sizeHint());
}

AboutDialog::~AboutDialog()
{
    delete ui;
}
