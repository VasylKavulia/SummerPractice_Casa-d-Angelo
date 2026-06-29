#include "client.h"
#include <QRegularExpression>

Client::Client()
    : m_id(0)
{}

Client::Client(int id, const QString &companyName, const QString &edrpou,
               const QString &contactPerson, const QString &phone,
               const QString &email, const QString &address,
               const QString &businessType)
    : m_id(id)
    , m_companyName(companyName)
    , m_edrpou(edrpou)
    , m_contactPerson(contactPerson)
    , m_phone(phone)
    , m_email(email)
    , m_address(address)
    , m_businessType(businessType)
{}

QString Client::summary() const
{
    return QString("Клієнт: %1 | ЄДРПОУ: %2 | Тип бізнесу: %3")
        .arg(m_companyName, m_edrpou.isEmpty() ? "—" : m_edrpou, m_businessType);
}

bool Client::validate(QString &err) const
{
    if (m_companyName.trimmed().isEmpty()) {
        err = "Назва компанії не може бути порожньою.";
        return false;
    }
    if (!m_edrpou.isEmpty()) {
        // ЄДРПОУ має містити рівно 8 цифр (для юридичних осіб)
        static const QRegularExpression reEdrpou("^\\d{8}$");
        if (!reEdrpou.match(m_edrpou).hasMatch()) {
            err = "ЄДРПОУ має містити рівно 8 цифр.";
            return false;
        }
    }
    if (!m_email.isEmpty()) {
        static const QRegularExpression reEmail(R"(^[^@\s]+@[^@\s]+\.[^@\s]+$)");
        if (!reEmail.match(m_email).hasMatch()) {
            err = "Некоректний формат email-адреси.";
            return false;
        }
    }
    return true;
}
