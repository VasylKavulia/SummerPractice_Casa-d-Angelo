-- ============================================================
-- Схема бази даних застосунку «Casa d'Angelo»
-- Страхова компанія (страхування бізнесів)
-- Автор: Кавуля Василь Андрійович, гр. 144А
-- ЧНУ ім. Ю. Федьковича, 2026
-- ============================================================

-- Увімкнення підтримки зовнішніх ключів (обов'язково для SQLite)
PRAGMA foreign_keys = ON;

-- ============================================================
-- Таблиця 1: users — користувачі застосунку
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- Ролі: admin (адміністратор), agent (страховий агент)
-- ============================================================
CREATE TABLE IF NOT EXISTS users (
    id        INTEGER PRIMARY KEY AUTOINCREMENT,
    username  TEXT    UNIQUE NOT NULL,
    password  TEXT    NOT NULL,              -- SHA-256 хеш пароля
    role      TEXT    NOT NULL CHECK(role IN ('admin','agent')),
    full_name TEXT                           -- ПІБ співробітника
);

-- ============================================================
-- Таблиця 2: clients — клієнти-бізнеси (юридичні особи / ФОП)
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- ============================================================
CREATE TABLE IF NOT EXISTS clients (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    company_name    TEXT NOT NULL,           -- назва компанії
    edrpou          TEXT,                    -- код ЄДРПОУ (8 цифр або 10 для ФОП)
    contact_person  TEXT,                    -- контактна особа
    phone           TEXT,                    -- телефон
    email           TEXT,                    -- електронна пошта
    address         TEXT,                    -- юридична адреса
    business_type   TEXT                     -- сфера діяльності
);

-- ============================================================
-- Таблиця 3: insurance_types — види страхування
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- ============================================================
CREATE TABLE IF NOT EXISTS insurance_types (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    name        TEXT NOT NULL,               -- назва виду страхування
    description TEXT,                        -- опис покриття
    base_rate   REAL,                        -- базовий тариф, % від страхової суми
    franchise   REAL                         -- франшиза, %
);

-- ============================================================
-- Таблиця 4: policies — страхові поліси (договори)
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- Зовнішні ключі:
--   client_id         → clients.id         (1 клієнт — N полісів)
--   insurance_type_id → insurance_types.id  (1 вид — N полісів)
--   agent_id          → users.id            (1 агент — N полісів)
-- ============================================================
CREATE TABLE IF NOT EXISTS policies (
    id                 INTEGER PRIMARY KEY AUTOINCREMENT,
    policy_number      TEXT    UNIQUE NOT NULL,  -- номер договору (CA-РРРР-ХХХХ)
    client_id          INTEGER NOT NULL,
    insurance_type_id  INTEGER NOT NULL,
    agent_id           INTEGER NOT NULL,
    start_date         TEXT,                     -- дата початку дії (РРРР-ММ-ДД)
    end_date           TEXT,                     -- дата закінчення дії (РРРР-ММ-ДД)
    insured_sum        REAL,                     -- страхова сума, грн
    premium            REAL,                     -- страховий платіж (премія), грн
    status             TEXT CHECK(status IN ('active','expired','terminated')),
    FOREIGN KEY (client_id)         REFERENCES clients(id)         ON DELETE RESTRICT,
    FOREIGN KEY (insurance_type_id) REFERENCES insurance_types(id) ON DELETE RESTRICT,
    FOREIGN KEY (agent_id)          REFERENCES users(id)           ON DELETE RESTRICT
);

-- ============================================================
-- Таблиця 5: payments — платежі за полісами
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- Зовнішній ключ: policy_id → policies.id (1 поліс — N платежів)
-- ============================================================
CREATE TABLE IF NOT EXISTS payments (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    policy_id    INTEGER NOT NULL,
    amount       REAL,                       -- сума платежу, грн
    payment_date TEXT,                       -- дата платежу (РРРР-ММ-ДД)
    method       TEXT CHECK(method IN ('cash','card','bank')),
    status       TEXT CHECK(status IN ('paid','pending')),
    FOREIGN KEY (policy_id) REFERENCES policies(id) ON DELETE CASCADE
);

-- ============================================================
-- Таблиця 6: claims — страхові випадки (виплати)
-- Первинний ключ: id (INTEGER PRIMARY KEY AUTOINCREMENT)
-- Зовнішній ключ: policy_id → policies.id (1 поліс — N страхових випадків)
-- ============================================================
CREATE TABLE IF NOT EXISTS claims (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    policy_id      INTEGER NOT NULL,
    claim_date     TEXT,                     -- дата страхового випадку (РРРР-ММ-ДД)
    description    TEXT,                     -- опис події
    claim_amount   REAL,                     -- заявлений збиток, грн
    payout_amount  REAL,                     -- фактична сума виплати, грн
    status         TEXT CHECK(status IN ('registered','review','paid','rejected')),
    FOREIGN KEY (policy_id) REFERENCES policies(id) ON DELETE CASCADE
);

-- ============================================================
-- Зв'язки між таблицями (1:N):
--   clients        (1) → policies   (N)
--   insurance_types(1) → policies   (N)
--   users/agents   (1) → policies   (N)
--   policies       (1) → payments   (N)
--   policies       (1) → claims     (N)
-- ============================================================
