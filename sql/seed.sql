BEGIN;

-- Все клиенты и телефоны являются условными учебными данными.
INSERT INTO clients(full_name, phone, registered_at) VALUES
('Иван Соколов', '000-101', CURRENT_DATE - 60),
('Анна Орлова', '000-102', CURRENT_DATE - 45),
('Павел Волков', '000-103', CURRENT_DATE - 40),
('Мария Кузнецова', '000-104', CURRENT_DATE - 35),
('Денис Климов', '000-105', CURRENT_DATE - 30),
('Алексей Новиков', '000-106', CURRENT_DATE - 20),
('Елена Морозова', '000-107', CURRENT_DATE - 10),
('Никита Романов', '000-108', CURRENT_DATE - 5);

INSERT INTO computers(number, zone, specs, enabled) VALUES
(1, 'Стандарт', 'Ryzen 5 5600 / RTX 3060 / 16 GB', TRUE),
(2, 'Стандарт', 'Ryzen 5 5600 / RTX 3060 / 16 GB', TRUE),
(3, 'VIP', 'Core i5-13600K / RTX 4070 / 32 GB', TRUE),
(4, 'Стандарт', 'Core i5-12400F / RTX 3060 / 16 GB', TRUE),
(5, 'VIP', 'Core i5-13600K / RTX 4070 / 32 GB', TRUE),
(6, 'Турнирная', 'Ryzen 7 7700 / RTX 4070 Ti / 32 GB', TRUE),
(7, 'Турнирная', 'Ryzen 7 7700 / RTX 4070 Ti / 32 GB', TRUE),
(8, 'Стандарт', 'Ryzen 5 5600 / RTX 3060 / 16 GB', TRUE),
(9, 'VIP', 'Core i5-13600K / RTX 4070 / 32 GB', TRUE),
(10, 'Стандарт', 'Core i5-10400F / GTX 1660 / 16 GB', FALSE);

INSERT INTO tariffs(name, price_per_hour, active) VALUES
('Стандарт', 100, TRUE),
('VIP', 180, TRUE),
('Турнирный', 250, TRUE);

-- Данные предназначены для первичного заполнения новой пустой БД.
INSERT INTO sessions(client_id, computer_id, tariff_id, started_at, ended_at) VALUES
(1, 1, 1, CURRENT_DATE - 6 + TIME '10:00', CURRENT_DATE - 6 + TIME '12:00'),
(2, 2, 1, CURRENT_DATE - 5 + TIME '12:00', CURRENT_DATE - 5 + TIME '13:30'),
(1, 3, 2, CURRENT_DATE - 4 + TIME '11:00', CURRENT_DATE - 4 + TIME '13:00'),
(3, 4, 1, CURRENT_DATE - 4 + TIME '16:00', CURRENT_DATE - 4 + TIME '17:00'),
(4, 5, 2, CURRENT_DATE - 3 + TIME '13:00', CURRENT_DATE - 3 + TIME '16:00'),
(1, 1, 1, CURRENT_DATE - 2 + TIME '09:00', CURRENT_DATE - 2 + TIME '10:00'),
(5, 6, 3, CURRENT_DATE - 2 + TIME '15:00', CURRENT_DATE - 2 + TIME '17:00'),
(6, 4, 2, CURRENT_DATE - 1 + TIME '10:00', CURRENT_DATE - 1 + TIME '11:30'),
(2, 7, 3, LOCALTIMESTAMP - INTERVAL '2 hours', NULL),
(3, 8, 1, LOCALTIMESTAMP - INTERVAL '30 minutes', NULL);

INSERT INTO payments(session_id, paid_at, amount, method) VALUES
(1, CURRENT_DATE - 6 + TIME '12:00', 200, 'Карта'),
(2, CURRENT_DATE - 5 + TIME '13:30', 150, 'Наличные'),
(3, CURRENT_DATE - 4 + TIME '13:00', 200, 'Карта'),
(5, CURRENT_DATE - 3 + TIME '16:00', 540, 'Карта'),
(6, CURRENT_DATE - 2 + TIME '10:00', 100, 'Наличные'),
(7, CURRENT_DATE - 2 + TIME '16:00', 300, 'Карта'),
(7, CURRENT_DATE - 2 + TIME '17:00', 200, 'Наличные'),
(8, CURRENT_DATE - 1 + TIME '11:30', 270, 'Карта'),
(9, LOCALTIMESTAMP, 250, 'Карта');

COMMIT;
