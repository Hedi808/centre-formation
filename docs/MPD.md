# MPD Oracle — CentreFormation

Le MPD cible Oracle AI Database 26ai Free dans le schéma `TRAINING_CENTER`.
Le script exécutable est [`../sql/schema.sql`](../sql/schema.sql).

## Table SALLE

| Colonne | Type Oracle | Contraintes principales |
|---|---|---|
| `ID_SALLE` | `NUMBER(10)` identity | PK |
| `NOM` | `VARCHAR2(80 CHAR)` | NOT NULL, UNIQUE, longueur minimale 2 |
| `CAPACITE` | `NUMBER(4)` | 1 à 9999 |
| `TYPE_SALLE` | `VARCHAR2(20 CHAR)` | CLASSE, INFORMATIQUE, LABORATOIRE ou CONFERENCE |
| `ETAGE` | `NUMBER(2)` | -2 à 20 |
| `EQUIPEMENT` | `VARCHAR2(500 CHAR)` | facultatif |
| `STATUT` | `VARCHAR2(20 CHAR)` | AVAILABLE, MAINTENANCE ou INACTIVE |
| `CREATED_AT` | `TIMESTAMP(0)` | valeur par défaut `SYSTIMESTAMP` |
| `UPDATED_AT` | `TIMESTAMP(0)` | mis à jour par la classe C++ |

## Table COURS

| Colonne | Type Oracle | Contraintes principales |
|---|---|---|
| `ID_COURS` | `NUMBER(10)` identity | PK |
| `TITRE` | `VARCHAR2(150 CHAR)` | NOT NULL, longueur minimale 2 |
| `DESCRIPTION` | `VARCHAR2(1000 CHAR)` | facultatif |
| `NIVEAU` | `VARCHAR2(20 CHAR)` | DEBUTANT, INTERMEDIAIRE ou AVANCE |
| `DATE_DEBUT` | `DATE` | date sans composante horaire |
| `DATE_FIN` | `DATE` | supérieure ou égale à la date de début |
| `HEURE_DEBUT` | `VARCHAR2(5 CHAR)` | format `HH:mm` contrôlé |
| `HEURE_FIN` | `VARCHAR2(5 CHAR)` | format `HH:mm` contrôlé |
| `NB_STAGIAIRES` | `NUMBER(4)` | 0 à 9999 |
| `ID_SALLE` | `NUMBER(10)` | FK obligatoire vers `SALLE.ID_SALLE` |
| `CREATED_AT` | `TIMESTAMP(0)` | valeur par défaut `SYSTIMESTAMP` |
| `UPDATED_AT` | `TIMESTAMP(0)` | mis à jour par la classe C++ |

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

