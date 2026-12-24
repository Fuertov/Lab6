-- 1. Каталог компьютеров по зонам
SELECT number AS "Номер ПК", zone AS "Зона", specs AS "Комплектация",
       CASE WHEN enabled THEN 'Да' ELSE 'Нет' END AS "Доступен"
FROM computers
ORDER BY zone, number;

-- 2. Активные игровые сеансы
SELECT c.full_name AS "Клиент", p.number AS "Номер ПК", t.name AS "Тариф",
       s.started_at AS "Начало", s.hourly_rate_at_start AS "Руб./час"
FROM sessions s
INNER JOIN clients c ON c.id = s.client_id
INNER JOIN computers p ON p.id = s.computer_id
INNER JOIN tariffs t ON t.id = s.tariff_id
WHERE s.ended_at IS NULL
ORDER BY s.started_at;

-- 3. Свободные рабочие места
SELECT p.number AS "Номер ПК", p.zone AS "Зона", p.specs AS "Комплектация"
FROM computers p
WHERE p.enabled AND NOT EXISTS (
    SELECT 1 FROM sessions s
    WHERE s.computer_id = p.id AND s.ended_at IS NULL
)
ORDER BY p.number;

-- 4. История завершённых сеансов за 30 дней
SELECT c.full_name AS "Клиент", p.number AS "Номер ПК", t.name AS "Тариф",
       s.started_at AS "Начало", s.ended_at AS "Конец",
       ROUND(EXTRACT(EPOCH FROM (s.ended_at - s.started_at))::NUMERIC / 3600
             * s.hourly_rate_at_start, 2) AS "Стоимость, руб."
FROM sessions s
JOIN clients c ON c.id = s.client_id
JOIN computers p ON p.id = s.computer_id
JOIN tariffs t ON t.id = s.tariff_id
WHERE s.ended_at IS NOT NULL AND s.started_at >= CURRENT_DATE - 30
ORDER BY s.started_at DESC;

-- 5. Клиенты без посещений
SELECT c.full_name AS "Клиент", c.phone AS "Телефон"
FROM clients c
LEFT JOIN sessions s ON s.client_id = c.id
WHERE s.id IS NULL
ORDER BY c.full_name;

-- 6. Выручка по дням
SELECT paid_at::DATE AS "Дата", COUNT(*) AS "Платежей",
       SUM(amount) AS "Выручка, руб."
FROM payments
GROUP BY paid_at::DATE
ORDER BY paid_at::DATE DESC;

-- 7. Популярность компьютеров за 30 дней
SELECT p.number AS "Номер ПК", p.zone AS "Зона", COUNT(s.id) AS "Сеансов"
FROM computers p
LEFT JOIN sessions s ON s.computer_id = p.id
                    AND s.started_at >= CURRENT_DATE - 30
GROUP BY p.id, p.number, p.zone
ORDER BY COUNT(s.id) DESC, p.number;

-- 8. Клиенты с тремя и более завершёнными посещениями
SELECT c.full_name AS "Клиент", COUNT(s.id) AS "Посещений"
FROM clients c
JOIN sessions s ON s.client_id = c.id
WHERE s.ended_at IS NOT NULL
GROUP BY c.id, c.full_name
HAVING COUNT(s.id) >= 3
ORDER BY COUNT(s.id) DESC, c.full_name;

-- 9. Средняя продолжительность сеанса по тарифам
SELECT t.name AS "Тариф", COUNT(s.id) AS "Сеансов",
       ROUND(AVG(EXTRACT(EPOCH FROM (s.ended_at - s.started_at))::NUMERIC / 60), 2)
           AS "Среднее, мин."
FROM tariffs t
LEFT JOIN sessions s ON s.tariff_id = t.id AND s.ended_at IS NOT NULL
GROUP BY t.id, t.name
ORDER BY t.name;

-- 10. Завершённые сеансы с задолженностью
WITH bills AS (
    SELECT s.id, c.full_name, p.number,
           ROUND(EXTRACT(EPOCH FROM (s.ended_at - s.started_at))::NUMERIC / 3600
                 * s.hourly_rate_at_start, 2) AS cost,
           COALESCE(SUM(pay.amount), 0) AS paid
    FROM sessions s
    JOIN clients c ON c.id = s.client_id
    JOIN computers p ON p.id = s.computer_id
    LEFT JOIN payments pay ON pay.session_id = s.id
    WHERE s.ended_at IS NOT NULL
    GROUP BY s.id, c.full_name, p.number
)
SELECT id AS "Сеанс", full_name AS "Клиент", number AS "Номер ПК",
       cost AS "Стоимость, руб.", paid AS "Оплачено, руб.",
       cost - paid AS "Долг, руб."
FROM bills
WHERE paid < cost
ORDER BY cost - paid DESC, id;
