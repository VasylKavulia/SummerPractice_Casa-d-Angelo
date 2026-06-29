#include "claim.h"

Claim::Claim()
    : m_id(0), m_policyId(0), m_claimAmount(0.0), m_payoutAmount(0.0)
{}

Claim::Claim(int id, int policyId, const QString &claimDate,
             const QString &description, double claimAmount,
             double payoutAmount, const QString &status)
    : m_id(id)
    , m_policyId(policyId)
    , m_claimDate(claimDate)
    , m_description(description)
    , m_claimAmount(claimAmount)
    , m_payoutAmount(payoutAmount)
    , m_status(status)
{}

QString Claim::summary() const
{
    return QString("Страховий випадок: поліс_id=%1 | Збиток: %2 грн | Виплата: %3 грн | Статус: %4")
        .arg(m_policyId)
        .arg(m_claimAmount, 0, 'f', 2)
        .arg(m_payoutAmount, 0, 'f', 2)
        .arg(m_status);
}

bool Claim::validate(QString &err) const
{
    if (m_policyId <= 0) {
        err = "Необхідно вказати поліс для страхового випадку.";
        return false;
    }
    if (m_claimDate.trimmed().isEmpty()) {
        err = "Дата страхового випадку не може бути порожньою.";
        return false;
    }
    if (m_claimAmount < 0.0) {
        err = "Заявлений збиток не може бути від'ємним.";
        return false;
    }
    if (m_payoutAmount < 0.0) {
        err = "Сума виплати не може бути від'ємною.";
        return false;
    }
    if (m_payoutAmount > m_claimAmount && m_claimAmount > 0.0) {
        err = "Сума виплати не може перевищувати заявлений збиток.";
        return false;
    }
    return true;
}
