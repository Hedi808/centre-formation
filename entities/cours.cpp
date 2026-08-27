#include "cours.h"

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
    qWarning().noquote() << "Erreur Oracle Cours -" << operation << ':' << technicalError;

    if (technicalError.contains(QStringLiteral("ORA-02291"), Qt::CaseInsensitive)
        || technicalError.contains(QStringLiteral("FK_COURS_SALLE"), Qt::CaseInsensitive)) {
        return QStringLiteral(
            "La salle sélectionnée n'existe plus. Actualisez la liste des salles.");
    }

    if (technicalError.contains(QStringLiteral("ORA-02290"), Qt::CaseInsensitive)) {
        return QStringLiteral("Les données du cours ne respectent pas les contraintes Oracle.");
    }

    if (technicalError.contains(QStringLiteral("ORA-01400"), Qt::CaseInsensitive)) {
        return QStringLiteral("Une information obligatoire du cours est manquante.");
    }

    return QStringLiteral("L'opération Oracle « %1 » a échoué.").arg(operation);
}
}

Cours::Cours(qint64 idCours,
             const QString &titre,
             const QString &description,
             const QString &niveau,
             const QDate &dateDebut,
             const QDate &dateFin,
             const QTime &heureDebut,
             const QTime &heureFin,
             int nombreStagiaires,
             qint64 idSalle,
             const QString &salleNom,
             const QDateTime &createdAt,
             const QDateTime &updatedAt)
    : m_idCours(idCours)
    , m_titre(titre)
    , m_description(description)
    , m_niveau(niveau)
    , m_dateDebut(dateDebut)
    , m_dateFin(dateFin)
    , m_heureDebut(heureDebut)
    , m_heureFin(heureFin)
    , m_nombreStagiaires(nombreStagiaires)
    , m_idSalle(idSalle)
    , m_salleNom(salleNom)
    , m_createdAt(createdAt)
    , m_updatedAt(updatedAt)
{
}

qint64 Cours::idCours() const
{
    return m_idCours;
}

QString Cours::titre() const
{
    return m_titre;
}

QString Cours::description() const
{
    return m_description;
}

QString Cours::niveau() const
{
    return m_niveau;
}

QDate Cours::dateDebut() const
{
    return m_dateDebut;
}

QDate Cours::dateFin() const
{
    return m_dateFin;
}

QTime Cours::heureDebut() const
{
    return m_heureDebut;
}

QTime Cours::heureFin() const
{
    return m_heureFin;
}

int Cours::nombreStagiaires() const
{
    return m_nombreStagiaires;
}

qint64 Cours::idSalle() const
{
    return m_idSalle;
}

QString Cours::salleNom() const
{
    return m_salleNom;
}

QDateTime Cours::createdAt() const
{
    return m_createdAt;
}

QDateTime Cours::updatedAt() const
{
    return m_updatedAt;
}

void Cours::setIdCours(qint64 idCours)
{
    m_idCours = idCours;
}

void Cours::setTitre(const QString &titre)
{
    m_titre = titre;
}

void Cours::setDescription(const QString &description)
{
    m_description = description;
}

void Cours::setNiveau(const QString &niveau)
{
    m_niveau = niveau;
}

void Cours::setDateDebut(const QDate &dateDebut)
{
    m_dateDebut = dateDebut;
}

void Cours::setDateFin(const QDate &dateFin)
{
    m_dateFin = dateFin;
}

void Cours::setHeureDebut(const QTime &heureDebut)
{
    m_heureDebut = heureDebut;
}

void Cours::setHeureFin(const QTime &heureFin)
{
    m_heureFin = heureFin;
}

void Cours::setNombreStagiaires(int nombreStagiaires)
{
    m_nombreStagiaires = nombreStagiaires;
}

void Cours::setIdSalle(qint64 idSalle)
{
    m_idSalle = idSalle;
}

QString Cours::validationError() const
{
    const QString cleanedTitle = m_titre.trimmed();
    const QString cleanedDescription = m_description.trimmed();

    if (cleanedTitle.size() < 2) {
        return QStringLiteral("Le titre du cours doit contenir au moins 2 caractères.");
    }
    if (cleanedTitle.size() > 150) {
        return QStringLiteral("Le titre du cours ne doit pas dépasser 150 caractères.");
    }
    if (cleanedDescription.size() > 1000) {
        return QStringLiteral("La description ne doit pas dépasser 1000 caractères.");
    }
    if (!niveauxAutorises().contains(m_niveau)) {
        return QStringLiteral("Le niveau sélectionné est invalide.");
    }
    if (!m_dateDebut.isValid() || !m_dateFin.isValid()) {
        return QStringLiteral("Les dates du cours sont invalides.");
    }
    if (m_dateFin < m_dateDebut) {
        return QStringLiteral("La date de fin ne peut pas précéder la date de début.");
    }
    if (!m_heureDebut.isValid() || !m_heureFin.isValid()) {
        return QStringLiteral("Les heures du cours sont invalides.");
    }
    if (m_dateDebut == m_dateFin && m_heureFin <= m_heureDebut) {
        return QStringLiteral(
            "Pour un cours sur une journée, l'heure de fin doit suivre l'heure de début.");
    }
    if (m_nombreStagiaires < 0 || m_nombreStagiaires > 9999) {
        return QStringLiteral("Le nombre de stagiaires doit être compris entre 0 et 9999.");
    }
    if (m_idSalle <= 0) {
        return QStringLiteral("Sélectionnez une salle pour le cours.");
    }

    return {};
}

bool Cours::ajouter(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    const QString validationMessage = validationError();
    if (!validationMessage.isEmpty()) {
        setErrorMessage(errorMessage, validationMessage);
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage) || !salleExiste(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "INSERT INTO COURS "
            "(TITRE, DESCRIPTION, NIVEAU, DATE_DEBUT, DATE_FIN, HEURE_DEBUT, "
            "HEURE_FIN, NB_STAGIAIRES, ID_SALLE) "
            "VALUES (:titre, :description, :niveau, :date_debut, :date_fin, "
            ":heure_debut, :heure_fin, :nb_stagiaires, :id_salle)"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "ajouter"));
        return false;
    }

    query.bindValue(QStringLiteral(":titre"), m_titre.trimmed());
    query.bindValue(QStringLiteral(":description"), m_description.trimmed());
    query.bindValue(QStringLiteral(":niveau"), m_niveau);
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":heure_debut"), m_heureDebut.toString(QStringLiteral("HH:mm")));
    query.bindValue(QStringLiteral(":heure_fin"), m_heureFin.toString(QStringLiteral("HH:mm")));
    query.bindValue(QStringLiteral(":nb_stagiaires"), m_nombreStagiaires);
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "ajouter"));
        return false;
    }

    return true;
}

bool Cours::modifier(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    if (m_idCours <= 0) {
        setErrorMessage(errorMessage, QStringLiteral("Sélectionnez un cours à modifier."));
        return false;
    }

    const QString validationMessage = validationError();
    if (!validationMessage.isEmpty()) {
        setErrorMessage(errorMessage, validationMessage);
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage) || !salleExiste(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "UPDATE COURS SET "
            "TITRE = :titre, DESCRIPTION = :description, NIVEAU = :niveau, "
            "DATE_DEBUT = :date_debut, DATE_FIN = :date_fin, "
            "HEURE_DEBUT = :heure_debut, HEURE_FIN = :heure_fin, "
            "NB_STAGIAIRES = :nb_stagiaires, ID_SALLE = :id_salle, "
            "UPDATED_AT = SYSTIMESTAMP WHERE ID_COURS = :id_cours"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "modifier"));
        return false;
    }

    query.bindValue(QStringLiteral(":titre"), m_titre.trimmed());
    query.bindValue(QStringLiteral(":description"), m_description.trimmed());
    query.bindValue(QStringLiteral(":niveau"), m_niveau);
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":heure_debut"), m_heureDebut.toString(QStringLiteral("HH:mm")));
    query.bindValue(QStringLiteral(":heure_fin"), m_heureFin.toString(QStringLiteral("HH:mm")));
    query.bindValue(QStringLiteral(":nb_stagiaires"), m_nombreStagiaires);
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);
    query.bindValue(QStringLiteral(":id_cours"), m_idCours);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "modifier"));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setErrorMessage(errorMessage, QStringLiteral("Le cours à modifier n'existe plus."));
        return false;
    }

    return true;
}

bool Cours::supprimer(QString *errorMessage) const
{
    setErrorMessage(errorMessage, {});
    if (m_idCours <= 0) {
        setErrorMessage(errorMessage, QStringLiteral("Sélectionnez un cours à supprimer."));
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "DELETE FROM COURS WHERE ID_COURS = :id_cours"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "supprimer"));
        return false;
    }
    query.bindValue(QStringLiteral(":id_cours"), m_idCours);

    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "supprimer"));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setErrorMessage(errorMessage, QStringLiteral("Le cours à supprimer n'existe plus."));
        return false;
    }

    return true;
}

bool Cours::chargerListe(QList<Cours> &cours, QString *errorMessage)
{
    cours.clear();
    setErrorMessage(errorMessage, {});
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(QStringLiteral(
            "SELECT C.ID_COURS, C.TITRE, C.DESCRIPTION, C.NIVEAU, "
            "C.DATE_DEBUT, C.DATE_FIN, C.HEURE_DEBUT, C.HEURE_FIN, "
            "C.NB_STAGIAIRES, C.ID_SALLE, S.NOM AS SALLE_NOM, "
            "C.CREATED_AT, C.UPDATED_AT "
            "FROM COURS C JOIN SALLE S ON S.ID_SALLE = C.ID_SALLE "
            "ORDER BY C.ID_COURS"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "afficher"));
        return false;
    }
    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "afficher"));
        return false;
    }

    while (query.next()) {
        cours.append(Cours(query.value(QStringLiteral("ID_COURS")).toLongLong(),
                           query.value(QStringLiteral("TITRE")).toString(),
                           query.value(QStringLiteral("DESCRIPTION")).toString(),
                           query.value(QStringLiteral("NIVEAU")).toString(),
                           query.value(QStringLiteral("DATE_DEBUT")).toDate(),
                           query.value(QStringLiteral("DATE_FIN")).toDate(),
                           QTime::fromString(query.value(QStringLiteral("HEURE_DEBUT")).toString(),
                                             QStringLiteral("HH:mm")),
                           QTime::fromString(query.value(QStringLiteral("HEURE_FIN")).toString(),
                                             QStringLiteral("HH:mm")),
                           query.value(QStringLiteral("NB_STAGIAIRES")).toInt(),
                           query.value(QStringLiteral("ID_SALLE")).toLongLong(),
                           query.value(QStringLiteral("SALLE_NOM")).toString(),
                           query.value(QStringLiteral("CREATED_AT")).toDateTime(),
                           query.value(QStringLiteral("UPDATED_AT")).toDateTime()));
    }

    return true;
}

QStringList Cours::niveauxAutorises()
{
    return {QStringLiteral("DEBUTANT"),
            QStringLiteral("INTERMEDIAIRE"),
            QStringLiteral("AVANCE")};
}

bool Cours::salleExiste(QString *errorMessage) const
{
    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(QStringLiteral(
            "SELECT ID_SALLE FROM SALLE WHERE ID_SALLE = :id_salle"))) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "vérifier la salle"));
        return false;
    }
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);

    if (!query.exec()) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "vérifier la salle"));
        return false;
    }
    if (!query.next()) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La salle sélectionnée n'existe plus."));
        return false;
    }

    return true;
}
