#include "policy.h"
#include "insurancetype.h"

Policy::Policy()
    : m_id(0), m_clientId(0), m_insuranceTypeId(0),
      m_agentId(0), m_insuredSum(0.0), m_premium(0.0)
{}

Policy::Policy(int id, const QString &policyNumber, int clientId,
               int insuranceTypeId, int agentId,
               const QString &startDate, const QString &endDate,
               double insuredSum, double premium, const QString &status)
    : m_id(id)
    , m_policyNumber(policyNumber)
    , m_clientId(clientId)
    , m_insuranceTypeId(insuranceTypeId)
    , m_agentId(agentId)
    , m_startDate(startDate)
    , m_endDate(endDate)
    , m_insuredSum(insuredSum)
    , m_premium(premium)
    , m_status(status)
{}

QString Policy::summary() const
{
    return QString("Поліс: %1 | Клієнт_id: %2 | Сума: %3 грн | Статус: %4")
        .arg(m_policyNumber)
        .arg(m_clientId)
        .arg(m_insuredSum, 0, 'f', 2)
        .arg(m_status);
}

bool Policy::validate(QString &err) const
{
    if (m_policyNumber.trimmed().isEmpty()) {
        err = "Номер договору не може бути порожнім.";
        return false;
    }
    if (m_clientId <= 0) {
        err = "Необхідно вказати клієнта.";
        return false;
    }
    if (m_insuranceTypeId <= 0) {
        err = "Необхідно вказати вид страхування.";
        return false;
    }
    if (m_insuredSum <= 0.0) {
        err = "Страхова сума має бути більше нуля.";
        return false;
    }
    if (m_premium < 0.0) {
        err = "Страховий платіж не може бути від'ємним.";
        return false;
    }
    if (!m_startDate.isEmpty() && !m_endDate.isEmpty() && m_startDate >= m_endDate) {
        err = "Дата початку дії договору має бути раніше дати завершення.";
        return false;
    }
    return true;
}

// ============================================================
// Дружні функції
// ============================================================

// #1 — оператор виводу у QDebug для зручного логування
QDebug operator<<(QDebug dbg, const Policy &p)
{
    dbg.nospace() << "Policy("
                  << p.m_policyNumber
                  << ", clientId=" << p.m_clientId
                  << ", sum=" << p.m_insuredSum
                  << ", status=" << p.m_status
                  << ")";
    return dbg;
}

// #2 — розрахунок рекомендованої страхової премії за тарифом виду страхування.
// Формула: страхова сума × базовий тариф% / 100
double calcPremium(const Policy &p, const InsuranceType &t)
{
    return p.m_insuredSum * t.m_baseRate / 100.0;
}

// #3 — перевірка, чи обидва поліси належать одному клієнту
bool sameClient(const Policy &a, const Policy &b)
{
    return a.m_clientId == b.m_clientId;
}
