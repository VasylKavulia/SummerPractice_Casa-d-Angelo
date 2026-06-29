#ifndef CLIENT_H
#define CLIENT_H

#include "entity.h"

// Client — клієнт-бізнес (юридична особа або ФОП).
// Відповідає таблиці clients у БД.
class Client : public Entity
{
public:
    Client();
    Client(int id, const QString &companyName, const QString &edrpou,
           const QString &contactPerson, const QString &phone,
           const QString &email, const QString &address,
           const QString &businessType);
    ~Client() override = default;

    // Гетери
    int     id()            const { return m_id; }
    QString companyName()   const { return m_companyName; }
    QString edrpou()        const { return m_edrpou; }
    QString contactPerson() const { return m_contactPerson; }
    QString phone()         const { return m_phone; }
    QString email()         const { return m_email; }
    QString address()       const { return m_address; }
    QString businessType()  const { return m_businessType; }

    // Сетери
    void setId(int v)                    { m_id = v; }
    void setCompanyName(const QString &v)   { m_companyName = v; }
    void setEdrpou(const QString &v)        { m_edrpou = v; }
    void setContactPerson(const QString &v) { m_contactPerson = v; }
    void setPhone(const QString &v)         { m_phone = v; }
    void setEmail(const QString &v)         { m_email = v; }
    void setAddress(const QString &v)       { m_address = v; }
    void setBusinessType(const QString &v)  { m_businessType = v; }

    // Entity interface
    QString summary() const override;
    bool validate(QString &err) const override;

private:
    int     m_id;
    QString m_companyName;
    QString m_edrpou;
    QString m_contactPerson;
    QString m_phone;
    QString m_email;
    QString m_address;
    QString m_businessType;
};

#endif // CLIENT_H
