# MCD — CentreFormation

Le modèle conceptuel contient deux entités : `SALLE` et `COURS`.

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

## Association et cardinalités

L'association est nommée **ACCUEILLIR / AFFECTER**.

- Une `SALLE` peut accueillir zéro, un ou plusieurs `COURS` : cardinalité `(0,N)`.
- Un `COURS` doit être affecté à une seule `SALLE` : cardinalité `(1,1)`.

La clé étrangère n'apparaît pas dans le MCD. Elle est ajoutée au modèle logique.

