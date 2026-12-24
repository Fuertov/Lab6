#pragma once

#include <QMainWindow>
#include <QList>
#include <QStringList>
#include <QVariantMap>
#include "db.h"

class QComboBox;
class QLabel;
class QPushButton;
class QTabWidget;
class QTableWidget;
class QSqlQuery;

class Window : public QMainWindow {
public:
    Window();

private:
    Db m_db;
    QTabWidget *m_tabs = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_connectButton = nullptr;
    QList<QTableWidget*> m_tables;
    QComboBox *m_queryBox = nullptr;
    QPushButton *m_runQueryButton = nullptr;
    QTableWidget *m_queryTable = nullptr;
    QStringList m_queries;

    QWidget *createTablePage(const QString &title, int index);
    QWidget *createQueryPage();
    void connectDatabase();
    bool refreshTables();
    bool loadTable(int index);
    void showRows(QTableWidget *table, QSqlQuery &query);
    void editRecord(int index, bool adding);
    void deleteRecord(int index);
    void finishSession();
    int selectedId(int index) const;
    bool saveRecord(int index, int id, const QVariantMap &values);
    bool writeQuery(const QString &sql, const QVariantList &values);
    void loadQueries();
    void executeQuery();
    void setStatus(const QString &text);
};
