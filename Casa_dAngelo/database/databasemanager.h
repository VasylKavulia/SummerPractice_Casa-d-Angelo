#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QVector>
#include <QVariantMap>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

// Доменні моделі — для методів, що повертають типізовані об'єкти
#include "models/client.h"
#include "models/insurancetype.h"
#include "models/policy.h"
#include "models/payment.h"
#include "models/claim.h"
#include "models/user.h"

// DatabaseManager — єдина точка доступу до SQLite-бази даних casa.db.
// Відповідає за: відкриття/закриття БД, ініціалізацію схеми,
// наповнення тестовими даними та CRUD-операції для всіх сутностей.
class DatabaseManager
{
public:
    explicit DatabaseManager(const QString &dbPath);
    ~DatabaseManager();

    // Повертає true, якщо з'єднання з БД встановлено
    bool isOpen() const;

    // Останнє повідомлення про помилку
    QString lastError() const;

    // --- Ініціалізація ---
    // Створює всі 6 таблиць (якщо не існують) і вмикає зовнішні ключі
    bool initSchema();

    // Наповнює БД тестовими даними, якщо вона порожня (таблиця users)
    bool seedIfEmpty();

    // Додає обов'язкові облікові записи, яких бракує (ідемпотентно).
    // Викликається на кожному старті — і для свіжої, і для наявної БД.
    bool ensureSeedAccounts();

    // --- USERS ---
    QVector<QVariantMap> getAllUsers();
    QVariantMap getUserByUsername(const QString &username);
    bool insertUser(const QString &username, const QString &passwordHash,
                    const QString &role, const QString &fullName);
    bool updateUser(int id, const QString &username, const QString &passwordHash,
                    const QString &role, const QString &fullName);
    bool deleteUser(int id);
    // Перевіряє логін/пароль, повертає дані користувача або порожній map
    QVariantMap authenticate(const QString &username, const QString &password);

    // --- CLIENTS ---
    QVector<QVariantMap> getAllClients();
    QVariantMap getClientById(int id);
    bool insertClient(const QString &companyName, const QString &edrpou,
                      const QString &contactPerson, const QString &phone,
                      const QString &email, const QString &address,
                      const QString &businessType);
    bool updateClient(int id, const QString &companyName, const QString &edrpou,
                      const QString &contactPerson, const QString &phone,
                      const QString &email, const QString &address,
                      const QString &businessType);
    bool deleteClient(int id);

    // --- INSURANCE TYPES ---
    QVector<QVariantMap> getAllInsuranceTypes();
    QVariantMap getInsuranceTypeById(int id);
    bool insertInsuranceType(const QString &name, const QString &description,
                             double baseRate, double franchise);
    bool updateInsuranceType(int id, const QString &name, const QString &description,
                             double baseRate, double franchise);
    bool deleteInsuranceType(int id);

    // --- POLICIES ---
    QVector<QVariantMap> getAllPolicies();
    QVector<QVariantMap> getPoliciesByClient(int clientId);
    QVariantMap getPolicyById(int id);
    bool insertPolicy(const QString &policyNumber, int clientId, int insuranceTypeId,
                      int agentId, const QString &startDate, const QString &endDate,
                      double insuredSum, double premium, const QString &status);
    bool updatePolicy(int id, const QString &policyNumber, int clientId, int insuranceTypeId,
                      int agentId, const QString &startDate, const QString &endDate,
                      double insuredSum, double premium, const QString &status);
    bool deletePolicy(int id);

    // --- PAYMENTS ---
    QVector<QVariantMap> getAllPayments();
    QVector<QVariantMap> getPaymentsByPolicy(int policyId);
    bool insertPayment(int policyId, double amount, const QString &paymentDate,
                       const QString &method, const QString &status);
    bool updatePayment(int id, int policyId, double amount, const QString &paymentDate,
                       const QString &method, const QString &status);
    bool deletePayment(int id);

    // --- CLAIMS ---
    QVector<QVariantMap> getAllClaims();
    QVector<QVariantMap> getClaimsByPolicy(int policyId);
    bool insertClaim(int policyId, const QString &claimDate, const QString &description,
                     double claimAmount, double payoutAmount, const QString &status);
    bool updateClaim(int id, int policyId, const QString &claimDate,
                     const QString &description, double claimAmount,
                     double payoutAmount, const QString &status);
    bool deleteClaim(int id);

    // --- Статистика ---
    // Повертає список {insurance_type_name, count} — кількість полісів за видами
    QVector<QVariantMap> statsPoliciesByType();
    // Повертає {month, total_premium} — дохід (премії) за останні 12 місяців
    QVector<QVariantMap> statsRevenueByMonth();
    // Повертає {company_name, total_payout} — топ-5 клієнтів за виплатами
    QVector<QVariantMap> statsTopClientsByPayout();

    // Утиліта: SHA-256 хеш рядка
    static QString hashPassword(const QString &password);

    // -------------------------------------------------------
    // Типізовані методи — повертають доменні об'єкти (Stage 2)
    // -------------------------------------------------------
    QVector<Client>        getClients();
    QVector<InsuranceType> getInsuranceTypes();
    QVector<Policy>        getPolicies();
    QVector<Policy>        getPoliciesByClientId(int clientId);
    QVector<Payment>       getPayments();
    QVector<Payment>       getPaymentsByPolicyId(int policyId);
    QVector<Claim>         getClaims();
    QVector<Claim>         getClaimsByPolicyId(int policyId);
    QVector<User>          getUsers();

private:
    QSqlDatabase m_db;
    QString m_lastError;

    bool execQuery(const QString &sql);
    bool execQuery(QSqlQuery &query);
};

#endif // DATABASEMANAGER_H
