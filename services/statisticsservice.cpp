#include "statisticsservice.h"

#include "database/databaseconnection.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

namespace {
void setErrorMessage(QString *destination, const QString &message)
{
    if (destination) {
        *destination = message;
    }
}

QString statisticsDatabaseError(const QSqlError &error)
{
    qWarning().noquote()
        << "Erreur Oracle - statistiques"
        << "\nnativeErrorCode:" << error.nativeErrorCode()
        << "\ndatabaseText:" << error.databaseText()
        << "\ndriverText:" << error.driverText();

    const QString detail = error.databaseText().trimmed().isEmpty()
                               ? error.driverText().trimmed()
                               : error.databaseText().trimmed();
    return detail.isEmpty()
               ? QStringLiteral("Impossible de charger les statistiques Oracle.")
               : QStringLiteral("Impossible de charger les statistiques Oracle.\nDétail : %1")
                     .arg(detail);
}

bool prepareAndExecute(QSqlQuery &query,
                       const QString &sql,
                       QString *errorMessage)
{
    if (!query.prepare(sql) || !query.exec()) {
        setErrorMessage(errorMessage, statisticsDatabaseError(query.lastError()));
        return false;
    }
    return true;
}

bool loadCategories(const QString &sql,
                    QList<StatisticsService::CategoryValue> &values,
                    QString *errorMessage)
{
    values.clear();
    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!prepareAndExecute(query, sql, errorMessage)) {
        return false;
    }

    while (query.next()) {
        values.append({query.value(0).toString(), query.value(1).toInt()});
    }
    return true;
}
}

bool StatisticsService::charger(DashboardData &data, QString *errorMessage)
{
    data = DashboardData{};
    setErrorMessage(errorMessage, {});

    const QSqlDatabase db = DatabaseConnection::database();
    if (!db.isValid() || !db.isOpen()) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La connexion partagée à Oracle n'est pas ouverte."));
        return false;
    }

    QSqlQuery kpiQuery(db);
    kpiQuery.setForwardOnly(true);
    if (!prepareAndExecute(
            kpiQuery,
            QStringLiteral(
                "SELECT "
                "(SELECT COUNT(*) FROM COURS) AS TOTAL_COURS, "
                "(SELECT COUNT(*) FROM SALLE) AS TOTAL_SALLES, "
                "NVL((SELECT AVG(CAPACITE) FROM SALLE), 0) AS CAPACITE_MOYENNE, "
                "NVL((SELECT AVG(NB_STAGIAIRES) FROM COURS), 0) AS STAGIAIRES_MOYENNE "
                "FROM DUAL"),
            errorMessage)
        || !kpiQuery.next()) {
        if (errorMessage && errorMessage->isEmpty()) {
            *errorMessage = QStringLiteral("Oracle n'a retourné aucun indicateur statistique.");
        }
        return false;
    }

    data.totalCours = kpiQuery.value(QStringLiteral("TOTAL_COURS")).toInt();
    data.totalSalles = kpiQuery.value(QStringLiteral("TOTAL_SALLES")).toInt();
    data.capaciteMoyenne = kpiQuery.value(QStringLiteral("CAPACITE_MOYENNE")).toDouble();
    data.stagiairesMoyenne = kpiQuery.value(QStringLiteral("STAGIAIRES_MOYENNE")).toDouble();

    return loadCategories(
               QStringLiteral(
                   "SELECT TYPE_SALLE, COUNT(*) "
                   "FROM SALLE GROUP BY TYPE_SALLE ORDER BY TYPE_SALLE"),
               data.sallesParType,
               errorMessage)
           && loadCategories(
               QStringLiteral(
                   "SELECT STATUT, COUNT(*) "
                   "FROM SALLE GROUP BY STATUT ORDER BY STATUT"),
               data.sallesParStatut,
               errorMessage)
           && loadCategories(
               QStringLiteral(
                   "SELECT S.NOM, COUNT(C.ID_COURS) AS NOMBRE_COURS "
                   "FROM SALLE S LEFT JOIN COURS C ON C.ID_SALLE = S.ID_SALLE "
                   "GROUP BY S.ID_SALLE, S.NOM "
                   "ORDER BY NOMBRE_COURS DESC, S.NOM ASC"),
               data.utilisationSalles,
               errorMessage)
           && loadCategories(
               QStringLiteral(
                   "SELECT NIVEAU, COUNT(*) "
                   "FROM COURS GROUP BY NIVEAU ORDER BY NIVEAU"),
               data.coursParNiveau,
               errorMessage)
           && loadCategories(
               QStringLiteral(
                   "SELECT TO_CHAR(TRUNC(DATE_DEBUT, 'MM'), 'YYYY-MM') AS MOIS, COUNT(*) "
                   "FROM COURS GROUP BY TRUNC(DATE_DEBUT, 'MM') "
                   "ORDER BY TRUNC(DATE_DEBUT, 'MM')"),
               data.coursParMois,
               errorMessage);
}
