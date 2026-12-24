-- Запуск на исходных данных после create.sql и seed.sql.
-- Изменения откатываются; значения последовательностей SERIAL могут
-- увеличиться, но существующие записи сохраняются.
BEGIN;

DO $$
DECLARE
    test_id INT;
    snapshot NUMERIC;
BEGIN
    IF (SELECT count(*) FROM clients) <> 8 OR
       (SELECT count(*) FROM computers) <> 10 OR
       (SELECT count(*) FROM tariffs) <> 3 OR
       (SELECT count(*) FROM sessions) <> 10 OR
       (SELECT count(*) FROM payments) <> 9 THEN
        RAISE EXCEPTION 'Неверное количество исходных записей';
    END IF;
    RAISE NOTICE 'Таблицы: 8 клиентов, 10 компьютеров, 3 тарифа, 10 сеансов, 9 платежей — OK';

    IF (SELECT count(*) FROM sessions WHERE ended_at IS NULL) <> 2 OR
       (SELECT count(*) FROM computers p WHERE p.enabled AND NOT EXISTS
        (SELECT 1 FROM sessions s WHERE s.computer_id=p.id AND s.ended_at IS NULL)) <> 7 OR
       (SELECT sum(amount) FROM payments) <> 2210 THEN
        RAISE EXCEPTION 'Неверные контрольные показатели клуба';
    END IF;
    RAISE NOTICE '2 активных сеанса, 7 свободных ПК, выручка 2210 руб. — OK';

    INSERT INTO clients(full_name, phone) VALUES ('Тестовый клиент', '999-001')
    RETURNING id INTO test_id;
    UPDATE clients SET full_name='Изменённый клиент' WHERE id=test_id;
    IF NOT EXISTS (SELECT 1 FROM clients WHERE id=test_id AND full_name='Изменённый клиент') THEN
        RAISE EXCEPTION 'Ошибка обновления записи';
    END IF;
    DELETE FROM clients WHERE id=test_id;
    IF EXISTS (SELECT 1 FROM clients WHERE id=test_id) THEN
        RAISE EXCEPTION 'Ошибка удаления записи';
    END IF;
    RAISE NOTICE 'Добавление, изменение, удаление — OK';

    BEGIN
        INSERT INTO clients(full_name, phone) VALUES ('76594', '999-002');
        RAISE EXCEPTION 'Имя из цифр должно быть запрещено';
    EXCEPTION WHEN check_violation THEN
        RAISE NOTICE 'Некорректное имя запрещено — OK';
    END;

    BEGIN
        INSERT INTO clients(full_name, phone) VALUES ('Тестовый клиент', 'abc');
        RAISE EXCEPTION 'Некорректный телефон должен быть запрещён';
    EXCEPTION WHEN check_violation THEN
        RAISE NOTICE 'Некорректный телефон запрещён — OK';
    END;

    BEGIN
        UPDATE clients SET full_name='76594' WHERE id=1;
        RAISE EXCEPTION 'Некорректное изменение имени должно быть запрещено';
    EXCEPTION WHEN check_violation THEN
        RAISE NOTICE 'Некорректное изменение имени запрещено — OK';
    END;

    BEGIN
        INSERT INTO sessions(client_id, computer_id, tariff_id) VALUES (1, 7, 1);
        RAISE EXCEPTION 'Повторный открытый сеанс должен быть запрещён';
    EXCEPTION WHEN unique_violation THEN
        RAISE NOTICE 'Два активных сеанса на одном ПК запрещены — OK';
    END;

    BEGIN
        INSERT INTO sessions(client_id, computer_id, tariff_id) VALUES (1, 10, 1);
        RAISE EXCEPTION 'Отключённый компьютер должен быть недоступен';
    EXCEPTION WHEN raise_exception THEN
        IF SQLERRM <> 'Компьютер не доступен для сеанса' THEN RAISE; END IF;
        RAISE NOTICE 'Отключённый ПК недоступен — OK';
    END;

    BEGIN
        INSERT INTO payments(session_id, amount, method) VALUES (1, -1, 'Карта');
        RAISE EXCEPTION 'Отрицательный платёж должен быть запрещён';
    EXCEPTION WHEN check_violation THEN
        RAISE NOTICE 'Ограничение суммы платежа — OK';
    END;

    BEGIN
        UPDATE sessions SET ended_at=started_at - INTERVAL '1 hour' WHERE id=1;
        RAISE EXCEPTION 'Дата завершения не должна предшествовать началу';
    EXCEPTION WHEN check_violation THEN
        RAISE NOTICE 'Ограничение дат сеанса — OK';
    END;

    BEGIN
        DELETE FROM clients WHERE id=1;
        RAISE EXCEPTION 'Удаление клиента с сеансами должно быть запрещено';
    EXCEPTION WHEN foreign_key_violation THEN
        RAISE NOTICE 'Ссылочная целостность — OK';
    END;

    UPDATE tariffs SET price_per_hour=123 WHERE id=1;
    SELECT hourly_rate_at_start INTO snapshot FROM sessions WHERE id=1;
    IF snapshot IS DISTINCT FROM 100::NUMERIC THEN
        RAISE EXCEPTION 'Историческая цена сеанса изменилась';
    END IF;
    INSERT INTO sessions(client_id, computer_id, tariff_id)
    VALUES (8, 9, 1) RETURNING hourly_rate_at_start INTO snapshot;
    IF snapshot IS DISTINCT FROM 123::NUMERIC THEN
        RAISE EXCEPTION 'Новая цена не сохранилась';
    END IF;
    RAISE NOTICE 'Фиксация цены при начале сеанса — OK';
    RAISE NOTICE 'Все SQL-проверки успешно пройдены';
END;
$$;

ROLLBACK;
