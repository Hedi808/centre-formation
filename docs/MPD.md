# MPD Oracle — CentreFormation

Le MPD cible Oracle AI Database 26ai Free dans le schéma `TRAINING_CENTER`.
Le script exécutable est [`../sql/schema.sql`](../sql/schema.sql).

## Table SALLE

| Colonne | Type Oracle | Contraintes principales |
|---|---|---|
| `ID_SALLE` | `NUMBER(10)` identity | PK |
| `NOM` | `VARCHAR2(80 CHAR)` | NOT NULL, UNIQUE, longueur minimale 2 |
| `CAPACITE` | `NUMBER(4)` | NOT NULL, 1 à 9999 |
| `TYPE_SALLE` | `VARCHAR2(20 CHAR)` | NOT NULL, CLASSE, INFORMATIQUE, LABORATOIRE ou CONFERENCE |
| `ETAGE` | `NUMBER(2)` | NOT NULL, défaut 0, -2 à 20 |
| `EQUIPEMENT` | `VARCHAR2(500 CHAR)` | facultatif |
| `STATUT` | `VARCHAR2(20 CHAR)` | NOT NULL, défaut AVAILABLE, valeurs AVAILABLE, MAINTENANCE ou INACTIVE |
| `CREATED_AT` | `TIMESTAMP(0)` | NOT NULL, défaut `SYSTIMESTAMP` |
| `UPDATED_AT` | `TIMESTAMP(0)` | NOT NULL, défaut `SYSTIMESTAMP`, mis à jour par la classe C++ |

## Table COURS

| Colonne | Type Oracle | Contraintes principales |
|---|---|---|
| `ID_COURS` | `NUMBER(10)` identity | PK |
| `TITRE` | `VARCHAR2(150 CHAR)` | NOT NULL, longueur minimale 2 |
| `DESCRIPTION` | `VARCHAR2(1000 CHAR)` | facultatif |
| `NIVEAU` | `VARCHAR2(20 CHAR)` | NOT NULL, DEBUTANT, INTERMEDIAIRE ou AVANCE |
| `DATE_DEBUT` | `DATE` | NOT NULL, valeur liée comme `QDate` |
| `DATE_FIN` | `DATE` | NOT NULL, supérieure ou égale à la date de début |
| `HEURE_DEBUT` | `VARCHAR2(5 CHAR)` | NOT NULL, format `HH:mm` contrôlé |
| `HEURE_FIN` | `VARCHAR2(5 CHAR)` | NOT NULL, format `HH:mm` contrôlé et ordre vérifié sur une même date |
| `NB_STAGIAIRES` | `NUMBER(4)` | NOT NULL, défaut 0, 0 à 9999 |
| `ID_SALLE` | `NUMBER(10)` | FK obligatoire vers `SALLE.ID_SALLE` |
| `CREATED_AT` | `TIMESTAMP(0)` | NOT NULL, défaut `SYSTIMESTAMP` |
| `UPDATED_AT` | `TIMESTAMP(0)` | NOT NULL, défaut `SYSTIMESTAMP`, mis à jour par la classe C++ |

## Contraintes nommées

| Table | Contrainte | Rôle |
|---|---|---|
| SALLE | `PK_SALLE` | clé primaire |
| SALLE | `UK_SALLE_NOM` | nom de salle unique |
| SALLE | `CK_SALLE_NOM`, `CK_SALLE_CAPACITE`, `CK_SALLE_TYPE`, `CK_SALLE_ETAGE`, `CK_SALLE_STATUT` | domaines et bornes |
| COURS | `PK_COURS` | clé primaire |
| COURS | `FK_COURS_SALLE` | salle obligatoire existante, sans cascade de suppression |
| COURS | `CK_COURS_TITRE`, `CK_COURS_NIVEAU`, `CK_COURS_DATES`, `CK_COURS_HEURE_DEBUT`, `CK_COURS_HEURE_FIN`, `CK_COURS_HORAIRES`, `CK_COURS_STAGIAIRES` | domaines, formats et cohérence |

## Index

- `IX_COURS_SALLE_PERIODE (ID_SALLE, DATE_DEBUT, DATE_FIN)` accélère les
  recherches de conflits et les jointures par salle ;
- `IX_COURS_NIVEAU (NIVEAU)` accélère le filtre et le regroupement par niveau ;
- `IX_COURS_TITRE (TITRE)` assiste les accès par titre.

## Règles inter-lignes et inter-tables

Une contrainte `CHECK` Oracle ne peut pas rechercher d'autres lignes ou lire une
autre table. Les règles suivantes seront donc implémentées dans les classes C++
avec des requêtes préparées :

- absence de chevauchement entre deux cours de la même salle ;
- exclusion du cours courant pendant une modification ;
- `NB_STAGIAIRES <= SALLE.CAPACITE` ;
- interdiction d'utiliser une salle `MAINTENANCE` ou `INACTIVE` ;
- proposition de salles disponibles et de capacité suffisante.

La contrainte FK sans `ON DELETE CASCADE` garantit que la base ne peut pas laisser
un cours orphelin.
