#include "insurancetype.h"

InsuranceType::InsuranceType()
    : m_id(0), m_baseRate(0.0), m_franchise(0.0)
{}

InsuranceType::InsuranceType(int id, const QString &name, const QString &description,
                             double baseRate, double franchise)
    : m_id(id)
    , m_name(name)
    , m_description(description)
    , m_baseRate(baseRate)
    , m_franchise(franchise)
{}

QString InsuranceType::summary() const
{
    return QString("Вид страхування: %1 | Тариф: %2% | Франшиза: %3%")
        .arg(m_name).arg(m_baseRate, 0, 'f', 2).arg(m_franchise, 0, 'f', 2);
}

bool InsuranceType::validate(QString &err) const
{
    if (m_name.trimmed().isEmpty()) {
        err = "Назва виду страхування не може бути порожньою.";
        return false;
    }
    if (m_baseRate < 0.0 || m_baseRate > 100.0) {
        err = "Базовий тариф має бути в межах від 0 до 100%.";
        return false;
    }
    if (m_franchise < 0.0 || m_franchise > 100.0) {
        err = "Франшиза має бути в межах від 0 до 100%.";
        return false;
    }
    return true;
}
