BEGIN;

-- 1) room_types 
INSERT INTO room_types (type_name, price_per_night, max_guests) VALUES
('STANDART', 5000.00, 2),
('Deluxe',   9000.00, 3),
('Suite',   15000.00, 4)
ON CONFLICT (type_name) DO NOTHING;

-- 2) rooms 
INSERT INTO rooms (room_number, room_type_id)
SELECT '101', room_type_id FROM room_types WHERE type_name='STANDART'
ON CONFLICT (room_number) DO NOTHING;

INSERT INTO rooms (room_number, room_type_id)
SELECT '102', room_type_id FROM room_types WHERE type_name='STANDART'
ON CONFLICT (room_number) DO NOTHING;

INSERT INTO rooms (room_number, room_type_id)
SELECT '201', room_type_id FROM room_types WHERE type_name='Deluxe'
ON CONFLICT (room_number) DO NOTHING;

INSERT INTO rooms (room_number, room_type_id)
SELECT '202', room_type_id FROM room_types WHERE type_name='Deluxe'
ON CONFLICT (room_number) DO NOTHING;

INSERT INTO rooms (room_number, room_type_id)
SELECT '301', room_type_id FROM room_types WHERE type_name='Suite'
ON CONFLICT (room_number) DO NOTHING;

-- 3) guests 
INSERT INTO guests (first_name, last_name, phone, email) VALUES
('Иван', 'Иванов', '+79161234567', 'ivan@mail.ru'),
('Петр', 'Петров', '+79030000001', 'petr@example.com'),
('Анна', 'Смирнова', '+79031112233', 'anna@example.com'),
('Джон', 'Смит', '+19998887766', 'john.smith@example.com')
ON CONFLICT DO NOTHING;


-- Бронь 1: "Arrived" 
INSERT INTO bookings (guest_id, room_id, check_in_date, check_out_date, num_guests, total_price, paid)
SELECT g.guest_id, r.room_id, DATE '2026-03-01', DATE '2026-03-05', 2, 4 * rt.price_per_night, TRUE
FROM guests g
JOIN rooms r ON r.room_number='101'
JOIN room_types rt ON rt.room_type_id=r.room_type_id
WHERE g.first_name='Иван' AND g.last_name='Иванов'
ON CONFLICT DO NOTHING;

-- Бронь 2: "Scheduled" 
INSERT INTO bookings (guest_id, room_id, check_in_date, check_out_date, num_guests, total_price, paid)
SELECT g.guest_id, r.room_id, DATE '2026-03-10', DATE '2026-03-12', 2, 2 * rt.price_per_night, FALSE
FROM guests g
JOIN rooms r ON r.room_number='102'
JOIN room_types rt ON rt.room_type_id=r.room_type_id
WHERE g.first_name='Петр' AND g.last_name='Петров'
ON CONFLICT DO NOTHING;

-- Бронь 3:
INSERT INTO bookings (guest_id, room_id, check_in_date, check_out_date, num_guests, total_price, paid)
SELECT g.guest_id, r.room_id, DATE '2026-04-01', DATE '2026-04-06', 2, 5 * rt.price_per_night, TRUE
FROM guests g
JOIN rooms r ON r.room_number='301'
JOIN room_types rt ON rt.room_type_id=r.room_type_id
WHERE g.first_name='Анна' AND g.last_name='Смирнова'
ON CONFLICT DO NOTHING;

-- Бронь 4: "Delayed" 
INSERT INTO bookings (guest_id, room_id, check_in_date, check_out_date, num_guests, total_price, paid)
SELECT g.guest_id, r.room_id, DATE '2026-04-15', DATE '2026-04-18', 1, 3 * rt.price_per_night, TRUE
FROM guests g
JOIN rooms r ON r.room_number='201'
JOIN room_types rt ON rt.room_type_id=r.room_type_id
WHERE g.first_name='Джон' AND g.last_name='Смит'
ON CONFLICT DO NOTHING;

-- 5) payments 
INSERT INTO payments (booking_id, amount, payment_date, payment_method)
SELECT b.booking_id, b.total_price, NOW(), 'card'
FROM bookings b
WHERE b.paid = TRUE
  AND NOT EXISTS (SELECT 1 FROM payments p WHERE p.booking_id = b.booking_id);

COMMIT;

-- Проверка
SELECT COUNT(*) AS room_types FROM room_types;
SELECT COUNT(*) AS rooms FROM rooms;
SELECT COUNT(*) AS guests FROM guests;
SELECT COUNT(*) AS bookings FROM bookings;
SELECT COUNT(*) AS payments FROM payments;
