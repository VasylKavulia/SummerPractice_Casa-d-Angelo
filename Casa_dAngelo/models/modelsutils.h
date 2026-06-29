#ifndef MODELSUTILS_H
#define MODELSUTILS_H

#include "entity.h"
#include "client.h"
#include "policy.h"
#include <QVector>
#include <QStringList>
#include <algorithm>

// ModelUtils — колекція утилітних функцій для роботи з доменними об'єктами.
//
// Демонструє вимоги чек-листа:
//   ✔ Лямбди (у std::sort, std::find_if, std::copy_if)
//   ✔ Контейнери STL: std::vector-сумісні алгоритми, QVector
//   ✔ Поліморфізм через Entity*: validateAll / summarizeAll

namespace ModelUtils {

// Сортує вектор полісів за датою початку (зростання).
// Лямбда передається у std::sort — OOP-вимога «лямбди».
inline void sortPoliciesByDate(QVector<Policy> &policies)
{
    std::sort(policies.begin(), policies.end(),
              [](const Policy &a, const Policy &b) {
                  return a.startDate() < b.startDate();
              });
}

// Шукає першого клієнта з заданим ЄДРПОУ.
// Повертає вказівник на знайдений елемент або nullptr.
// Лямбда — у std::find_if.
inline const Client *findClientByEdrpou(const QVector<Client> &clients,
                                        const QString &edrpou)
{
    auto it = std::find_if(clients.cbegin(), clients.cend(),
                           [&edrpou](const Client &c) {
                               return c.edrpou() == edrpou;
                           });
    return (it != clients.cend()) ? &(*it) : nullptr;
}

// Фільтрує поліси за статусом (active / expired / terminated).
// Лямбда — у std::copy_if.
inline QVector<Policy> filterPoliciesByStatus(const QVector<Policy> &policies,
                                               const QString &status)
{
    QVector<Policy> result;
    std::copy_if(policies.cbegin(), policies.cend(),
                 std::back_inserter(result),
                 [&status](const Policy &p) {
                     return p.status() == status;
                 });
    return result;
}

// Повертає поліс з найбільшою страховою сумою.
// Лямбда — у std::max_element.
inline const Policy *maxInsuredSumPolicy(const QVector<Policy> &policies)
{
    if (policies.isEmpty()) return nullptr;
    auto it = std::max_element(policies.cbegin(), policies.cend(),
                               [](const Policy &a, const Policy &b) {
                                   return a.insuredSum() < b.insuredSum();
                               });
    return &(*it);
}

// Перевіряє колекцію сутностей через поліморфізм (Entity*).
// Демонструє виклик validate() через базовий вказівник.
// Повертає true, якщо всі сутності валідні; помилки — у errors.
inline bool validateAll(const QVector<Entity *> &entities, QStringList &errors)
{
    bool allValid = true;
    for (Entity *e : entities) {
        QString err;
        if (!e->validate(err)) {
            errors << err;
            allValid = false;
        }
    }
    return allValid;
}

// Збирає summary() всіх сутностей через поліморфізм (Entity*).
inline QStringList summarizeAll(const QVector<Entity *> &entities)
{
    QStringList result;
    for (const Entity *e : entities) {
        result << e->summary();
    }
    return result;
}

} // namespace ModelUtils

#endif // MODELSUTILS_H
