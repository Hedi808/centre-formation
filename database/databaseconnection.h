#ifndef DATABASECONNECTION_H
#define DATABASECONNECTION_H

#include <QSqlDatabase>
#include <QString>

class DatabaseConnection final
{
public:
    DatabaseConnection() = delete;

    static bool open(QString *errorMessage = nullptr);
    static QSqlDatabase database();
    static bool isOpen();
    static void close();

    static QString passwordEnvironmentVariable();

private:
    static QString connectionName();
};

#endif // DATABASECONNECTION_H

