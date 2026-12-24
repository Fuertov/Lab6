#pragma once

#include <QSqlDatabase>
#include <QString>

class Db {
public:
    Db();
    bool open(const QString &password);
    QString error() const;
    QSqlDatabase connection() const { return m_db; }

private:
    QSqlDatabase m_db;
};
