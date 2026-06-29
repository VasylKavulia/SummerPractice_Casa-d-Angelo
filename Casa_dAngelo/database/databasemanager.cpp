#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QCryptographicHash>

// ============================================================
// Конструктор / деструктор
// ============================================================

DatabaseManager::DatabaseManager(const QString &dbPath)
{
    // Використовуємо іменоване з'єднання, щоб уникнути конфліктів
    m_db = QSqlDatabase::addDatabase("QSQLITE", "casa_connection");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qCritical() << "[DatabaseManager] Не вдалося відкрити БД:" << m_lastError;
    } else {
        // Вмикаємо підтримку зовнішніх ключів (для кожного з'єднання окремо)
        execQuery("PRAGMA foreign_keys = ON;");
        qInfo() << "[DatabaseManager] БД відкрито:" << dbPath;
    }
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
        qInfo() << "[DatabaseManager] З'єднання з БД закрито.";
    }
    QSqlDatabase::removeDatabase("casa_connection");
}

bool DatabaseManager::isOpen() const
{
    return m_db.isOpen();
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

// ============================================================
// Приватні допоміжні методи
// ============================================================

bool DatabaseManager::execQuery(const QString &sql)
{
    QSqlQuery q(m_db);
    if (!q.exec(sql)) {
        m_lastError = q.lastError().text();
        qWarning() << "[DatabaseManager] SQL помилка:" << m_lastError;
        qWarning() << "  Запит:" << sql;
        return false;
    }
    return true;
}

bool DatabaseManager::execQuery(QSqlQuery &query)
{
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        qWarning() << "[DatabaseManager] SQL помилка:" << m_lastError;
        return false;
    }
    return true;
}

// ============================================================
// SHA-256 хеш пароля
// ============================================================

QString DatabaseManager::hashPassword(const QString &password)
{
    QByteArray hash = QCryptographicHash::hash(
        password.toUtf8(),
        QCryptographicHash::Sha256
    );
    return QString(hash.toHex());
}

// ============================================================
// initSchema — створення схеми БД (6 таблиць)
// ============================================================
// Порядок важливий: спершу незалежні таблиці (users, clients,
// insurance_types), потім залежні (policies, payments, claims).

bool DatabaseManager::initSchema()
{
    // PRAGMA для забезпечення цілісності зовнішніх ключів
    if (!execQuery("PRAGMA foreign_keys = ON;")) return false;

    // 1) users — користувачі застосунку (адміністратор, агент)
    const QString sqlUsers = R"(
        CREATE TABLE IF NOT EXISTS users (
            id        INTEGER PRIMARY KEY AUTOINCREMENT,
            username  TEXT    UNIQUE NOT NULL,
            password  TEXT    NOT NULL,
            role      TEXT    NOT NULL CHECK(role IN ('admin','agent')),
            full_name TEXT
        );
    )";

    // 2) clients — клієнти-бізнеси (юридичні особи / ФОП)
    const QString sqlClients = R"(
        CREATE TABLE IF NOT EXISTS clients (
            id              INTEGER PRIMARY KEY AUTOINCREMENT,
            company_name    TEXT NOT NULL,
            edrpou          TEXT,
            contact_person  TEXT,
            phone           TEXT,
            email           TEXT,
            address         TEXT,
            business_type   TEXT
        );
    )";

    // 3) insurance_types — види страхування (майно, відповідальність тощо)
    const QString sqlInsuranceTypes = R"(
        CREATE TABLE IF NOT EXISTS insurance_types (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            name        TEXT NOT NULL,
            description TEXT,
            base_rate   REAL,
            franchise   REAL
        );
    )";

    // 4) policies — страхові поліси (договори)
    //    Зовнішні ключі: client_id → clients, insurance_type_id → insurance_types,
    //    agent_id → users. Зв'язки типу 1:N (один клієнт — багато полісів).
    const QString sqlPolicies = R"(
        CREATE TABLE IF NOT EXISTS policies (
            id                 INTEGER PRIMARY KEY AUTOINCREMENT,
            policy_number      TEXT    UNIQUE NOT NULL,
            client_id          INTEGER NOT NULL,
            insurance_type_id  INTEGER NOT NULL,
            agent_id           INTEGER NOT NULL,
            start_date         TEXT,
            end_date           TEXT,
            insured_sum        REAL,
            premium            REAL,
            status             TEXT CHECK(status IN ('active','expired','terminated')),
            FOREIGN KEY (client_id)         REFERENCES clients(id)          ON DELETE RESTRICT,
            FOREIGN KEY (insurance_type_id) REFERENCES insurance_types(id)  ON DELETE RESTRICT,
            FOREIGN KEY (agent_id)          REFERENCES users(id)            ON DELETE RESTRICT
        );
    )";

    // 5) payments — страхові платежі (внески за полісами); зв'язок 1:N (поліс→платежі)
    const QString sqlPayments = R"(
        CREATE TABLE IF NOT EXISTS payments (
            id           INTEGER PRIMARY KEY AUTOINCREMENT,
            policy_id    INTEGER NOT NULL,
            amount       REAL,
            payment_date TEXT,
            method       TEXT CHECK(method IN ('cash','card','bank')),
            status       TEXT CHECK(status IN ('paid','pending')),
            FOREIGN KEY (policy_id) REFERENCES policies(id) ON DELETE CASCADE
        );
    )";

    // 6) claims — страхові випадки (виплати); зв'язок 1:N (поліс→страхові випадки)
    const QString sqlClaims = R"(
        CREATE TABLE IF NOT EXISTS claims (
            id             INTEGER PRIMARY KEY AUTOINCREMENT,
            policy_id      INTEGER NOT NULL,
            claim_date     TEXT,
            description    TEXT,
            claim_amount   REAL,
            payout_amount  REAL,
            status         TEXT CHECK(status IN ('registered','review','paid','rejected')),
            FOREIGN KEY (policy_id) REFERENCES policies(id) ON DELETE CASCADE
        );
    )";

    bool ok = true;
    ok = ok && execQuery(sqlUsers);
    ok = ok && execQuery(sqlClients);
    ok = ok && execQuery(sqlInsuranceTypes);
    ok = ok && execQuery(sqlPolicies);
    ok = ok && execQuery(sqlPayments);
    ok = ok && execQuery(sqlClaims);

    if (ok) {
        qInfo() << "[DatabaseManager] Схему БД ініціалізовано успішно.";
    }
    return ok;
}

// ============================================================
// seedIfEmpty — наповнення тестовими даними
// ============================================================

bool DatabaseManager::seedIfEmpty()
{
    // Перевіряємо, чи таблиця users порожня
    QSqlQuery check(m_db);
    check.exec("SELECT COUNT(*) FROM users;");
    if (check.next() && check.value(0).toInt() > 0) {
        qInfo() << "[DatabaseManager] Тестові дані вже існують, seed пропущено.";
        return true;
    }

    qInfo() << "[DatabaseManager] Наповнення тестовими даними...";
    bool ok = true;

    // --- USERS (1 admin + 2 agent) ---
    // Паролі зберігаються як SHA-256 хеш
    ok = ok && insertUser("admin",  hashPassword("admin123"), "admin", "Романів Олег Петрович");
    ok = ok && insertUser("agent1", hashPassword("agent111"), "agent", "Мельник Соломія Іванівна");
    ok = ok && insertUser("agent2", hashPassword("agent222"), "agent", "Бойченко Тарас Миколайович");
    ok = ok && insertUser("vasyl",  hashPassword("vasyl123"), "agent", "Кавуля Василь Андрійович");

    // --- INSURANCE TYPES (5 видів) ---
    ok = ok && insertInsuranceType(
        "Страхування майна",
        "Покриває збитки від пожежі, стихійних лих, пограбування та пошкодження майна підприємства.",
        0.35, 1.0);
    ok = ok && insertInsuranceType(
        "Страхування відповідальності",
        "Захист від претензій третіх осіб за шкоду, заподіяну бізнесом.",
        0.25, 0.5);
    ok = ok && insertInsuranceType(
        "Транспортне страхування",
        "Страхування корпоративних транспортних засобів (КАСКО).",
        0.80, 2.0);
    ok = ok && insertInsuranceType(
        "Страхування від кіберризиків",
        "Покриття збитків від кібератак, витоку даних та збоїв ІТ-систем.",
        0.45, 0.0);
    ok = ok && insertInsuranceType(
        "Страхування вантажів",
        "Захист товарів при транспортуванні (внутрішнє та міжнародне перевезення).",
        0.30, 1.5);

    // --- CLIENTS (7 клієнтів-бізнесів) ---
    ok = ok && insertClient("ТОВ «Карпатський текстиль»",   "32105678", "Гнатюк Василь Романович",
                            "+380442123456", "karpat.textile@ukr.net",
                            "м. Чернівці, вул. Хотинська, 12", "Виробництво");
    ok = ok && insertClient("ФОП Зінченко В.О.",             "2345678901", "Зінченко Валентина Олексіївна",
                            "+380503334455", "zinchenko.fop@gmail.com",
                            "м. Чернівці, вул. Головна, 55", "Торгівля");
    ok = ok && insertClient("ТОВ «Буковина-Логістик»",       "40123456", "Мороз Андрій Степанович",
                            "+380672223344", "buk.logistic@ukr.net",
                            "м. Чернівці, вул. Руська, 89", "Логістика");
    ok = ok && insertClient("ТОВ «УкрСофтPro»",              "55667788", "Ковальська Оксана Юріївна",
                            "+380632001122", "info@ukrsoftpro.com",
                            "м. Чернівці, вул. Університетська, 3", "IT");
    ok = ok && insertClient("ТОВ «Вінтаж Агро»",             "11223344", "Семенюк Богдан Михайлович",
                            "+380664445566", "vintaj.agro@ukr.net",
                            "смт Глибока, вул. Незалежності, 7", "Сільське господарство");
    ok = ok && insertClient("ФОП Яремчук Р.І.",              "3456789012", "Яремчук Роман Ігорович",
                            "+380951112233", "r.yaremchuk@gmail.com",
                            "м. Чернівці, вул. Садова, 18", "Послуги");
    ok = ok && insertClient("ТОВ «Чернівецькі продукти»",    "66778899", "Дячук Ірина Василівна",
                            "+380447890123", "chern.produkt@ukr.net",
                            "м. Чернівці, вул. Кобилянської, 22", "Торгівля");

    // --- POLICIES (9 полісів) ---
    // (client_id, insurance_type_id, agent_id від 1)
    ok = ok && insertPolicy("CA-2025-0001", 1, 1, 2, "2025-01-15", "2026-01-15",
                            500000.0, 1750.0, "expired");
    ok = ok && insertPolicy("CA-2025-0002", 2, 3, 2, "2025-03-01", "2026-03-01",
                            200000.0, 500.0, "expired");
    ok = ok && insertPolicy("CA-2025-0003", 3, 3, 3, "2025-06-10", "2026-06-10",
                            1200000.0, 9600.0, "expired");
    ok = ok && insertPolicy("CA-2026-0001", 4, 4, 2, "2026-01-10", "2027-01-10",
                            800000.0, 3600.0, "active");
    ok = ok && insertPolicy("CA-2026-0002", 1, 2, 3, "2026-02-01", "2027-02-01",
                            600000.0, 2100.0, "active");
    ok = ok && insertPolicy("CA-2026-0003", 5, 1, 2, "2026-02-15", "2027-02-15",
                            300000.0, 1050.0, "active");
    ok = ok && insertPolicy("CA-2026-0004", 6, 5, 3, "2026-03-01", "2027-03-01",
                            150000.0, 675.0, "active");
    ok = ok && insertPolicy("CA-2026-0005", 7, 2, 2, "2026-04-01", "2027-04-01",
                            400000.0, 1000.0, "active");
    ok = ok && insertPolicy("CA-2026-0006", 3, 4, 3, "2026-05-01", "2027-05-01",
                            950000.0, 4275.0, "active");

    // --- PAYMENTS (12 платежів) ---
    ok = ok && insertPayment(1, 1750.0, "2025-01-15", "bank", "paid");
    ok = ok && insertPayment(2, 500.0,  "2025-03-01", "bank", "paid");
    ok = ok && insertPayment(3, 9600.0, "2025-06-10", "bank", "paid");
    ok = ok && insertPayment(4, 1800.0, "2026-01-10", "bank", "paid");
    ok = ok && insertPayment(4, 1800.0, "2026-04-10", "card", "pending");
    ok = ok && insertPayment(5, 2100.0, "2026-02-01", "bank", "paid");
    ok = ok && insertPayment(6, 1050.0, "2026-02-15", "cash", "paid");
    ok = ok && insertPayment(7, 675.0,  "2026-03-01", "card", "paid");
    ok = ok && insertPayment(8, 500.0,  "2026-04-01", "bank", "paid");
    ok = ok && insertPayment(8, 500.0,  "2026-07-01", "bank", "pending");
    ok = ok && insertPayment(9, 4275.0, "2026-05-01", "bank", "paid");
    ok = ok && insertPayment(5, 2100.0, "2026-05-01", "bank", "paid");

    // --- CLAIMS (5 страхових випадків) ---
    ok = ok && insertClaim(1, "2025-08-22",
                           "Пожежа у складському приміщенні, пошкоджено обладнання.",
                           85000.0, 78000.0, "paid");
    ok = ok && insertClaim(3, "2025-09-15",
                           "Пошкодження вантажу при транспортуванні з Одеси.",
                           45000.0, 40500.0, "paid");
    ok = ok && insertClaim(4, "2026-02-28",
                           "Витік бази даних клієнтів внаслідок кібератаки.",
                           120000.0, 0.0, "review");
    ok = ok && insertClaim(6, "2026-03-10",
                           "Пошкодження майна орендаря через прорив труби.",
                           18000.0, 15000.0, "paid");
    ok = ok && insertClaim(9, "2026-06-01",
                           "Пошкодження вантажу під час митного оформлення.",
                           32000.0, 0.0, "registered");

    if (ok) {
        qInfo() << "[DatabaseManager] Тестові дані успішно додані.";
    } else {
        qWarning() << "[DatabaseManager] Помилка при додаванні тестових даних:" << m_lastError;
    }
    return ok;
}

// ============================================================
// ensureSeedAccounts — обов'язкові акаунти для наявної БД
// ============================================================

bool DatabaseManager::ensureSeedAccounts()
{
    // Агент Василь — додаємо, якщо його ще немає (для БД, заповненої раніше)
    if (getUserByUsername("vasyl").isEmpty()) {
        if (insertUser("vasyl", hashPassword("vasyl123"), "agent",
                       "Кавуля Василь Андрійович")) {
            qInfo() << "[DatabaseManager] Додано агента vasyl.";
        } else {
            qWarning() << "[DatabaseManager] Не вдалося додати агента vasyl:" << m_lastError;
            return false;
        }
    }
    return true;
}

// ============================================================
// USERS
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllUsers()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT id, username, role, full_name FROM users ORDER BY id;");
    while (q.next()) {
        QVariantMap row;
        row["id"]        = q.value("id");
        row["username"]  = q.value("username");
        row["role"]      = q.value("role");
        row["full_name"] = q.value("full_name");
        result.append(row);
    }
    return result;
}

QVariantMap DatabaseManager::getUserByUsername(const QString &username)
{
    QVariantMap row;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, username, password, role, full_name FROM users WHERE username = :u;");
    q.bindValue(":u", username);
    if (q.exec() && q.next()) {
        row["id"]        = q.value("id");
        row["username"]  = q.value("username");
        row["password"]  = q.value("password");
        row["role"]      = q.value("role");
        row["full_name"] = q.value("full_name");
    }
    return row;
}

bool DatabaseManager::insertUser(const QString &username, const QString &passwordHash,
                                 const QString &role, const QString &fullName)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO users (username, password, role, full_name) "
              "VALUES (:u, :p, :r, :fn);");
    q.bindValue(":u",  username);
    q.bindValue(":p",  passwordHash);
    q.bindValue(":r",  role);
    q.bindValue(":fn", fullName);
    return execQuery(q);
}

bool DatabaseManager::updateUser(int id, const QString &username, const QString &passwordHash,
                                 const QString &role, const QString &fullName)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE users SET username=:u, password=:p, role=:r, full_name=:fn WHERE id=:id;");
    q.bindValue(":u",  username);
    q.bindValue(":p",  passwordHash);
    q.bindValue(":r",  role);
    q.bindValue(":fn", fullName);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deleteUser(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM users WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

QVariantMap DatabaseManager::authenticate(const QString &username, const QString &password)
{
    const QString hash = hashPassword(password);
    QSqlQuery q(m_db);
    q.prepare("SELECT id, username, role, full_name FROM users "
              "WHERE username=:u AND password=:p;");
    q.bindValue(":u", username);
    q.bindValue(":p", hash);
    QVariantMap row;
    if (q.exec() && q.next()) {
        row["id"]        = q.value("id");
        row["username"]  = q.value("username");
        row["role"]      = q.value("role");
        row["full_name"] = q.value("full_name");
    }
    return row;
}

// ============================================================
// CLIENTS
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllClients()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT id, company_name, edrpou, contact_person, phone, email, address, business_type "
           "FROM clients ORDER BY company_name;");
    while (q.next()) {
        QVariantMap row;
        row["id"]             = q.value("id");
        row["company_name"]   = q.value("company_name");
        row["edrpou"]         = q.value("edrpou");
        row["contact_person"] = q.value("contact_person");
        row["phone"]          = q.value("phone");
        row["email"]          = q.value("email");
        row["address"]        = q.value("address");
        row["business_type"]  = q.value("business_type");
        result.append(row);
    }
    return result;
}

QVariantMap DatabaseManager::getClientById(int id)
{
    QVariantMap row;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, company_name, edrpou, contact_person, phone, email, address, business_type "
              "FROM clients WHERE id=:id;");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        row["id"]             = q.value("id");
        row["company_name"]   = q.value("company_name");
        row["edrpou"]         = q.value("edrpou");
        row["contact_person"] = q.value("contact_person");
        row["phone"]          = q.value("phone");
        row["email"]          = q.value("email");
        row["address"]        = q.value("address");
        row["business_type"]  = q.value("business_type");
    }
    return row;
}

bool DatabaseManager::insertClient(const QString &companyName, const QString &edrpou,
                                   const QString &contactPerson, const QString &phone,
                                   const QString &email, const QString &address,
                                   const QString &businessType)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO clients (company_name, edrpou, contact_person, phone, email, address, business_type) "
              "VALUES (:cn, :e, :cp, :ph, :em, :ad, :bt);");
    q.bindValue(":cn", companyName);
    q.bindValue(":e",  edrpou);
    q.bindValue(":cp", contactPerson);
    q.bindValue(":ph", phone);
    q.bindValue(":em", email);
    q.bindValue(":ad", address);
    q.bindValue(":bt", businessType);
    return execQuery(q);
}

bool DatabaseManager::updateClient(int id, const QString &companyName, const QString &edrpou,
                                   const QString &contactPerson, const QString &phone,
                                   const QString &email, const QString &address,
                                   const QString &businessType)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE clients SET company_name=:cn, edrpou=:e, contact_person=:cp, "
              "phone=:ph, email=:em, address=:ad, business_type=:bt WHERE id=:id;");
    q.bindValue(":cn", companyName);
    q.bindValue(":e",  edrpou);
    q.bindValue(":cp", contactPerson);
    q.bindValue(":ph", phone);
    q.bindValue(":em", email);
    q.bindValue(":ad", address);
    q.bindValue(":bt", businessType);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deleteClient(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM clients WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

// ============================================================
// INSURANCE TYPES
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllInsuranceTypes()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT id, name, description, base_rate, franchise FROM insurance_types ORDER BY name;");
    while (q.next()) {
        QVariantMap row;
        row["id"]          = q.value("id");
        row["name"]        = q.value("name");
        row["description"] = q.value("description");
        row["base_rate"]   = q.value("base_rate");
        row["franchise"]   = q.value("franchise");
        result.append(row);
    }
    return result;
}

QVariantMap DatabaseManager::getInsuranceTypeById(int id)
{
    QVariantMap row;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, name, description, base_rate, franchise FROM insurance_types WHERE id=:id;");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        row["id"]          = q.value("id");
        row["name"]        = q.value("name");
        row["description"] = q.value("description");
        row["base_rate"]   = q.value("base_rate");
        row["franchise"]   = q.value("franchise");
    }
    return row;
}

bool DatabaseManager::insertInsuranceType(const QString &name, const QString &description,
                                          double baseRate, double franchise)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO insurance_types (name, description, base_rate, franchise) "
              "VALUES (:n, :d, :br, :fr);");
    q.bindValue(":n",  name);
    q.bindValue(":d",  description);
    q.bindValue(":br", baseRate);
    q.bindValue(":fr", franchise);
    return execQuery(q);
}

bool DatabaseManager::updateInsuranceType(int id, const QString &name, const QString &description,
                                          double baseRate, double franchise)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE insurance_types SET name=:n, description=:d, base_rate=:br, franchise=:fr "
              "WHERE id=:id;");
    q.bindValue(":n",  name);
    q.bindValue(":d",  description);
    q.bindValue(":br", baseRate);
    q.bindValue(":fr", franchise);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deleteInsuranceType(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM insurance_types WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

// ============================================================
// POLICIES
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllPolicies()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    // JOIN для зручного відображення назв замість числових id
    const QString sql = R"(
        SELECT p.id, p.policy_number, p.client_id, c.company_name,
               p.insurance_type_id, it.name AS insurance_type_name,
               p.agent_id, u.full_name AS agent_name,
               p.start_date, p.end_date, p.insured_sum, p.premium, p.status
        FROM policies p
        JOIN clients c        ON p.client_id         = c.id
        JOIN insurance_types it ON p.insurance_type_id = it.id
        JOIN users u          ON p.agent_id           = u.id
        ORDER BY p.policy_number;
    )";
    q.exec(sql);
    while (q.next()) {
        QVariantMap row;
        row["id"]                  = q.value("id");
        row["policy_number"]       = q.value("policy_number");
        row["client_id"]           = q.value("client_id");
        row["company_name"]        = q.value("company_name");
        row["insurance_type_id"]   = q.value("insurance_type_id");
        row["insurance_type_name"] = q.value("insurance_type_name");
        row["agent_id"]            = q.value("agent_id");
        row["agent_name"]          = q.value("agent_name");
        row["start_date"]          = q.value("start_date");
        row["end_date"]            = q.value("end_date");
        row["insured_sum"]         = q.value("insured_sum");
        row["premium"]             = q.value("premium");
        row["status"]              = q.value("status");
        result.append(row);
    }
    return result;
}

QVector<QVariantMap> DatabaseManager::getPoliciesByClient(int clientId)
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, policy_number, insurance_type_id, agent_id, start_date, end_date, "
              "insured_sum, premium, status FROM policies WHERE client_id=:cid ORDER BY policy_number;");
    q.bindValue(":cid", clientId);
    if (q.exec()) {
        while (q.next()) {
            QVariantMap row;
            row["id"]                = q.value("id");
            row["policy_number"]     = q.value("policy_number");
            row["insurance_type_id"] = q.value("insurance_type_id");
            row["agent_id"]          = q.value("agent_id");
            row["start_date"]        = q.value("start_date");
            row["end_date"]          = q.value("end_date");
            row["insured_sum"]       = q.value("insured_sum");
            row["premium"]           = q.value("premium");
            row["status"]            = q.value("status");
            result.append(row);
        }
    }
    return result;
}

QVariantMap DatabaseManager::getPolicyById(int id)
{
    QVariantMap row;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, policy_number, client_id, insurance_type_id, agent_id, "
              "start_date, end_date, insured_sum, premium, status FROM policies WHERE id=:id;");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        row["id"]                = q.value("id");
        row["policy_number"]     = q.value("policy_number");
        row["client_id"]         = q.value("client_id");
        row["insurance_type_id"] = q.value("insurance_type_id");
        row["agent_id"]          = q.value("agent_id");
        row["start_date"]        = q.value("start_date");
        row["end_date"]          = q.value("end_date");
        row["insured_sum"]       = q.value("insured_sum");
        row["premium"]           = q.value("premium");
        row["status"]            = q.value("status");
    }
    return row;
}

bool DatabaseManager::insertPolicy(const QString &policyNumber, int clientId,
                                   int insuranceTypeId, int agentId,
                                   const QString &startDate, const QString &endDate,
                                   double insuredSum, double premium, const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO policies (policy_number, client_id, insurance_type_id, agent_id, "
              "start_date, end_date, insured_sum, premium, status) "
              "VALUES (:pn, :ci, :it, :ai, :sd, :ed, :is, :pr, :st);");
    q.bindValue(":pn", policyNumber);
    q.bindValue(":ci", clientId);
    q.bindValue(":it", insuranceTypeId);
    q.bindValue(":ai", agentId);
    q.bindValue(":sd", startDate);
    q.bindValue(":ed", endDate);
    q.bindValue(":is", insuredSum);
    q.bindValue(":pr", premium);
    q.bindValue(":st", status);
    return execQuery(q);
}

bool DatabaseManager::updatePolicy(int id, const QString &policyNumber, int clientId,
                                   int insuranceTypeId, int agentId,
                                   const QString &startDate, const QString &endDate,
                                   double insuredSum, double premium, const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE policies SET policy_number=:pn, client_id=:ci, insurance_type_id=:it, "
              "agent_id=:ai, start_date=:sd, end_date=:ed, insured_sum=:is, premium=:pr, "
              "status=:st WHERE id=:id;");
    q.bindValue(":pn", policyNumber);
    q.bindValue(":ci", clientId);
    q.bindValue(":it", insuranceTypeId);
    q.bindValue(":ai", agentId);
    q.bindValue(":sd", startDate);
    q.bindValue(":ed", endDate);
    q.bindValue(":is", insuredSum);
    q.bindValue(":pr", premium);
    q.bindValue(":st", status);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deletePolicy(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM policies WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

// ============================================================
// PAYMENTS
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllPayments()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT py.id, py.policy_id, p.policy_number, py.amount, py.payment_date, py.method, py.status "
           "FROM payments py JOIN policies p ON py.policy_id = p.id ORDER BY py.payment_date DESC;");
    while (q.next()) {
        QVariantMap row;
        row["id"]            = q.value("id");
        row["policy_id"]     = q.value("policy_id");
        row["policy_number"] = q.value("policy_number");
        row["amount"]        = q.value("amount");
        row["payment_date"]  = q.value("payment_date");
        row["method"]        = q.value("method");
        row["status"]        = q.value("status");
        result.append(row);
    }
    return result;
}

QVector<QVariantMap> DatabaseManager::getPaymentsByPolicy(int policyId)
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, policy_id, amount, payment_date, method, status "
              "FROM payments WHERE policy_id=:pid ORDER BY payment_date;");
    q.bindValue(":pid", policyId);
    if (q.exec()) {
        while (q.next()) {
            QVariantMap row;
            row["id"]           = q.value("id");
            row["policy_id"]    = q.value("policy_id");
            row["amount"]       = q.value("amount");
            row["payment_date"] = q.value("payment_date");
            row["method"]       = q.value("method");
            row["status"]       = q.value("status");
            result.append(row);
        }
    }
    return result;
}

bool DatabaseManager::insertPayment(int policyId, double amount, const QString &paymentDate,
                                    const QString &method, const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO payments (policy_id, amount, payment_date, method, status) "
              "VALUES (:pi, :am, :pd, :me, :st);");
    q.bindValue(":pi", policyId);
    q.bindValue(":am", amount);
    q.bindValue(":pd", paymentDate);
    q.bindValue(":me", method);
    q.bindValue(":st", status);
    return execQuery(q);
}

bool DatabaseManager::updatePayment(int id, int policyId, double amount,
                                    const QString &paymentDate,
                                    const QString &method, const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE payments SET policy_id=:pi, amount=:am, payment_date=:pd, "
              "method=:me, status=:st WHERE id=:id;");
    q.bindValue(":pi", policyId);
    q.bindValue(":am", amount);
    q.bindValue(":pd", paymentDate);
    q.bindValue(":me", method);
    q.bindValue(":st", status);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deletePayment(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM payments WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

// ============================================================
// CLAIMS
// ============================================================

QVector<QVariantMap> DatabaseManager::getAllClaims()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT cl.id, cl.policy_id, p.policy_number, cl.claim_date, cl.description, "
           "cl.claim_amount, cl.payout_amount, cl.status "
           "FROM claims cl JOIN policies p ON cl.policy_id = p.id ORDER BY cl.claim_date DESC;");
    while (q.next()) {
        QVariantMap row;
        row["id"]            = q.value("id");
        row["policy_id"]     = q.value("policy_id");
        row["policy_number"] = q.value("policy_number");
        row["claim_date"]    = q.value("claim_date");
        row["description"]   = q.value("description");
        row["claim_amount"]  = q.value("claim_amount");
        row["payout_amount"] = q.value("payout_amount");
        row["status"]        = q.value("status");
        result.append(row);
    }
    return result;
}

QVector<QVariantMap> DatabaseManager::getClaimsByPolicy(int policyId)
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, policy_id, claim_date, description, claim_amount, payout_amount, status "
              "FROM claims WHERE policy_id=:pid ORDER BY claim_date;");
    q.bindValue(":pid", policyId);
    if (q.exec()) {
        while (q.next()) {
            QVariantMap row;
            row["id"]            = q.value("id");
            row["policy_id"]     = q.value("policy_id");
            row["claim_date"]    = q.value("claim_date");
            row["description"]   = q.value("description");
            row["claim_amount"]  = q.value("claim_amount");
            row["payout_amount"] = q.value("payout_amount");
            row["status"]        = q.value("status");
            result.append(row);
        }
    }
    return result;
}

bool DatabaseManager::insertClaim(int policyId, const QString &claimDate,
                                  const QString &description,
                                  double claimAmount, double payoutAmount,
                                  const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO claims (policy_id, claim_date, description, claim_amount, payout_amount, status) "
              "VALUES (:pi, :cd, :de, :ca, :pa, :st);");
    q.bindValue(":pi", policyId);
    q.bindValue(":cd", claimDate);
    q.bindValue(":de", description);
    q.bindValue(":ca", claimAmount);
    q.bindValue(":pa", payoutAmount);
    q.bindValue(":st", status);
    return execQuery(q);
}

bool DatabaseManager::updateClaim(int id, int policyId, const QString &claimDate,
                                  const QString &description,
                                  double claimAmount, double payoutAmount,
                                  const QString &status)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE claims SET policy_id=:pi, claim_date=:cd, description=:de, "
              "claim_amount=:ca, payout_amount=:pa, status=:st WHERE id=:id;");
    q.bindValue(":pi", policyId);
    q.bindValue(":cd", claimDate);
    q.bindValue(":de", description);
    q.bindValue(":ca", claimAmount);
    q.bindValue(":pa", payoutAmount);
    q.bindValue(":st", status);
    q.bindValue(":id", id);
    return execQuery(q);
}

bool DatabaseManager::deleteClaim(int id)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM claims WHERE id=:id;");
    q.bindValue(":id", id);
    return execQuery(q);
}

// ============================================================
// СТАТИСТИКА
// ============================================================

QVector<QVariantMap> DatabaseManager::statsPoliciesByType()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    q.exec("SELECT it.name AS insurance_type_name, COUNT(p.id) AS count "
           "FROM insurance_types it "
           "LEFT JOIN policies p ON it.id = p.insurance_type_id "
           "GROUP BY it.id ORDER BY count DESC;");
    while (q.next()) {
        QVariantMap row;
        row["insurance_type_name"] = q.value("insurance_type_name");
        row["count"]               = q.value("count");
        result.append(row);
    }
    return result;
}

QVector<QVariantMap> DatabaseManager::statsRevenueByMonth()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    // Дохід (сплачені премії) по місяцях за останній рік
    q.exec("SELECT strftime('%Y-%m', payment_date) AS month, SUM(amount) AS total_premium "
           "FROM payments "
           "WHERE status = 'paid' "
           "  AND payment_date >= date('now', '-12 months') "
           "GROUP BY month ORDER BY month;");
    while (q.next()) {
        QVariantMap row;
        row["month"]         = q.value("month");
        row["total_premium"] = q.value("total_premium");
        result.append(row);
    }
    return result;
}

QVector<QVariantMap> DatabaseManager::statsTopClientsByPayout()
{
    QVector<QVariantMap> result;
    QSqlQuery q(m_db);
    // Топ-5 клієнтів за загальною сумою виплат
    q.exec("SELECT c.company_name, SUM(cl.payout_amount) AS total_payout "
           "FROM clients c "
           "JOIN policies p  ON c.id = p.client_id "
           "JOIN claims cl   ON p.id = cl.policy_id "
           "WHERE cl.status = 'paid' "
           "GROUP BY c.id ORDER BY total_payout DESC LIMIT 5;");
    while (q.next()) {
        QVariantMap row;
        row["company_name"]  = q.value("company_name");
        row["total_payout"]  = q.value("total_payout");
        result.append(row);
    }
    return result;
}

// ============================================================
// ТИПІЗОВАНІ МЕТОДИ (Stage 2) — повертають доменні об'єкти
// ============================================================

QVector<Client> DatabaseManager::getClients()
{
    QVector<Client> result;
    for (const QVariantMap &row : getAllClients()) {
        result.append(Client(
            row["id"].toInt(),
            row["company_name"].toString(),
            row["edrpou"].toString(),
            row["contact_person"].toString(),
            row["phone"].toString(),
            row["email"].toString(),
            row["address"].toString(),
            row["business_type"].toString()
        ));
    }
    return result;
}

QVector<InsuranceType> DatabaseManager::getInsuranceTypes()
{
    QVector<InsuranceType> result;
    for (const QVariantMap &row : getAllInsuranceTypes()) {
        result.append(InsuranceType(
            row["id"].toInt(),
            row["name"].toString(),
            row["description"].toString(),
            row["base_rate"].toDouble(),
            row["franchise"].toDouble()
        ));
    }
    return result;
}

QVector<Policy> DatabaseManager::getPolicies()
{
    QVector<Policy> result;
    // getAllPolicies() повертає JOIN-результат; для об'єкта достатньо базових полів
    QSqlQuery q(m_db);
    q.exec("SELECT id, policy_number, client_id, insurance_type_id, agent_id, "
           "start_date, end_date, insured_sum, premium, status FROM policies ORDER BY policy_number;");
    while (q.next()) {
        result.append(Policy(
            q.value("id").toInt(),
            q.value("policy_number").toString(),
            q.value("client_id").toInt(),
            q.value("insurance_type_id").toInt(),
            q.value("agent_id").toInt(),
            q.value("start_date").toString(),
            q.value("end_date").toString(),
            q.value("insured_sum").toDouble(),
            q.value("premium").toDouble(),
            q.value("status").toString()
        ));
    }
    return result;
}

QVector<Policy> DatabaseManager::getPoliciesByClientId(int clientId)
{
    QVector<Policy> result;
    for (const QVariantMap &row : getPoliciesByClient(clientId)) {
        result.append(Policy(
            row["id"].toInt(),
            row["policy_number"].toString(),
            clientId,
            row["insurance_type_id"].toInt(),
            row["agent_id"].toInt(),
            row["start_date"].toString(),
            row["end_date"].toString(),
            row["insured_sum"].toDouble(),
            row["premium"].toDouble(),
            row["status"].toString()
        ));
    }
    return result;
}

QVector<Payment> DatabaseManager::getPayments()
{
    QVector<Payment> result;
    QSqlQuery q(m_db);
    q.exec("SELECT id, policy_id, amount, payment_date, method, status "
           "FROM payments ORDER BY payment_date DESC;");
    while (q.next()) {
        result.append(Payment(
            q.value("id").toInt(),
            q.value("policy_id").toInt(),
            q.value("amount").toDouble(),
            q.value("payment_date").toString(),
            q.value("method").toString(),
            q.value("status").toString()
        ));
    }
    return result;
}

QVector<Payment> DatabaseManager::getPaymentsByPolicyId(int policyId)
{
    QVector<Payment> result;
    for (const QVariantMap &row : getPaymentsByPolicy(policyId)) {
        result.append(Payment(
            row["id"].toInt(),
            row["policy_id"].toInt(),
            row["amount"].toDouble(),
            row["payment_date"].toString(),
            row["method"].toString(),
            row["status"].toString()
        ));
    }
    return result;
}

QVector<Claim> DatabaseManager::getClaims()
{
    QVector<Claim> result;
    QSqlQuery q(m_db);
    q.exec("SELECT id, policy_id, claim_date, description, claim_amount, payout_amount, status "
           "FROM claims ORDER BY claim_date DESC;");
    while (q.next()) {
        result.append(Claim(
            q.value("id").toInt(),
            q.value("policy_id").toInt(),
            q.value("claim_date").toString(),
            q.value("description").toString(),
            q.value("claim_amount").toDouble(),
            q.value("payout_amount").toDouble(),
            q.value("status").toString()
        ));
    }
    return result;
}

QVector<Claim> DatabaseManager::getClaimsByPolicyId(int policyId)
{
    QVector<Claim> result;
    for (const QVariantMap &row : getClaimsByPolicy(policyId)) {
        result.append(Claim(
            row["id"].toInt(),
            row["policy_id"].toInt(),
            row["claim_date"].toString(),
            row["description"].toString(),
            row["claim_amount"].toDouble(),
            row["payout_amount"].toDouble(),
            row["status"].toString()
        ));
    }
    return result;
}

QVector<User> DatabaseManager::getUsers()
{
    QVector<User> result;
    // getAllUsers() не повертає password (для безпеки) — тут так само
    for (const QVariantMap &row : getAllUsers()) {
        result.append(User(
            row["id"].toInt(),
            row["username"].toString(),
            QString(),          // хеш пароля не повертаємо в списку
            row["role"].toString(),
            row["full_name"].toString()
        ));
    }
    return result;
}
