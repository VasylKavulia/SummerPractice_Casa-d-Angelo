#ifndef ENTITY_H
#define ENTITY_H

#include <QString>

// Entity — абстрактний базовий клас для всіх доменних сутностей застосунку.
// Закриває OOP-вимоги чек-листа: абстрактний клас, поліморфізм, наслідування.
//
// Всі конкретні сутності (Client, InsuranceType, Policy, Payment, Claim, User)
// успадковують цей клас і зобов'язані реалізувати обидва чисто-віртуальні методи.
class Entity
{
public:
    virtual ~Entity() = default;

    // Повертає короткий текстовий опис об'єкта (для логування та відображення)
    virtual QString summary() const = 0;

    // Перевіряє коректність полів об'єкта.
    // Якщо перевірка не пройдена — записує повідомлення про помилку в err і повертає false.
    virtual bool validate(QString &err) const = 0;
};

#endif // ENTITY_H
