BEGIN;

-- 0) СНОСИМ СТАРОЕ (правильный порядок: зависящие таблицы первыми)
DROP TABLE IF EXISTS payments CASCADE;
DROP TABLE IF EXISTS bookings CASCADE;
DROP TABLE IF EXISTS rooms CASCADE;
DROP TABLE IF EXISTS room_types CASCADE;
DROP TABLE IF EXISTS guests CASCADE;

-- 1) ГОСТИ
CREATE TABLE guests (
    guest_id    SERIAL PRIMARY KEY,
    first_name  VARCHAR(100) NOT NULL,
    last_name   VARCHAR(100) NOT NULL,
    phone       VARCHAR(50) UNIQUE,
    email       VARCHAR(150) UNIQUE
);

-- 2) ТИПЫ НОМЕРОВ
CREATE TABLE room_types (
    room_type_id     SERIAL PRIMARY KEY,
    type_name        VARCHAR(50) NOT NULL UNIQUE,
    price_per_night  DECIMAL(10,2) NOT NULL CHECK (price_per_night >= 0),
    max_guests       INT NOT NULL CHECK (max_guests > 0)
);

-- 3) НОМЕРА
CREATE TABLE rooms (
    room_id       SERIAL PRIMARY KEY,
    room_number   VARCHAR(20) UNIQUE NOT NULL,
    room_type_id  INT NOT NULL REFERENCES room_types(room_type_id) ON DELETE RESTRICT
);

-- 4) БРОНИ
CREATE TABLE bookings (
    booking_id      SERIAL PRIMARY KEY,
    guest_id        INT NOT NULL REFERENCES guests(guest_id) ON DELETE CASCADE,
    room_id         INT NOT NULL REFERENCES rooms(room_id) ON DELETE RESTRICT,
    check_in_date   DATE NOT NULL,
    check_out_date  DATE NOT NULL,
    num_guests      INT NOT NULL CHECK (num_guests > 0),
    total_price     DECIMAL(10,2) NOT NULL CHECK (total_price >= 0),
    paid            BOOLEAN NOT NULL DEFAULT FALSE,
    CONSTRAINT chk_dates CHECK (check_out_date > check_in_date)
);

-- 5) ПЛАТЕЖИ
CREATE TABLE payments (
    payment_id     SERIAL PRIMARY KEY,
    booking_id     INT NOT NULL REFERENCES bookings(booking_id) ON DELETE CASCADE,
    amount         DECIMAL(10,2) NOT NULL CHECK (amount >= 0),
    payment_date   TIMESTAMP NOT NULL DEFAULT NOW(),
    payment_method VARCHAR(50) NOT NULL
);

-- 6) ИНДЕКСЫ (чтобы запросы не ползали на карачках)
CREATE INDEX idx_guests_last_name ON guests(last_name);
CREATE INDEX idx_bookings_guest_id ON bookings(guest_id);
CREATE INDEX idx_bookings_room_id ON bookings(room_id);
CREATE INDEX idx_bookings_check_in ON bookings(check_in_date);
CREATE INDEX idx_payments_booking_id ON payments(booking_id);

COMMIT;

-- ======================================================================
-- ДАННЫЕ (тестовые)
-- ======================================================================

BEGIN;

INSERT INTO room_types(type_name, price_per_night, max_guests)
VALUES 
  ('STANDART', 5000.00, 2),
  ('Deluxe',   9000.00, 3),
  ('Suite',   15000.00, 4);

INSERT INTO rooms (room_number, room_type_id)
VALUES
  ('101', 1),
  ('102', 1),
  ('201', 2),
  ('202', 2),
  ('301', 3);

INSERT INTO guests (first_name, last_name, phone, email)
VALUES
  ('Иван',      'Иванов',     '+79161234567', 'ivan@mail.ru'),
  ('Анна',      'Смирнова',   '+79031112233', 'anna@example.com'),
  ('Пётр',      'Кузнецов',   '+79998887766', NULL),
  ('Александр', 'Алексеев',   '+79998885723', NULL),
  ('Олег',      'Олегов',     '+799987642',   'oleg@example.com'),
  ('Виталий',   'Витальев',   '+79998884231', 'vitalya@example.com'),
  ('Владислав', 'Владиславов','+79998885611', 'vladick@example.com'),
  ('Вадим',     'Вадимов',    '+79998881496', NULL);

INSERT INTO bookings (guest_id, room_id, check_in_date, check_out_date, num_guests, total_price, paid)
VALUES
  (4, 3, '2026-03-01', '2026-03-05', 2, 36000.00, TRUE),
  (5, 5, '2026-03-10', '2026-03-12', 3, 30000.00, FALSE),
  (6, 2, '2026-04-01', '2026-04-06', 2, 25000.00, TRUE),
  (7, 4, '2026-04-15', '2026-04-18', 3, 27000.00, TRUE),
  (8, 1, '2026-05-01', '2026-05-03', 1, 10000.00, FALSE),
  (1, 5, '2026-05-20', '2026-05-22', 2, 30000.00, TRUE),
  (2, 3, '2026-06-01', '2026-06-08', 2, 63000.00, FALSE),
  (3, 2, '2026-07-10', '2026-07-13', 2, 15000.00, TRUE);

-- Автоматически создаём платежи для оплаченных броней (paid = TRUE)
INSERT INTO payments (booking_id, amount, payment_method, payment_date)
SELECT booking_id, total_price, 'card', NOW()
FROM bookings
WHERE paid = TRUE;

COMMIT;

-- ======================================================================
-- БЫСТРЫЕ ПРОВЕРКИ
-- ======================================================================

-- Список таблиц (в psql ещё можно \dt)
SELECT to_regclass('public.guests')     AS guests,
       to_regclass('public.room_types') AS room_types,
       to_regclass('public.rooms')      AS rooms,
       to_regclass('public.bookings')   AS bookings,
       to_regclass('public.payments')   AS payments;

-- Проверка данных
SELECT COUNT(*) AS guests_count   FROM guests;
SELECT COUNT(*) AS rooms_count    FROM rooms;
SELECT COUNT(*) AS bookings_count FROM bookings;
SELECT COUNT(*) AS payments_count FROM payments;