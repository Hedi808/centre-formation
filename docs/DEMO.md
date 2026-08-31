# Démonstration finale — 7 à 10 minutes

## Préparation

- Démarrer Oracle et vérifier le listener sur `localhost:1521/FREEPDB1`.
- Vérifier `TRAINING_CENTER_DB_PASSWORD` dans l'environnement Run de Qt Creator.
- Construire avec le kit Qt 6.11.2 MinGW 64-bit.
- Préparer un dossier vide pour les deux PDF.
- Si `JURY-A01` existe déjà, supprimer d'abord son cours puis sa salle.

Les données ci-dessous utilisent une date éloignée pour éviter les conflits avec
les données initiales :

```text
Salle :
Nom          JURY-A01
Capacité     12
Type         Salle de classe
Étage        1
Équipement   Vidéoprojecteur, tableau blanc, accès Wi-Fi
Statut       Disponible

Cours :
Titre        Démonstration Qt
Description  Cours temporaire créé devant le jury pour valider le flux complet.
Niveau       Débutant
Date début   15/06/2030
Date fin     15/06/2030
Heure début  09:00
Heure fin    11:00
Stagiaires   10
Salle        JURY-A01
```

## Déroulement chronométré

### 0:00–0:40 — Lancement et architecture

1. Lancer `CentreFormation` depuis Qt Creator.
2. Montrer l'indicateur « Base de données : Connectée ».
3. Expliquer en une phrase : GUI → entités/services → connexion QOCI partagée → Oracle.
4. Montrer la navigation latérale par `QStackedWidget`.

### 0:40–1:20 — Tableau de bord

1. Montrer les quatre KPI.
2. Montrer les graphiques par niveau, mois, type, statut et utilisation des salles.
3. Noter mentalement les valeurs « Total salles » et « Total cours ».

### 1:20–2:40 — Salle CRUD, recherche et tri

1. Ouvrir **Salles** et créer `JURY-A01` avec les données ci-dessus.
2. Vérifier que la ligne apparaît immédiatement.
3. Rechercher `JURY`, type Classe, capacité minimale 10 et statut Disponible.
4. Trier par capacité décroissante, puis réinitialiser les filtres.
5. Sélectionner la salle, remplacer l'équipement par
   `Vidéoprojecteur, tableau interactif, accès Wi-Fi`, puis modifier.
6. Revenir au dashboard : « Total salles » doit avoir augmenté de 1.

### 2:40–4:10 — Cours CRUD et relation

1. Ouvrir **Cours** et saisir le cours `Démonstration Qt`.
2. Montrer que la combo affiche le nom et la capacité de `JURY-A01`.
3. Cliquer **Salles adaptées** : `JURY-A01` doit rester proposée.
4. Ajouter le cours puis montrer la salle par son nom dans le tableau.
5. Rechercher par titre `Démonstration`, niveau Débutant, salle `JURY-A01` et
   date 15/06/2030.
6. Trier par nombre de stagiaires décroissant, puis réinitialiser.
7. Sélectionner la ligne, modifier la description et enregistrer.

### 4:10–5:20 — Règles métier

1. **Capacité** : vider le formulaire, reprendre le même créneau dans `JURY-A01`,
   saisir 13 stagiaires et tenter l'ajout. Montrer le refus de capacité.
2. **Conflit** : saisir 8 stagiaires et le créneau 10:00–12:00 le 15/06/2030.
   Montrer « Cette salle est déjà occupée pendant ce créneau. »
3. **Statut** : dans Salles, passer temporairement `JURY-A01` en Maintenance.
   Dans Cours, tenter un nouveau cours le 16/06/2030 ; montrer le refus.
4. Remettre `JURY-A01` en Disponible pour la suite.

### 5:20–6:10 — Statistiques dynamiques

1. Revenir au dashboard.
2. Montrer que Total salles et Total cours ont changé sans redémarrage.
3. Montrer `JURY-A01` dans l'utilisation des salles avec un cours.
4. Expliquer le signal `donneesModifiees()` et la relecture Oracle.

### 6:10–7:20 — PDF uniquement

1. Dans Salles, sélectionner `JURY-A01`, cliquer **PDF** et enregistrer
   `Salle_JURY-A01.pdf`.
2. Dans Cours, sélectionner `Démonstration Qt`, générer
   `Cours_Demonstration_Qt.pdf`.
3. Ouvrir rapidement les fichiers : en-tête, données personnalisées, accents,
   date de génération et pagination.
4. Préciser qu'il s'agit de texte mis en page par `QPdfWriter`, pas d'une capture.

### 7:20–8:10 — Intégrité référentielle

1. Essayer de supprimer `JURY-A01` alors que le cours la référence.
2. Montrer le refus clair de la FK.
3. Supprimer d'abord `Démonstration Qt`, puis supprimer `JURY-A01`.
4. Revenir au dashboard et vérifier le retour des deux totaux initiaux.

### 8:10–9:00 — Git et conclusion

1. Montrer brièvement `git log --oneline --decorate -15`.
2. Citer les commits par phase : schéma, CRUD, métier, statistiques, PDF, UI, audit.
3. Conclure avec les trois idées fortes : séparation des responsabilités,
   intégrité Oracle et automatisation des mises à jour.

## Nettoyage

Après la démonstration, vérifier que le cours temporaire a été supprimé avant la
salle. Les PDF peuvent être effacés du dossier de démonstration ; ils ne font pas
partie du dépôt Git.
