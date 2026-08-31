# Check-list finale de tests manuels

Date : __________  Testeur : __________  Commit : __________

## Démarrage

- [ ] Oracle Database et le listener sont démarrés.
- [ ] `TRAINING_CENTER_DB_PASSWORD` est défini dans l'environnement d'exécution.
- [ ] L'application démarre avec le kit Qt 6.11.2 MinGW 64-bit.
- [ ] L'indicateur Oracle affiche « Connectée ».
- [ ] Aucun message d'erreur ne s'affiche au démarrage.
- [ ] Sans variable de mot de passe, le démarrage échoue avec un message clair.

## Salles

- [ ] La liste affiche les salles Oracle et toutes les colonnes attendues.
- [ ] Ajouter une salle valide actualise immédiatement le tableau.
- [ ] Sélectionner une ligne remplit exactement le formulaire.
- [ ] Modifier la salle actualise la ligne et conserve son ID.
- [ ] Supprimer une salle non référencée fonctionne après confirmation.
- [ ] Un nom déjà existant est rejeté clairement.
- [ ] La suppression d'une salle référencée est rejetée clairement.
- [ ] Un nom de moins de 2 caractères est rejeté.
- [ ] Capacité, étage, type et statut invalides sont empêchés ou rejetés.
- [ ] Équipement de plus de 500 caractères est rejeté par la validation C++.
- [ ] Recherche combinée avec nom + type + capacité + statut fonctionne.
- [ ] Tri par nom fonctionne en ordre croissant et décroissant.
- [ ] Tri par capacité fonctionne en ordre croissant et décroissant.
- [ ] Tri par étage fonctionne en ordre croissant et décroissant.
- [ ] Réinitialiser efface les filtres et restaure le tri initial.
- [ ] PDF sans sélection affiche un message clair.
- [ ] Annuler le dialogue PDF ne crée aucun fichier et aucune erreur.
- [ ] Le PDF sélectionné contient ID, nom, capacité, type, étage, équipement et statut.
- [ ] Un équipement long passe à la ligne sans chevauchement.

## Cours

- [ ] La liste affiche les cours Oracle et le nom de la salle.
- [ ] Ajouter un cours valide actualise immédiatement le tableau.
- [ ] Sélectionner une ligne remplit exactement tous les champs du formulaire.
- [ ] Modifier le cours actualise la ligne et conserve son ID.
- [ ] Supprimer le cours fonctionne après confirmation.
- [ ] Un titre de moins de 2 caractères est rejeté.
- [ ] Les niveaux Oracle restent DEBUTANT, INTERMEDIAIRE ou AVANCE.
- [ ] Une date de fin antérieure à la date de début est rejetée.
- [ ] Sur une même date, une heure de fin non postérieure est rejetée.
- [ ] Le nombre de stagiaires négatif est impossible et les bornes sont contrôlées.
- [ ] La salle sélectionnée existe et son ID est persisté dans `COURS.ID_SALLE`.
- [ ] Recherche combinée titre + niveau + salle + date fonctionne.
- [ ] Tri par titre fonctionne dans les deux sens.
- [ ] Tri par date de début fonctionne dans les deux sens.
- [ ] Tri par nombre de stagiaires fonctionne dans les deux sens.
- [ ] Réinitialiser efface les filtres et restaure le tri initial.
- [ ] Un créneau qui chevauche un cours de la même salle est rejeté.
- [ ] Modifier un cours sans changer son créneau ne crée pas un auto-conflit.
- [ ] Une salle trop petite est rejetée.
- [ ] Une salle MAINTENANCE est rejetée.
- [ ] Une salle INACTIVE est rejetée.
- [ ] **Salles adaptées** ne propose que les salles disponibles, assez grandes et libres.
- [ ] PDF sans sélection affiche un message clair.
- [ ] Annuler le dialogue PDF ne crée aucun fichier et aucune erreur.
- [ ] Le PDF contient toutes les données du cours et le nom de la salle.
- [ ] Une description longue passe à la ligne ou sur une nouvelle page sans chevauchement.

## Statistiques

- [ ] KPI Total cours correspond à Oracle.
- [ ] KPI Total salles correspond à Oracle.
- [ ] KPI Capacité moyenne correspond à Oracle.
- [ ] KPI Moyenne stagiaires correspond à Oracle.
- [ ] Graphique Cours par niveau correspond à Oracle.
- [ ] Graphique Cours par mois correspond à Oracle.
- [ ] Graphique Salles par type correspond à Oracle.
- [ ] Graphique Salles par statut correspond à Oracle.
- [ ] Graphique Utilisation des salles correspond au nombre de cours par salle.
- [ ] Ajouter, modifier ou supprimer une Salle actualise immédiatement le dashboard.
- [ ] Ajouter, modifier ou supprimer un Cours actualise immédiatement le dashboard.
- [ ] Ouvrir le dashboard relit les statistiques même sans CRUD récent.

## PDF et format documentaire

- [ ] Les deux PDF s'ouvrent dans un lecteur standard.
- [ ] Les données correspondent à la ligne sélectionnée et aux données Oracle.
- [ ] Les caractères `é`, `è`, `à`, `ç` et `œ` sont lisibles.
- [ ] Les textes longs ne se chevauchent pas.
- [ ] En-tête, sections, marges, pied et numéros de pages sont visibles.
- [ ] Le contenu est du texte personnalisé et non une capture d'écran.
- [ ] Aucun export Word, Excel ou CSV n'est proposé.

## GUI

- [ ] Navigation Tableau de bord / Cours / Salles fluide.
- [ ] Raccourcis Alt+1, Alt+2 et Alt+3 fonctionnent.
- [ ] Redimensionnement à 1100×700 sans contrôle inaccessible.
- [ ] Redimensionnement plus grand exploite correctement l'espace.
- [ ] Tous les textes restent lisibles même si Windows utilise un thème sombre.
- [ ] Libellés, messages et valeurs affichées sont en français clair.
- [ ] Les tableaux sont lisibles, sélectionnables et non éditables directement.
- [ ] Aucun contrôle ne se chevauche.

## Persistance

- [ ] Créer une donnée temporaire, fermer puis relancer l'application.
- [ ] La donnée temporaire est toujours présente après redémarrage.
- [ ] Supprimer proprement la donnée temporaire après le test.

## Git et remise

- [ ] `git status --short --branch` montre un arbre propre avant la remise.
- [ ] `git log --oneline --decorate -15` contient des commits de phases significatifs.
- [ ] Aucun dossier de build, exécutable, PDF ou capture temporaire n'est suivi.
- [ ] Aucun mot de passe n'est suivi ou documenté.
- [ ] README, MCD, MLD, MPD, DEFENSE, DEMO, FINAL_TESTS et RUBRIC_AUDIT sont présents.
