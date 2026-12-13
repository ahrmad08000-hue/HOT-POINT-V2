# Coordination des sessions — production de POINT CHAUD

> À lire avant de commencer et à chaque reprise. Ce document attribue les systèmes, les dossiers et les responsabilités. **La cible est le jeu complet V1** ; les tâches Txx sont des lots de production et d'intégration, pas des jalons pour livrer un prototype.

## 1. Sources de vérité et priorité

- `GAME_DESIGN.md` contient les règles actuelles du jeu, y compris les décisions les plus récentes du créateur.
- `PRODUCTION.md` est le plan de production du jeu complet ; les tâches Txx sont des lots d'intégration et non des étapes de prototype.
- `ARCHITECTURE.md` décrit les contrats techniques, `STYLE.md` la direction visuelle, `AGENTS.md` les règles de travail.
- Les fiches `TASKS/` expliquent comment construire et tester les systèmes. Elles ne peuvent pas remplacer ni contredire une règle actuelle des documents centraux.
- En cas de divergence, la décision la plus récente explicitement validée par le créateur prévaut. Corriger les fiches concernées avant de continuer ; ne pas maintenir simultanément une ancienne et une nouvelle version d'une règle.
- Les journaux sont des archives de travail, pas des sources de règles. Une décision historique n'est plus en vigueur si le document central la remplace.

## 2. Mode de production

Le jeu complet est construit directement, avec ses systèmes définitifs : serveurs dédiés, matchmaking, profil persistant, monde, véhicules, personnages, combats, criminalité, police, commerces, grands coups, interface, voix et déploiement. Les systèmes sont développés et intégrés par lots, mais aucun lot ne constitue une version de jeu volontairement amputée.

Les cartes de test, bots, scénarios automatiques, bancs de conduite et builds de validation sont des outils d'ingénierie. Ils ne sont pas des prototypes livrables et ne justifient pas de reporter une fonction prévue pour la V1.

Ordre de construction : respecter les dépendances techniques et les contrats entre systèmes. Les responsables peuvent travailler en parallèle sur des dossiers distincts. L'intégration se fait régulièrement sur un serveur dédié et une configuration représentative de la partie complète.

## 3. Cycle de chaque tâche

1. **Cadrer** : lire `GAME_DESIGN.md`, `ARCHITECTURE.md`, `STYLE.md` et les fiches liées ; identifier les dépendances et le propriétaire des fichiers.
2. **Étudier** : choisir une méthode adaptée, examiner les solutions existantes et documenter les risques avant d'implémenter.
3. **Planifier** : mettre à jour la fiche de tâche avec le périmètre V1, les données, les interfaces, les fichiers concernés, les scénarios de test et les critères de fin.
4. **Construire** : implémenter le parcours complet du système, y compris erreurs, interruptions, reconnexion, sauvegarde et intégration réseau lorsque pertinent.
5. **Vérifier** : compiler, lancer les tests automatiques, tests réseau, serveur dédié, intégration, sécurité et mesures de charge nécessaires au système.
6. **Essayer** : organiser les essais du créateur lorsque le système touche aux sensations ou à l'expérience ; intégrer les retours.
7. **Clore** : mettre la fiche, les données, les références et le journal à jour. Une tâche n'est terminée que lorsque ses critères de fin sont prouvés.

Une compilation réussie ou un test unitaire vert ne suffit pas à déclarer un système terminé. Le rapport indique les tests exécutés, leurs résultats, les mesures, les éléments restant à faire et les dépendances.

## 4. Responsabilités et propriété des dossiers

Un dossier a un responsable. Toute session qui doit modifier le travail d'une autre session demande d'abord à son propriétaire ou à la coordinatrice. Les interfaces communes sont documentées et convenues avant l'intégration.

| Session / responsable | Périmètre | Dossiers principaux |
| --- | --- | --- |
| **Conduite** | Véhicules jouables, conduite, caméras, effets, sons et outils d'essai | `Source/HotPoint/Vehicles/` (hors dossiers d'Ibrahim), `Plugins/DriftVehicleKit/`, `Plugins/DVKPresentation/`, CSV de conduite, `Tools/conduite/`, `Tools/dvk/` |
| **Carrosseries** | Modèles 3D des véhicules et correspondances de carrosserie | `Content/Vehicules/Carrosseries/`, `Data/Carrosseries.csv`, outils et dossiers de préparation associés |
| **Ville neuve / carte** | Carte, géométrie, routes, placements, repères et fonctions du monde | `Tools/ville_neuve/`, `Data/VilleNeuve/` (sauf `Cassables.csv`), `Content/VilleNeuve/`, `Source/HotPoint/VilleNeuve/` (sauf `Casse*`) |
| **Civils** | Piétons, objets portés, réactions, circulation civile | `Tools/pnj/`, `Data/PNJ/`, `Content/PNJ/`, fiche et code propres au système civils |
| **Casse** | Objets destructibles de la ville | `Source/HotPoint/VilleNeuve/Casse*`, `Data/VilleNeuve/Cassables.csv` |
| **Personnages joueurs** | Apparence, tenue, peau, corpulence, cheveux, barbe et assemblage | `Tools/personnages/`, `Data/Personnages/`, `Source/HotPoint/Personnages/`, fiches TP1 |
| **Ressources** | Inventaire et préparation des ressources candidates | `Saved/Claude/Ressources/` (hors Git), fiches de ressources |
| **Documents** | Sources de vérité et cohérence documentaire | `GAME_DESIGN.md`, `PRODUCTION.md`, `ARCHITECTURE.md`, `STYLE.md`, `AGENTS.md`, `CLAUDE.md`, coordination et licences |
| **Coordination** | Dépendances, arbitrage entre sessions et intégration globale | `TASKS/JEU-COMPLET.md`, `TASKS/SESSIONS-SYSTEME.md`, `TASKS/_CYCLE_COMPLET.md`, `Tools/ville_neuve/enregistrer.py`, configurations partagées |

### Sessions de système

| Session | Périmètre | Dossiers principaux |
| --- | --- | --- |
| **Fouille** | Lieux, points de fouille, alarmes, objectifs et recharges | `Source/HotPoint/Crime/Lieux/`, `Data/Lieux.csv`, `Data/Butin.csv`, `Data/TypesLieux.csv`, `Data/Fouille.csv`, tests T06a |
| **Argent-sac** | Argent, sac, emplacements, coffres et réserves de planque | `Source/HotPoint/Crime/Sac/`, `Data/Sac.csv`, colonnes de sac dans `Data/Joueur.csv`, tests associés |
| **Piste** | Chaleur, signalements, point chaud et vieillissement de piste | `Source/HotPoint/Heat/`, `Data/Signalements.csv`, `Data/Piste.csv`, `Data/Chaleur.csv`, `Data/ChaleurActes.csv`, `Data/Oubli.csv` |
| **Arrestation** | Plaquage, menottes, libération, état détenu et retour en partie | `Source/HotPoint/Prison/`, `Data/Arrestation.csv`, tests T08 |
| **Commissariat** | Équipement police, réapparition, scellés, fourrière et réparation | `Source/HotPoint/Commissariat/`, `Data/Commissariat.csv`, `Data/Commissariat_Points.csv` |
| **Commerces** | Boutiques, employés, nourriture, achats, braquages et horaires | `Source/HotPoint/Ville/Commerces/`, `Data/Commerces.csv`, `Data/Nourriture.csv`, `Content/Commerces/`, horloge commune |
| **Distributeurs** | Distributeurs, forçage et utilisation de cartes volées | `Source/HotPoint/Ville/Distributeurs/`, `Data/Distributeurs.csv`, `Data/Distributeurs_Quartier.csv`, `Content/Distributeurs/` |
| **Banque** | Banque et parcours de braquage | `Source/HotPoint/Ville/Banque/`, `Data/Banque.csv`, `Content/Donnees/DT_Banque`, fiche TB1 |
| **Intérieurs** | Espaces accessibles, repères, portes et intégration des bâtiments | `Tools/interieurs/`, `Data/Interieurs/`, `Content/Interieurs/`, `Source/HotPoint/Ville/Interieurs/` |

### Responsabilités partagées

- **Ibrahim** garde la propriété des dossiers qui lui sont attribués : `Core/`, `Weapons/`, `Police/`, `Net/`, `UI/`, `Vehicles/Degats/` et `Vehicles/Sirene/`. Toute autre session lui demande les changements nécessaires.
- La session de coordination gère les dépendances entre sessions, les fichiers partagés, les interfaces et les créneaux de compilation.
- `Data/Joueur.csv`, `HotPointLigneJoueur.h`, `Config/DefaultGame.ini`, `HotPoint.Build.cs`, les contrats de `Core/` et les outils communs ne sont pas modifiés en parallèle. Leur propriétaire valide les demandes et effectue ou autorise les changements.
- Les tests automatiques ne modifient pas les `.uasset`, `.umap` ni les CSV de données ; les résultats temporaires sont écrits en mémoire ou dans `Saved/`.

## 5. Git, Unreal et environnement

- Avant de commencer, vérifier l'état du dépôt, la branche de travail et les fichiers modifiés par les autres sessions. Ne jamais écraser le travail non commité d'un autre propriétaire.
- Utiliser des commits ciblés avec des chemins précis ; ne pas utiliser `git add -A` ni ajouter des fichiers sans rapport avec la tâche.
- Les fichiers `.uasset` et `.umap` ont un propriétaire unique et sont verrouillés via Git LFS avant modification. Ne pas déverrouiller le travail d'une autre session.
- Plus de limite « un seul Unreal / une seule compilation à la fois » (décision du créateur, 12/11). Ne jamais fermer l'éditeur d'une autre session.
- Toute tâche affectant le multijoueur est testée avec client(s) distant(s) et serveur dédié. Les scénarios de test couvrent latence, perte de paquets, reconnexion et autorité serveur selon le système concerné.
- Une tâche ne démarre pas de dépense, abonnement, location ou création de compte sans l'accord écrit du créateur, conformément à `AGENTS.md` §7.

## 6. Points de validation intégrée

Les points de validation ne sont pas des jalons prototype. Ils vérifient la qualité du jeu complet à mesure que les systèmes s'intègrent.

- **Socle réseau** : client distant, serveur dédié, authentification, ticket de connexion, réplication et reconnexion.
- **Boucle de partie** : deux camps, matchmaking, objectif, braquages, signalements, police, arrestation, extraction et fin de partie.
- **Monde et contenu** : carte complète, véhicules, circulation, civils, commerces, banque, yacht, intérieurs et interactions.
- **Persistance** : profil, progression, équipements, résultats, restauration après déconnexion et redémarrage.
- **Échelle et publication** : population cible, tests de charge, sécurité, télémétrie, déploiement et stabilité.

Les essais du créateur portent sur le jeu intégré et ses sensations. Ils servent à régler et améliorer le produit complet, pas à décider s'il faut abandonner la construction du système.

## 7. Blocage et arrêt

Une session prévient la coordinatrice et documente le blocage lorsqu'une dépendance essentielle manque, qu'une modification affecte un fichier partagé, qu'une compilation ou un test reste en échec après deux approches distinctes, ou qu'un changement dépasse son périmètre. Toute dépense, location, achat, création de compte, publication du dépôt ou suppression de fichiers non suivis nécessite l'accord écrit du créateur selon `AGENTS.md` §7.

Un retour du créateur peut modifier une décision. La nouvelle règle est alors écrite dans `GAME_DESIGN.md` ou le document central approprié ; les fiches qui la contredisent sont harmonisées avant de reprendre.

## 8. Journal et compte rendu

`TASKS/_JOURNAL.md` et les journaux de session consignent l'avancement technique, les commits, les preuves, les problèmes et les décisions historiques. Ils ne remplacent pas les règles centrales.

Un compte rendu doit indiquer : tâches terminées, commits, tests et mesures effectués, intégration vérifiée, points restant à traiter et décision attendue du créateur lorsqu'elle est réellement indispensable.