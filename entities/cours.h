#ifndef COURS_H
#define COURS_H

#include "salle.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTime>

class Cours
{
public:
    struct Recherche
    {
        QString titre;
        QString niveau;
        qint64 idSalle = 0;
        QDate date;
        bool filtrerParDate = false;
    };

    enum class CritereTri
    {
        IdCours,
        Titre,
        DateDebut,
        NombreStagiaires
    };

    enum class OrdreTri
    {
        Croissant,
        Decroissant
    };

    Cours() = default;
    Cours(qint64 idCours,
          const QString &titre,
          const QString &description,
          const QString &niveau,
          const QDate &dateDebut,
          const QDate &dateFin,
          const QTime &heureDebut,
          const QTime &heureFin,
          int nombreStagiaires,
          qint64 idSalle,
          const QString &salleNom = {},
          const QDateTime &createdAt = {},
          const QDateTime &updatedAt = {});

    qint64 idCours() const;
    QString titre() const;
    QString description() const;
    QString niveau() const;
    QDate dateDebut() const;
    QDate dateFin() const;
    QTime heureDebut() const;
    QTime heureFin() const;
    int nombreStagiaires() const;
    qint64 idSalle() const;
    QString salleNom() const;
    QDateTime createdAt() const;
    QDateTime updatedAt() const;

    void setIdCours(qint64 idCours);
    void setTitre(const QString &titre);
    void setDescription(const QString &description);
    void setNiveau(const QString &niveau);
    void setDateDebut(const QDate &dateDebut);
    void setDateFin(const QDate &dateFin);
    void setHeureDebut(const QTime &heureDebut);
    void setHeureFin(const QTime &heureFin);
    void setNombreStagiaires(int nombreStagiaires);
    void setIdSalle(qint64 idSalle);

    QString validationError() const;

    bool ajouter(QString *errorMessage = nullptr) const;
    bool modifier(QString *errorMessage = nullptr) const;
    bool supprimer(QString *errorMessage = nullptr) const;

    static bool chargerListe(QList<Cours> &cours, QString *errorMessage = nullptr);
    static bool rechercher(QList<Cours> &cours,
                           const Recherche &recherche,
                           CritereTri critereTri,
                           OrdreTri ordreTri,
                           QString *errorMessage = nullptr);
    bool chargerSallesAdaptees(QList<Salle> &salles,
                               QString *errorMessage = nullptr) const;
    static QStringList niveauxAutorises();

private:
    QString planningValidationError() const;
    bool verifierSalleAffectable(QString *errorMessage) const;
    bool verifierAbsenceConflit(QString *errorMessage) const;

    qint64 m_idCours = 0;
    QString m_titre;
    QString m_description;
    QString m_niveau = QStringLiteral("DEBUTANT");
    QDate m_dateDebut;
    QDate m_dateFin;
    QTime m_heureDebut;
    QTime m_heureFin;
    int m_nombreStagiaires = 0;
    qint64 m_idSalle = 0;
    QString m_salleNom;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
};

#endif // COURS_H
