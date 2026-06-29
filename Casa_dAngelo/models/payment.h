#ifndef PAYMENT_H
#define PAYMENT_H

#include "entity.h"

// Payment — страховий платіж (внесок за полісом).
// Відповідає таблиці payments у БД.
class Payment : public Entity
{
public:
    Payment();
    Payment(int id, int policyId, double amount, const QString &paymentDate,
            const QString &method, const QString &status);
    ~Payment() override = default;

    // Гетери
    int     id()          const { return m_id; }
    int     policyId()    const { return m_policyId; }
    double  amount()      const { return m_amount; }
    QString paymentDate() const { return m_paymentDate; }
    QString method()      const { return m_method; }
    QString status()      const { return m_status; }

    // Сетери
    void setId(int v)                       { m_id = v; }
    void setPolicyId(int v)                 { m_policyId = v; }
    void setAmount(double v)                { m_amount = v; }
    void setPaymentDate(const QString &v)      { m_paymentDate = v; }
    void setMethod(const QString &v)           { m_method = v; }
    void setStatus(const QString &v)           { m_status = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

private:
    int     m_id;
    int     m_policyId;
    double  m_amount;
    QString m_paymentDate;
    QString m_method;   // cash / card / bank
    QString m_status;   // paid / pending
};

#endif // PAYMENT_H
