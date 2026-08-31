# CentreFormation

## Description

CentreFormation est une application de bureau universitaire pour gérer les cours
et les salles d'un centre de formation. Elle utilise une interface Qt Widgets et
une base Oracle accessible avec le pilote QOCI. Les deux modules métier du projet
sont exclusivement **Cours** et **Salles**.

## Modules

- **Cours** : planification, affectation à une salle et suivi des stagiaires.
- **Salles** : capacité, type, étage, équipement et disponibilité.

## Technologies

- Qt 6.11.2
- C++17
- Qt Widgets
- Qt Graphs
- Qt SQL
- Oracle AI Database 26ai Free
- QOCI
- CMake
- Git

## Fonctionnalités

### Cours

- CRUD complet : ajouter, afficher, modifier et supprimer ;
- recherche combinée par titre, niveau, salle et date ;
- tri par titre, date de début ou nombre de stagiaires, croissant ou décroissant ;
- détection des conflits de créneaux dans une même salle ;
- contrôle de la capacité et du statut de la salle ;
- proposition de salles adaptées au créneau et au nombre de stagiaires ;
- statistiques Oracle avec graphiques actualisés automatiquement ;
- génération d'une fiche PDF personnalisée.

### Salles

- CRUD complet : ajouter, afficher, modifier et supprimer ;
- recherche combinée par nom, type, capacité minimale et statut ;
- tri par nom, capacité ou étage, croissant ou décroissant ;
- gestion des statuts Disponible, Maintenance et Inactive ;
- protection contre la suppression d'une salle utilisée par un cours ;
- statistiques de répartition et d'utilisation actualisées automatiquement ;
- génération d'une fiche PDF personnalisée.

## Architecture

```text
GUI Qt Widgets (MainWindow et pages)
              |
              v
Entités / services C++ (Cours, Salle, StatisticsService, PdfService)
              |
              v
QSqlQuery préparées + bindValue()
              |
              v
DatabaseConnection partagé (QOCI)
              |
              v
Oracle AI Database 26ai Free
```

- `MainWindow` coordonne la navigation et les signaux de rafraîchissement.
- `CoursPage`, `SallesPage` et `StatisticsPage` ne contiennent aucune requête SQL.
- `Cours` et `Salle` portent les validations et les opérations de base de données.
- `StatisticsService` calcule les indicateurs depuis Oracle.
- `PdfService` reçoit des objets déjà chargés et ne contient aucun SQL.
- `DatabaseConnection` crée et expose l'unique connexion nommée de l'application.

## Installation

Pré-requis :

- Qt 6.11.2 MinGW 64-bit avec Widgets, SQL, QML, Quick, QuickWidgets et Graphs ;
- pilote QOCI fonctionnel pour ce kit Qt ;
- Oracle AI Database 26ai Free avec le service `FREEPDB1` accessible sur
  `localhost:1521` ;
- CMake et Ninja fournis par Qt Creator.

## Configuration Oracle

1. Créer ou utiliser l'utilisateur Oracle `training_center` dans `FREEPDB1`.
2. Se connecter avec SQL*Plus à ce schéma.
3. Exécuter `@sql/schema.sql`.
4. Exécuter une seule fois `@sql/seed.sql` pour charger les données de démonstration.

En cas d'installation partielle ratée, `sql/cleanup_failed_schema.sql` supprime
les deux tables avant une réinstallation propre. Ce script détruit leurs données
et ne doit donc pas être utilisé sur une base à conserver.

## Variable d'environnement

Le mot de passe Oracle n'est jamais stocké dans le dépôt. Définir dans
**Qt Creator > Projects > Run > Environment** :

```text
TRAINING_CENTER_DB_PASSWORD=<votre mot de passe Oracle>
```

Ne pas écrire la vraie valeur dans un fichier suivi par Git.

## Build

Dans Qt Creator :

1. ouvrir `CMakeLists.txt` ;
2. choisir le kit **Desktop Qt 6.11.2 MinGW 64-bit** ;
3. exécuter **Build > Run CMake** ;
4. exécuter **Build > Rebuild Project**.

En ligne de commande, avec les outils Qt dans le `PATH` :

```powershell
cmake -S . -B build-final -G Ninja -DCMAKE_PREFIX_PATH=D:/Qt/6.11.2/mingw_64
cmake --build build-final
```

## Exécution

Vérifier qu'Oracle et son listener sont démarrés, que la variable
`TRAINING_CENTER_DB_PASSWORD` est définie dans l'environnement d'exécution, puis
lancer la cible `CentreFormation`. L'application s'arrête avec un message clair
si QOCI ou la connexion Oracle est indisponible.

## Scripts de base de données

- `sql/schema.sql` : tables, PK, FK, contraintes CHECK et index ;
- `sql/seed.sql` : 10 salles et 18 cours de démonstration ;
- `sql/cleanup_failed_schema.sql` : nettoyage volontaire d'un schéma partiel.

## Structure du projet

```text
database/   connexion Oracle partagée
entities/   entités et logique SQL Cours/Salle
services/   statistiques et génération PDF
ui/         pages Qt Widgets et composant de graphiques
resources/  feuille de style et ressources Qt
sql/        création, données initiales et nettoyage Oracle
docs/       conception, audit, préparation jury et tests finaux
```

## Captures d'écran

Emplacements conseillés avant la remise, sans obligation de les versionner :

- `[à ajouter]` tableau de bord ;
- `[à ajouter]` gestion des cours ;
- `[à ajouter]` gestion des salles ;
- `[à ajouter]` exemples de fiches PDF.

## Documentation de soutenance

- [MCD](docs/MCD.md), [MLD](docs/MLD.md) et [MPD](docs/MPD.md) ;
- [préparation de la soutenance](docs/DEFENSE.md) ;
- [scénario de démonstration](docs/DEMO.md) ;
- [check-list de tests finaux](docs/FINAL_TESTS.md) ;
- [audit de conformité](docs/RUBRIC_AUDIT.md).
