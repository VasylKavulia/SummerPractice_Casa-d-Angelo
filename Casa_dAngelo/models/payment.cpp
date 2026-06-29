#include "payment.h"
#include <QStringList>

Payment::Payment()
    : m_id(0), m_policyId(0), m_amount(0.0)
{}

Payment::Payment(int id, int policyId, double amount, const QString &paymentDate,
                 const QString &method, const QString &status)
    : m_id(id)
    , m_policyId(policyId)
    , m_amount(amount)
    , m_paymentDate(paymentDate)
    , m_method(method)
    , m_status(status)
{}

QString Payment::summary() const
{
    return QString("Платіж: %1 грн від %2 | Метод: %3 | Статус: %4")
        .arg(m_amount, 0, 'f', 2)
        .arg(m_paymentDate, m_method, m_status);
}

bool Payment::validate(QString &err) const
{
    if (m_policyId <= 0) {
        err = "Необхідно вказати поліс для платежу.";
        return false;
    }
    if (m_amount <= 0.0) {
        err = "Сума платежу має бути більше нуля.";
        return false;
    }
    if (m_paymentDate.trimmed().isEmpty()) {
        err = "Дата платежу не може бути порожньою.";
        return false;
    }
    const QStringList validMethods = {"cash", "card", "bank"};
    if (!m_method.isEmpty() && !validMethods.contains(m_method)) {
        err = "Метод оплати має бути: cash, card або bank.";
        return false;
    }
    return true;
}
