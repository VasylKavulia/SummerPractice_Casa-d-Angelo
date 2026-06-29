#ifndef POLICY_H
#define POLICY_H

#include "entity.h"
#include <QDebug>

class InsuranceType; // forward declaration для дружніх функцій

// Policy — страховий поліс (договір страхування).
// Відповідає таблиці policies у БД.
class Policy : public Entity
{
public:
    Policy();
    Policy(int id, const QString &policyNumber, int clientId,
           int insuranceTypeId, int agentId,
           const QString &startDate, const QString &endDate,
           double insuredSum, double premium, const QString &status);
    ~Policy() override = default;

    // Гетери
    int     id()              const { return m_id; }
    QString policyNumber()    const { return m_policyNumber; }
    int     clientId()        const { return m_clientId; }
    int     insuranceTypeId() const { return m_insuranceTypeId; }
    int     agentId()         const { return m_agentId; }
    QString startDate()       const { return m_startDate; }
    QString endDate()         const { return m_endDate; }
    double  insuredSum()      const { return m_insuredSum; }
    double  premium()         const { return m_premium; }
    QString status()          const { return m_status; }

    // Сетери
    void setId(int v)                        { m_id = v; }
    void setPolicyNumber(const QString &v)      { m_policyNumber = v; }
    void setClientId(int v)                  { m_clientId = v; }
    void setInsuranceTypeId(int v)           { m_insuranceTypeId = v; }
    void setAgentId(int v)                   { m_agentId = v; }
    void setStartDate(const QString &v)         { m_startDate = v; }
    void setEndDate(const QString &v)           { m_endDate = v; }
    void setInsuredSum(double v)             { m_insuredSum = v; }
    void setPremium(double v)                { m_premium = v; }
    void setStatus(const QString &v)            { m_status = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

    // Дружня функція #1: логування об'єкта через QDebug
    friend QDebug operator<<(QDebug dbg, const Policy &p);

    // Дружня функція #2: розрахунок рекомендованої премії за тарифом виду страхування
    friend double calcPremium(const Policy &p, const InsuranceType &t);

    // Дружня функція #3: перевірка, чи поліси належать одному клієнту
    friend bool sameClient(const Policy &a, const Policy &b);

private:
    int     m_id;
    QString m_policyNumber;
    int     m_clientId;
    int     m_insuranceTypeId;
    int     m_agentId;
    QString m_startDate;
    QString m_endDate;
    double  m_insuredSum;
    double  m_premium;
    QString m_status;
};

#endif // POLICY_H
