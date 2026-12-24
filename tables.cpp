#include "window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaType>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QVector>
#include <functional>

namespace {
const QStringList tableNames = {"clients", "computers", "tariffs", "sessions", "payments"};

const QStringList tableQueries = {
    "SELECT id AS \"ID\", full_name AS \"Клиент\", phone AS \"Телефон\", "
    "registered_at AS \"Регистрация\" FROM clients ORDER BY id",

    "SELECT p.id AS \"ID\", p.number AS \"Номер ПК\", p.zone AS \"Зона\", "
    "p.specs AS \"Комплектация\", CASE WHEN NOT p.enabled THEN 'Отключён' "
    "WHEN EXISTS(SELECT 1 FROM sessions s WHERE s.computer_id=p.id AND s.ended_at IS NULL) "
    "THEN 'Занят' ELSE 'Свободен' END AS \"Состояние\" "
    "FROM computers p ORDER BY p.number",

    "SELECT id AS \"ID\", name AS \"Тариф\", price_per_hour AS \"Руб./час\", "
    "CASE WHEN active THEN 'Да' ELSE 'Нет' END AS \"Активен\" FROM tariffs ORDER BY id",

    "SELECT s.id AS \"ID\", c.full_name AS \"Клиент\", p.number AS \"Номер ПК\", "
    "t.name AS \"Тариф\", s.started_at AS \"Начало\", s.ended_at AS \"Конец\", "
    "s.hourly_rate_at_start AS \"Руб./час\" FROM sessions s "
    "JOIN clients c ON c.id=s.client_id JOIN computers p ON p.id=s.computer_id "
    "JOIN tariffs t ON t.id=s.tariff_id ORDER BY s.id",

    "SELECT pay.id AS \"ID\", pay.session_id AS \"Сеанс\", c.full_name AS \"Клиент\", "
    "pay.paid_at AS \"Дата оплаты\", pay.amount AS \"Сумма, руб.\", "
    "pay.method AS \"Способ оплаты\" FROM payments pay "
    "JOIN sessions s ON s.id=pay.session_id JOIN clients c ON c.id=s.client_id ORDER BY pay.id"
};

struct Field {
    QString name;
    std::function<QVariant()> value;
};
}

QWidget *Window::createTablePage(const QString &title, int index) {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    QHBoxLayout *buttons = new QHBoxLayout;

    QPushButton *add = new QPushButton(index == 3 ? "Начать сеанс" : "Добавить", page);
    QPushButton *edit = new QPushButton("Изменить", page);
    QPushButton *remove = new QPushButton("Удалить", page);
    QPushButton *refresh = new QPushButton("Обновить", page);
    buttons->addWidget(add);
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    if (index == 3) {
        QPushButton *finish = new QPushButton("Завершить сеанс", page);
        buttons->addWidget(finish);
        connect(finish, &QPushButton::clicked, this, [this] { finishSession(); });
    }
    buttons->addWidget(refresh);
    buttons->addStretch();

    QTableWidget *table = new QTableWidget(page);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);

    QLabel *hint = new QLabel("Выберите строку для изменения или удаления. "
                              "Двойной щелчок открывает форму редактирования.", page);
    hint->setWordWrap(true);
    layout->addWidget(new QLabel(title, page));
    layout->addLayout(buttons);
    layout->addWidget(table, 1);
    layout->addWidget(hint);
    m_tables.append(table);

    connect(add, &QPushButton::clicked, this, [this, index] { editRecord(index, true); });
    connect(edit, &QPushButton::clicked, this, [this, index] { editRecord(index, false); });
    connect(remove, &QPushButton::clicked, this, [this, index] { deleteRecord(index); });
    connect(refresh, &QPushButton::clicked, this, [this] {
        if (refreshTables()) setStatus("Данные обновлены из PostgreSQL.");
    });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this, index](int, int) {
        editRecord(index, false);
    });
    return page;
}

void Window::showRows(QTableWidget *table, QSqlQuery &query) {
    QSqlRecord record = query.record();
    table->clear();
    table->setRowCount(0);
    table->setColumnCount(record.count());

    QStringList headers;
    for (int i = 0; i < record.count(); ++i)
        headers.append(record.fieldName(i));
    table->setHorizontalHeaderLabels(headers);

    int row = 0;
    while (query.next()) {
        table->insertRow(row);
        for (int i = 0; i < record.count(); ++i) {
            QVariant value = query.value(i);
            QString text;
            if (value.isNull()) text = "—";
            else if (value.userType() == QMetaType::QDateTime)
                text = value.toDateTime().toString("dd.MM.yyyy HH:mm:ss");
            else if (value.userType() == QMetaType::QDate)
                text = value.toDate().toString("dd.MM.yyyy");
            else text = value.toString();
            table->setItem(row, i, new QTableWidgetItem(text));
        }
        ++row;
    }

    table->resizeColumnsToContents();
}

bool Window::loadTable(int index) {
    QSqlQuery query(m_db.connection());
    if (!query.exec(tableQueries[index])) {
        setStatus("Ошибка чтения таблицы: " + query.lastError().text());
        QMessageBox::critical(this, "Ошибка чтения", query.lastError().text());
        return false;
    }
    showRows(m_tables[index], query);
    return true;
}

bool Window::refreshTables() {
    for (int i = 0; i < m_tables.size(); ++i)
        if (!loadTable(i)) return false;
    return true;
}

int Window::selectedId(int index) const {
    QTableWidget *table = m_tables[index];
    int row = table->currentRow();
    if (row < 0 || !table->item(row, 0)) return -1;
    return table->item(row, 0)->text().toInt();
}

void Window::editRecord(int index, bool adding) {
    if (!m_db.connection().isOpen()) return;

    int id = adding ? -1 : selectedId(index);
    if (!adding && id < 0) {
        QMessageBox::information(this, "Редактирование", "Выберите строку таблицы.");
        return;
    }

    QVariantMap old;
    if (!adding) {
        QSqlQuery query(m_db.connection());
        query.prepare("SELECT * FROM " + tableNames[index] + " WHERE id = ?");
        query.addBindValue(id);
        if (!query.exec() || !query.next()) {
            QMessageBox::warning(this, "Редактирование", "Запись не найдена или произошла ошибка чтения.");
            return;
        }
        QSqlRecord record = query.record();
        for (int i = 0; i < record.count(); ++i)
            old.insert(record.fieldName(i), query.value(i));
    }

    QDialog dialog(this);
    dialog.setWindowTitle(adding ? "Новая запись" : "Изменение записи");
    dialog.setMinimumWidth(440);
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QFormLayout *form = new QFormLayout;
    layout->addLayout(form);

    QVector<Field> fields;
    QList<QComboBox*> requiredChoices;
    bool referenceError = false;

    auto addText = [&](const QString &key, const QString &label, int length) {
        QLineEdit *input = new QLineEdit(old.value(key).toString(), &dialog);
        input->setMaxLength(length);
        form->addRow(label, input);
        fields.append(Field{key, [input] { return QVariant(input->text().trimmed()); }});
    };
    auto addNumber = [&](const QString &key, const QString &label) {
        QSpinBox *input = new QSpinBox(&dialog);
        input->setRange(1, 1000000);
        input->setValue(old.value(key, 1).toInt());
        form->addRow(label, input);
        fields.append(Field{key, [input] { return QVariant(input->value()); }});
    };
    auto addMoney = [&](const QString &key, const QString &label, double initial) {
        QDoubleSpinBox *input = new QDoubleSpinBox(&dialog);
        input->setDecimals(2);
        input->setRange(0.01, 99999999.99);
        input->setValue(old.value(key, initial).toDouble());
        form->addRow(label, input);
        // Bind a locale-independent decimal string for PostgreSQL NUMERIC.
        fields.append(Field{key, [input] {
            return QVariant(QString::number(input->value(), 'f', 2));
        }});
    };
    auto addBool = [&](const QString &key, const QString &label) {
        QCheckBox *input = new QCheckBox(&dialog);
        input->setChecked(old.value(key, true).toBool());
        form->addRow(label, input);
        fields.append(Field{key, [input] { return QVariant(input->isChecked()); }});
    };
    auto addDate = [&](const QString &key, const QString &label) {
        QDateEdit *input = new QDateEdit(old.value(key, QDate::currentDate()).toDate(), &dialog);
        input->setCalendarPopup(true);
        input->setDisplayFormat("dd.MM.yyyy");
        form->addRow(label, input);
        fields.append(Field{key, [input] { return QVariant(input->date()); }});
    };
    auto makeDateTime = [&](const QString &key, const QString &label) {
        QDateTime dt = old.value(key).toDateTime();
        if (!dt.isValid()) dt = QDateTime::currentDateTime();
        QDateTimeEdit *input = new QDateTimeEdit(dt, &dialog);
        input->setCalendarPopup(true);
        input->setDisplayFormat("dd.MM.yyyy HH:mm:ss");
        form->addRow(label, input);
        return input;
    };
    auto addDateTime = [&](const QString &key, const QString &label) {
        QDateTimeEdit *input = makeDateTime(key, label);
        fields.append(Field{key, [input] {
            return QVariant(input->dateTime().toString("yyyy-MM-dd HH:mm:ss"));
        }});
    };
    auto addChoice = [&](const QString &key, const QString &label, const QString &sql,
                         bool locked = false) {
        QComboBox *input = new QComboBox(&dialog);
        QSqlQuery query(m_db.connection());
        if (!query.exec(sql)) {
            QMessageBox::warning(&dialog, "Ошибка чтения", query.lastError().text());
            referenceError = true;
        } else {
            while (query.next()) input->addItem(query.value(1).toString(), query.value(0));
        }

        if (old.contains(key)) input->setCurrentIndex(input->findData(old.value(key)));
        else input->setCurrentIndex(-1);
        input->setEnabled(!locked);
        form->addRow(label, input);
        requiredChoices.append(input);
        if (!locked)
            fields.append(Field{key, [input] { return input->currentData(); }});
    };

    if (index == 0) {
        addText("full_name", "Имя клиента", 150);
        addText("phone", "Телефон", 30);
        addDate("registered_at", "Дата регистрации");
    } else if (index == 1) {
        addNumber("number", "Номер компьютера");
        addText("zone", "Зона", 60);
        addText("specs", "Комплектация", 200);
        addBool("enabled", "Доступен для сеансов");
    } else if (index == 2) {
        addText("name", "Название тарифа", 80);
        addMoney("price_per_hour", "Цена, руб./час", 100.0);
        addBool("active", "Активный тариф");
    } else if (index == 3) {
        addChoice("client_id", "Клиент", "SELECT id, full_name FROM clients ORDER BY full_name", !adding);
        addChoice("computer_id", "Компьютер", adding
            ? "SELECT p.id, 'ПК ' || p.number || ' — ' || p.zone FROM computers p "
              "WHERE p.enabled AND NOT EXISTS (SELECT 1 FROM sessions s "
              "WHERE s.computer_id=p.id AND s.ended_at IS NULL) ORDER BY p.number"
            : "SELECT id, 'ПК ' || number || ' — ' || zone FROM computers ORDER BY number", !adding);
        addChoice("tariff_id", "Тариф", adding
            ? "SELECT id, name || ' (' || price_per_hour || ' руб./час)' FROM tariffs WHERE active ORDER BY name"
            : "SELECT id, name FROM tariffs ORDER BY name", !adding);
        // При создании время начала выставляется PostgreSQL (DEFAULT LOCALTIMESTAMP).
        if (!adding) {
            form->addRow("Сохранённая цена", new QLabel(old.value("hourly_rate_at_start").toString() + " руб./час", &dialog));
            addDateTime("started_at", "Начало");
            QCheckBox *closed = new QCheckBox("Сеанс завершён", &dialog);
            closed->setChecked(!old.value("ended_at").isNull());
            form->addRow(closed);
            QDateTimeEdit *end = makeDateTime("ended_at", "Дата завершения");
            end->setEnabled(closed->isChecked());
            connect(closed, &QCheckBox::toggled, end, &QDateTimeEdit::setEnabled);
            fields.append(Field{"ended_at", [closed, end] {
                if (!closed->isChecked()) return QVariant(QVariant::String);
                return QVariant(end->dateTime().toString("yyyy-MM-dd HH:mm:ss"));
            }});
        }
    } else if (index == 4) {
        addChoice("session_id", "Сеанс",
                  "SELECT s.id, '№' || s.id || ' — ' || c.full_name || ' / ПК ' || p.number "
                  "FROM sessions s JOIN clients c ON c.id=s.client_id "
                  "JOIN computers p ON p.id=s.computer_id ORDER BY s.id");
        addDateTime("paid_at", "Дата оплаты");
        addMoney("amount", "Сумма, руб.", 100.0);
        QComboBox *method = new QComboBox(&dialog);
        method->addItems({"Наличные", "Карта"});
        method->setCurrentText(old.value("method", "Карта").toString());
        form->addRow("Способ оплаты", method);
        fields.append(Field{"method", [method] { return QVariant(method->currentText()); }});
    }

    if (referenceError) return;

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        for (QComboBox *choice : requiredChoices) {
            if (choice->currentIndex() < 0) {
                QMessageBox::warning(&dialog, "Заполнение формы", "Выберите значение из списка.");
                return;
            }
        }
        QVariantMap values;
        for (const Field &field : fields) values.insert(field.name, field.value());
        if (index == 0) {
            const QRegularExpression namePattern(QStringLiteral("^[A-Za-zА-Яа-яЁё]+([ -][A-Za-zА-Яа-яЁё]+)*$"));
            const QRegularExpression phonePattern(QStringLiteral("^([0-9]{3}-[0-9]{3}|[+]?[0-9]{10,15})$"));
            if (!namePattern.match(values.value("full_name").toString()).hasMatch()) {
                QMessageBox::warning(&dialog, "Ошибка ввода",
                    "Имя должно содержать только буквы, разделённые пробелом или дефисом.");
                return;
            }
            if (!phonePattern.match(values.value("phone").toString()).hasMatch()) {
                QMessageBox::warning(&dialog, "Ошибка ввода",
                    "Введите 10–15 цифр (можно с +) или учебный номер 000-101.");
                return;
            }
        }
        if (saveRecord(index, id, values)) dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted && refreshTables())
        setStatus("Запись сохранена в PostgreSQL.");
}

bool Window::saveRecord(int index, int id, const QVariantMap &values) {
    QStringList columns, placeholders, assignments;
    QVariantList args;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        columns.append(it.key());
        placeholders.append("?");
        assignments.append(it.key() + " = ?");
        args.append(it.value());
    }

    QString sql;
    if (id < 0) {
        sql = "INSERT INTO " + tableNames[index] + " (" + columns.join(", ") + ") VALUES ("
              + placeholders.join(", ") + ")";
    } else {
        sql = "UPDATE " + tableNames[index] + " SET " + assignments.join(", ") + " WHERE id = ?";
        args.append(id);
    }
    return writeQuery(sql, args);
}

bool Window::writeQuery(const QString &sql, const QVariantList &values) {
    QSqlDatabase connection = m_db.connection();
    if (!connection.transaction()) {
        QMessageBox::critical(this, "Ошибка транзакции", connection.lastError().text());
        return false;
    }

    QSqlQuery query(connection);
    bool ok = query.prepare(sql);
    if (ok) {
        for (const QVariant &value : values) query.addBindValue(value);
        ok = query.exec();
    }
    if (!ok || query.numRowsAffected() == 0) {
        const QString error = ok ? "Запись не найдена или её состояние уже изменилось." : query.lastError().text();
        query.finish();
        connection.rollback();
        QMessageBox::warning(this, "Ошибка сохранения", error);
        setStatus("Изменение не сохранено: " + error);
        return false;
    }

    query.finish();
    if (!connection.commit()) {
        QString error = connection.lastError().text();
        connection.rollback();
        QMessageBox::critical(this, "Ошибка транзакции", error);
        return false;
    }
    return true;
}

void Window::deleteRecord(int index) {
    int id = selectedId(index);
    if (id < 0) {
        QMessageBox::information(this, "Удаление записи", "Выберите строку таблицы.");
        return;
    }
    if (QMessageBox::question(this, "Удаление записи", "Удалить выбранную запись?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    if (writeQuery("DELETE FROM " + tableNames[index] + " WHERE id = ?", {id}) && refreshTables())
        setStatus("Запись удалена из PostgreSQL.");
}

void Window::finishSession() {
    int id = selectedId(3);
    if (id < 0) {
        QMessageBox::information(this, "Завершение сеанса", "Выберите открытый сеанс.");
        return;
    }
    if (QMessageBox::question(this, "Завершение сеанса", "Завершить выбранный сеанс сейчас?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    if (writeQuery("UPDATE sessions SET ended_at = LOCALTIMESTAMP WHERE id = ? AND ended_at IS NULL", {id})
        && refreshTables()) setStatus("Сеанс завершён. Компьютер свободен, если не отключён.");
}
