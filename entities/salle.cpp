#include "salle.h"

#include "database/databaseconnection.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
void setErrorMessage(QString *destination, const QString &message)
{
    if (destination) {
        *destination = message;
    }
}

bool sharedConnectionIsReady(QString *errorMessage)
{
    const QSqlDatabase db = DatabaseConnection::database();
    if (db.isValid() && db.isOpen()) {
        return true;
    }

    setErrorMessage(errorMessage,
                    QStringLiteral("La connexion partagée à Oracle n'est pas ouverte."));
    return false;
}

QString friendlyDatabaseError(const QSqlError &error, const QString &operation)
{
    const QString technicalError = error.text();
    qWarning().noquote() << "Erreur Oracle Salle -" << operation << ':' << technicalError;

    if (technicalError.contains(QStringLiteral("ORA-00001"), Qt::CaseInsensitive)
        || technicalError.contains(QStringLiteral("UK_SALLE_NOM"), Qt::CaseInsensitive)) {
        return QStringLiteral("Une salle portant ce nom existe déjà.");
    }

    if (technicalError.contains(QStringLiteral("ORA-02292"), Qt::CaseInsensitive)
        || technicalError.contains(QStringLiteral("FK_COURS_SALLE"), Qt::CaseInsensitive)) {
        return QStringLiteral(
            "Cette salle ne peut pas être supprimée car des cours lui sont affectés.");
    }

    if (technicalError.contains(QStringLiteral("ORA-02290"), Qt::CaseInsensitive)) {
        return QStringLiteral("Les données de la salle ne respectent pas les contraintes Oracle.");
    }

    return QStringLiteral("L'opération Oracle « %1 » a échoué.").arg(operation);
}
}

Salle::Salle(qint64 idSalle,
             const QString &nom,
             int capacite,
             const QString &typeSalle,
             int etage,
             const QString &equipement,
             const QString &statut,
             const QDateTime &createdAt,
             const QDateTime &updatedAt)
    : m_idSalle(idSalle)
    , m_nom(nom)
    , m_capacite(capacite)
    , m_typeSalle(typeSalle)
    , m_etage(etage)
    , m_equipement(equipement)
    , m_statut(statut)
    , m_createdAt(createdAt)
    , m_updatedAt(updatedAt)
{
}

qint64 Salle::idSalle() const
{
    return m_idSalle;
}

QString Salle::nom() const
{
    return m_nom;
}

int Salle::capacite() const
{
    return m_capacite;
}

QString Salle::typeSalle() const
{
    return m_typeSalle;
}

int Salle::etage() const
{
    return m_etage;
}

QString Salle::equipement() const
{
    return m_equipement;
}

QString Salle::statut() const
{
    return m_statut;
}

QDateTime Salle::createdAt() const
{
    return m_createdAt;
}

QDateTime Salle::updatedAt() const
{
    return m_updatedAt;
}

void Salle::setIdSalle(qint64 idSalle)
{
    m_idSalle = idSalle;
}

void Salle::setNom(const QString &nom)
{
    m_nom = nom;
}

void Salle::setCapacite(int capacite)
{
    m_capacite = capacite;
}

void Salle::setTypeSalle(const QString &typeSalle)
{
    m_typeSalle = typeSalle;
}

void Salle::setEtage(int etage)
{
    m_etage = etage;
}

void Salle::setEquipement(const QString &equipement)
{
    m_equipement = equipement;
}

void Salle::setStatut(const QString &statut)
{
    m_statut = statut;
}

QString Salle::validationError() const
{
    const QString cleanedName = m_nom.trimmed();
    const QString cleanedEquipment = m_equipement.trimmed();

    if (cleanedName.size() < 2) {
        return QStringLiteral("Le nom de la salle doit contenir au moins 2 caractères.");
    }
    if (cleanedName.size() > 80) {
        return QStringLiteral("Le nom de la salle ne doit pas dépasser 80 caractères.");
    }
    if (m_capacite < 1 || m_capacite > 9999) {
        return QStringLiteral("La capacité doit être comprise entre 1 et 9999.");
    }
    if (!typesAutorises().contains(m_typeSalle)) {
        return QStringLiteral("Le type de salle sélectionné est invalide.");
    }
    if (m_etage < -2 || m_etage > 20) {
        return QStringLiteral("L'étage doit être compris entre -2 et 20.");
    }
    if (cleanedEquipment.size() > 500) {
        return QStringLiteral("La description des équipements ne doit pas dépasser 500 caractères.");
    }
    if (!statutsAutorises().contains(m_statut)) {
        return QStringLiteral("Le statut de salle sélectionné est invalide.");
    }

    return {};
}

bool Salle::ajouter(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    const QString validationMessage = validationError();
    if (!validationMessage.isEmpty()) {
        setErrorMessage(errorMessage, validationMessage);
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "INSERT INTO SALLE "
            "(NOM, CAPACITE, TYPE_SALLE, ETAGE, EQUIPEMENT, STATUT) "
            "VALUES (:nom, :capacite, :type_salle, :etage, :equipement, :statut)"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "ajouter"));
        return false;
    }

    query.bindValue(QStringLiteral(":nom"), m_nom.trimmed());
    query.bindValue(QStringLiteral(":capacite"), m_capacite);
    query.bindValue(QStringLiteral(":type_salle"), m_typeSalle);
    query.bindValue(QStringLiteral(":etage"), m_etage);
    query.bindValue(QStringLiteral(":equipement"), m_equipement.trimmed());
    query.bindValue(QStringLiteral(":statut"), m_statut);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "ajouter"));
        return false;
    }

    return true;
}

bool Salle::modifier(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    if (m_idSalle <= 0) {
        setErrorMessage(errorMessage, QStringLiteral("Sélectionnez une salle à modifier."));
        return false;
    }

    const QString validationMessage = validationError();
    if (!validationMessage.isEmpty()) {
        setErrorMessage(errorMessage, validationMessage);
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "UPDATE SALLE SET "
            "NOM = :nom, CAPACITE = :capacite, TYPE_SALLE = :type_salle, "
            "ETAGE = :etage, EQUIPEMENT = :equipement, STATUT = :statut, "
            "UPDATED_AT = SYSTIMESTAMP WHERE ID_SALLE = :id_salle"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "modifier"));
        return false;
    }

    query.bindValue(QStringLiteral(":nom"), m_nom.trimmed());
    query.bindValue(QStringLiteral(":capacite"), m_capacite);
    query.bindValue(QStringLiteral(":type_salle"), m_typeSalle);
    query.bindValue(QStringLiteral(":etage"), m_etage);
    query.bindValue(QStringLiteral(":equipement"), m_equipement.trimmed());
    query.bindValue(QStringLiteral(":statut"), m_statut);
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "modifier"));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setErrorMessage(errorMessage, QStringLiteral("La salle à modifier n'existe plus."));
        return false;
    }

    return true;
}

bool Salle::supprimer(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    if (m_idSalle <= 0) {
        setErrorMessage(errorMessage, QStringLiteral("Sélectionnez une salle à supprimer."));
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "DELETE FROM SALLE WHERE ID_SALLE = :id_salle"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "supprimer"));
        return false;
    }
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "supprimer"));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setErrorMessage(errorMessage, QStringLiteral("La salle à supprimer n'existe plus."));
        return false;
    }

    return true;
}

bool Salle::chargerListe(QList<Salle> &salles, QString *errorMessage)
{
    salles.clear();
    setErrorMessage(errorMessage, {});
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(QStringLiteral(
            "SELECT ID_SALLE, NOM, CAPACITE, TYPE_SALLE, ETAGE, EQUIPEMENT, "
            "STATUT, CREATED_AT, UPDATED_AT FROM SALLE ORDER BY ID_SALLE"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "afficher"));
        return false;
    }
    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "afficher"));
        return false;
    }

    while (query.next()) {
        salles.append(Salle(query.value(QStringLiteral("ID_SALLE")).toLongLong(),
                            query.value(QStringLiteral("NOM")).toString(),
                            query.value(QStringLiteral("CAPACITE")).toInt(),
                            query.value(QStringLiteral("TYPE_SALLE")).toString(),
                            query.value(QStringLiteral("ETAGE")).toInt(),
                            query.value(QStringLiteral("EQUIPEMENT")).toString(),
                            query.value(QStringLiteral("STATUT")).toString(),
                            query.value(QStringLiteral("CREATED_AT")).toDateTime(),
                            query.value(QStringLiteral("UPDATED_AT")).toDateTime()));
    }

    return true;
}

QStringList Salle::typesAutorises()
{
    return {QStringLiteral("CLASSE"),
            QStringLiteral("INFORMATIQUE"),
            QStringLiteral("LABORATOIRE"),
            QStringLiteral("CONFERENCE")};
}

QStringList Salle::statutsAutorises()
{
    return {QStringLiteral("AVAILABLE"),
            QStringLiteral("MAINTENANCE"),
            QStringLiteral("INACTIVE")};
}

