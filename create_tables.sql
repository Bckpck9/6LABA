
-- Таблицы: guests, room_types, rooms, bookings, payments

BEGIN;

DROP TABLE IF EXISTS payments CASCADE;
DROP TABLE IF EXISTS bookings CASCADE;
DROP TABLE IF EXISTS rooms CASCADE;
DROP TABLE IF EXISTS room_types CASCADE;
DROP TABLE IF EXISTS guests CASCADE;

-- 1) Гости
CREATE TABLE guests (
    guest_id    SERIAL PRIMARY KEY,
    first_name  VARCHAR(100) NOT NULL,
    last_name   VARCHAR(100) NOT NULL,
    phone       VARCHAR(50) UNIQUE,
    email       VARCHAR(150) UNIQUE
);

-- 2) Типы номеров
CREATE TABLE room_types (
    room_type_id     SERIAL PRIMARY KEY,
    type_name        VARCHAR(50) NOT NULL UNIQUE,
    price_per_night  DECIMAL(10,2) NOT NULL CHECK (price_per_night >= 0),
    max_guests       INT NOT NULL CHECK (max_guests > 0)
);

-- 3) Номера
CREATE TABLE rooms (
    room_id       SERIAL PRIMARY KEY,
    room_number   VARCHAR(20) UNIQUE NOT NULL,
    room_type_id  INT NOT NULL REFERENCES room_types(room_type_id) ON DELETE RESTRICT
);

-- 4) Бронирования
CREATE TABLE bookings (
    booking_id      SERIAL PRIMARY KEY,
    guest_id        INT NOT NULL REFERENCES guests(guest_id) ON DELETE CASCADE,
    room_id         INT NOT NULL REFERENCES rooms(room_id) ON DELETE RESTRICT,
    check_in_date   DATE NOT NULL,
    check_out_date  DATE NOT NULL,
    num_guests      INT NOT NULL CHECK (num_guests > 0),
    total_price     DECIMAL(10,2) NOT NULL CHECK (total_price >= 0),
    paid            BOOLEAN NOT NULL DEFAULT FALSE,
    CONSTRAINT chk_booking_dates CHECK (check_out_date > check_in_date)
);

-- 5) Платежи
CREATE TABLE payments (
    payment_id     SERIAL PRIMARY KEY,
    booking_id     INT NOT NULL REFERENCES bookings(booking_id) ON DELETE CASCADE,
    amount         DECIMAL(10,2) NOT NULL CHECK (amount >= 0),
    payment_date   TIMESTAMP NOT NULL DEFAULT NOW(),
    payment_method VARCHAR(50) NOT NULL
);

-- Индексы (чтобы поиск/джоины не ползали)
CREATE INDEX idx_guests_last_name ON guests(last_name);
CREATE INDEX idx_rooms_room_type_id ON rooms(room_type_id);
CREATE INDEX idx_bookings_guest_id ON bookings(guest_id);
CREATE INDEX idx_bookings_room_id ON bookings(room_id);
CREATE INDEX idx_bookings_check_in_date ON bookings(check_in_date);
CREATE INDEX idx_payments_booking_id ON payments(booking_id);

COMMIT;
