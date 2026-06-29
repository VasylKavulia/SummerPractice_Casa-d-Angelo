#ifndef CLAIM_H
#define CLAIM_H

#include "entity.h"

// Claim — страховий випадок (подія, за якою здійснюється виплата).
// Відповідає таблиці claims у БД.
class Claim : public Entity
{
public:
    Claim();
    Claim(int id, int policyId, const QString &claimDate,
          const QString &description, double claimAmount,
          double payoutAmount, const QString &status);
    ~Claim() override = default;

    // Гетери
    int     id()           const { return m_id; }
    int     policyId()     const { return m_policyId; }
    QString claimDate()    const { return m_claimDate; }
    QString description()  const { return m_description; }
    double  claimAmount()  const { return m_claimAmount; }
    double  payoutAmount() const { return m_payoutAmount; }
    QString status()       const { return m_status; }

    // Сетери
    void setId(int v)                      { m_id = v; }
    void setPolicyId(int v)                { m_policyId = v; }
    void setClaimDate(const QString &v)       { m_claimDate = v; }
    void setDescription(const QString &v)     { m_description = v; }
    void setClaimAmount(double v)            { m_claimAmount = v; }
    void setPayoutAmount(double v)           { m_payoutAmount = v; }
    void setStatus(const QString &v)          { m_status = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

private:
    int     m_id;
    int     m_policyId;
    QString m_claimDate;
    QString m_description;
    double  m_claimAmount;   // заявлений збиток
    double  m_payoutAmount;  // фактична виплата
    QString m_status;        // registered / review / paid / rejected
};

#endif // CLAIM_H
