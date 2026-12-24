#include "db.h"
#include <QSqlError>

Db::Db() {
    m_db = QSqlDatabase::addDatabase("QPSQL");
    m_db.setHostName("127.0.0.1");
    m_db.setPort(5432);
    m_db.setDatabaseName("computer_club");
    m_db.setUserName("club_user");
}

bool Db::open(const QString &password) {
    // open(user, password) does not store the password in Qt's connection settings.
    return m_db.open(m_db.userName(), password);
}

QString Db::error() const {
    return m_db.lastError().text();
}
