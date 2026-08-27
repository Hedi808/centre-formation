#include "databaseconnection.h"

#include <QSqlError>
#include <QStringList>
#include <QtGlobal>

namespace {
constexpr auto kDriver = "QOCI";
}

QString DatabaseConnection::connectionName()
{
    return QStringLiteral("centreformation_oracle");
}

QString DatabaseConnection::passwordEnvironmentVariable()
{
    return QStringLiteral("TRAINING_CENTER_DB_PASSWORD");
}

bool DatabaseConnection::open(QString *errorMessage)
{
    if (errorMessage) {
        errorMessage->clear();
    }

    const QString password = qEnvironmentVariable("TRAINING_CENTER_DB_PASSWORD");
    if (password.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "La variable d'environnement TRAINING_CENTER_DB_PASSWORD "
                "n'est pas définie.");
        }
        return false;
    }

    if (!QSqlDatabase::isDriverAvailable(QString::fromLatin1(kDriver))) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                                "Le pilote Oracle QOCI est indisponible. "
                                "Pilotes Qt détectés : %1")
                                .arg(QSqlDatabase::drivers().join(", "));
        }
        return false;
    }

    QSqlDatabase db;
    if (QSqlDatabase::contains(connectionName())) {
        db = QSqlDatabase::database(connectionName(), false);
    } else {
        db = QSqlDatabase::addDatabase(QString::fromLatin1(kDriver), connectionName());
    }

    if (!db.isValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Impossible d'initialiser le pilote Oracle QOCI.");
        }
        return false;
    }

    if (db.isOpen()) {
        return true;
    }

    db.setDatabaseName(QStringLiteral("localhost:1521/FREEPDB1"));
    db.setUserName(QStringLiteral("training_center"));
    db.setPassword(password);

    if (!db.open()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                                "Connexion à Oracle impossible "
                                "(localhost:1521/FREEPDB1).\nDétail : %1")
                                .arg(db.lastError().text());
        }
        return false;
    }

    return true;
}

QSqlDatabase DatabaseConnection::database()
{
    if (!QSqlDatabase::contains(connectionName())) {
        return {};
    }

    return QSqlDatabase::database(connectionName(), false);
}

bool DatabaseConnection::isOpen()
{
    const QSqlDatabase db = database();
    return db.isValid() && db.isOpen();
}

void DatabaseConnection::close()
{
    if (!QSqlDatabase::contains(connectionName())) {
        return;
    }

    QSqlDatabase db = QSqlDatabase::database(connectionName(), false);
    if (db.isOpen()) {
        db.close();
    }
}
