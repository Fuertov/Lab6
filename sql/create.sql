BEGIN;

CREATE TABLE clients (
    id SERIAL PRIMARY KEY,
    full_name VARCHAR(150) NOT NULL CHECK (btrim(full_name) <> ''),
    phone VARCHAR(30) NOT NULL UNIQUE CHECK (btrim(phone) <> ''),
    registered_at DATE NOT NULL DEFAULT CURRENT_DATE,
    CONSTRAINT clients_name_format CHECK (full_name COLLATE "C" ~ '^[A-Za-zА-Яа-яЁё]+([ -][A-Za-zА-Яа-яЁё]+)*$'),
    CONSTRAINT clients_phone_format CHECK (phone COLLATE "C" ~ '^([0-9]{3}-[0-9]{3}|[+]?[0-9]{10,15})$')
);

CREATE TABLE computers (
    id SERIAL PRIMARY KEY,
    number INT NOT NULL UNIQUE CHECK (number > 0),
    zone VARCHAR(60) NOT NULL CHECK (btrim(zone) <> ''),
    specs VARCHAR(200) NOT NULL CHECK (btrim(specs) <> ''),
    enabled BOOLEAN NOT NULL DEFAULT TRUE
);

CREATE TABLE tariffs (
    id SERIAL PRIMARY KEY,
    name VARCHAR(80) NOT NULL UNIQUE CHECK (btrim(name) <> ''),
    price_per_hour NUMERIC(10,2) NOT NULL CHECK (price_per_hour > 0),
    active BOOLEAN NOT NULL DEFAULT TRUE
);

CREATE TABLE sessions (
    id SERIAL PRIMARY KEY,
    client_id INT NOT NULL REFERENCES clients(id),
    computer_id INT NOT NULL REFERENCES computers(id),
    tariff_id INT NOT NULL REFERENCES tariffs(id),
    started_at TIMESTAMP NOT NULL DEFAULT LOCALTIMESTAMP,
    ended_at TIMESTAMP,
    hourly_rate_at_start NUMERIC(10,2) NOT NULL CHECK (hourly_rate_at_start > 0),
    CHECK (ended_at IS NULL OR ended_at >= started_at)
);

CREATE TABLE payments (
    id SERIAL PRIMARY KEY,
    session_id INT NOT NULL REFERENCES sessions(id),
    paid_at TIMESTAMP NOT NULL DEFAULT LOCALTIMESTAMP,
    amount NUMERIC(10,2) NOT NULL CHECK (amount > 0),
    method VARCHAR(20) NOT NULL CHECK (method IN ('Наличные', 'Карта'))
);

-- Один компьютер не может участвовать в двух открытых сеансах.
CREATE UNIQUE INDEX one_open_session_per_computer
ON sessions (computer_id) WHERE ended_at IS NULL;

-- Цена запоминается при создании сеанса и не зависит от дальнейших
-- изменений тарифа. При открытии сеанса проверяется состояние ПК и тарифа.
CREATE FUNCTION check_session() RETURNS TRIGGER AS $$
BEGIN
    IF TG_OP = 'INSERT' THEN
        SELECT price_per_hour INTO NEW.hourly_rate_at_start
        FROM tariffs WHERE id = NEW.tariff_id;
    ELSIF NEW.tariff_id <> OLD.tariff_id
          OR NEW.hourly_rate_at_start <> OLD.hourly_rate_at_start THEN
        RAISE EXCEPTION 'Тариф и сохранённая цена сеанса неизменяемы';
    END IF;

    IF NEW.ended_at IS NULL THEN
        IF NOT EXISTS (SELECT 1 FROM computers WHERE id = NEW.computer_id AND enabled) THEN
            RAISE EXCEPTION 'Компьютер не доступен для сеанса';
        END IF;
        IF TG_OP = 'INSERT' THEN
            IF NOT EXISTS (SELECT 1 FROM tariffs WHERE id = NEW.tariff_id AND active) THEN
                RAISE EXCEPTION 'Тариф отключён';
            END IF;
        ELSIF OLD.ended_at IS NOT NULL THEN
            IF NOT EXISTS (SELECT 1 FROM tariffs WHERE id = NEW.tariff_id AND active) THEN
                RAISE EXCEPTION 'Тариф отключён';
            END IF;
        END IF;
    END IF;
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER session_check
BEFORE INSERT OR UPDATE ON sessions
FOR EACH ROW EXECUTE FUNCTION check_session();

COMMIT;
