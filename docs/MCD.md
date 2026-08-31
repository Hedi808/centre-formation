# MCD — CentreFormation

Le modèle conceptuel de données contient exactement les deux entités métier
`SALLE` et `COURS`. Les colonnes techniques de traçabilité `CREATED_AT` et
`UPDATED_AT` relèvent du MPD et ne changent pas le modèle métier.

```mermaid
erDiagram
    SALLE ||--o{ COURS : "ACCUEILLIR / AFFECTER"

    SALLE {
        number ID_SALLE PK
        string NOM
        number CAPACITE
        string TYPE_SALLE
        number ETAGE
        string EQUIPEMENT
        string STATUT
    }

    COURS {
        number ID_COURS PK
        string TITRE
        string DESCRIPTION
        string NIVEAU
        date DATE_DEBUT
        date DATE_FIN
        time HEURE_DEBUT
        time HEURE_FIN
        number NB_STAGIAIRES
    }
```

## Identifiants et attributs

- `SALLE` est identifiée par `ID_SALLE`. Ses attributs métier sont `NOM`,
  `CAPACITE`, `TYPE_SALLE`, `ETAGE`, `EQUIPEMENT` et `STATUT`.
- `COURS` est identifié par `ID_COURS`. Ses attributs métier sont `TITRE`,
  `DESCRIPTION`, `NIVEAU`, `DATE_DEBUT`, `DATE_FIN`, `HEURE_DEBUT`,
  `HEURE_FIN` et `NB_STAGIAIRES`.

## Association et cardinalités

L'association est nommée **ACCUEILLIR / AFFECTER**.

- Une `SALLE` peut accueillir zéro, un ou plusieurs `COURS` : cardinalité `(0,N)`.
- Un `COURS` doit être affecté à une seule `SALLE` : cardinalité `(1,1)`.

La clé étrangère `ID_SALLE` n'apparaît volontairement pas comme attribut de
`COURS` dans le MCD : elle résulte de la transformation de l'association dans le
MLD.
