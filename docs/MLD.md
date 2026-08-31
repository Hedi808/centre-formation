# MLD — CentreFormation

Notation : `#` désigne une clé primaire et `*` une clé étrangère.

```text
SALLE(
    #ID_SALLE,
    NOM [UNIQUE, NOT NULL],
    CAPACITE [NOT NULL],
    TYPE_SALLE [NOT NULL],
    ETAGE [NOT NULL],
    EQUIPEMENT,
    STATUT [NOT NULL],
    CREATED_AT [NOT NULL],
    UPDATED_AT [NOT NULL]
)

COURS(
    #ID_COURS,
    TITRE [NOT NULL],
    DESCRIPTION,
    NIVEAU [NOT NULL],
    DATE_DEBUT [NOT NULL],
    DATE_FIN [NOT NULL],
    HEURE_DEBUT [NOT NULL],
    HEURE_FIN [NOT NULL],
    NB_STAGIAIRES [NOT NULL],
    *ID_SALLE [NOT NULL, FK -> SALLE.ID_SALLE],
    CREATED_AT [NOT NULL],
    UPDATED_AT [NOT NULL]
)
```

## Transformation de la relation

La relation `SALLE (0,N) — COURS (1,1)` devient la clé étrangère obligatoire
`COURS.ID_SALLE`.

La suppression en cascade n'est pas activée. Oracle refuse donc la suppression
d'une salle encore référencée par un cours. L'application présente un message
clair ; il faut d'abord réaffecter ou supprimer les cours concernés.
