# Préparation de la soutenance — CentreFormation

## A. Présentation en deux minutes

« CentreFormation est une application de bureau réalisée en C++ avec Qt Widgets.
Elle gère deux modules liés : les salles et les cours. Les données sont conservées
dans Oracle AI Database 26ai Free et l'application s'y connecte avec QOCI.

Chaque module possède un CRUD complet, une recherche multicritère, trois choix de
tri dans les deux sens, des statistiques graphiques et une fiche PDF personnalisée.
Le module Cours ajoute des règles métier : une salle doit exister, être disponible,
avoir une capacité suffisante et être libre pendant le créneau. L'application peut
aussi proposer uniquement les salles adaptées.

L'architecture sépare l'interface, les entités métier, les services et la connexion.
Les boutons appellent les méthodes de `Cours` ou `Salle` ; le SQL reste hors de
l'interface. Les valeurs sont transmises par des requêtes préparées et
`bindValue()`. Une seule connexion Oracle est partagée. Enfin, les graphiques se
rechargent automatiquement après un CRUD et les PDF sont construits avec
`QPdfWriter` et `QPainter`, jamais par capture d'écran. »

## B. Architecture

```text
MainWindow (navigation et coordination)
  ├─ CoursPage ───────> Cours ───────────────┐
  ├─ SallesPage ──────> Salle ───────────────┤
  └─ StatisticsPage ──> StatisticsService ───┼─> DatabaseConnection ─> QOCI ─> Oracle
                        PdfService <──────── objets déjà chargés
```

- La GUI lit les champs, affiche les résultats et appelle les méthodes métier.
- `Cours` et `Salle` valident les objets et exécutent le SQL préparé.
- `StatisticsService` exécute uniquement les agrégations statistiques.
- `PdfService` ne connaît pas la base : il reçoit un `Cours` ou une `Salle`.
- `DatabaseConnection` possède le seul nom de connexion QSqlDatabase.

Cette séparation facilite les tests, évite le SQL derrière les boutons et empêche
`MainWindow` de devenir une classe géante.

## C. MCD, MLD et MPD

- Le **MCD** représente les concepts métier, leurs attributs et cardinalités, sans
  dépendre d'Oracle.
- Le **MLD** transforme la relation en tables logiques avec PK et FK.
- Le **MPD** donne les types Oracle, contraintes nommées et index réellement créés.

Les trois modèles détaillés sont dans `MCD.md`, `MLD.md` et `MPD.md`.

## D. Relation Cours ↔ Salle

Une salle accueille de zéro à plusieurs cours `(0,N)`. Un cours appartient à une
et une seule salle `(1,1)`. Dans Oracle, `COURS.ID_SALLE NOT NULL` référence
`SALLE.ID_SALLE`. Il n'y a pas de `ON DELETE CASCADE` : une salle utilisée ne peut
pas être supprimée accidentellement avec ses cours.

## E. CRUD

Pour chaque ajout ou modification, la page construit un objet métier. L'objet
valide les données, prépare la requête, lie les valeurs, exécute l'opération et
retourne un message clair. En cas de succès, la page recharge son tableau, vide le
formulaire et émet `donneesModifiees()`. La suppression demande une confirmation.
La sélection d'une ligne recharge le formulaire pour modifier ou générer le PDF.

## F. Requêtes préparées

Une requête préparée contient des placeholders comme `:id_salle`. `bindValue()`
transmet séparément la valeur et son type. Cela évite d'assembler directement le
texte fourni par l'utilisateur avec le SQL et protège notamment contre l'injection
SQL. Les colonnes de tri ne peuvent pas être liées ; elles proviennent donc d'une
énumération transformée par une whitelist stricte.

### Workaround QOCI observé dans ce projet

Dans l'environnement précis **Qt 6.11.2 / MinGW / QOCI** du projet, la liaison
normale de certains `QString` du module Cours a produit du texte corrompu avant
l'exécution Oracle. Il s'agit d'un **workaround de compatibilité observé dans cet
environnement**, pas de l'affirmation d'un bug universel de Qt.

Les champs texte concernés sont liés comme `QByteArray` UTF-8, donc via le chemin
RAW du pilote. La requête préparée applique ensuite
`UTL_RAW.CAST_TO_VARCHAR2(:parametre)` pour retrouver le `VARCHAR2` Oracle. Les
valeurs utilisateur restent liées avec `bindValue()` et ne sont jamais concaténées
au SQL. Les dates restent liées comme `QDate` et les heures sont converties au
format fixe `HH:mm` avant leur liaison.

## G. Statistiques

`StatisticsService::charger()` lit Oracle avec des agrégations `COUNT`, `AVG` et
`GROUP BY`. Il fournit quatre KPI et cinq séries de graphiques. Le chemin de mise
à jour est :

```text
CRUD réussi
→ CoursPage/SallesPage émet donneesModifiees()
→ connexion établie dans MainWindow
→ StatisticsPage::actualiser()
→ StatisticsService::charger()
→ requêtes Oracle
→ KPI et graphiques Qt Graphs remplacés
```

`StatisticsPage::actualiser()` est aussi appelée quand le tableau de bord devient
la page active. Aucune valeur statistique n'est codée en dur.

## H. PDF

La page demande d'abord une ligne sélectionnée, puis ouvre un dialogue limité aux
fichiers PDF. `PdfService` reçoit l'objet sélectionné déjà chargé. Il construit un
document HTML échappé avec sections et tableaux, puis le dessine avec
`QTextDocument`, `QPdfWriter` et `QPainter`. Les marges, en-tête, pied de page,
numéros de pages et retours à la ligne sont gérés. Ce n'est pas une capture d'écran.
Le projet ne génère ni Word, ni Excel, ni CSV.

## I. Cinq fonctionnalités avancées par module

| Module | # | Fonctionnalité avancée | Utilité métier |
|---|---:|---|---|
| Cours | 1 | Recherche multicritère combinée | retrouver un cours par titre, niveau, salle et date |
| Cours | 2 | Tri configurable | ordonner par titre, date ou stagiaires dans les deux sens |
| Cours | 3 | Affectation intelligente | vérifier conflit, capacité et statut, puis proposer les salles adaptées |
| Cours | 4 | Statistiques graphiques dynamiques | suivre niveaux, mois, moyenne et volumes |
| Cours | 5 | Fiche PDF personnalisée | produire un document exploitable pour le cours sélectionné |
| Salles | 1 | Recherche multicritère combinée | retrouver une salle par nom, type, capacité et statut |
| Salles | 2 | Tri configurable | ordonner par nom, capacité ou étage dans les deux sens |
| Salles | 3 | Gestion opérationnelle de disponibilité | gérer AVAILABLE/MAINTENANCE/INACTIVE et empêcher une affectation interdite |
| Salles | 4 | Statistiques d'inventaire et d'utilisation | suivre types, statuts, capacité et nombre de cours par salle |
| Salles | 5 | Fiche PDF personnalisée | produire un document exploitable pour la salle sélectionnée |

La recherche et le tri sont comptés séparément car ils répondent à deux besoins et
ont deux implémentations distinctes : prédicats `WHERE` liés d'un côté, whitelist
`ORDER BY` avec direction de l'autre. Le CRUD n'est pas compté.

## J. Git

Git conserve l'historique du code. Le projet a été développé par phases avec des
commits distincts pour l'architecture, le schéma, chaque CRUD, les fonctionnalités
avancées, les statistiques, les PDF et l'interface. Un commit est un instantané
local ; `push` envoie les commits vers un dépôt distant et `pull` récupère puis
intègre les changements distants. Aucun push automatique n'est effectué.

## Questions probables du jury

1. **Pourquoi avoir choisi Cours et Salles ?**  Ce sont deux concepts centraux et
   naturellement liés d'un centre de formation : un cours doit être planifié dans
   une salle adaptée.
2. **Quelle est la relation entre Cours et Salle ?**  Une salle peut accueillir
   0 à N cours ; chaque cours doit appartenir à exactement une salle.
3. **Qu'est-ce qu'un MCD ?**  Une représentation conceptuelle des entités,
   attributs, associations et cardinalités, indépendante du SGBD.
4. **Quelle différence entre MCD, MLD et MPD ?**  Le MCD décrit le métier, le MLD
   les tables logiques et clés, le MPD les types et contraintes Oracle réels.
5. **Quelle est la clé primaire de SALLE ?**  `ID_SALLE`, un `NUMBER(10)` identity.
6. **Quelle est la clé étrangère ?**  `COURS.ID_SALLE` vers `SALLE.ID_SALLE`.
7. **Pourquoi utiliser Oracle ?**  C'est le SGBD imposé et il fournit contraintes,
   transactions, agrégations et intégrité référentielle.
8. **Comment Qt se connecte-t-il à Oracle ?**  Par Qt SQL, le pilote QOCI et
   l'Easy Connect `localhost:1521/FREEPDB1`.
9. **Qu'est-ce que QOCI ?**  Le pilote Qt SQL qui utilise l'interface Oracle OCI.
10. **Pourquoi une seule connexion BD ?**  Pour centraliser la configuration,
    éviter des sessions incohérentes et respecter l'architecture demandée.
11. **Qu'est-ce qu'une requête préparée ?**  Une requête SQL préparée avec des
    placeholders dont les valeurs sont transmises séparément.
12. **Pourquoi utiliser bindValue() ?**  Pour conserver types et valeurs séparés
    du SQL et éviter l'injection par les entrées utilisateur.
13. **Quelle attaque évitent les requêtes préparées ?**  Principalement
    l'injection SQL.
14. **Pourquoi ne pas mettre SQL derrière les boutons ?**  Pour séparer interface
    et métier, réutiliser le code et rendre la maintenance plus sûre.
15. **Comment fonctionne Ajouter Salle ?**  La page crée un objet `Salle`, puis
    `Salle::ajouter()` valide, prépare l'INSERT, lie les champs et l'exécute.
16. **Comment fonctionne Modifier Salle ?**  L'ID vient de la sélection ; la
    méthode valide puis exécute un UPDATE préparé lié par ID.
17. **Comment empêchez-vous une salle en double ?**  Validation Oracle
    `UK_SALLE_NOM` ; ORA-00001 est convertie en message utilisateur.
18. **Pourquoi une salle référencée ne peut-elle pas être supprimée ?**  La FK
    n'a pas de cascade ; Oracle déclenche ORA-02292 et préserve les cours.
19. **Comment fonctionne Ajouter Cours ?**  Après validation, le code contrôle la
    salle et le conflit, puis exécute l'INSERT préparé.
20. **Comment la salle est-elle associée au cours ?**  L'ID stocké comme donnée de
    la combo est lié à `COURS.ID_SALLE` ; le tableau affiche le nom par jointure.
21. **Comment détectez-vous un conflit horaire ?**  Une requête cherche un cours
    de la même salle avec dates et heures qui se chevauchent.
22. **Comment évitez-vous qu'un cours se compare à lui-même ?**  En modification,
    la requête ajoute `C.ID_COURS <> :id_cours`.
23. **Comment vérifiez-vous la capacité ?**  La capacité de la salle est lue et
    comparée à `NB_STAGIAIRES` avant INSERT ou UPDATE.
24. **Comment traitez-vous MAINTENANCE ?**  La salle reste gérable et visible,
    mais toute nouvelle affectation de cours est refusée.
25. **Comment traitez-vous INACTIVE ?**  Comme Maintenance pour l'affectation,
    avec un message spécifique.
26. **Comment trouvez-vous les salles adaptées ?**  Une requête garde les salles
    AVAILABLE, assez grandes et sans cours superposé.
27. **Comment fonctionne la recherche multicritère ?**  Les filtres actifs
    ajoutent des prédicats AND ; toutes les valeurs utilisateur sont liées.
28. **Pourquoi le tri utilise-t-il une whitelist ?**  Un nom de colonne ne peut
    pas être lié ; l'énumération garantit qu'aucun texte utilisateur n'entre dans
    `ORDER BY`.
29. **Comment les statistiques sont-elles calculées ?**  Avec `COUNT`, `AVG`,
    `GROUP BY` et des jointures exécutés par `StatisticsService` sur Oracle.
30. **Comment les graphiques se mettent-ils à jour ?**  Le signal de CRUD appelle
    le slot du dashboard, qui relit Oracle et remplace toutes les séries.
31. **Pourquoi Qt Graphs ?**  C'est un module Qt natif adapté aux graphiques en
    barres et en anneau du dashboard.
32. **Comment le PDF est-il généré ?**  `PdfService` compose le contenu puis le
    peint page par page avec `QPdfWriter` et `QPainter`.
33. **Pourquoi le PDF n'est-il pas un screenshot ?**  Chaque libellé et valeur de
    l'objet est mis en page comme texte vectoriel dans un vrai document.
34. **Pourquoi utiliser QPdfWriter ?**  Il est natif Qt, évite une dépendance
    externe et permet marges, métadonnées et pages.
35. **Comment gérez-vous les erreurs Oracle ?**  Les classes métier journalisent
    le détail technique et retournent un message français adapté à la contrainte.
36. **À quoi servent les CHECK constraints ?**  À refuser en base les domaines,
    formats et bornes invalides même hors de la GUI.
37. **À quoi sert la foreign key ?**  À garantir qu'aucun cours ne référence une
    salle inexistante.
38. **Que fait Git ?**  Il versionne le projet et permet de retrouver chaque phase.
39. **Différence commit, push et pull ?**  Commit enregistre localement, push
    publie, pull récupère et intègre depuis le distant.
40. **Quel problème avez-vous rencontré avec QOCI ?**  Dans cet environnement,
    certaines liaisons QString étaient corrompues ; le projet lie l'UTF-8 en RAW
    et le reconvertit côté Oracle tout en gardant prepare/bindValue.
41. **Pourquoi stocker les heures en `HH:mm` ?**  Le format fixe est lisible,
    contrôlé par regex et son ordre lexical correspond à l'ordre horaire.
42. **Pourquoi lier les dates comme QDate ?**  Cela évite la dépendance au format
    régional affiché et laisse le pilote transmettre une vraie date.
43. **Comment garantissez-vous le rafraîchissement au retour au dashboard ?**  Le
    changement de page appelle explicitement `StatisticsPage::actualiser()`.
44. **Qui possède les modèles et widgets ?**  Qt les détruit avec leur parent ;
    les modèles ont la page pour parent et les objets temporaires sont sur la pile.
45. **Pourquoi ne pas supprimer en cascade ?**  Une suppression de salle ne doit
    pas effacer silencieusement l'historique des cours ; la décision doit être
    explicite.
46. **Les graphiques utilisent-ils des données codées en dur ?**  Non, seules les
    couleurs et traductions sont fixes ; toutes les valeurs viennent d'Oracle.
47. **Pourquoi PDF seulement ?**  Le cahier des charges impose un unique format ;
    le projet n'implémente donc ni Word ni Excel.
48. **Que se passe-t-il sans mot de passe ?**  Le démarrage s'arrête et explique
    comment définir `TRAINING_CENTER_DB_PASSWORD` sans révéler de secret.
49. **Comment une sélection alimente-t-elle le formulaire ?**  La ligne correspond
    au même index dans la liste d'objets chargée, dont les champs remplissent les
    widgets.
50. **Quelle amélioration future serait raisonnable ?**  Ajouter des utilisateurs
    et rôles serait possible, mais ce n'est pas dans le périmètre approuvé des deux
    modules.
