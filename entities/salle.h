#ifndef SALLE_H
#define SALLE_H

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

class Salle
{
public:
    struct Recherche
    {
        QString nom;
        QString typeSalle;
        int capaciteMinimale = 0;
        QString statut;
    };

    enum class CritereTri
    {
        IdSalle,
        Nom,
        Capacite,
        Etage
    };

    enum class OrdreTri
    {
        Croissant,
        Decroissant
    };

    Salle() = default;
    Salle(qint64 idSalle,
          const QString &nom,
          int capacite,
          const QString &typeSalle,
          int etage,
          const QString &equipement,
          const QString &statut,
          const QDateTime &createdAt = {},
          const QDateTime &updatedAt = {});

    qint64 idSalle() const;
    QString nom() const;
    int capacite() const;
    QString typeSalle() const;
    int etage() const;
    QString equipement() const;
    QString statut() const;
    QDateTime createdAt() const;
    QDateTime updatedAt() const;

    void setIdSalle(qint64 idSalle);
    void setNom(const QString &nom);
    void setCapacite(int capacite);
    void setTypeSalle(const QString &typeSalle);
    void setEtage(int etage);
    void setEquipement(const QString &equipement);
    void setStatut(const QString &statut);

    QString validationError() const;

    bool ajouter(QString *errorMessage = nullptr) const;
    bool modifier(QString *errorMessage = nullptr) const;
    bool supprimer(QString *errorMessage = nullptr) const;

    static bool chargerListe(QList<Salle> &salles, QString *errorMessage = nullptr);
    static bool rechercher(QList<Salle> &salles,
                           const Recherche &recherche,
                           CritereTri critereTri,
                           OrdreTri ordreTri,
                           QString *errorMessage = nullptr);
    static QStringList typesAutorises();
    static QStringList statutsAutorises();

private:
    qint64 m_idSalle = 0;
    QString m_nom;
    int m_capacite = 1;
    QString m_typeSalle = QStringLiteral("CLASSE");
    int m_etage = 0;
    QString m_equipement;
    QString m_statut = QStringLiteral("AVAILABLE");
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
};

#endif // SALLE_H
