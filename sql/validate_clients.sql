-- Обновление существующей БД без удаления таблиц и записей.
BEGIN;
ALTER TABLE clients
    DROP CONSTRAINT IF EXISTS clients_name_format,
    DROP CONSTRAINT IF EXISTS clients_phone_format;
ALTER TABLE clients
    ADD CONSTRAINT clients_name_format CHECK (full_name COLLATE "C" ~ '^[A-Za-zА-Яа-яЁё]+([ -][A-Za-zА-Яа-яЁё]+)*$'),
    ADD CONSTRAINT clients_phone_format CHECK (phone COLLATE "C" ~ '^([0-9]{3}-[0-9]{3}|[+]?[0-9]{10,15})$');
COMMIT;
