# Audit final de conformité — CentreFormation

Audit réalisé sur le code, les scripts et l'historique Git du dépôt. Légende :

- **PASS** : exigence présente avec preuve directe ;
- **PARTIAL** : présente mais une vérification ou une partie reste à faire ;
- **FAIL** : absente ou non conforme.

## Résumé

| Domaine | PASS | PARTIAL | FAIL |
|---|---:|---:|---:|
| Périmètre et technologies | 5 | 0 | 0 |
| Conception et Oracle | 12 | 0 | 0 |
| CRUD et validation | 12 | 0 | 0 |
| Architecture et sécurité | 12 | 0 | 0 |
| Fonctionnalités avancées | 10 | 0 | 0 |
| GUI, Git et documentation | 10 | 1 | 0 |
| **Total** | **61** | **1** | **0** |

Les validations runtime des phases 1 à 7 ont été confirmées manuellement. La
check-list `FINAL_TESTS.md` reste à cocher une dernière fois sur la machine de
soutenance ; elle ne remplace pas les preuves de code ci-dessous.

## 1. Périmètre et technologies

| Exigence | Implémentation | Preuve | Statut | Action restante |
|---|---|---|---|---|
| Application desktop Qt/C++ | Exécutable C++ Qt Widgets | `CMakeLists.txt`, `main.cpp` | PASS | aucune |
| Qt 6.11.2 / C++17 / CMake | Qt 6 requis, C++17 obligatoire | `CMakeLists.txt` | PASS | sélectionner le bon kit à la soutenance |
| Oracle via Qt SQL et QOCI | Easy Connect vers FREEPDB1 | `database/databaseconnection.cpp` | PASS | Oracle doit être démarré |
| Exactement deux modules métier | Cours et Salles ; dashboard transversal | `entities/`, `ui/`, `README.md` | PASS | aucune |
| PDF comme seul format documentaire | QPdfWriter seulement, aucun Word/Excel/CSV | `services/pdfservice.cpp`, recherche dépôt | PASS | aucune |

## 2. Conception et Oracle

| Exigence | Implémentation | Preuve | Statut | Action restante |
|---|---|---|---|---|
| MCD complet | Deux entités, attributs, association, cardinalités et identifiants | `docs/MCD.md` | PASS | aucune |
| MLD complet | Deux relations, PK, FK obligatoire et règle de suppression | `docs/MLD.md` | PASS | aucune |
| MPD Oracle complet | Types, défauts, contraintes nommées et index | `docs/MPD.md`, `sql/schema.sql` | PASS | aucune |
| SALLE créée avant COURS | Ordre correct du script | `sql/schema.sql` | PASS | aucune |
| PK SALLE | `PK_SALLE(ID_SALLE)` identity | `sql/schema.sql` | PASS | aucune |
| PK COURS | `PK_COURS(ID_COURS)` identity | `sql/schema.sql` | PASS | aucune |
| FK Cours → Salle | `FK_COURS_SALLE`, ID obligatoire | `sql/schema.sql` | PASS | aucune |
| Intégrité SALLE | UNIQUE, NOT NULL et cinq CHECK | `sql/schema.sql` | PASS | aucune |
| Intégrité COURS | NOT NULL et sept CHECK | `sql/schema.sql` | PASS | aucune |
| Dates/heures/stagiaires contrôlés | Dates ordonnées, regex HH:mm, ordre journalier, borne 0..9999 | `sql/schema.sql`, `Cours::validationError()` | PASS | aucune |
| Suppression référencée protégée | FK sans cascade + message ORA-02292 | `sql/schema.sql`, `Salle::supprimer()`, `friendlyDatabaseError()` | PASS | aucune |
| Index valides et cohérents | Salle/période, niveau et titre après création des tables | `sql/schema.sql` | PASS | aucune |

## 3. CRUD et validation

| Exigence | Implémentation | Preuve | Statut | Action restante |
|---|---|---|---|---|
| Ajouter Cours | INSERT préparé après validations métier | `Cours::ajouter()`, `CoursPage::ajouterCours()` | PASS | aucune |
| Afficher Cours | SELECT joint à SALLE, table rechargée | `Cours::rechercher()`, `CoursPage::actualiserTable()` | PASS | aucune |
| Modifier Cours | UPDATE préparé, ID et auto-conflit gérés | `Cours::modifier()` | PASS | aucune |
| Supprimer Cours | DELETE préparé avec confirmation GUI | `Cours::supprimer()`, `CoursPage::supprimerCours()` | PASS | aucune |
| Ajouter Salle | INSERT préparé et validation C++ | `Salle::ajouter()` | PASS | aucune |
| Afficher Salle | SELECT préparé et modèle Qt | `Salle::rechercher()`, `SallesPage::actualiserTable()` | PASS | aucune |
| Modifier Salle | UPDATE préparé avec contrôle de ligne | `Salle::modifier()` | PASS | aucune |
| Supprimer Salle | DELETE préparé, confirmation et protection FK | `Salle::supprimer()`, `SallesPage::supprimerSalle()` | PASS | aucune |
| Validation Cours en C++ | titre, description, niveau, dates, heures, stagiaires, salle | `Cours::validationError()`, `planningValidationError()` | PASS | aucune |
| Validation Salle en C++ | nom, capacité, type, étage, équipement, statut | `Salle::validationError()` | PASS | aucune |
| Messages Oracle conviviaux | Mapping des violations principales | fonctions `friendlyDatabaseError()` | PASS | aucune |
| Rafraîchissement après CRUD | table, formulaire, signal statistiques | handlers des deux pages | PASS | aucune |

## 4. Architecture et sécurité

| Exigence | Implémentation | Preuve | Statut | Action restante |
|---|---|---|---|---|
| Une seule connexion | Un seul `addDatabase`, connexion nommée partagée | `DatabaseConnection`, recherche `addDatabase` | PASS | aucune |
| Aucun fallback de SGBD | Seul le pilote QOCI apparaît | `database/databaseconnection.cpp`, recherche dépôt | PASS | aucune |
| Mot de passe non versionné | Variable d'environnement uniquement | `.gitignore`, `DatabaseConnection::open()` | PASS | définir localement la variable |
| Requêtes préparées | Tous les QSqlQuery passent par `prepare()` | `entities/*.cpp`, `services/statisticsservice.cpp` | PASS | aucune |
| Valeurs liées | Toutes les valeurs utilisateur passent par `bindValue()` | `entities/cours.cpp`, `entities/salle.cpp` | PASS | aucune |
| Aucun SQL dans MainWindow | Navigation et signaux uniquement | `mainwindow.cpp` | PASS | aucune |
| Aucun SQL dans les pages | Aucune inclusion QSqlQuery ni texte SQL | `ui/*.cpp` | PASS | aucune |
| SQL métier hors GUI | CRUD/recherche dans entités, agrégations dans service | `entities/`, `services/statisticsservice.cpp` | PASS | aucune |
| PdfService sans SQL | Reçoit des objets déjà chargés | `services/pdfservice.cpp` | PASS | aucune |
| Tri sécurisé | enums converties par whitelist, jamais par saisie libre | `coursSortColumn()`, `salleSortColumn()` | PASS | aucune |
| Workaround QOCI reste paramétré | QByteArray UTF-8 + CAST_TO_VARCHAR2, toujours prepare/bind | `entities/cours.cpp`, `docs/DEFENSE.md` | PASS | aucune |
| Propriété mémoire Qt | modèles/widgets parentés, objets SQL/PDF temporaires sur pile | constructeurs UI et services | PASS | aucune |

## 5. Cinq fonctionnalités avancées — Cours

Le CRUD n'est pas compté. Recherche et tri sont séparés car leurs buts et leurs
mécanismes sont distincts.

| # | Fonctionnalité | Preuve réelle | Statut | Action restante |
|---:|---|---|---|---|
| 1 | Recherche multicritère combinée : titre, niveau, salle, date | `Cours::Recherche`, `Cours::rechercher()`, filtres `CoursPage` | PASS | aucune |
| 2 | Tri : titre, date début, stagiaires ; ASC/DESC | enums et whitelist `coursSortColumn()` | PASS | aucune |
| 3 | Affectation intelligente : conflit, capacité, statut, salles adaptées | `verifierAbsenceConflit()`, `verifierSalleAffectable()`, `chargerSallesAdaptees()` | PASS | aucune |
| 4 | Statistiques graphiques dynamiques | niveau, mois, moyenne, total, utilisation | `StatisticsService`, `StatisticsPage` | PASS | aucune |
| 5 | Fiche PDF Cours personnalisée | sélection, données du cours, QTextDocument/QPdfWriter | `PdfService::genererFicheCours()` | PASS | aucune |

## 6. Cinq fonctionnalités avancées — Salles

| # | Fonctionnalité | Preuve réelle | Statut | Action restante |
|---:|---|---|---|---|
| 1 | Recherche multicritère : nom, type, capacité, statut | `Salle::Recherche`, `Salle::rechercher()` | PASS | aucune |
| 2 | Tri : nom, capacité, étage ; ASC/DESC | enums et whitelist `salleSortColumn()` | PASS | aucune |
| 3 | Gestion de disponibilité/statut | statuts éditables, domaines Oracle, affectation refusée hors AVAILABLE | `Salle`, `Cours::verifierSalleAffectable()`, `CK_SALLE_STATUT` | PASS | aucune |
| 4 | Statistiques d'inventaire/utilisation | type, statut, capacité moyenne, cours par salle | `StatisticsService::charger()` | PASS | aucune |
| 5 | Fiche PDF Salle personnalisée | sélection, caractéristiques et équipement | `PdfService::genererFicheSalle()` | PASS | aucune |

## 7. Recherche et tri détaillés

| Module | Recherche combinable | Tri whitelist | Sens | Statut |
|---|---|---|---|---|
| Cours | titre, niveau, salle, date incluse dans la période | titre, date début, nombre stagiaires | croissant/décroissant | PASS |
| Salles | nom, type, capacité minimale, statut | nom, capacité, étage | croissant/décroissant | PASS |

Les chaînes dynamiques du `WHERE` sont des fragments internes contrôlés ; les
valeurs actives sont liées. Le `ORDER BY` reçoit exclusivement une colonne et une
direction issues d'énumérations.

## 8. Statistiques et rafraîchissement

| Exigence | Preuve | Statut |
|---|---|---|
| Statistiques Cours et Salles | cinq requêtes d'agrégation + quatre KPI | PASS |
| Graphiques Qt Graphs | barres et anneau, séries remplacées à chaque chargement | PASS |
| Données Oracle non codées en dur | `StatisticsService::charger()` | PASS |
| Actualisation après Salle CRUD | `SallesPage::donneesModifiees` connecté à `StatisticsPage::actualiser` | PASS |
| Actualisation après Cours CRUD | `CoursPage::donneesModifiees` connecté au même slot | PASS |
| Actualisation à l'ouverture | `QStackedWidget::currentChanged` appelle `actualiser()` | PASS |

Trace exacte :

```text
ajouter/modifier/supprimer réussit
→ la page recharge son tableau
→ emit donneesModifiees()
→ connexion signal/slot dans MainWindow
→ StatisticsPage::actualiser()
→ StatisticsService::charger()
→ QSqlQuery sur DatabaseConnection::database()
→ Oracle
→ KPI et séries Qt Graphs actualisés
```

## 9. Audit PDF

| Exigence | Preuve | Statut |
|---|---|---|
| PDF seul | filtre `*.pdf`, aucun autre moteur documentaire | PASS |
| Personnalisé | objet sélectionné injecté champ par champ | PASS |
| Pas une capture | QTextDocument dessiné dans QPdfWriter | PASS |
| Cours et Salle | deux méthodes dédiées | PASS |
| Long texte | HTML échappé, `word-wrap`, pagination QTextDocument | PASS |
| Accents français | chaînes Unicode QString et document UTF-8 | PASS |
| Écriture sûre | QSaveFile, contrôle commit/existence/taille | PASS |

## 10. GUI, Git et documentation

| Exigence | Implémentation | Preuve | Statut | Action restante |
|---|---|---|---|---|
| Navigation par conteneur | sidebar + QStackedWidget | `mainwindow.cpp` | PASS | aucune |
| Ergonomie et fluidité | layouts, tooltips, confirmations, messages, raccourcis | `ui/`, `mainwindow.cpp` | PASS | aucune |
| Lisibilité | palette Fusion claire et QSS centralisée | `main.cpp`, `resources/styles/app.qss` | PASS | aucune |
| Tableaux lisibles | QTableView, colonnes, étirement, sélection par ligne | pages et `.ui` | PASS | aucune |
| Git initialisé | branche main et historique conservé | `.git`, `git log` | PASS | aucune |
| Commits réguliers | commits distincts des phases 1 à 7 | `git log --oneline` | PASS | commit Phase 8 après revue |
| Artefacts ignorés | build, Qt Creator, binaires, secrets et PDF locaux | `.gitignore` | PASS | aucune |
| README complet | installation, architecture, fonctions et exécution | `README.md` | PASS | captures optionnelles |
| Conception cohérente | MCD/MLD/MPD alignés sur schema.sql | `docs/` | PASS | aucune |
| Préparation jury | présentation, 50 Q/R, démonstration et tests | `docs/DEFENSE.md`, `DEMO.md`, `FINAL_TESTS.md` | PASS | répéter la démonstration |
| Capacité de l'étudiant à défendre ses choix | supports simples et réponses préparées, mais l'aisance orale ne peut pas être prouvée par le dépôt | `docs/DEFENSE.md`, `docs/DEMO.md` | PARTIAL | répéter à voix haute et répondre sans lire |

## Limites connues non bloquantes

- La connexion cible volontairement l'environnement local imposé
  `localhost:1521/FREEPDB1` et l'utilisateur `training_center`.
- Le workaround de liaison texte est spécifique au comportement observé avec le
  kit Qt 6.11.2 / MinGW / QOCI du projet ; il n'est pas présenté comme universel.
- Le projet n'inclut pas de framework de tests automatisés ; la recette universitaire
  est couverte par `FINAL_TESTS.md` et les validations runtime successives.
- Les captures d'écran restent optionnelles et ne sont pas versionnées afin de ne
  pas polluer la remise.

## Build final

**BUILD PASS** en configuration Release avec Qt 6.11.2 MinGW 64-bit :

```text
CMake  : configuration et génération réussies
Qt     : MOC, UIC, RCC et qmlimportscanner réussis
C++    : 17/17 étapes Ninja réussies
Lien   : CentreFormation.exe généré
```

La détection facultative des en-têtes Vulkan a indiqué leur absence, sans erreur
de configuration ni de compilation ; le projet ne dépend pas de Vulkan.

## Conclusion d'audit

Aucune exigence universitaire obligatoire n'est absente dans le code audité. Le
projet possède bien deux modules, les deux CRUD, dix fonctionnalités avancées
défendables, la conception Oracle, l'architecture en couches, la sécurité des
requêtes, les statistiques dynamiques, les PDF personnalisés et un historique Git
par phases. La seule mention PARTIAL concerne l'aisance orale, impossible à
certifier par le code. Avant la remise, il reste à répéter la soutenance et à
exécuter la recette manuelle finale sur la machine utilisée pour la présentation.
