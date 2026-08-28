#include "cours.h"

#include "database/databaseconnection.h"

#include <QDebug>
#include <QRegularExpression>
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
    const QString technicalError = error.databaseText()
                                   + QLatin1Char(' ') + error.driverText()
                                   + QLatin1Char(' ') + error.nativeErrorCode();
    qWarning().noquote()
        << "Erreur Oracle Cours -" << operation
        << "\nnativeErrorCode:" << error.nativeErrorCode()
        << "\ndatabaseText:" << error.databaseText()
        << "\ndriverText:" << error.driverText();

    if (technicalError.contains(QStringLiteral("ORA-02291"), Qt::CaseInsensitive)
        || technicalError.contains(QStringLiteral("FK_COURS_SALLE"), Qt::CaseInsensitive)) {
        return QStringLiteral(
            "La salle sélectionnée n'existe plus. Actualisez la liste des salles.");
    }

    if (technicalError.contains(QStringLiteral("ORA-02290"), Qt::CaseInsensitive)
        || error.nativeErrorCode() == QStringLiteral("2290")) {
        static const QRegularExpression constraintPattern(
            QStringLiteral(R"(\((?:[A-Z0-9_$#]+\.)?([A-Z0-9_$#]+)\))"),
            QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch match = constraintPattern.match(technicalError);
        const QString constraintName = match.hasMatch()
                                           ? match.captured(1).toUpper()
                                           : QString();

        qWarning().noquote() << "Contrainte CHECK Oracle détectée:" << constraintName;

        if (constraintName == QStringLiteral("CK_COURS_TITRE")) {
            return QStringLiteral("Le titre du cours doit contenir au moins 2 caractères.");
        }
        if (constraintName == QStringLiteral("CK_COURS_NIVEAU")) {
            return QStringLiteral(
                "Le niveau doit être DEBUTANT, INTERMEDIAIRE ou AVANCE.");
        }
        if (constraintName == QStringLiteral("CK_COURS_DATES")) {
            return QStringLiteral("La date de fin ne peut pas précéder la date de début.");
        }
        if (constraintName == QStringLiteral("CK_COURS_DATES_SANS_HEURE")) {
            return QStringLiteral(
                "Les dates du cours doivent être enregistrées sans composante horaire.");
        }
        if (constraintName == QStringLiteral("CK_COURS_HEURE_DEBUT")) {
            return QStringLiteral("L'heure de début doit respecter le format HH:mm.");
        }
        if (constraintName == QStringLiteral("CK_COURS_HEURE_FIN")) {
            return QStringLiteral("L'heure de fin doit respecter le format HH:mm.");
        }
        if (constraintName == QStringLiteral("CK_COURS_HORAIRES")
            || constraintName == QStringLiteral("CK_COURS_PERIODE")) {
            return QStringLiteral(
                "Pour un cours sur une journée, l'heure de fin doit suivre l'heure de début.");
        }
        if (constraintName == QStringLiteral("CK_COURS_STAGIAIRES")) {
            return QStringLiteral(
                "Le nombre de stagiaires doit être compris entre 0 et 9999.");
        }
        if (!constraintName.isEmpty()) {
            return QStringLiteral("La contrainte Oracle %1 a refusé les données du cours.")
                .arg(constraintName);
        }

        return QStringLiteral(
            "Oracle a refusé une contrainte CHECK du cours. Consultez le journal technique.");
    }

    if (technicalError.contains(QStringLiteral("ORA-01400"), Qt::CaseInsensitive)) {
        return QStringLiteral("Une information obligatoire du cours est manquante.");
    }

    return QStringLiteral("L'opération Oracle « %1 » a échoué.").arg(operation);
}

QString coursSortColumn(Cours::CritereTri critere)
{
    switch (critere) {
    case Cours::CritereTri::IdCours:
        return QStringLiteral("C.ID_COURS");
    case Cours::CritereTri::Titre:
        return QStringLiteral("C.TITRE");
    case Cours::CritereTri::DateDebut:
        return QStringLiteral("C.DATE_DEBUT");
    case Cours::CritereTri::NombreStagiaires:
        return QStringLiteral("C.NB_STAGIAIRES");
    }

    return {};
}

QString coursSortDirection(Cours::OrdreTri ordre)
{
    switch (ordre) {
    case Cours::OrdreTri::Croissant:
        return QStringLiteral("ASC");
    case Cours::OrdreTri::Decroissant:
        return QStringLiteral("DESC");
    }

    return {};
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

    const QString planningMessage = planningValidationError();
    if (!planningMessage.isEmpty()) {
        return planningMessage;
    }
    if (m_idSalle <= 0) {
        return QStringLiteral("Sélectionnez une salle pour le cours.");
    }

    return {};
}

QString Cours::planningValidationError() const
{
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
    if (!sharedConnectionIsReady(errorMessage)
        || !verifierSalleAffectable(errorMessage)
        || !verifierAbsenceConflit(errorMessage)) {
        return false;
    }

    // With the Qt 6.11.2 QOCI/Oracle 26ai combination used by this project,
    // QString SQLT_STR input buffers are corrupted before OCI executes the
    // statement. QByteArray uses QOCI's stable RAW binding path; Oracle then
    // converts the UTF-8 bytes back to VARCHAR2 inside the prepared statement.
    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "INSERT INTO COURS "
            "(TITRE, DESCRIPTION, NIVEAU, DATE_DEBUT, DATE_FIN, HEURE_DEBUT, "
            "HEURE_FIN, NB_STAGIAIRES, ID_SALLE) "
            "VALUES (UTL_RAW.CAST_TO_VARCHAR2(:titre), "
            "UTL_RAW.CAST_TO_VARCHAR2(:description), "
            "UTL_RAW.CAST_TO_VARCHAR2(:niveau), :date_debut, :date_fin, "
            "UTL_RAW.CAST_TO_VARCHAR2(:heure_debut), "
            "UTL_RAW.CAST_TO_VARCHAR2(:heure_fin), :nb_stagiaires, :id_salle)"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "ajouter"));
        return false;
    }

    const QString heureDebutSql = m_heureDebut.toString(QStringLiteral("HH:mm"));
    const QString heureFinSql = m_heureFin.toString(QStringLiteral("HH:mm"));
    query.bindValue(QStringLiteral(":titre"), m_titre.trimmed().toUtf8());
    query.bindValue(QStringLiteral(":description"), m_description.trimmed().toUtf8());
    query.bindValue(QStringLiteral(":niveau"), m_niveau.toUtf8());
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":heure_debut"), heureDebutSql.toUtf8());
    query.bindValue(QStringLiteral(":heure_fin"), heureFinSql.toUtf8());
    query.bindValue(QStringLiteral(":nb_stagiaires"), m_nombreStagiaires);
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);

    const QStringList boundNames = query.boundValueNames();
    const QVariantList boundValues = query.boundValues();
    qDebug() << "Prepared query:" << query.lastQuery();
    qDebug() << "Bound names:" << boundNames;
    qDebug() << "Bound values:" << boundValues;

    const qsizetype boundCount = qMin(boundNames.size(), boundValues.size());
    for (qsizetype i = 0; i < boundCount; ++i) {
        qDebug() << i
                 << boundNames.at(i)
                 << boundValues.at(i)
                 << boundValues.at(i).typeName();
    }

    const QVariant niveauBound = query.boundValue(QStringLiteral(":niveau"));
    qDebug() << ":niveau QVariant =" << niveauBound;
    qDebug() << ":niveau type =" << niveauBound.typeName();
    qDebug() << ":niveau string =" << niveauBound.toString();
    qDebug() << ":niveau length =" << niveauBound.toString().length();
    qDebug() << ":niveau UTF8 HEX =" << niveauBound.toString().toUtf8().toHex();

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
    if (!sharedConnectionIsReady(errorMessage)
        || !verifierSalleAffectable(errorMessage)
        || !verifierAbsenceConflit(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseConnection::database());
    if (!query.prepare(QStringLiteral(
            "UPDATE COURS SET "
            "TITRE = UTL_RAW.CAST_TO_VARCHAR2(:titre), "
            "DESCRIPTION = UTL_RAW.CAST_TO_VARCHAR2(:description), "
            "NIVEAU = UTL_RAW.CAST_TO_VARCHAR2(:niveau), "
            "DATE_DEBUT = :date_debut, DATE_FIN = :date_fin, "
            "HEURE_DEBUT = UTL_RAW.CAST_TO_VARCHAR2(:heure_debut), "
            "HEURE_FIN = UTL_RAW.CAST_TO_VARCHAR2(:heure_fin), "
            "NB_STAGIAIRES = :nb_stagiaires, ID_SALLE = :id_salle, "
            "UPDATED_AT = SYSTIMESTAMP WHERE ID_COURS = :id_cours"))) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "modifier"));
        return false;
    }

    query.bindValue(QStringLiteral(":titre"), m_titre.trimmed().toUtf8());
    query.bindValue(QStringLiteral(":description"), m_description.trimmed().toUtf8());
    query.bindValue(QStringLiteral(":niveau"), m_niveau.toUtf8());
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":heure_debut"),
                    m_heureDebut.toString(QStringLiteral("HH:mm")).toUtf8());
    query.bindValue(QStringLiteral(":heure_fin"),
                    m_heureFin.toString(QStringLiteral("HH:mm")).toUtf8());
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
    return rechercher(cours,
                      Recherche{},
                      CritereTri::IdCours,
                      OrdreTri::Croissant,
                      errorMessage);
}

bool Cours::rechercher(QList<Cours> &cours,
                       const Recherche &recherche,
                       CritereTri critereTri,
                       OrdreTri ordreTri,
                       QString *errorMessage)
{
    cours.clear();
    setErrorMessage(errorMessage, {});
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    const QString sortColumn = coursSortColumn(critereTri);
    const QString sortDirection = coursSortDirection(ordreTri);
    if (sortColumn.isEmpty() || sortDirection.isEmpty()) {
        setErrorMessage(errorMessage, QStringLiteral("Le critère de tri des cours est invalide."));
        return false;
    }
    if (!recherche.niveau.isEmpty()
        && !niveauxAutorises().contains(recherche.niveau)) {
        setErrorMessage(errorMessage, QStringLiteral("Le niveau de cours recherché est invalide."));
        return false;
    }
    if (recherche.idSalle < 0) {
        setErrorMessage(errorMessage, QStringLiteral("La salle recherchée est invalide."));
        return false;
    }
    if (recherche.filtrerParDate && !recherche.date.isValid()) {
        setErrorMessage(errorMessage, QStringLiteral("La date recherchée est invalide."));
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT C.ID_COURS, C.TITRE, C.DESCRIPTION, C.NIVEAU, "
        "C.DATE_DEBUT, C.DATE_FIN, C.HEURE_DEBUT, C.HEURE_FIN, "
        "C.NB_STAGIAIRES, C.ID_SALLE, S.NOM AS SALLE_NOM, "
        "C.CREATED_AT, C.UPDATED_AT "
        "FROM COURS C JOIN SALLE S ON S.ID_SALLE = C.ID_SALLE "
        "WHERE 1 = 1");
    if (!recherche.titre.trimmed().isEmpty()) {
        sql += QStringLiteral(
            " AND UPPER(C.TITRE) LIKE '%' || "
            "UPPER(UTL_RAW.CAST_TO_VARCHAR2(:titre)) || '%'");
    }
    if (!recherche.niveau.isEmpty()) {
        sql += QStringLiteral(
            " AND C.NIVEAU = UTL_RAW.CAST_TO_VARCHAR2(:niveau)");
    }
    if (recherche.idSalle > 0) {
        sql += QStringLiteral(" AND C.ID_SALLE = :id_salle");
    }
    if (recherche.filtrerParDate) {
        sql += QStringLiteral(
            " AND C.DATE_DEBUT <= :date_recherche_debut "
            "AND C.DATE_FIN >= :date_recherche_fin");
    }
    // Only values selected from the enums above reach this ORDER BY clause.
    sql += QStringLiteral(" ORDER BY %1 %2, C.ID_COURS ASC")
               .arg(sortColumn, sortDirection);

    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(sql)) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "afficher"));
        return false;
    }
    if (!recherche.titre.trimmed().isEmpty()) {
        query.bindValue(QStringLiteral(":titre"), recherche.titre.trimmed().toUtf8());
    }
    if (!recherche.niveau.isEmpty()) {
        query.bindValue(QStringLiteral(":niveau"), recherche.niveau.toUtf8());
    }
    if (recherche.idSalle > 0) {
        query.bindValue(QStringLiteral(":id_salle"), recherche.idSalle);
    }
    if (recherche.filtrerParDate) {
        query.bindValue(QStringLiteral(":date_recherche_debut"), recherche.date);
        query.bindValue(QStringLiteral(":date_recherche_fin"), recherche.date);
    }
    if (!query.exec()) {
        setErrorMessage(errorMessage, friendlyDatabaseError(query.lastError(), "rechercher"));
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

bool Cours::chargerSallesAdaptees(QList<Salle> &salles, QString *errorMessage) const
{
    salles.clear();
    setErrorMessage(errorMessage, {});

    const QString validationMessage = planningValidationError();
    if (!validationMessage.isEmpty()) {
        setErrorMessage(errorMessage, validationMessage);
        return false;
    }
    if (!sharedConnectionIsReady(errorMessage)) {
        return false;
    }

    QString sql = QStringLiteral(
        "SELECT S.ID_SALLE, S.NOM, S.CAPACITE, S.TYPE_SALLE, S.ETAGE, "
        "S.EQUIPEMENT, S.STATUT, S.CREATED_AT, S.UPDATED_AT "
        "FROM SALLE S "
        "WHERE S.STATUT = 'AVAILABLE' "
        "AND S.CAPACITE >= :nb_stagiaires "
        "AND NOT EXISTS ("
        "SELECT 1 FROM COURS C "
        "WHERE C.ID_SALLE = S.ID_SALLE "
        "AND C.DATE_DEBUT <= :date_fin "
        "AND C.DATE_FIN >= :date_debut "
        "AND C.HEURE_DEBUT < UTL_RAW.CAST_TO_VARCHAR2(:heure_fin) "
        "AND C.HEURE_FIN > UTL_RAW.CAST_TO_VARCHAR2(:heure_debut)");
    if (m_idCours > 0) {
        sql += QStringLiteral(" AND C.ID_COURS <> :id_cours");
    }
    sql += QStringLiteral(") ORDER BY S.CAPACITE ASC, S.NOM ASC");

    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(sql)) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "chercher les salles adaptées"));
        return false;
    }
    query.bindValue(QStringLiteral(":nb_stagiaires"), m_nombreStagiaires);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":heure_fin"),
                    m_heureFin.toString(QStringLiteral("HH:mm")).toUtf8());
    query.bindValue(QStringLiteral(":heure_debut"),
                    m_heureDebut.toString(QStringLiteral("HH:mm")).toUtf8());
    if (m_idCours > 0) {
        query.bindValue(QStringLiteral(":id_cours"), m_idCours);
    }

    if (!query.exec()) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "chercher les salles adaptées"));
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

QStringList Cours::niveauxAutorises()
{
    return {QStringLiteral("DEBUTANT"),
            QStringLiteral("INTERMEDIAIRE"),
            QStringLiteral("AVANCE")};
}

bool Cours::verifierSalleAffectable(QString *errorMessage) const
{
    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(QStringLiteral(
            "SELECT CAPACITE, STATUT FROM SALLE WHERE ID_SALLE = :id_salle"))) {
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

    const int capacite = query.value(QStringLiteral("CAPACITE")).toInt();
    const QString statut = query.value(QStringLiteral("STATUT")).toString();
    if (statut == QStringLiteral("MAINTENANCE")) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La salle sélectionnée est en maintenance."));
        return false;
    }
    if (statut == QStringLiteral("INACTIVE")) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La salle sélectionnée est inactive."));
        return false;
    }
    if (statut != QStringLiteral("AVAILABLE")) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La salle sélectionnée n'est pas disponible."));
        return false;
    }
    if (m_nombreStagiaires > capacite) {
        setErrorMessage(errorMessage,
                        QStringLiteral("La capacité de cette salle est insuffisante pour le nombre de stagiaires."));
        return false;
    }

    return true;
}

bool Cours::verifierAbsenceConflit(QString *errorMessage) const
{
    QString sql = QStringLiteral(
        "SELECT C.ID_COURS FROM COURS C "
        "WHERE C.ID_SALLE = :id_salle "
        "AND C.DATE_DEBUT <= :date_fin "
        "AND C.DATE_FIN >= :date_debut "
        "AND C.HEURE_DEBUT < UTL_RAW.CAST_TO_VARCHAR2(:heure_fin) "
        "AND C.HEURE_FIN > UTL_RAW.CAST_TO_VARCHAR2(:heure_debut)");
    if (m_idCours > 0) {
        sql += QStringLiteral(" AND C.ID_COURS <> :id_cours");
    }
    sql += QStringLiteral(" FETCH FIRST 1 ROW ONLY");

    QSqlQuery query(DatabaseConnection::database());
    query.setForwardOnly(true);
    if (!query.prepare(sql)) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "vérifier le créneau"));
        return false;
    }
    query.bindValue(QStringLiteral(":id_salle"), m_idSalle);
    query.bindValue(QStringLiteral(":date_fin"), m_dateFin);
    query.bindValue(QStringLiteral(":date_debut"), m_dateDebut);
    query.bindValue(QStringLiteral(":heure_fin"),
                    m_heureFin.toString(QStringLiteral("HH:mm")).toUtf8());
    query.bindValue(QStringLiteral(":heure_debut"),
                    m_heureDebut.toString(QStringLiteral("HH:mm")).toUtf8());
    if (m_idCours > 0) {
        query.bindValue(QStringLiteral(":id_cours"), m_idCours);
    }

    if (!query.exec()) {
        setErrorMessage(errorMessage,
                        friendlyDatabaseError(query.lastError(), "vérifier le créneau"));
        return false;
    }
    if (query.next()) {
        setErrorMessage(errorMessage,
                        QStringLiteral("Cette salle est déjà occupée pendant ce créneau."));
        return false;
    }

    return true;
}
