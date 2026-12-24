#include "window.h"

#include <QComboBox>
#include <QFile>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWidget>

QWidget *Window::createQueryPage() {
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    QHBoxLayout *controls = new QHBoxLayout;

    m_queryBox = new QComboBox(page);
    m_runQueryButton = new QPushButton("Выполнить запрос", page);
    m_runQueryButton->setEnabled(false);
    controls->addWidget(m_queryBox, 1);
    controls->addWidget(m_runQueryButton);

    m_queryTable = new QTableWidget(page);
    m_queryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_queryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_queryTable->setAlternatingRowColors(true);
    m_queryTable->verticalHeader()->hide();
    m_queryTable->horizontalHeader()->setStretchLastSection(true);

    layout->addWidget(new QLabel("Десять подготовленных SQL-запросов к базе computer_club:", page));
    layout->addLayout(controls);
    layout->addWidget(m_queryTable, 1);

    connect(m_runQueryButton, &QPushButton::clicked, this, [this] { executeQuery(); });
    return page;
}

void Window::loadQueries() {
    QFile file(":/sql/queries.sql");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setStatus("Не удалось открыть встроенный файл запросов.");
        return;
    }

    // Заголовки вида "-- 1. Название" разделяют SQL-запросы.
    QString text = QString::fromUtf8(file.readAll());
    QStringList lines = text.split('\n');
    QRegularExpression header("^--\\s+(\\d+\\.\\s+.+)$");
    QString current;
    for (const QString &line : lines) {
        auto match = header.match(line.trimmed());
        if (match.hasMatch()) {
            if (!current.trimmed().isEmpty()) m_queries.append(current.trimmed());
            current.clear();
            m_queryBox->addItem(match.captured(1));
        } else {
            current += line + '\n';
        }
    }
    if (!current.trimmed().isEmpty()) m_queries.append(current.trimmed());

    if (m_queries.size() != 10 || m_queryBox->count() != 10) {
        m_queries.clear();
        m_queryBox->clear();
        setStatus("Ошибка чтения списка SQL-запросов.");
        return;
    }
    m_runQueryButton->setEnabled(true);
}

void Window::executeQuery() {
    if (!m_db.connection().isOpen()) return;
    int index = m_queryBox->currentIndex();
    if (index < 0 || index >= m_queries.size()) return;

    QSqlQuery query(m_db.connection());
    if (!query.exec(m_queries[index])) {
        m_queryTable->clear();
        m_queryTable->setRowCount(0);
        m_queryTable->setColumnCount(0);
        setStatus("Ошибка SQL-запроса: " + query.lastError().text());
        QMessageBox::warning(this, "Ошибка SQL-запроса", query.lastError().text());
        return;
    }

    showRows(m_queryTable, query);
    setStatus("SQL-запрос выполнен. Получено строк: " + QString::number(m_queryTable->rowCount()));
}
