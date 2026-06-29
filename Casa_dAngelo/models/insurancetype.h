#ifndef INSURANCETYPE_H
#define INSURANCETYPE_H

#include "entity.h"

class Policy; // forward declaration для дружньої функції calcPremium

// InsuranceType — вид страхування (майно, відповідальність, кіберризики тощо).
// Відповідає таблиці insurance_types у БД.
class InsuranceType : public Entity
{
public:
    InsuranceType();
    InsuranceType(int id, const QString &name, const QString &description,
                  double baseRate, double franchise);
    ~InsuranceType() override = default;

    // Гетери
    int     id()          const { return m_id; }
    QString name()        const { return m_name; }
    QString description() const { return m_description; }
    double  baseRate()    const { return m_baseRate; }
    double  franchise()   const { return m_franchise; }

    // Сетери
    void setId(int v)                   { m_id = v; }
    void setName(const QString &v)         { m_name = v; }
    void setDescription(const QString &v)  { m_description = v; }
    void setBaseRate(double v)             { m_baseRate = v; }
    void setFranchise(double v)            { m_franchise = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

    // Дружня функція: розрахунок страхової премії.
    // Потребує доступу до приватних полів baseRate та franchise.
    friend double calcPremium(const Policy &p, const InsuranceType &t);

private:
    int     m_id;
    QString m_name;
    QString m_description;
    double  m_baseRate;   // базовий тариф, % від страхової суми
    double  m_franchise;  // франшиза, %
};

#endif // INSURANCETYPE_H
