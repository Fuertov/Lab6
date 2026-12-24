#include "window.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

Window::Window() {
    setWindowTitle("Компьютерный клуб — PostgreSQL");
    resize(1100, 650);

    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    QHBoxLayout *topLayout = new QHBoxLayout;

    m_connectButton = new QPushButton("Подключиться к PostgreSQL", central);
    m_status = new QLabel("Нет подключения к базе computer_club.", central);
    m_status->setWordWrap(true);
    topLayout->addWidget(m_connectButton);
    topLayout->addWidget(m_status, 1);

    m_tabs = new QTabWidget(central);
    const QStringList titles = {"Клиенты", "Компьютеры", "Тарифы", "Сеансы", "Платежи"};
    for (int i = 0; i < titles.size(); ++i)
        m_tabs->addTab(createTablePage(titles[i], i), titles[i]);
    m_tabs->addTab(createQueryPage(), "SQL-запросы");
    m_tabs->setEnabled(false);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_tabs, 1);
    setCentralWidget(central);

    loadQueries();
    connect(m_connectButton, &QPushButton::clicked, this, [this] {
        connectDatabase();
    });
}

void Window::connectDatabase() {
    bool ok = false;
    QString password = QInputDialog::getText(
        this, "Подключение к PostgreSQL", "Пароль пользователя club_user:",
        QLineEdit::Password, QString(), &ok);
    if (!ok) return;

    if (!m_db.open(password)) {
        QMessageBox::critical(this, "Ошибка подключения", m_db.error());
        setStatus("Не удалось подключиться: " + m_db.error());
        return;
    }
    if (!refreshTables()) {
        m_db.connection().close();
        return;
    }

    m_tabs->setEnabled(true);
    m_connectButton->setEnabled(false);
    setStatus("Подключено к PostgreSQL. Пять таблиц, десять SQL-запросов.");
}

void Window::setStatus(const QString &text) {
    m_status->setText(text);
}
