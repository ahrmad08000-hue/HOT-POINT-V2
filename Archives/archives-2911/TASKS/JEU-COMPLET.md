# POINT CHAUD — Plan du jeu complet

> **Cible de production : la V1 complète.** Le projet ne prévoit ni prototype livrable ni version volontairement réduite. Les tâches listées ci-dessous sont des lots de conception, de développement et d'intégration des systèmes du jeu complet.
>
> La construction peut être progressive et les systèmes sont testés dès qu'ils sont intégrés ; cela ne signifie pas que le périmètre fonctionnel est repoussé ou remplacé par un prototype. Les cartes d'essai, bots, bancs de conduite et scénarios automatiques sont des outils de développement.
>
> **Référence des règles actuelles :** `GAME_DESIGN.md`. En cas de contradiction, la règle récente explicitement validée par le créateur et inscrite dans cette référence prévaut. Les fiches de tâches sont harmonisées ; elles ne créent pas une règle concurrente.

## Objectif du plan

Construire toutes les fonctions prévues pour la V1 : deux camps jouables, parties en ligne, matchmaking, serveurs dédiés, progression et sauvegarde du profil, ville complète, véhicules, personnages, armes, criminalité, PNJ, police, arrestations, commerces, grands coups, intérieurs, interface, communication, sécurité, optimisation et déploiement.

Le jeu est conçu pour 14 joueurs au maximum par partie, dans la configuration actuelle de 7 policiers et 7 voleurs (`GAME_DESIGN.md`). Les systèmes sont conçus pour la partie finale et l'autorité du serveur dès leur création.

## Décisions de gameplay confirmées

- La violence de gameplay est autorisée : menacer, frapper, blesser et tuer des personnages. La représentation visuelle du sang et du gore suit `STYLE.md`.
- Le transport d'otages et les boucliers humains sont des mécaniques autorisées à concevoir et intégrer.
- Les drogues et médicaments réels peuvent être représentés dans le jeu.
- Les voitures de circulation sont des voitures particulières légères pilotées par l'IA : elles ne sont ni volables ni conduisibles par les joueurs. Les bus, camions et camping-cars sont exclus de la V1. Les voitures garées, les voitures rares et les voitures de police restent soumises à leurs règles de vol et d'accès propres.
- Les voitures peuvent partager une base de conduite ou avoir des comportements distincts. Les voitures de police peuvent être marquées ou banalisées, mais leurs livrées, marques, logos, plaques, emblèmes et inscriptions sont exclusivement fictifs.
- Le rapport physique/fréquence d'images, le lien des effets de caméra avec la physique et les effets temporels en réseau sont des choix de conception ; l'aspiration automobile est autorisée.
- L'interface de réglage du jeu est réservée au joueur : sensibilité, touches, son, musique et autres paramètres de ce type. La manette est autorisée.

## Comment utiliser ce plan

- Les étapes de chaque fiche correspondent au cycle complet de `TASKS/_CYCLE_COMPLET.md`. Un système n'est pas déclaré terminé tant que son parcours fonctionnel, ses liens, tests, mesures et validations ne sont pas prouvés.
- Les chiffres hypothétiques sont testés dans des scénarios représentatifs du jeu complet, puis les décisions finales sont reportées dans `GAME_DESIGN.md` et les données correspondantes.
- Un élément marqué à spécifier doit recevoir une conception complète et une fiche ; il ne constitue pas une interdiction ni une raison de l'écarter de la V1.
- Abréviations : GD = `GAME_DESIGN.md` ; PR = `PRODUCTION.md` (plan de production) ; EN = `TASKS/_ENCHAINEMENT.md` ; CC = `TASKS/_CYCLE_COMPLET.md` ; TMF = `TASKS/TM3-fonctions-elements.md` ; ASR = `TASKS/JEU-argent-sac-rangement.md` ; LVN = `Data/VilleNeuve/Lieux_VilleNeuve.csv` ; RVN = `Data/VilleNeuve/Reperes_VilleNeuve.csv`.

---

## 1. Ce qui existe déjà

| Morceau | État | Détail |
| --- | --- | --- |
| Règles : chaleur, piste, arrestation, prison, civils, carte vivante | **décrit** | GD §3 à §10 ; TMF validée le 06/11 |
| Règle du cycle complet ; étude « argent, sac, rangement » | **décrit** | CC (12 étapes) ; ASR (8 décisions attendues) |
| Ville neuve : 32 lieux posés (6 supérettes, 5 maisons, 3 armureries, 2 bijouteries, 2 entrepôts, banque, banque internationale, commissariat, boutique, 6 planques, 4 extractions) | **codé** | Tour 22 noté 8,6/20 par les juges. Ce sont des éléments de la carte finale, sans intérieur (LVN). Ton essai au volant est attendu (`Tools\Essayer_ville_neuve.bat`) |
| Repères de jeu de la ville neuve | **codé** | RVN : station-service, restaurant rapide, concession, pylône radio, château d'eau, 5 grues, 5 city stades. Pour le yacht : yacht à quai, ponton, passerelle, guérite, 3 caméras, coffret du phare, guetteur, aire de chargement. `Marine_VilleNeuve.csv` : les bateaux (commits f66b2882 et f3a60e69) |
| Conduite (DriftVehicleKit, turbo, prédiction) et 20 carrosseries | **essayé** | 13/20 au premier essai de T02z. T02s à T02u : tes essais sont attendus. La branche n'est pas fusionnée |
| Poursuite par des voitures de police IA (T02p) | **codé** | `Vehicles/Poursuite/HotPointPiloteIA.h`, `Data/PiloteIA.csv`. C'est un outil d'essai, absent du jeu livré (fiche T02p l.15). Ton essai est attendu |
| À pied, touche E, voler une voiture (E 2 s), porte | **codé** | T02c. Ton essai à la main est attendu |
| Chaleur de 0 à 100, 4 paliers, zone, barre d'oubli, statut recherché | **codé** | T04. C'est la zone simple, pas encore la piste |
| Santé, mise à terre, couteau, pistolet vérifié par le serveur | **codé** | T05a, T05b (Ibrahim) |
| Policiers IA à pied : arrivent, cherchent, repèrent | **codé, pas essayé** | T07a. Ni poursuite ni arrestation |
| Objets de rue qui cassent | **codé, pas essayé** | TM3e (9 essais verts) |
| Heure et météo | **codé** | `HotPointCiel`, sur la ville neuve seulement (GD l.223). Sans effet sur le jeu |
| Personnages joueurs (tenue, peau, corpulence, cheveux, barbe) et écran de création | **codé, en partie jugé** | TP1 : tu as validé la peau et la corpulence. `Personnages/HotPointEcranCreation.h`. Essais verts, dont `HotPoint.TP1.ServeurDedie`. Hommes seulement pour l'instant |
| Civils | **en cours** | 3 civils montés ; série des 14 autres en cours. Aucun civil dans le jeu |
| Fouille, sac, piste, arrestation, prison, argent, écran du joueur, menus, jeu en ligne, sauvegarde | **décrit seulement** | T06a et T04b : fiches « à faire ». T08a, T07b, T09a : pas de fiche |

**Cinq blocages aujourd'hui :**
1. Personne n'est libre pour le cœur du jeu. Il est dans la file de la session conduite (EN l.29), qui est prise par T02u.
2. T07b d'Ibrahim attend T08a depuis le 22/10.
3. `main` a 99 commits de retard sur la branche du dossier, et la branche TM3 en a 74 de son côté.
4. ~~Un seul Unreal et une seule compilation à la fois~~ : limite supprimée par le créateur le 12/11.
5. Le code du cœur (`Player/`, `Crime/`, `Heat/`) dépend de la lignée T02. Il ne peut donc pas passer par `enregistrer.py`, qui écrit sur la branche TM3 (EN l.96).

---

## 2. Ce qui manque

### Lieux
- **Absents partout** (code, CSV, règles) : bars, bars-tabacs, distributeurs de billets, pharmacies, agences bancaires.
- **Pas jouables** : banque, banque internationale, commissariat. Ils ont leur ligne dans LVN, mais ce sont des éléments de la carte finale.
- **Station-service, restaurant rapide, concession** : leur position est posée (RVN), mais ils n'ont ni ligne de lieu ni butin.
- **Hypermarchés** : 15 grandes surfaces sont construites, sans aucune ligne de lieu.
- **Aucun intérieur.** Le commissariat n'a ni accueil, ni cellules, ni salle des scellés, ni cour, ni fourrière.
- **Butin absent** pour la bijouterie, la banque, la banque internationale, l'entrepôt, l'hypermarché et le yacht. `Butin.csv` ne couvre que la supérette, la maison et l'armurerie.
- **Enseignes** : le jeu de lettres n'a ni F, J, K, Q, W, Y, ni les chiffres (`facades.py` l.348). « BANQUE », « CAFÉ » et « BIJOUTERIE » ne peuvent donc pas s'écrire.
- **Repères absents** :
  - comptoir, caisse, coffre (celui du yacht aussi), distributeur, porte de service ;
  - positions des 361 conteneurs et du cargo ;
  - intérieur du yacht.
- **Noms affichés** : LVN ne donne que des codes (BIJOUTERIE_1). Il faut un nom lisible pour les appels radio, du type « Supérette du city stade » (GD l.138).
- **Nombre de lieux** : les nouveaux lieux dépassent les « 20 lieux » de GD l.17 et §4. `plan.py` (l.890-891) ne compte que les types actuels.

### PNJ qui travaillent
- Aucun gérant, caissier, barman, buraliste, pharmacien ni guichetier. Aucun client posté.
- Aucun modèle : `Data/PNJ/Civils.csv` n'a que `CIVIL_14` (serveur de café) et `CIVIL_15` (vigile).
- Aucune gérante n'est prévue : la diversité doit aussi compter les femmes.
- Il n'y a ni IA de commerçant, ni gestes de travail, ni horaires.
- Gardes = policiers IA postés : la règle est écrite (TMF, décision 2) mais pas codée. TMF l.64 la contredit encore.
- `CIVIL_15` « vigile » : **décision du créateur (06/11, soir)** : c'est un **garde de sécurité**. Il est posté à un lieu à surveiller (banque, bijouterie, yacht), armé, et défend le lieu plus souvent qu'un civil. Il déclenche l'alerte et ne menotte pas, car ce n'est pas un policier (`Data/PNJ/Civils.csv`, `TASKS/TM2-circulation-pietons.md`).

### Mécaniques
- **Cambrioler** : fouille (crocheter E 6 s, forcer Maj + E 2 s), sac, sac au sol, ramasser (T06a).
- **Nouveaux coups** : voler dans un commerce ouvert ; forcer un distributeur ; ouvrir ou fermer selon les horaires.
- **Piste** : signalements, point chaud, posture (T04b). Sources nouvelles :
  - `TEMOIN`, dans le système complet de signalements (GD §5) ;
  - `CAMERA_LIEU` et `VU_VIGILE` (TMF l.43) ;
  - `TRACEUR_SAC`, pour la balise du yacht (GD l.247).
- **Arrêter** : plaquage, endurance, menottes, saisie, mise à l'abri (T08a). L'IA qui poursuit et arrête (T07b).
- **Après l'arrestation** :
  - aucune règle pour la chaleur, le lieu de réapparition ni la protection ;
  - prison, sauvetage, fourgon, trahison (GD §9).
- **Voitures** :
  - voiture saisie et poursuite en voiture (T08b) ;
  - dégâts et « moteur cassé » (T02h) ;
  - se réarmer au coffre de la voiture de police (GD l.171).
- **Carte vivante** : les 9 briques de TMF §1. Aucune n'est codée.
- **Équipement** : GD l.75 le cite, `Butin.csv` n'en a pas (pied-de-biche, disqueuse, badge, manifeste, carte bancaire).
- **Argent** :
  - comment un butin (cartouches, bijoux, lingots, tableau, cartons, voiture) devient des pièces ;
  - ce que deviennent les armes et les munitions mises à l'abri ;
  - ce que deviennent les emplacements du sac à l'arrestation (ASR §5).
- **Armes** : mitraillette, mitrailleuse, munitions, police IA armée (T05c).
- **Police** :
  - réparation au commissariat (V1) et Intégrité (GD l.100) ;
  - progression et achats de la police (GD l.83, TMF l.78) ;
  - herse et barrage (V1) ; gyrophare (GD l.208) ;
  - actions de la carte vivante (TMF l.154, l.155, l.162-163, l.223, l.266) : fouiller une corbeille, ouvrir un conteneur à ordures, déplacer les barrières Vauban, escorter le fourgon, saisir une caisse.
- **Progresser** : argent, prix, boutique, garage, prime, niveaux, alliances (V1).
- **Changer de camp** : aucune règle. GD l.30 ne parle que du choix en arrivant.
- **Délits de figurants** (GD l.415) : tels qu'ils sont écrits, ils contredisent GD l.219.
- **Actes de chaleur absents** de `ChaleurActes.csv` :
  - `CAMBRIOLAGE_DISCRET` (T06a) ;
  - `PERCUTER_POLICIER` et `VOL_VOITURE_POLICE` (T04b l.45) ;
  - les 6 actes de la carte vivante (GD l.245).

### Systèmes
- **Un objectif commun à tous les coups** (caisse, coffre, distributeur, coffre du yacht) : posé par le serveur, un seul joueur à la fois, barre vue de tous.
- **Maj + E** : l'information n'arrive pas au serveur (`ServeurDebutInteraction(AActor*)`, `HotPointPersonnage.cpp` l.455).
- **Dedans ou dehors** : `EstDehors()` vaut toujours vrai (`Weapons/HotPointArmes.h` l.55).
- **État du monde répliqué et rattrapé** : lieux vidés, fermés, en recharge.
- **Navigation de la police** sur 2 km² et dans les intérieurs : ni méthode ni propriétaire.
- **Choix du camp 7/7** : le serveur répartit les joueurs entre 7 voleurs et 7 policiers au maximum par partie.
- **Une seule horloge de jeu** pour les horaires, le yacht et les recharges. `HotPointCiel` repart de zéro à chaque démarrage (`HotPointCiel.cpp` l.192).
- **Budget de personnages** : 14 joueurs au maximum (7 voleurs et 7 policiers), 60 civils, policiers IA et commerçants selon les besoins du serveur. Il y a un risque vers 100 personnages qui marchent (`TASKS/TM2-methode-civils.md` l.102, `ARCHITECTURE.md` l.125).
- **Sauvegarde** : le monde sur le serveur, les joueurs dans Nakama (V1). Le choix du personnage est aujourd'hui sur le PC (`HotPointProfilPersonnage.h` l.1, déjà prévu pour Nakama).
- **Mesures de partie** (T10a, sans fiche) : braquages par type de lieu, gains par minute.
- **Anti-triche** : contrôle de chaque demande, journal des refus, sanctions.

### Interface
- **Pour le bandit** : chaleur, posture, point chaud, santé, endurance, munitions, sac et ses emplacements, jauge de repérage, viseur, arme en main (1 ou 2), mini-carte ronde (`STYLE.md` l.57), écran « à terre » avec 30 s.
- **Pour la police** :
  - points chauds et appels radio en texte ;
  - « je prends l'appel », demander du renfort, « fin de poursuite ».
- **Pour tous** :
  - message E sur deux lignes : « E — … » et « Maj + E — … » ;
  - liste des joueurs, avec les places 5/10 et les pseudos (orange pour les bandits, GD l.14) ;
  - annonces (yacht à quai, commerce fermé) ;
  - minuteur de prison (V1).
- **Écrans** :
  - prévus : écran titre, liste des serveurs, rejoindre, choix du camp, pause ;
  - options : souris, champ de vision, volumes, touches, langue, réglage graphique sûr. Les lanceurs coupent déjà les ombres virtuelles (`Tools/Essayer_ville_neuve.bat`) ;
  - GD l.18 interdit « menu de partie ou salon séparé ». Il faut écrire ce qui reste permis.
- **Version 1** : carte de la ville (lieux, horaires) ; profil F2.
- **Tutoriel** : rien n'est prévu nulle part.
- **Téléphone dans le jeu** et **traduction** : rien n'est décidé. Le jeu est en français, avec de l'argot.

### Réseau et serveurs
- Premier essai sur 2 PC (T09a) ; Steam (T09b).
- **Serveur dédié réel** :
  - il n'existe que `HotPoint.Target.cs` et `HotPointEditor.Target.cs` ;
  - `OnlineSubsystem` est en commentaire (`HotPoint.Build.cs` l.64-67) ;
  - un essai en serveur dédié **simulé** existe déjà (`HotPoint.TP1.ServeurDedie`).
- Nakama, voix, test de charge à 15 (T11).
- Rejoindre en cours de partie, se déconnecter, revenir, changer de camp, changer de serveur.
- **Administration** :
  - liste des serveurs, fichier de réglage du serveur ;
  - exclure, bannir, annoncer ;
  - même version pour le client et le serveur, mises à jour ;
  - reprise après un plantage ; départ de l'hôte (`ARCHITECTURE.md` l.134).
- **Serveurs communautaires** (GD l.403) : qui a le droit d'écrire la progression dans Nakama ?

### Contenu
- Intérieurs par type, comptoirs, caisses, coffres.
- Distributeur 3D : aucun dans les packs du projet.
- Objets : liasses vertes (ASR), cartouches sans marque, lingots, tableau inventé, cartons, badge, manifeste.
- Commerçants et commerçantes : modèles, tenues de travail, gestes.
- **Animations des joueurs vues par les autres** : porter à deux mains, être menotté, plaqué, à terre, relever, crocheter, forcer, sauter d'une voiture. T05a est « sans bras ni modèle ».
- **Joueuses** : TP1 fait « hommes d'abord » (fiche TP1 l.26 ; corps de femme : l.146).
- Enseignes et noms inventés (atelier « noms », GD l.426).
- Pack d'armes que tu fourniras (GD l.160).
- **Eau et bords de la ville neuve** (fiche TM3 l.101) :
  - moteur cassé après 2 s dans l'eau ; échelles tous les 100 m ;
  - retour au départ sous −50 m ; murs invisibles au bord ;
  - rien n'est prévu pour un piéton qui tombe à l'eau.

### Sons
- Seul le moteur des voitures existe (`HotPointSonVoiture.*`).
- Manquent :
  - **lieux** : alarmes, tiroir-caisse, rideau de fer, distributeur, porte du coffre, corne de brume, cloche de l'église ;
  - **joueurs** : pas, menottes, plaquage, sac ;
  - **voitures** : alarme de la voiture volée (T02c), sirène et klaxon (T02i) ;
  - **PNJ** : cris et appels des civils, cris des policiers IA ;
  - **armes** (T05d) ;
  - **ville et météo** : ambiance (T02i), pluie, orage, mer, port ;
  - **musique** (GD l.13, l.209) et **sons d'interface**.

---

## 3. Les lieux du jeu complet

**Comment lire le tableau.**
- Les lieux de GD §4, de TMF et de LVN sont repris tels quels. Les lieux **nouveaux** sont marqués.
- Surveillance de 0 à 5 : l'échelle de TMF §1.
- « Recharge » : le temps pour que le lieu refasse son stock (GD §4 : 10 min, sauf mention).
- Signalements : ceux de GD §5. `CAMERA_LIEU` (2 s, 10 m, tenue notée) et `VU_VIGILE` (0 s, 5 m, toutes les 2 s) sont proposés par TMF l.43.
- La session carte pose les positions des nouveaux lieux (TM3h), répartis dans tous les quartiers.
- Les niveaux requis ne valent qu'en version 1 (TMF l.40 ; T06a, règle 6).
- « Ouvert / fermé » n'existe que si tu choisis les horaires (décision 6). Le gérant suit la décision 4.

| Lieu | Quartier | Nombre | PNJ présents | Ce qu'on y vole ou fait | Risque | Surv. | Recharge | Signalement à la police | Périmètre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Supérette | COMMERCES ×3, CITE ×2, VILLAS ×1 | 6 | caissier ou caissière ; clients (hyp. sans source) | 100-300 pièces, 12 munitions légères (60 %), couteau (40 %), mitraillette (15 %) (butin par type de point : fiche T06a, E2 ; mêmes totaux par lieu). Ouvert : forcer la caisse. Fermé : cambrioler, caisse vide, coffre et réserve pleins | Faible | 1-2 | 10 min | `ALARME_LIEU` (forcé, ou bouton du comptoir) ; `TEMOIN` (caissier, clients) | Version complète : commerce ouvert/fermé avec caissier et clients |
| **Bar** (nouveau) | tous quartiers, dont CENTRE et corniche (hyp.) | 4 (hyp. sans source) | barman, serveur (`CIVIL_14`), clients | ouvert : caisse du comptoir ; fermé : la recette est au coffre du bureau. 100-300 dans les deux cas (hyp. : même échelle que la supérette, gardé sous l'armurerie). Objets posés en terrasse : vol sur un civil, 10-40 (TMF l.165) | Faible | 1 (TMF l.165 : beaucoup de témoins) | 10 min | `TEMOIN` (barman, clients) ; `ALARME_LIEU` (coffre forcé) | Version complète : bar/café avec barman et clients |
| **Bar-tabac** (nouveau) | tous quartiers (hyp.) | 4 (hyp. sans source) | buraliste, clients | caisse 100-300 (hyp., comme la supérette). Stock de cartouches sans marque, dans le sac ; valeur : étape 1 (commerces), total gardé sous l'armurerie. Composition réelle : caisse + cartouches (Lyon Capitale) | Faible | 2 (hyp. : une caméra, comme la station TMF l.101) | 10 min | `ALARME_LIEU` (bouton sous le comptoir) ; `TEMOIN` ; `CAMERA_LIEU` | Version complète : bar-tabac avec buraliste et clients |
| **Distributeur de billets** (nouveau) | façades des banques, agences, stations, hypermarchés, bars-tabacs | une grappe par lieu porteur (hyp.) | aucun ; les passants sont témoins | forcer (Maj + E ; durée hyp. : 5 s dans Mad City) ; montant : étape 1 (distributeurs), sous la supérette. Carte d'un portefeuille volé : retrait discret (l'argent va dans le sac), 200 au plus (GD §6, « Les civils ») | Faible | 2 (caméra) | 10 min **par grappe** (le lieu porteur, GD §4) | forcé : `ALARME_LIEU` ; carte d'un civil qui a déjà appelé : `CAMERA_LIEU` (hyp. : Watch Dogs) | Version complète : forçage et retrait avec carte volée |
| **Pharmacie** (nouveau ; lieu de soins, décision du créateur 07/11) | CENTRE, CITE, RESIDENTIEL (hyp.) | 3 (hyp.) | pharmacien (menaçable pour avoir la clé de la réserve, peut être blessé ou tué comme tout civil, réponse du créateur du 07/11 « Vrai criminel gagne » : `GAME_DESIGN.md` §4), clients | 3 points : caisse 100-200 ; rayon (pansements, autoinjecteurs) ; réserve (trousses, doses de relevage). Ouverte : caisse et rayon ; fermée : réserve pleine. Les drogues et médicaments peuvent être représentés ; leurs marques, logos et identités visibles sont fictifs. Lignes de `Butin.csv` : `GAME_DESIGN.md` §4 et `Docs/Propositions/Objets-du-jeu.md` §10 | Moyen | 3 : caméra tournante, pharmacien, détecteur de mouvement (réserve) | 15 min | `TEMOIN` (pharmacien) ; `CAMERA_LIEU` ; `ALARME_LIEU` si forcée | Version complète, niveau 2 ; **bâtiment à construire dans la ville neuve** |
| Station-service | COMMERCES (RVN `STATION`) | 1 | caissier, automobilistes | boutique 100-300 (TMF l.101) | Faible | 2 | 10 min | `CAMERA_LIEU` ; `ALARME_LIEU` | Version complète, niveau 2 |
| Restaurant rapide | COMMERCES (RVN `RESTAURANT`) | 1 | équipier, clients en file | forcer la caisse du guichet sans descendre de voiture, 50-150 (TMF l.102) | Faible | 2 | 10 min | `TEMOIN` | V1 complète, niveau 2 |
| Hypermarché | COMMERCES (15 grandes surfaces) | nombre braquable : question (commerces) | caissiers, 1 policier IA posté, clients | accueil (coffre de la recette) et caisses, 400-900 (TMF l.99) | Moyen | 3 | 10 min | `CAMERA_LIEU`, `VU_VIGILE` | Version complète, niveau 3 |
| Petits commerces des îlots | CENTRE | une vitrine sur dix « ouverte » (TMF l.80) | commerçant du lieu (session commerces) | casse-vitrine (Maj + E 2 s) : 20-80 | Faible | 1 | 10 min | `ALARME_LIEU`, `TEMOIN` | V1 complète |
| Maison | RESIDENTIEL ×2, VILLAGE ×2, VILLAS ×1 | 5 | voisins (témoins) | 50-150, munitions, couteau, pistolet (50 %) | Faible | 1 | 10 min | `ALARME_LIEU` ; `TEMOIN` | V1 complète |
| Armurerie | COMMERCES, ACTIVITES, PORT_NORD | 3 | armurier derrière sa vitre (hyp.) | 300-600, munitions légères 36 et lourdes 50, mitraillette (30 %), mitrailleuse (10 %) (butin par type de point : fiche T06a, E2 ; mêmes totaux par lieu) | Moyen | 3 | 10 min | `ALARME_LIEU`, `CAMERA_LIEU` | V1 complète, niveau 3 |
| Bijouterie | CENTRE, AFFAIRES | 2 | bijoutier ou bijoutière | vitrine (Maj + E 3 s) ou porte (10 s) ; 800-1 500 en bijoux ; sac à traceur | Élevé | 3 | 10 min | `ALARME_LIEU`, `CAMERA_LIEU`, `TRACEUR_SAC` | Version complète, niveau 4 |
| Banque | CENTRE | 1 | guichetiers, 1 policier IA posté, clients | 6 points (3 s / 12 s), 2 000-3 500, sac à traceur ; distributeurs en façade | Très élevé | 4 | 15 min (LVN : 900 s) | `ALARME_LIEU`, `CAMERA_LIEU`, `VU_VIGILE`, `TRACEUR_SAC` | TB1 dans le périmètre complet ; niveau requis selon `GAME_DESIGN.md` |
| Banque internationale | AFFAIRES (île, tour de 112 m) | 1 | 2 policiers IA postés, employés, gens d'affaires (badge) | 8 points (4 s / 15 s), 6 000-9 000, traceur ; porte de service ouverte par un badge volé | Maximum | 5 | 20 min (LVN : 1 200 s) | comme la banque | Version complète, niveau 10 |
| **Agence bancaire** (nouveau ; question à la session banque) | COMMERCES, RESIDENTIEL (hyp.) | 2 (hyp. sans source) | guichetier, clients | guichet et petit coffre, entre la bijouterie et la banque (hyp. : les petites agences de GTA Online) ; distributeurs | Élevé | 3 (hyp.) | 15 min (hyp. : comme la banque) | `ALARME_LIEU`, `CAMERA_LIEU` | V1, si tu dis oui |
| Entrepôts et bureau du port | PORT (×2) | 2 | gardien du port (policier IA posté) | 5 points (2 s / 8 s) ; le manifeste du cargo (équipement) | Moyen | 3 | 10 min | `ALARME_LIEU` | V1, niveau 3 |
| Porte-conteneurs et conteneurs | PORT | 1 conteneur de valeur parmi 361 | 2 gardiens postés | 2 à 4 cartons de 25 kg, 400 pièces chacun | Élevé (hyp.) | 4 | 30 min (TMF l.347 : 1 800 s) | `ALARME_LIEU`, `VU_VIGILE` | V1, niveau 6 |
| Yacht du milliardaire | ponton de la jetée du phare (RVN `YACHT_QUAI`) | 1 | milliardaire (civil) ; 4 gardes, 1 guetteur et 1 policier en faction, tous policiers IA postés (décision 7) | 3 caisses de lingots à 1 500 pièces (50 kg, portées à deux mains) ; montre 400 | Maximum | 5 | à quai 12 min toutes les 40 min | annonce à tous (corne de brume, radio) ; `ALARME_LIEU`, `VU_VIGILE`, `CAMERA_LIEU`, `TRACEUR_SAC` (balise) | Version complète, niveau requis selon `GAME_DESIGN.md` |
| Yachts au mouillage | au large | 5 | — | coffre de bord 300-800 (TMF l.113) | Moyen (hyp.) | 3 | étape 1 (grands coups) | `ALARME_LIEU` | V1 avec les vedettes, si tu dis oui |
| Fourgon blindé | trajet fixe : hypermarché, station, banque, banque internationale (TMF l.263) | 1 | 2 convoyeurs (statut : question aux grands coups) | 4 sacs de billets de 10 kg, 600 pièces chacun, traceur | Élevé | 4 | étape 1 (grands coups) | `ALARME_LIEU`, `TRACEUR_SAC` | V1, niveau 7 |
| Concession | COMMERCES (RVN `CONCESSION`) | 1 | vendeur ou vendeuse | voiture d'exposition à traceur : 2 000 une fois garée 10 s en planque (TMF l.287) | Élevé (hyp.) | 3 | étape 1 (grands coups) | `ALARME_LIEU`, `TRACEUR_VOITURE` | V1, niveau 5 |
| Garage | ACTIVITES | 1 ou plus | garagiste | repeindre (30 s ; payant : question ASR l.36), enlever un traceur (10 s), réparer (GD §16) | — (service) | 1 | — | aucun | V1, niveau 3 |
| Relais radio | colline des VILLAS (RVN `PYLONE_RADIO`) | 1 | — | 60 s de signalements brouillés (15 s plus tard, 1,5 fois moins précis) | Moyen (hyp.) | 2 | 20 min (TMF l.292) | « panne du relais » au central après 30 s | V1, niveau 6 |
| Villa du collectionneur | VILLAS (`MAISON_5`) | 1 | 1 gardien (policier IA posté) | tableau 1 500 (8 kg, à deux mains) ; coffre 300-600 | Élevé (hyp.) | 3 | étape 1 (grands coups) | `ALARME_LIEU`, `TRACEUR_SAC` | V1, niveau 5 |
| Commissariat (« poste de police ») | COMMERCES (`COMMISSARIAT_1`) | 1 | policiers humains et IA ; agent d'accueil (hyp.) | police : réapparition (30 s, GD l.180), armoire à munitions, départ des voitures ; réparation 30 s (GD l.203) ; cellules (GD §9) ; fourrière (hyp.). Bandits : salle des scellés (5 000 au plus, crocheter 15 s, TMF l.298-299) | Maximum (scellés) | 5 | scellés : étape 1 (grands coups) | scellés : alarme de tout le commissariat | Version complète : réapparition, armoire, véhicules, réparation, cellules, fourrière et scellés (niveau 9) |
| Boutique | CENTRE | 1 | vendeur ou vendeuse | tenues, masques, accessoires ; changer de tenue = +1/3 de barre d'oubli (GD l.149) | — | 1 | — | aucun | V1 |
| Planques | CENTRE ×2, CITE, VILLAS, 2 hors quartier | 6 | — | mise à l'abri en 10 s ; barre d'oubli ×2 | — | 0 | — | aucun (la police garde le dernier point chaud) | Version complète : planques réparties sur la carte |
| Points d'extraction | PORT, PLAGE, COL, TUNNEL | 4 | — | mise à l'abri en 10 s | — | 0 | — | aucun | Version complète : points d'extraction sur la carte |
| Postes de secours | PLAGE | 2 | sauveteur | témoin rapide : 5 s au lieu de 15 (TMF l.129) | — | 1 | — | `TEMOIN` rapide | V1 |

**Règles pour ces lieux :**
- **Échelle des gains.** Au milieu des fourchettes : supérette 1, bijouterie 5,8, banque 14, banque internationale 37,5 (ASR l.79). C'est entre Jailbreak (1 : 5) et Sea of Thieves (1 : 32). On la garde, et l'essai la règle.
- **Aucun lieu nouveau ne paie plus qu'un lieu plus surveillé** (GD l.79 et l.157). Le bar et le tabac restent sous l'armurerie.
- **Distributeurs** : la recharge se fait par grappe (le lieu porteur). Ainsi, leur réserve totale reste sous celle de la banque.
- **Aucun quartier lié au crime** (TMF l.358, GD §13). Les commerces sont répartis dans tous les quartiers.
- Les marques, logos, plaques, enseignes, insignes et identités visibles sont exclusivement fictifs, conformément à `GAME_DESIGN.md` §13 et `STYLE.md`.
- **Un nom affiché par lieu** : nouvelle colonne de LVN (session carte), pour les appels radio.
- **Au-delà des 20 lieux de GD l.17** : c'est la décision 5. Il faudra alors mettre à jour `plan.py` (l.890-891, session carte).

---

## 4. Les PNJ qui travaillent

**Décision du créateur du 06/11, 21 h 40** (mot pour mot) : « on s'en fou, modifié la régle on peut eléminé des pnj ou des civile faire en sorte que tout soit possible et optimisé tout ca comme un vrais criminele si il a une arme il peut le faire si il veut négosié ou lé volé il peut mais si il le vole il le pnj s'en rends comte toutes suite et meme parfois le pnj peut sortie une arme et tirer sur la persone qui veut le voler ou il peut le tapé »
- Tout PNJ (civil, gérant, guichetier, vigile, client) peut être négocié, volé, braqué arme au poing, frappé ou tué. Braquer, frapper ou tuer est une **violence** (GD §5, mis à jour le 06/11 par la session distributeurs, commit fbd88b2).
- Un PNJ volé s'en rend compte **tout de suite**. Selon son rôle, il fuit et appelle, il frappe, ou il sort une arme et tire. Qui riposte, et à quelle fréquence : chiffres sourcés à l'étape 1 des sessions commerces, banque et pnj-civils.
- Otages : transport d'otages et boucliers humains autorisés ; concevoir la prise, le maintien, le déplacement, la libération, les réactions de PNJ et les règles de tir policier.
- La règle TMF l.356 (« pas de civil menacé ») est remplacée (session carte-tm3 prévenue).
- Chaque réaction est un **signalement** de GD §5, jamais une information magique.
- **Un gérant a toujours un moyen de prévenir** : le bouton sous le comptoir, ou son téléphone, qu'on ne peut pas voler (hyp. : sinon, un vol sans client ne serait jamais signalé, contre GD §6, « Les civils »).
- **Deux sortes de gardes** (décision du créateur du 06/11 au soir, sur `CIVIL_15`) :
  - les **vigiles**, gardes de sécurité civils, armés, postés aux lieux à surveiller ; ils défendent le lieu et donnent l'alerte, sans menotter ;
  - les **policiers IA postés**, pris sur les places de police libres (TMF, décision 2), avec la règle de partage de la décision 7.
  - Les vigiles ne prennent pas de place de police : ils allègent le partage de la décision 7. Qui garde quoi : tranché le 07/11 par carte-tm3 (règle « Décider soi-même ») : les lieux privés (yacht, bijouteries, grandes surfaces, port, villa) n'ont que leurs vigiles ; seule la banque a, en plus de ses 2 vigiles, 2 policiers IA postés (GD §6, « La carte vivante »).
- **Diversité** : hommes et femmes. Peau, corpulence, âge, cheveux et barbe sont tirés dans la palette commune (`Data/Personnages/Peaux.csv`). Rien n'est lié au commerce ni au quartier (GD §13).

Les réactions « pendant un vol » de ce tableau datent d'avant la décision du 06/11, 21 h 40 : les sessions commerces, banque et pnj-civils les remplacent dans leurs fiches (braquage, riposte, PNJ tué).

| Rôle | Où | Vie normale | Pendant un vol (avant la décision du 06/11 : à remplacer par les fiches) | Signalement (GD §5) |
| --- | --- | --- | --- | --- |
| Caissier, caissière | supérettes | encaisse, range, ouvre et ferme à l'heure | arme sortie ou caisse forcée : appuie sur le bouton, ou fuit par la porte de service et appelle | `ALARME_LIEU` (0 s, 30 m) ou `TEMOIN` (15 s, 50 m + direction) |
| Buraliste | bars-tabacs | sert au comptoir ; des clients entrent et sortent | comme le caissier | comme le caissier |
| Barman, serveur (`CIVIL_14`) | bars et terrasses | essuie, sert ; le serveur va et vient en terrasse | barman : comme le caissier ; serveur : fuit et appelle | `TEMOIN` ; `ALARME_LIEU` |
| Pharmacien, caissier de station | pharmacies, station | sert, encaisse | comme le caissier | comme le caissier |
| Équipier du restaurant rapide | guichet | sert la file de voitures | se met à l'abri ; appelle quand la voiture part | `TEMOIN` |
| Guichetier | banque, agences | guichet, file de clients | alarme silencieuse (hyp. : comme dans la réalité) | `ALARME_LIEU` |
| Bijoutier, armurier | bijouteries, armureries | derrière la vitrine | se met à l'abri et sonne | `ALARME_LIEU` |
| Vendeur, garagiste | boutique, garage, concession | services aux joueurs | témoin | `TEMOIN` |
| Clients (civils de TM2) | file, comptoir, terrasse | entrent, achètent, sortent | fuient ; chacun appelle une fois | `TEMOIN` |
| Policiers IA postés | banque (2) | à leur poste | règles de la police IA : ils repèrent, plaquent, et ne tirent que sur un « armé » (GD §8, statut « recherché ») | `VU_VIGILE` |
| Vigiles | yacht, bijouteries, grandes surfaces, port, villa, banques | à leur poste | défendent le lieu plus souvent qu'un civil et donnent l'alerte, sans menotter ; ils peuvent être braqués, frappés ou tués (GD §6, « La carte vivante ») | `VU_VIGILE` |
| Convoyeurs du fourgon | fourgon blindé | à bord | TMF §4 (« Le fourgon blindé ») : ils fuient et appellent tout de suite ; parfois l'un d'eux sort une arme et tire ; les blesser ou les tuer est une violence. Civils ou policiers postés : question aux grands coups | `TEMOIN` ou `VU_VIGILE` |
| Milliardaire, sauveteurs | yacht, plage | se promène ; guette aux jumelles | témoin ; le sauveteur appelle en 5 s | `TEMOIN` |

### Le vol dans un commerce ouvert, pas à pas (cas « vol sans arme » ; décision 4 tranchée le 06/11 : négocier, voler, braquer ou tuer)
1. Le commerce est ouvert : le gérant est au comptoir, des clients sont là.
2. Le bandit force la caisse (Maj + E, 2 s, comme tout forçage : GD §4, « Deux façons de fouiller ») : c'est un **délit**. S'il pointe une arme sur le gérant, c'est un **braquage**, donc une **violence** (GD §4, « Menacer l'employé »).
3. La réaction du gérant suit une **règle sourcée** : le bouton suit une règle fixe, la riposte est tirée une fois par le serveur (T06c, A7) (fiche `TASKS/T06c-commerces.md`, validée « tout A » par le créateur le 06/11), avec **la règle du bouton** de GD §4 : caisse attaquée sous ses yeux → bouton ; tenu en joue, il n'appuie pas ; relâché, il appuie 3 s plus tard ; frappé ou blessé, tout de suite ; une seule alarme par visite. Il riposte parfois (fiche T06c).
4. **Bouton** : `ALARME_LIEU` dès qu'il appuie. **Fuite** : le gérant sort par la porte de service et appelle, ce qui donne `TEMOIN` 15 s plus tard.
5. Les clients fuient. Chacun appelle une fois.
6. Le bandit vide la caisse. Le butin va dans son sac.
7. Après le coup, le rideau est baissé avec « FERMÉ » pendant la recharge (10 min, GD §4, « Deux façons de fouiller »). Le gérant revient à la fin.
8. **Version 1** : un gérant qui reconnaît une tenue déjà signalée chez lui sonne dès que le bandit entre (idée de GTA V). Cela dépend de la « tenue signalée » (GD §5, « La piste »).

**Chaleur** :
- `CAMBRIOLAGE` (15) plus `BUTIN_PAR_100_PIECES` (3). Le vol à l'étalage ajoute `VOL_ETALAGE` (2), avec l'accord de la piste. Braquer le gérant est un acte à part, `BRAQUAGE_GERANT` (20, violence).
- Vol sans violence : la police plaque, elle ne tire pas (GD §5). Après un braquage, un coup ou un tir signalé, le bandit est « armé » et la police IA tire (GD §5, posture).

**Arme sortie dans le commerce** :
- GD §8 (statut « recherché ») ne rend recherché que « dehors ».
- Or `EstDehors()` vaut toujours vrai : le lot T06b-1 corrige cela dans le jeu complet.

**Braquage arme au poing (décision du créateur du 06/11)** :
- Le gérant lève les mains et remplit lui-même le sac (E maintenu ; durée hyp. : la jauge de GTA Online), ou il riposte (frappe, arme sortie) selon la fiche T06c.
- Le gérant peut être frappé ou tué ; c'est une violence (GD §5).
- La règle TMF l.356 est remplacée.

**La nuit, quand c'est fermé :**
- Il n'y a pas de gérant.
- On crochète la porte (E 6 s) ou on la force (Maj + E 2 s) (GD §4, « Deux façons de fouiller »).
- La caisse est vide : la recette est au coffre du bureau (hyp. : comme dans la réalité). Le coffre et le stock restent.

### Ce qui les rend vivants
- **Horaires** selon l'heure du jeu (décision 6). Le gérant arrive et repart par la porte (hyp.).
- **Gestes de travail** : montages simples faits dans Unreal (méthode de TM2). Les animations Motifect Daily Life sont téléchargées hors du projet par la session ressources. Elles ne sont pas importées, et il faut les adapter au mannequin.
- **Clients** pris parmi les civils de TM2.
- **Répliques courtes**, pour l'humour de situation (GD §2), avec les voix (V1).
- **Modèles** :
  - la chaîne des civils les fabrique (session pnj-civils), à la demande de la session commerces ;
  - 3 tenues de travail (tablier, polo de caissier, blouse blanche), chacune en homme et en femme : 6 personnes, plus la serveuse de terrasse (GD §6, « Les PNJ qui travaillent ») ;
  - **croquis d'abord** (`STYLE.md` l.5) pour les tenues de travail, les comptoirs, le distributeur et les enseignes.
- **Bars et commerces** : cafés, bars-tabacs et autres commerces peuvent proposer les produits prévus par leur conception ; marques, logos, emballages et identités visibles sont fictifs. Les clients sont des civils comme les autres (GD §6).
- **Coût** :
  - un PNJ n'existe que si un joueur est dans le rayon actif (TMF l.63 : 60 à 250 m) ;
  - les commerçants comptent dans le plafond de 60 civils (hyp. : budget de TM2) ;
  - tant qu'ils ne réagissent pas, ils sont immobiles et ne calculent pas leur marche ;
  - au pire : 14 joueurs + 60 civils + policiers IA (policiers postés compris) + 12 vigiles au plus (TMF §1, « Le coût pour un serveur à 15 joueurs » ; ils ne prennent pas de place de police) = 97, sous le seuil de risque d'environ 100 (`TM2-methode-civils.md` l.102) ;
  - le coût réel se mesure avec 14 joueurs simulés (TM2, vérification 8 ; T11).

---

## 5. Les mécanismes complets

### 5.1 Boucle complète des bandits
1. **Arriver.**
   - Créer son personnage une fois (TP1, GD l.35).
   - Choisir le camp : 7 voleurs et 7 policiers au maximum par partie ; le serveur répartit les places et complète les rôles IA selon `GAME_DESIGN.md`.
   - Réapparaître avec un couteau, un pistolet et 36 munitions (GD l.157, l.171).
   - Où : une planque tirée au hasard, sans policier tout près (hyp. : la règle `apparition_loin_des_bandits_m` de `Police.csv`, retournée). Aujourd'hui, la ville neuve n'a que 3 départs.
2. **Repérer.**
   - Horaires, gardes, caméras.
   - Le yacht est annoncé à tous.
   - On peut guetter du haut d'une grue ou du château d'eau (TMF l.116, l.139 ; V1).
3. **Préparer.**
   - Voler de l'équipement : badge, portefeuille et sa carte, manifeste, pied-de-biche.
   - Couper les caméras au coffret du phare selon la durée définie dans `Data/Dispositifs.csv`.
   - Brouiller la radio au relais (60 s ; V1).
   - Voler une voiture (E 2 s).
4. **Frapper.**
   - Crocheter ou forcer (GD l.77).
   - Voler dans un commerce ouvert (section 4).
   - Forcer un distributeur.
   - Faire un grand coup (GD l.247-248).
5. **Porter** (décisions ASR attendues).
   - Un sac de butin visible (plus de 200 $ ou un objet lourd) rend recherché (GD §8, « recherché »). L'argent (des billets) est hors emplacements et sans plafond, mais il est sale : plus on en porte, plus la chaleur monte (GD §4, 07/11).
   - 6 emplacements du sac au départ, améliorables ; un petit objet en prend un (GD §4, 07/11).
   - Un objet lourd se porte à deux mains, sans arme ni course. Marche à 75 % (ASR 5.5 A) ou à 70/85/90 % (TMF) : question ASR.
   - On peut cacher son sac 9 min dans une corbeille (T06s, Q7).
6. **Fuir.**
   - En voiture. On saute au-dessus de 20 km/h, pour −10 de santé (GD l.56).
   - À pied.
   - Changer de voiture : +1/3 de barre d'oubli (GD l.149).
   - Dans le tunnel, les traceurs se taisent (V1).
7. **Se mettre à l'abri** : rester 10 s sans être vu, en planque ou au point d'extraction (GD l.336). Le butin devient des pièces gardées (5.3).
8. **Dépenser** (V1) : boutique ; garage, si tu le décides (ASR l.36).
9. **Progresser** (V1) : les niveaux débloquent les gros coups (GD l.83, l.266).

### 5.2 Boucle complète de la police
1. **Arriver.**
   - Choisir la police : 7 joueurs au maximum ; les places restantes peuvent être tenues par la police IA selon `GAME_DESIGN.md`. Le joueur prend la place d'un policier IA (GD l.31).
   - Il apparaît au commissariat (T08c ; avant T08c, au point de départ, GD l.180).
2. **Patrouiller librement** (GD l.33). Sirène et klaxon (T02i) ; gyrophare (V1, GD l.208).
3. **Recevoir les appels radio** en texte (GD l.138).
   - Chaque appel fait un point chaud qui vieillit : 3 m/s à pied, 12 m/s en voiture, 400 m au plus, piste perdue après 90 s (GD l.130).
   - « Je prends l'appel », renfort, « fin de poursuite » : TI1.
4. **Intervenir** (GD §8).
   - Étiquette rouge à 50 m, ou 20 m si le bandit ne correspond plus à la description.
   - Plaquer à 1,5 m, menotter en 4 s ; percuter avec la voiture.
   - Un policier humain tire librement sur un recherché. En V1, tirer sur un « à interpeller » lui coûte de l'Intégrité (GD l.100).
   - L'IA ne tire que sur un « armé ».
5. **Fouiller et bloquer** (V1, carte vivante).
   - Fouiller une corbeille où l'on a vu cacher un sac ; ouvrir un conteneur à ordures ; ces interactions sont intégrées au système complet de carte vivante.
   - Fermer une rue avec les barrières Vauban et les blocs (l.162-163) ; escorter le fourgon (l.266).
6. **Saisir.**
   - Butin, armes et caisses lourdes sont saisis et dirigés vers la salle des scellés selon les règles de persistance et de propriété.
   - Voiture saisie : à l'arrêt, sous 5 km/h, avec un véhicule de police à moins de 6 m pendant 5 s (GD l.337).
   - Une voiture saisie est gérée par le système de fourrière ; sa restitution, son état et son retour en circulation sont définis par les règles de véhicules.
7. **Convoyer** (V1) : fourgon, puis cellule (GD l.312, §9).
8. **Garder** : les policiers humains peuvent garder un grand coup annoncé ; les IA sont postées (décision 7).
9. **Se réarmer** au coffre de sa voiture ou au commissariat (GD l.171).
   - V1 : réparer sa voiture au commissariat en 30 s (GD l.203) ; réparer le relais radio (TMF l.293).
10. **Être récompensé et progresser** (V1).
    - Prime partagée entre ceux qui arrêtent (GD l.139).
    - « États de service » et « Butin récupéré » au profil (GD §7).
    - Niveaux de police (GD l.83) ; accessoires à la boutique (TMF l.78).
11. **Quand peu de bandits jouent** : délits de figurants (GD l.415, après TM2), une fois réglée la contradiction avec GD l.219 (question).
12. **Policiers IA en voiture** : à concevoir et intégrer dans le système de poursuite complet. Le pilote IA de T02p existe déjà ; le comportement, les véhicules et les scénarios sont validés dans des essais intégrés.

### 5.3 Argent et économie (aligné sur ASR et les règles actuelles de `GAME_DESIGN.md`)
- **La monnaie** : les pièces (`Butin.csv`). Elles se voient en liasses vertes (ASR 5.1 A).
- **Deux états** (ASR 5.2 A) :
  - **porté** : peut se perdre. À terre, le sac tombe. Arrêté, on perd tout ce qu'on porte, emplacements du sac compris, sauf le couteau et le pistolet de départ (GD l.313, ASR 5.8 A) ;
  - **à l'abri** : gardé, et sauvegardé en V1 (GD l.80).
- **Du butin aux pièces** :
  - chaque objet (cartouches, bijoux, lingots, tableau, cartons, voiture d'exposition) a une valeur en pièces ;
  - elle est comptée **à la mise à l'abri** ;
  - Le receleur et les filières de vente sont des systèmes d'économie du jeu complet ; leurs règles et leurs valeurs sont spécifiées avec la session argent-sac.
- **Armes et munitions mises à l'abri** : question (ASR l.38, la règle des 2 armes).
- **Équipement** : nouvelle catégorie `OBJET` dans `Butin.csv`.
  - Exemples : pied-de-biche (forcer 25 % plus vite pendant 10 min, TMF l.191), disqueuse (TMF l.257), badge, manifeste, carte bancaire.
  - Il va dans un emplacement du sac et il est saisi à l'arrestation.
- **Coffre de voiture** : 2 places, 3 dans un fourgon. Il est saisi avec la voiture (ASR 5.6 A).
- **Planque** : une seule réserve par personnage, la même partout. Personne n'y touche (ASR 5.7 A).
- **Gros coups et plafond du sac** : une banque remplit 2 à 4 sacs, la banque internationale 6 à 9, pour 7 bandits au plus. Sans objet depuis le 07/11 : l'argent n'a plus de plafond (GD §4).
- **Dépenses** (V1) :
  - boutique : tenues, masques, accessoires ; pas d'armes (GD l.81) ;
  - garage payant : question (ASR l.36) ;
  - prix : étape 1 (argent-sac). Repère : sans usage, l'argent ennuie (ASR l.67).
- **Police** : prime partagée (V1, GD l.139). Gains et achats d'accessoires : session progression.
- **Contre le « farm »** (braquer le même lieu en boucle) :
  - recharge de 10 min par lieu (GD l.77) ;
  - un seul lieu à la fois reçoit des policiers IA postés (décision 7) ;
  - gérant qui reconnaît la tenue (V1).
- **Mesure** : gains par minute et par type de lieu (T10a). Le but : environ 50 % de victoires par camp (GD l.338).

### 5.4 Progression (version 1)
- Un niveau bandit et un niveau police, séparés (GD l.32, §7).
- **Bandits** : la colonne « niveau » de TMF (échelle de 1 à 10, hyp. de l'atelier 03).
- **Police** : elle progresse aussi (GD l.83). Déblocages possibles : herse, barrage, voiture d'interception (hyp. sans source ; étape 1 de la session progression).
- **Actes** enregistrés dès le début de la V1, pour le profil F2 (GD l.270).
- **Personnage** :
  - un seul par joueur, et on peut le supprimer (GD l.265) ;
  - sauvegardé dans Nakama, jamais sur le PC (GD l.348). Le profil est persisté par le service de comptes ; le client ne fait pas autorité sur la sauvegarde.
- **Pseudo** : il vient de Steam et il est modéré (GD l.362 ; V1-A, V1-D).
- **Alliances** : s'allier, prendre le sac d'un allié à terre (GD l.289).

### 5.5 Planques et extraction
- Mise à l'abri : 10 s sans être vu (GD l.336).
- Barre d'oubli ×2 en planque. Au palier 4, elle ne se remplit qu'en planque ou au point d'extraction (GD l.149-151).
- La planque n'est pas invincible : la police garde le dernier point chaud (GD l.152). Attendre devant une planque est donc permis.
- Ville neuve : 6 planques, 4 points d'extraction (LVN). Les planques et points d'extraction sont répartis sur la carte complète.
- Extraction par la mer : avec les vedettes (V1, TMF décision 5 et l.249).

### 5.6 Arrestation et prison
- **Arrestation** : plaquage, menottage, transport/état détenu, libération et retour en partie suivent les règles complètes de `GAME_DESIGN.md`.
  - Où : une planque tirée au hasard, sans policier tout près (hyp.). La sortie du commissariat serait un piège : les policiers y réapparaissent.
  - Chaleur remise à 0 : le statut « recherché » tombe (hyp. ; sans cela, on serait arrêté en boucle). C'est une question à la session arrestation.
  - Protection : 5 s sans pouvoir être plaqué, comme après un plaquage raté (hyp. : GD l.322).
- **Version 1** (GD §9) :
  - fourgon, puis cellule ; minuteur de 90 s au plus ;
  - sauvetage par un allié : piratage de 10 s ;
  - interception du fourgon ;
  - trahison : peine de 30 s, inscrite au profil.
- **Salle des scellés** (V1, niveau 9, TMF l.297-302) : reprendre le butin saisi. Plafond de 5 000 et surplus : question (ASR l.42).

### 5.7 Réapparition
- **Bandit** : couteau, pistolet, 36 munitions (GD l.157, l.171), à une planque (5.6).
- **Bandit à terre** : relevé par un allié en 5 s (santé 50), ou seul après 30 s (santé 25) (GD l.179).
- **Policier à terre** : relevé par un collègue en 5 s. Sinon, il réapparaît au commissariat après 30 s (GD l.180 ; lot T08c).

### 5.8 Horaires et heure du jeu
- Une journée dure **2 h réelles** (décision du créateur à l'essai du 06/11 ; GD §6 l.226 mis d'accord par la session carte, commit 430cdea7) : **1 h de jeu = 5 min réelles**.
- **Une seule horloge** pour tout le jeu : l'heure du ciel (`HotPointCiel`, décidée par le serveur, la même pour tous). L'horloge commune des commerces (`HotPointHorloge`) la lit, elle n'en tient pas une autre.
- **Tout joueur voit l'heure de la carte** (décision du créateur du 06/11) : une horloge à l'écran.
- Les horaires lèvent l'interdit de PR l.47 (« effets de l'heure ») : c'est la décision 6.
- Ils n'existent que sur la ville neuve. `L_Ville` et le carte finale ont une heure fixe (GD l.223). Les horaires dépendent donc de la décision 1.

| Lieu | Ouvert (heure du jeu, hyp. : horaires usuels en France) | Ouvert / fermé (minutes réelles) |
| --- | --- | --- |
| Bar-tabac | 6 h - 20 h | 28 / 20 |
| Supérette | 7 h - 23 h | 32 / 16 |
| Hypermarché | 8 h - 21 h | 26 / 22 |
| Banque, agences | 9 h - 17 h | 16 / 32 |
| Armurerie | 9 h - 19 h | 20 / 28 |
| Pharmacie | 9 h - 20 h | 22 / 26 |
| Bijouterie | 10 h - 19 h | 18 / 30 |
| Bar | 17 h - 2 h | 18 / 30 |
| Station-service, restaurant rapide | 24 h sur 24 | 48 / 0 |

- **Ouvert** : gérant et clients ; vol au comptoir (décision 4).
- **Fermé** : rideau baissé, cambriolage, caisse vide.
- Le yacht suit la même horloge : à quai 12 min toutes les 40 min (GD l.247).
- **Commerces de la carte complète** : un seul commerce par emplacement ; l'état ouvert/fermé dépend des horaires de `Lieux.csv` et de l'horloge commune, tandis que la recharge est gérée par le serveur.

### 5.9 Recharge des lieux et horloge
- **Petits lieux** : 10 min (GD l.77).
- **Grands lieux** :
  - banque 15 min, banque internationale 20 min (LVN) ;
  - yacht : un passage toutes les 40 min (GD l.247) ;
  - relais radio 20 min (TMF l.292) ; conteneur de valeur 30 min (TMF l.347) ;
  - fourgon, concession, villa, scellés : étape 1 (grands coups).
- **Fin d'un grand coup** : quand son butin est à l'abri ou saisi, ou quand sa fenêtre se ferme (yacht : départ du quai).
- **Une seule horloge** : le temps du serveur, déjà lu par `HotPointCiel` (l.192).
  - Elle repart de zéro à chaque démarrage, tant que rien n'est sauvegardé (PR l.45).
  - En V1, TR1 sauvegarde l'heure, la météo et les recharges (dates en temps universel).

### 5.10 Annonces
- **Yacht** : corne de brume pour tous, appel radio à la police (GD l.247).
- **Alarme d'un lieu** : un son, entendu à 100 m (hyp. : « Shop Robbery » de GTA Online). La police n'apprend le coup que par le signalement (GD l.106).
- **Cloche de l'église** quand une alarme part au village (TMF l.141) : V1, avec les sons (TS3).
- **Commerce fermé** après un vol : rideau et « FERMÉ », visibles de tous.
- **Ouvrir un coup ne demande aucun policier humain** (hyp. : les places de police sont toujours tenues, par des joueurs ou par l'IA, GD l.31). Question aux grands coups ; mesure en T10.

### 5.11 Coopération
- **Bandits** :
  - relever un allié en 5 s ;
  - ramasser le sac d'un allié à terre ; la trahison est permise (GD l.288, T06a) ;
  - porter les caisses à plusieurs : un seul aller au lieu de 3 (TMF l.221) ;
  - faire diversion (GD l.137) ; guetter ;
  - alliances en V1 (GD §7).
- **Police** :
  - relever un collègue ; appels radio partagés ;
  - prendre un appel, demander du renfort, finir une poursuite (TI1) ;
  - garder ensemble un grand coup annoncé ; réparer le relais radio (V1).
- **Voix** : voix de proximité et radio d'équipe intégrées au jeu complet (GD §11).

### 5.12 Rejoindre, quitter, changer de camp
- **Arriver en cours de partie** : on reçoit l'état des lieux (vidés, fermés, en recharge), comme pour la casse (TM3e).
- **Quitter** : un bandit recherché qui quitte le serveur lâche le butin qu'il porte, comme s'il était à terre (hyp. : règles des serveurs FiveM).
- **Revenir** :
  - dans le jeu complet, la réserve de planque est gardée tant que le serveur tourne (une reconnexion la retrouve) ; rien n'est sauvegardé au redémarrage (PR l.45) ; ce qu'on portait en partant est tombé au sol (T06s L3) ;
  - en V1, la chaleur et la place sont gardées quelques minutes (hyp. sans source), pour qu'on ne se déconnecte pas pour effacer sa chaleur.
- **Changer de serveur** : les recharges sont propres à chaque serveur, la progression est commune (Nakama). On l'accepte (hyp.) et on le mesure en V1-D.
- **Changer de camp** : seulement à chaleur 0, après une attente (hyp. sans source). L'écran de la police n'est plus visible après le changement. Question à Ibrahim (réseau).

---

## 6. La suite complète

**Méthode commune à tous les lots (CC) :**
- **12 étapes.** Chaque élément fait les 12 étapes de CC. Chaque fiche de système commence par son tableau de suivi : une ligne par élément, une colonne par étape (CC l.30-32).
- **Étape 1.**
  - Un tableau comparatif de jeux appréciés, avec sources et avis des joueurs, écrit **dans le dépôt** : `TASKS/JEU-<système>.md`, comme ASR.
  - Une méthode technique éprouvée, avec les en-têtes 5.8 cités.
- **Étape 2.** Les questions au créateur sont posées **en une fois** par système : 2 ou 3 choix et une recommandation. Aucun « plus tard » : un point ouvert devient du travail fait ou une question (CC l.10).
- **Étape 8.** Le jeu complet sauvegarde les éléments persistants par les services et règles définis dans `GAME_DESIGN.md` et `ARCHITECTURE.md`. Chaque élément écrit ce que TR1 devra garder.
- **Étape 9.** Les essais :
  - solo ;
  - réseau à 2 joueurs simulés (50 ms par sens, 1 % de pertes) ;
  - serveur dédié simulé, sur le modèle de `HotPoint.TP1.ServeurDedie` ;
  - « client tricheur refusé » ;
  - rattrapage par un joueur qui arrive en cours de partie, pour chaque état nouveau ;
  - charge à 14 joueurs (7/7), avec marge de sécurité si l'élément le demande.
- **Étape 10.** Ton essai : une note sur 20 et une phrase.
  - Les systèmes se valident dans des scénarios représentatifs de la partie complète, sur le serveur dédié.
  - Chaque élément est validé sur la carte et les contenus finaux du jeu.
- **Étape 11.** Un agent neuf relit tout : « rien ne manque ». Chaque manque est corrigé.
- **Étape 12.** La session documents met `GAME_DESIGN.md` à jour. Une ligne au journal, et l'enregistrement est poussé.
- **Un dossier, un propriétaire** (EN l.95). Chaque session a ses sous-dossiers.
  - Un événement nouveau dans `Core/` se demande à Ibrahim (PR l.152).
  - Exception : les champs que T04b ajoute elle-même (T04b l.52).
- **Git.**
  - **Règle du 06/11, 17 h** (remplace la précédente) : la branche TM3 contient tout (fusion d194f68f : conduite, `main` 6e4146ff, ville neuve) et compile seule. Tout le code des sessions de système s'y enregistre par `enregistrer.py --seulement=…`, `Player/`, `Crime/`, `Heat/` et `Prison/` compris.
  - La coordinatrice ajoute les chemins à `CHEMINS`, donne les créneaux de compilation et fusionne dans `main` après `Build.bat` et la suite « HotPoint ».
  - Fichiers partagés, propriétaires et tour de rôle : `TASKS/SESSIONS-SYSTEME.md`, « Git et fichiers partagés ».
- **Unreal.** Limite « un seul Unreal / une seule compilation » supprimée le 12/11.
  - Les études et les fiches (étapes 1 et 2) se font sans Unreal, en même temps.
  - Le code passe à tour de rôle, dans l'ordre des jalons. La coordinatrice tient l'ordre.
- **Journaux** : `_JOURNAL_TM3.md` (sessions dédiées), `_JOURNAL.md` (conduite), `_JOURNAL_COLLAB.md` (Ibrahim).

**Les systèmes et leurs sessions** (tableau à écrire dans `TASKS/JEU-COMPLET.md`, déjà prévu dans `CHEMINS`, `enregistrer.py` l.39) :

| Système | Session | Ses dossiers | Fiches reprises | Éléments |
| --- | --- | --- | --- | --- |
| Fouille et lieux | **fouille** (nouvelle) | `Source/HotPoint/Crime/Lieux/`, `Data/Lieux.csv`, `Data/Butin.csv`, `Tests/HotPointT06aTest.cpp` | T06a (lieux, fouille), T06b | lieux de la carte finale, points de fouille, objectifs communs, Maj + E, recharge, état répliqué, volumes « dedans » |
| Argent et sac | **argent-sac** (nouvelle) | `Crime/Sac/`, `Data/Sac.csv` (nouveau), colonnes `sac_*` de `Joueur.csv` | T06a (sac), ASR | sac et ses emplacements, mains (PORTER, avec carte-vivante), coffre de voiture, réserve de planque, conversion en pièces, équipement ; jeu complet : prix, boutique, garage (TE1) |
| Piste et signalements | **piste** (nouvelle) | `Heat/`, `Signalements.csv`, `Piste.csv`, `Chaleur.csv`, `ChaleurActes.csv` | T04b | signalements du jeu complet, `TEMOIN`, `CAMERA_LIEU`, `VU_VIGILE`, `TRACEUR_SAC`, actes de chaleur nouveaux |
| Arrestation et prison | **arrestation** (nouvelle) | `Prison/`, colonnes d'endurance de `Joueur.csv`, `Tests/HotPointT08*Test.cpp` | T08a, T10a | plaquage, endurance, menottes, saisie, mise à l'abri, réapparition du bandit, mesures de partie ; jeu complet : prison, sauvetage, fourgon, cellule et retour en partie (T08d) |
| Commissariat | **commissariat** (nouvelle) | `Source/HotPoint/Commissariat/`, `Data/Commissariat.csv` | — | réapparition de la police, armoire, départ des voitures ; jeu complet : réparation, fourrière |
| Commerces et commerçants | **commerces** (nouvelle) | `Source/HotPoint/Ville/Commerces/`, `Data/Commerces.csv` | — | bars, bars-tabacs, supérettes ouvertes, pharmacies, station, restaurant, hypermarchés, petits commerces, gérant IA, clients, horaires |
| Distributeurs | **distributeurs** (nouvelle) | `Source/HotPoint/Ville/Distributeurs/`, `Data/Distributeurs.csv` | — | forcer, carte volée |
| Banque | **banque** (nouvelle) | `Source/HotPoint/Ville/Banque/`, `Data/Banque.csv` | — | banque, agences, guichetiers et banque internationale |
| Grands coups | **grands-coups** (nouvelle) | `Source/HotPoint/Ville/GrandsCoups/`, `Data/GrandsCoups.csv` | TMF §3-§4 | yacht, conteneurs, fourgon, bijouterie, concession, relais, villa et scellés |
| Briques de la carte vivante | **carte-vivante** (nouvelle) | `Source/HotPoint/Ville/CarteVivante/` ; lit `Data/VilleNeuve/Fonctions.csv` (écrit par la session carte) | TMF §1, §5 | PRENDRE, PORTER, CACHER ; jeu complet : briques restantes |
| Police IA | Ibrahim | `Police/`, `Data/Police.csv` | T07a, T07b | poursuite, arrestation, gardes postés, « voir » des caméras (T07c), herse et barrage (T07e), délits de figurants et voitures IA (questions) |
| Interface | Ibrahim | `UI/` | T09a | écran du joueur, appels radio, message E, écrans permis, options, tutoriel (TU1) ; jeu complet : carte, profil F2 (TI1) |
| Réseau et serveurs | Ibrahim | `Net/`, `Config/`, `Source/*.Target.cs` | T09a, T09b | choix du camp, rejoindre, quitter, changer de camp, Steam ; socle réseau : serveur dédié, Nakama, voix, anti-triche et administration |
| Armes, dégâts, sirène | Ibrahim | `Weapons/`, `Vehicles/Degats/`, `Vehicles/Sirene/` | T05c, T02h, T02i | armes, munitions, « moteur cassé », sirène, klaxon, ambiance, gyrophare, « dedans / dehors » (T06b-1) |
| Sauvegarde et progression | **progression** (nouvelle, V1) | `Source/HotPoint/Monde/`, `Source/HotPoint/Profile/` | — | sauvegarde du monde (TR1), profils dans Nakama, niveaux des deux camps, progression et alliances |
| Sons | **sons** (nouvelle) | `Content/Sons/` (hors voitures et sirène), `Source/HotPoint/Sons/` | — | lieux, joueurs, PNJ, météo, mer, interface, musique (TS3) |
| Personnages joueurs | personnages-joueurs (existe) | `Source/HotPoint/Personnages/`, `Data/Personnages/`, `Content/Personnages/` | TP1 | joueuses, animations vues par les autres (TA1) |
| Carte | carte-tm3 (existe) | `Tools/ville_neuve/`, `Data/VilleNeuve/` (sauf `Cassables.csv`), `Content/VilleNeuve/`, `Source/HotPoint/VilleNeuve/` (sauf `Casse*`) | TM3, TMF | TM3f, TM3h, TM3i, positions de tous les systèmes, navigation de la police |
| Civils | pnj-civils (existe) | `Tools/pnj/`, `Data/PNJ/`, `Content/PNJ/`, `Source/HotPoint/Ville/Pietons/` | TM2 | civils, objets portés, témoins, modèles des commerçants |
| Casse | casse-objets (existe) | `VilleNeuve/Casse*`, `Cassables.csv` | TM3e | vitrines, baie vitrée de la concession |
| Conduite | conduite (existe) | `Vehicles/` (hors dossiers d'Ibrahim), plugins DVK | T02u, T02g1, T08b | voitures dans le quartier, poursuite en voiture ; jeu complet : vedettes (TV2), voitures de police IA |
| Documents | documents (existe) | documents de règles | — | L0, étape 12 de chaque système, textes de J5 |
| IA du jeu (API Claude) | **ia-du-jeu** (nouvelle, 06/11) | `Source/HotPoint/IA/`, `Tools/ia_relais/`, `Data/IA/`, `Tests/HotPointTIATest.cpp` | TIA | PNJ qui parlent, aiguilleur Haiku/Sonnet (IA23, coût à mesurer pour 14 joueurs, ≈ 185 h pour 250 €), voix, directeur ; clé de l'API jamais dans Git ni chez les joueurs |

| Jalon | Lots | Sessions |
| --- | --- | --- |
| Tout de suite | L0 Règles d'accord ; L0b `main` à jour ; L0c Études et fiches de tous les systèmes | documents ; coordinatrice ; toutes |
| **Lot A** socle et systèmes essentiels | T06a, T04b, T08a ; T07b, T09a ; serveur dédié et contrats Net | fouille, argent-sac, piste, arrestation ; Ibrahim ; Net |
| **Lot B** lieux et systèmes de criminalité complets | T08c, T06c, T06b-1, T06d-1, T06e, T07c, T06f, TM3i-1 ; T02g1, T08b, T10a ; T05c, T02h, T02i, T09b | commissariat, commerces, distributeurs, carte-vivante, grands-coups, carte-tm3, conduite, arrestation ; Ibrahim |
| **Lot C** carte finale, PNJ et expérience joueur | TM3f, TM3h, TM3i-2/3 ; T06b ; TM2, T06c-2 ; T06d-2 ; TB1 ; TS3 ; TA1 ; TS2, T05d, T02j, T02z-suite ; TIA-1 (texte, relais, budget, secours, avec T06c-2) ; TIA-2 (voix, central qui parle, policier IA qui parle, avant T10) | carte-tm3, fouille, pnj-civils, commerces, distributeurs, banque, sons, personnages-joueurs, conduite, ia-du-jeu |
| **Validation finale** tests entre amis et charge | TU1, T10, T11 ; TIA-3 (directeur, aide) | Ibrahim ; les deux ordinateurs ; ia-du-jeu |
| **V1 complète** stabilisation, déploiement et publication | V1-A à V1-E, TR1, TE1, T08d, T06g, T06h, TV2, T07e, TI1, TM3i-4, TRAD ; TIA-4 | voir la liste V1 ; ia-du-jeu |
| **J5** vers Steam | page, bande-annonce, Steamworks, budget des serveurs | documents, coordinatrice, toi |
| **Version 2** | GD §15 | rien à coder avant (GD l.388) |

### Tout de suite

**L0 — Mettre les règles d'accord**
- **But** : plus aucune règle contradictoire avant de coder.
- **Contenu** :
  - **GD** :
    - §2 (carte ; l.17 : « 20 lieux » ; l.18 : écrans permis ; « options ») ;
    - §4 (commerces, distributeurs, horaires, équipement) ;
    - §5 (`CAMERA_LIEU`, `VU_VIGILE`, balise du yacht) ;
    - §6 (PNJ qui travaillent) ; §8 (réapparition après l'arrestation) ;
    - §16 (questions nouvelles).
  - **PR** :
    - §1 et §3 : « 3 bâtiments » (l.9, l.32) ; « ne pas coder… boutique » et « effets de l'heure » (l.47) ;
    - §5 : lots nouveaux ;
    - §7 l.165 « rien à faire avant » : selon les décisions 2 et 5.
  - **EN** :
    - §2 : files des sessions, et T07c dans la file d'Ibrahim, avec son accord ;
    - l.37 : dossiers attribués à des sessions, plus à « Ahrmad » ;
    - §4 : sessions nouvelles et leurs dossiers ; l.61.
  - **`ARCHITECTURE.md`** : §3 (dossiers `Commissariat/`, `Ville/Commerces/`, `Ville/Distributeurs/`, `Ville/Banque/`, `Ville/GrandsCoups/`, `Ville/CarteVivante/`, `Monde/`, `Sons/`, `Personnages/`) ; l.106 (`Lieux.csv` n'est plus « version 1 »).
  - **Fiches** :
    - TMF l.64 (contre la décision 2), l.266 (convoyeurs), l.356 (remplacée par la décision du créateur du 06/11, 21 h 40) ;
    - T04b l.42 : `TEMOIN` dans la version complète ;
    - T06a : règle 6, et partage entre fouille et sac ;
    - T09a : message E sur deux lignes ;
    - T02h l.12 et l.91 : « ARRÊT 1A » périmé ; T02h et T02i mises d'accord avec DriftVehicleKit ;
    - fiche TM3 l.170-171 : tableau périmé. La casse est TM3e ; « prête pour le jeu » est TM3f (l.62).
  - **`Data/PNJ/Civils.csv`** : `CIVIL_15` est un garde de sécurité (décision du 06/11 au soir, déjà écrite par pnj-civils).
- **Fichiers** : documents (session documents) ; TMF et fiche TM3 (carte-tm3) ; `Civils.csv` (pnj-civils) ; T04b, T06a, T09a, T02h, T02i (leurs sessions).
- **Dépend de** : la section 7.
- **Terminé quand** : un agent neuf relit tout et ne trouve aucune contradiction ; ligne au journal.
- **Session** : documents.

**L0b — Remettre `main` à jour** (décision 3)
- **But** : que les deux ordinateurs travaillent sur le même jeu avant T07b et T09a.
- **Méthode** (écrite et vérifiée en lecture seule avant d'agir) :
  - `origin/main` est un ancêtre de la branche du dossier (99 commits). Une **avance rapide** suffit, sans changer de branche : `git push origin agent/claude/T02u-glisse-turbo:main`.
  - Pas de `git fetch origin main:main` suivi d'une fusion : cela fait entrer `main` dans la branche, pas l'inverse.
  - Ensuite, la branche TM3 (74 commits), sans changer de branche : `git merge-tree --write-tree`, puis `git commit-tree`, puis mise à jour de la référence.
  - Un conflit est signalé sur `Docs/Licences/LISTE.md` : il se résout à la main.
  - Jamais de `checkout` avec un Unreal ouvert.
- **Terminé quand** : `Build.bat` donne le code 0 sur le `main` fusionné, les suites sont vertes, et Ibrahim fait `git pull` puis compile.
- **Session** : coordinatrice, avec la conduite.

**L0c — Études et fiches de tous les systèmes**
- **But** : chaque système a son étude comparative et sa fiche complète avant de coder (CC, étapes 1 et 2).
- **Contenu** :
  - une étude `TASKS/JEU-<système>.md` et une fiche avec son tableau de suivi ;
  - les sources de la section 8 y sont écrites, avec leurs citations ;
  - les questions sont posées en une fois par système.
- **Ordre** : les contrats réseau, les données et les systèmes de base d'abord ; les autres sessions avancent en parallèle dès que leurs interfaces sont définies. Tous les systèmes sont destinés à la version complète.
- **Terminé quand** : un agent neuf a relu la fiche, et les questions sont posées.
- **Session** : chaque session de système.

### Lot A — Socle de gameplay, données et contrats serveur

**T06a — Lieux, fouille et sac** (fiche existante, partagée)
- **But** : un bandit fouille et porte son butin.
- **Contenu** : la fiche telle qu'elle est écrite. Deux ajouts, déclarés comme hypothèses dans la fiche :
  - le point de fouille est un **objectif** dont le type vient du CSV (CAISSE, COFFRE, RÉSERVE…), réutilisé plus tard ;
  - un seul joueur à la fois sur un objectif.
  - Les lieux sont intégrés à la carte finale avec leurs volumes, accès, repères et intérieurs définitifs ; les outils et gabarits de test restent hors du contenu livré.
- **Partage** :
  - session fouille : lieux, points de fouille, Maj + E ;
  - session argent-sac : sac, sac au sol, ramasser, et **d'abord** l'interface du sac et de ses emplacements dont TM2 a besoin.
- **Maj + E** : suivre la fiche (section E4). Le personnage passe « Maj tenue » au serveur dans `ServeurDebutInteraction`, et les objets le lisent sur l'acteur. `IHotPointInteractif` reçoit deux fonctions à corps vide, `DebutMaintien` et `FinMaintien` (raison dans la fiche, E4). `HotPointPersonnage.*` appartient à la session arrestation : la fouille lui demande ses retouches. Sinon, `HotPointVoiture.h`, `HotPointPorte.h` et le relevé de T05a devraient changer aussi.
- **Fichiers** : ceux de la fiche (section « Fichiers autorisés »), rangés dans `Crime/Lieux/` et `Crime/Sac/`.
- **Dépend de** : T05a (fait) ; L0b.
- **Terminé quand** :
  - la liste de la fiche (section « Terminé quand ») est cochée, `HotPoint.T06a.Reseau` compris ;
  - le serveur dédié simulé et le client tricheur sont verts ;
  - le tableau de suivi de CC est à jour.
- **Sessions** : fouille, argent-sac.

**T04b — La piste** (fiche existante)
- **Première action** : mettre la fiche d'accord avec GD l.115. `TEMOIN` passe au jeu complet : la règle du 06/11 est plus récente que la fiche du 20/10 (`CLAUDE.md`).
- **Contenu en plus** :
  - `TEMOIN` branché : le civil diffuse un événement « témoin ». C'est un nouvel événement de Core, à demander à Ibrahim ;
  - lignes `CAMERA_LIEU` et `VU_VIGILE` ;
  - `TRACEUR_SAC` pour la balise du yacht (GD l.247, plus récent que l.118) ;
  - actes `PERCUTER_POLICIER` et `VOL_VOITURE_POLICE` (fiche l.45).
- **Core** : T04b ajoute elle-même ses champs (fiche l.52-55) et le signale à Ibrahim.
- **Fichiers** : fiche l.61-64.
- **Terminé quand** : la liste de la fiche est cochée, plus l'étape 9 de CC.
- **Session** : piste.

**T08a — Plaquage, endurance, arrestation, mise à l'abri** (fiche à écrire)
- **Contenu** :
  - les chiffres de GD §8 et §10 ;
  - la réapparition du bandit (5.6 : planque, chaleur, protection), avec les questions de sa fiche ;
  - la saisie : le butin saisi est traité par le système de scellés et de persistance du jeu complet ;
  - Les valeurs sont comparées et validées dans des scénarios intégrés du jeu complet.
- **Fichiers** : `Prison/` et les colonnes d'endurance de `Joueur.csv`. Les colonnes de plaquage de `Police.csv` sont demandées à Ibrahim.
- **Dépend de** : T06a.
- **Terminé quand** : `HotPoint.T08a.*`, réseau, serveur dédié simulé et client tricheur sont verts ; les 3 versions sont prêtes.
- **Session** : arrestation.

**T07b, T09a** (Ibrahim)
- T07b ne change pas.
- T09a change, si Ibrahim est d'accord : message E sur deux lignes, emplacements du sac, liste des joueurs.

**Validation d'intégration A** : les systèmes de base fonctionnent sur serveur dédié et clients distants ; les systèmes suivants peuvent être intégrés selon leurs dépendances.

### Lot B — Commerces, commissariat, distributeurs et grands coups complets

**T08c — Le commissariat qui fonctionne, partie 1** (nouveau)
- **But** : la police réapparaît, se réarme et part en voiture du commissariat.
- **Contenu** :
  - ligne `COMMISSARIAT` de `Lieux.csv` : bâtiment et intérieur définitifs sur la carte complète ;
  - points posés par le serveur : réapparition (remplace le point de départ, GD l.180), armoire à munitions, départ des voitures de police ;
  - se réarmer au coffre de la voiture de police (GD l.171), avec la session conduite ;
  - voiture saisie rendue à son point de départ (GD l.203).
- **Fichiers** : `Commissariat/`, `Data/Commissariat.csv`. Un point d'accroche est demandé à Ibrahim dans `Weapons/HotPointSante.cpp` (réapparition).
- **Dépend de** : T06a, T08a.
- **Terminé quand** :
  - `HotPoint.T08c.*` est vert : réapparition en 30 s, armoire, voiture ;
  - réseau, serveur dédié simulé, client tricheur ;
  - vérification sur plusieurs PC et serveur dédié dans les scénarios de braquage complets.
- **Session** : commissariat.

**T06c — Commerces complets de la ville** (nouveau)
- **But** : voler dans un bar, un bar-tabac ou une supérette, ouverts ou fermés, avec les briques de T06a.
- **Contenu** :
  - types `BAR` et `TABAC` ;
  - objectifs `CAISSE`, `COFFRE_BUREAU`, `STOCK` ; lignes de `Butin.csv` (section 3) ;
  - rideau « FERMÉ » pendant la recharge ; état répliqué et rattrapé ;
  - **un gérant complet** qui se déplace, lève les mains, riposte et peut mourir ; il utilise le système commun de PNJ de TM2 (santé, mort, corps, animations, réplication et réactions). Ses réactions sont lues dans `Data/Commerces.csv` ; T06c-2 ne remplacera que le modèle et les gestes ;
  - Le lot intègre aussi le braquage, les ripostes et « À terre ! » (fiche T06c, A6 à A8), l'arme du gérant (O11) et le gérant tué (S9) ;
  - un seul acteur de commerce par emplacement ; son état ouvert/fermé dépend des horaires communs et de la recharge, déterminés par le serveur.
- **Fichiers** : `Ville/Commerces/`, `Data/Commerces.csv`. Les lignes de `Lieux.csv` et `Butin.csv` sont demandées à la session fouille. Un événement nouveau du gérant se demande à Ibrahim.
- **Dépend de** : T06a, T04b ; décisions 4 et 5.
- **Terminé quand** :
  - essais verts, réseau, serveur dédié simulé, client tricheur ;
  - ton essai de 10 min, avec une note sur 20 : « voler un bar-tabac, est-ce amusant ? ».
- **Session** : commerces.

**T06b-1 — Dedans ou dehors** (intégration selon la dépendance à T06a)
- **But** : sortir une arme dans un commerce ne rend pas recherché. Dehors, si (GD l.298).
- **Contenu** : `EstDehors()` (`Weapons/HotPointArmes.h` l.55) lit les volumes des lieux (`AHotPointLieu::EstDedans`, T06a).
- **Terminé quand** : l'essai « arme sortie dans la supérette : pas recherché ; sur le trottoir : recherché » est vert, réseau compris.
- **Session** : Ibrahim, à la demande de la session fouille.

**T06d-1 — Distributeurs : forcer** (nouveau)
- **Contenu** :
  - forcer (Maj + E ; durée et montant : étape 1) et alarme ;
  - recharge par grappe ;
  - chaque distributeur est un acteur répliqué posé par le serveur, jamais une simple instance de maillage (section 8).
- **Fichiers** :
  - code : `Ville/Distributeurs/`, `Data/Distributeurs.csv` ;
  - positions : `Data/VilleNeuve/Distributeurs_VilleNeuve.csv` (carte-tm3, TM3h) ;
  - modèle 3D : carte-tm3 (TRELLIS.2 ou Blender), après les croquis.
- **Dépend de** : T06a ; décision 5.
- **Terminé quand** : essais verts (forcer, alarme, recharge par grappe, client tricheur), réseau ; ton essai.
- **Session** : distributeurs.

**T06e — Briques PRENDRE, PORTER, CACHER** (nouveau, TMF §1)
- **Contenu** :
  - PRENDRE ;
  - PORTER : à deux mains, vitesse selon ASR 5.5, rangement dans le coffre de voiture ;
  - CACHER : dans une corbeille, 9 min (T06s, Q7) ;
  - lecture de `Fonctions.csv` (écrit par la session carte, TMF §5) ;
  - les actes de GD l.245 dans `ChaleurActes.csv`, demandés à la session piste.
- **Fichiers** : `Ville/CarteVivante/`.
- **Dépend de** : T06a, T08a ; réponses à ASR.
- **Terminé quand** : essais verts et réseau. La caisse lâchée à terre est reprise par un bandit, ou saisie par un policier.
- **Sessions** : carte-vivante ; argent-sac pour PORTER.

**T07c — Policiers IA postés et caméras** (nouveau ; dans la file d'Ibrahim après T05c, si Ibrahim est d'accord)
- **Contenu** :
  - gardes pris selon la décision 7 ;
  - le « voir » des gardes et des caméras, avec la même jauge que T07a ;
  - zone privée (idée de Payday 3) ;
  - le signalement passe par la piste.
- **Fichiers** : `Police/`, `Police.csv`.
- **Dépend de** : T07b, T04b ; décision 7.
- **Terminé quand** : `HotPoint.T07c.*` vert, réseau compris. Avec 7 policiers humains, aucun garde n'est posté ; le plafond de la décision 7 est tenu.
- **Session** : Ibrahim.

**T06f — Le yacht complet** (ta décision, TMF décision 3)
- **Contenu** :
  - cycle de 12 min toutes les 40 min, sur l'horloge du serveur ; corne de brume, appel radio ;
  - coffre ; 3 caisses ; balise (`TRACEUR_SAC`) ;
  - coffret électrique (120 s sans caméras) ; diversion.
- **Où** :
  - sur la ville neuve (décision 1 = B). Ponton, passerelle, guérite, caméras et coffret sont déjà posés (RVN). La session carte intègre la navigation de la jetée, le salon, le coffre, les caméras et les repères dans le jeu complet ;
- **Fichiers** : `Ville/GrandsCoups/`. La partie carte : carte-tm3.
- **Dépend de** : T06e, T07c, T08a, T04b.
- **Terminé quand** : essais verts, réseau, serveur dédié simulé ; ton essai, avec une note sur 20.
- **Sessions** : grands-coups ; carte-tm3.

**Autres lots du lot B :**
- **T02g1** : à réécrire par la session conduite pour DriftVehicleKit, car la voiture Chaos est sortie du projet. Elle débloque T08b, T02h et T02i (PR l.110-113). Elle entre dans la file de la conduite, après T02u.
- **T08b** (poursuite en voiture, voiture saisie) : session conduite, avec la session arrestation.
- **T10a** (mesures) : fiche à écrire. Elle ajoute les braquages par type de lieu et les gains par minute. Session arrestation.
- **T05c, T02h, T02i, T09b** : Ibrahim.

**Validation d'intégration B** : les parcours de vol, braquage, signalement, intervention policière et extraction fonctionnent ensemble sur serveur dédié.
- Tu essaies en plus : un bar-tabac ouvert et fermé, un distributeur, le commissariat, le yacht.
- Prix de la décision 5 avant cet arrêt : environ 5 à 7 séances de plus avec A, 7 à 10 avec B (hyp. : tailles de PR §5, S = 1 séance, M = 2 à 3).

### Lot C — Carte finale, personnages, intérieurs, interface et présentation

**TM3f — Prête pour le jeu** (nom de la fiche TM3, l.62)
- **Contenu** :
  - coques ouvertes, avec une porte ;
  - navigation de la police : méthode et coût mesurés (section 8) ;
  - vraies voitures à l'approche ;
  - départs : bandits aux planques, police au commissariat ;
  - `?Zone=Centre` (taille de carte, GD l.385) ;
  - eau et bords (fiche TM3 l.101). Pour un piéton tombé à l'eau : échelle ou retour au départ (hyp.) ;
  - colonne « nom affiché » dans LVN.
- **Terminé quand** :
  - relevé VERT et photos ;
  - essai réseau de la navigation ;
  - heure et météo identiques sur 2 PC (GD l.227) ;
  - ton essai.
- **Session** : carte-tm3.

**TM3h — Lieux, repères et enseignes du jeu complet**
- **Contenu** :
  - nouveaux types dans `LieuxPlan.csv` et dans les nombres attendus de `plan.py` (l.890-891), après L0 ;
  - lettres F, J, K, Q, W, Y et chiffres (`facades.py` l.348) ;
  - enseignes inventées, après les croquis ;
  - repères **restants** : comptoir, caisse, coffre, porte de service, distributeurs, 361 conteneurs, cargo, coffre du yacht.
  - Déjà faits (RVN, f66b2882 et f3a60e69) : station, restaurant, concession, pylône, château d'eau, grues, city stades, éléments du yacht.
- **Fichiers** : `Tools/ville_neuve/`, `Data/VilleNeuve/` (sauf `Cassables.csv`). `Reperes_VilleNeuve.csv` est écrit par le code, jamais à la main.
- **Terminé quand** : `plan.py` sans erreur, avec les nouveaux types comptés ; construction faite ; relevé VERT ; photos ; ton essai.
- **Session** : carte-tm3.

**TM3i — Les intérieurs, en 4 vagues** (décision 8)
- **Vagues** :
  - TM3i-1 : yacht (salon, coffre) ; commissariat (hall et couloir, vestiaire et armoire, cour) ;
  - TM3i-2 : supérette, bar, bar-tabac, planque, **pharmacie** (lieu de soins, `GAME_DESIGN.md` §4, règle du 07/11), boulangerie et snack (déplacés de TM3i-4 le 07/11 : les packs StorePropsCollection et Vendors_And_Customers les meublent) ;
  - TM3i-3 : banque (hall, salle des coffres), bijouterie, armurerie ;
  - TM3i-4 : tous les autres lieux de §3 (station, restaurant rapide, hypermarché, agence, banque internationale, boutique, maisons, villa, entrepôt, cellules, scellés, place de réparation, concession, garage) ;
  - vagues complétées par la fiche TM3i (S12) : aucun lieu sans vague.
- **Pour chaque vague** :
  - 3 ou 4 croquis de styles différents te sont montrés d'abord (`STYLE.md` l.5) ;
  - même programme Blender que la carte ;
  - navigation à l'intérieur ;
  - intérieurs exclus des maillages vus de loin.
- **Terminé quand** : relevé VERT ; un policier IA entre et sort ; ton essai.
- **Session** : interieurs (carte-tm3 perce les façades, pose les acteurs intérieurs, fait la navigation TM3f).

**T06b — Les lieux habillés** (fiche à écrire, PR l.129)
- **Contenu** : sur la carte finale, les objectifs sont posés aux repères des intérieurs définitifs.
- **Session** : fouille.

**TM2 (en cours), puis T06c-2 — Des gérants vivants**
- **Contenu** :
  - le gérant utilise son modèle, ses animations et ses comportements définitifs ;
  - gestes de travail, clients posés, horaires (décision 6).
- **Modèles** : la session civils les fabrique. Ce sont des lignes nouvelles de `Civils.csv`, en homme et en femme ; le nombre de variantes est fixé à l'étape 1.
- **Dépend de** : TM2 étape 8 (IA des civils, `TM2-methode-civils.md` l.88), T06c, TM3i-2.
- **Terminé quand** :
  - essais verts, réseau compris ;
  - coût mesuré avec 14 joueurs simulés ;
  - ton essai : « le vol du bar-tabac est-il vivant et drôle ? ».
- **Sessions** : commerces (IA, réactions) ; pnj-civils (modèles). La caisse reste dans `Crime/Lieux/` (session fouille).

**T06d-2 — Distributeurs : carte volée**
- Après les portefeuilles de TM2. Session distributeurs.

**TB1 — La banque complète** (après intégration des systèmes de fouille, signalements, gardes et intérieurs)
- **Contenu** :
  - les 6 points de fouille de LVN ;
  - des guichetiers (même IA que le gérant) et 1 policier IA posté ;
  - caméras, sac à traceur, distributeurs en façade ;
  - les agences, si tu dis oui.
- **Dépend de** : T07c, T06c, TM3i-3, T04b (`TRACEUR_SAC`).
- **Terminé quand** : les 12 cases de CC sont faites, ton essai compris.
- **Session** : banque.

**TS3 — Les sons** (nouveau)
- **Contenu** : lieux, joueurs, PNJ, météo, mer, interface, cloche de l'église, musique (si tu en veux).
- **Règles** : Sons sous licence libre ou calculés, comme le moteur des voitures.
- **Recherche** des sons libres : session ressources, avec ton accord.
- **Pas dans ce lot** :
  - sirène, klaxon, ambiance de ville, gyrophare : Ibrahim (T02i) ;
  - armes : T05d ;
  - moteur : conduite.
- **Terminé quand** : les 12 cases de CC sont faites ; ton essai à l'oreille.
- **Session** : sons.

**TA1 — Les animations des joueurs** (nouveau)
- **Contenu** :
  - vues par les autres : porter à deux mains, être menotté, plaqué, à terre, relever, crocheter, forcer, sauter d'une voiture ;
  - corps de femme (fiche TP1 l.146).
- **Dépend de** : TP1, T08a, T06e.
- **Terminé quand** : essai réseau (l'autre joueur voit le bon geste) ; ton essai.
- **Session** : personnages-joueurs.

**À intégrer selon les dépendances** : TS2, T05d, T02j, T02z-suite ; tes essais de TM3e, TP1 et T02p.

**ARRÊT 2** (style), puis ton essai sur la ville neuve.

### Validation finale — Partie complète entre amis et tests de charge

**TU1 — La première arrivée (tutoriel)** (nouveau)
- **Contenu** :
  - création du personnage (TP1) et choix du camp ;
  - apprendre dans le monde, sans écran de cours séparé (GD l.18) : E, Maj + E, sac, planque ; plaquer, menotter, appels radio.
- **Terminé quand** : au test T10, un ami qui n'a jamais joué réussit son premier vol ou sa première arrestation en moins de 10 min (hyp. sans source).
- **Session** : Ibrahim (`UI/`). Les textes viennent de la session documents.

**T10 et T11 :**
- **T10** : la liste de contrôle ajoute les commerces, les distributeurs, le commissariat, le yacht et les gérants. Mesures par type de lieu.
- **T11** : charge à 14 joueurs (7 policiers, 7 voleurs), 60 civils (commerçants compris) et policiers IA selon le scénario. Toute location de machine se fait avec ton accord écrit.

### V1 complète — Intégration finale, stabilisation et publication

> Les identifiants V1-A à V1-E sont des lots de production internes, pas des versions partielles à livrer. Aucune version réduite ou publique n'est publiée avant que la carte complète, les systèmes prévus et les validations de la V1 soient terminés.
- **Socle réseau complet** (Ibrahim, `Net/`; ancien identifiant V1-A) :
  - créer la cible serveur dédiée Linux/Windows avec le socle réseau initial ; compiler et exécuter le jeu sur un vrai processus serveur dédié dès les premiers essais réseau ; durcir et déployer l'infrastructure de production avant la publication ;
  - choix du camp 7/7, changement de camp ;
  - Nakama ; voix ;
  - anti-triche : contrôle de chaque demande, journal des refus, sanctions par identifiant Steam, anti-triche gratuit trouvé sur GitHub, jamais au niveau noyau (GD §12, `AGENTS.md` §7) ;
  - liste des serveurs, fichier de réglage, administration, versions, reprise après un plantage ;
  - progression sur les serveurs communautaires.
  - Terminé quand : un serveur tourne 24 h sans fuite de mémoire ; le client tricheur est refusé ; une version différente est refusée.
- **V1-B — Monde complet** : carte finale de 2 km² au plus (tolérance 0,2 km²), 20 lieux et plus, tous les quartiers, commissariat, planques, boutiques, herse, barrage, intérieurs, circulation et systèmes de navigation. Le centre-ville peut être utilisé en premier dans les tests d'intégration, mais la carte réduite n'est pas le contenu livré.
- **V1-C** (session progression) :
  - joueurs dans Nakama ; niveaux et déblocages des deux camps ;
  - supprimer son personnage (GD l.265) ; pseudo ; alliances (GD §7).
- **TR1** (session progression, `Monde/`) : sauvegarde des stocks, des recharges en temps universel, de l'heure, de la météo et des scellés.
  - Terminé quand : redémarrer le serveur au milieu d'une recharge ne remet rien à zéro.
- **TE1** (session argent-sac) : prix, boutique, garage.
- **T08d** (session arrestation) : prison complète (GD §9). Le fourgon utilise la même technique que le fourgon blindé.
- **T06g** (session grands-coups) : conteneurs, fourgon blindé, bijouterie, concession, relais radio, villa, scellés. La banque internationale reste à la session banque (V1). Une ligne de suivi par coup.
  - Vitrines et baie vitrée : session casse.
  - Carrosserie du fourgon : session carrosseries.
- **T06h** (session carte-vivante) : les briques restantes.
  - GRIMPER (échelles, halls traversants, porches) ;
  - OBSTACLE (borne à incendie, jet d'eau de 30 s) ;
  - se cacher dans un conteneur à ordures ; repérage ×0,7 sur un banc ou sous un parasol ;
  - linge des balcons ; lampadaire cassé qui fait une zone sombre la nuit ;
  - caméras des feux ; portillons des city stades ; caméra du hall des tours.
- **TV2** (session conduite) : vedettes, fuite et extraction par la mer, réponse de la police sur l'eau (TMF décision 5).
- **T07e** (Ibrahim) : herse et barrage (GD l.257-258) ; gyrophare (suite de T02i).
- **TI1** (Ibrahim) : carte de la ville, profil F2, options complètes, appels radio qu'on peut prendre.
- **TM3i-4** (session intérieurs ; carte-tm3 pose les portes et les emprises).
- **TRAD** : traduction en anglais, si tu dis oui.
- **V1-D — Validation prépublication** : essais complets sur serveurs dédiés jusqu'à 14 joueurs (7/7), voix intégrée et tous les contenus de la V1 réunis. Le test public intervient seulement après la clôture du contenu complet.
- **V1-E — Clôture de contenu et de progression** : vérifier que la carte entière de 2 km² au plus, les 20 lieux et plus, le profil F2, les titres, les systèmes de progression et tous les contenus prévus sont intégrés et validés avant la publication. Ce lot ne correspond pas à une extension après une V1 réduite.
- **Points de conception à finaliser avant leur intégration** (GD §16) : policiers IA en voiture (l.412) ; « Coup de filet » et courses de rue (l.406) ; délits de la route (l.416).

### Publication sur Steam
- Page Steam, bande-annonce, intégration Steamworks, budget des serveurs (ta décision, GD l.403).
- Sessions : documents (textes) et coordinatrice. Rien n'est payé sans ton accord.

### Version 2 (GD §15 : « rien à coder avant »)
- Artifice, extincteur, bouclier, policier en civil, policier corrompu, armes réservées à la police, armes lourdes des bandits, drone, filet-grappin, 2e personnage.

---

## 7. Décisions du plan (prises le 06/11 et le 07/11)

Les décisions 3 et 4 sont prises par toi le 06/11. Les autres sont prises le 07/11 par la session documents, d'après ta règle « Décider soi-même » : tu es informé. Les choix A, B et C restent écrits pour l'historique.

1. **La carte du jeu complet** — **Prise le 07/11 par la session documents (« Décider soi-même ») : B.**
   - A : la ville neuve devient la carte du jeu.
   - B : tu fais d'abord ton essai au volant (`Tools\Essayer_ville_neuve.bat`, 10 min), puis tu choisis.
   - C : on garde `L_Ville`.
   - Ce que A change :
     - le travail d'Ibrahim sur `L_Ville` (TM1a, TM1b, navigation de Paris) ne sert plus au jeu ;
     - les horaires et le yacht n'existent que sur la ville neuve ;
     - la carte fait désormais 2 km² au plus (décision du créateur, 12/11) : plus de jeu limité au centre.
   - **Recommandation : B tout de suite, en visant A.** Tous les lieux et leurs données sont sur la ville neuve ; `L_Ville` n'en a aucun.

2. **Comment organiser le travail** (ta règle : un système = une session, CC l.8) — **Prise le 07/11 par la session documents (« Décider soi-même ») : B.**
   - A : une session par système, toutes sur ton PC. Les études et les fiches tout de suite ; le code en parallèle (limite « un seul Unreal » supprimée le 12/11).
   - B : comme A, mais la police, l'interface, le réseau et les armes restent sur le PC d'Ibrahim (ses dossiers, son propre Unreal), avec son accord.
   - C : une seule session « boucle » pour tout le cœur du jeu (contraire à ta règle).
   - **Recommandation : B.** Le PC d'Ibrahim évite d'attendre le seul Unreal de ton PC, et ces dossiers sont déjà les siens (EN §2, « Dossiers de code »).

3. **Remettre `main` à jour maintenant ?** — **Prise par toi le 06/11 (« Oui envoie tout ») : A.** Fait (`main` à jour, 6e4146ff).
   - A : oui. La conduite (99 commits, pas encore notée par toi) et la ville neuve (74 commits) entrent dans `main`.
   - B : attendre tes essais de conduite T02s à T02u.
   - C : ne rien fusionner. Les sessions de code travaillent sur la branche du dossier.
   - **Recommandation : A.** Ibrahim a besoin du même jeu pour T07b et T09a. La conduite reste réglable après, par ses CSV.

4. **Le gérant pendant un vol** — **TRANCHÉE par le créateur le 06/11 à 21 h 40, au-delà du choix C** : « comme un vrai criminel » ; négocier, voler, braquer, frapper ou tuer tout PNJ ; le PNJ volé s'en rend compte tout de suite (sauf un vol en douce, de dos et sans témoin : il ne s'aperçoit de rien, 07/11), et parfois frappe ou tire (§4). Les choix ci-dessous sont gardés pour l'historique.
   - A : on ne vole que quand c'est fermé. Quand c'est ouvert, le gérant n'est qu'un témoin.
   - B : on vole aussi quand c'est ouvert, sans menacer.
     - Le bandit force la caisse. Le gérant sonne l'alarme ou s'enfuit appeler la police.
     - Si une arme est sortie, il fuit (règle validée, TMF l.356).
Le personnage peut être blessé, transporté en otage ou utilisé comme bouclier humain selon les règles de gameplay.
   - C : braquage arme au poing. Le gérant lève les mains et remplit le sac. Cela change TMF l.356,.
   - **Recommandation : B.** Tes gérants vivent et réagissent, sans changer une règle que tu as validée.

5. **Quels nouveaux lieux sont intégrés à la V1 complète ?** Ils s'ajoutent aux 20 lieux de GD l.17. — **Prise le 07/11 par la session documents (« Décider soi-même ») : A, avec la banque dès que ses dépendances techniques sont intégrées (TB1).**
   - A : bars, bars-tabacs, distributeurs (forcer) et un commissariat qui fonctionne. Environ 5 à 7 séances de plus avant la validation intégrée du parcours complet (hyp.).
   - B : A, plus la banque. Environ 7 à 10 séances de plus (hyp.).
   - C : aucun ; tout attend après T10 (PR §7, « Après T10 : vers la version 1 »).
   - À changer avec A ou B : PR §1 et §3 (« 3 bâtiments », « ne pas coder… boutique »), T06a règle 6, TMF l.75, GD l.17.
   - **Recommandation : A, avec la banque dès que ses dépendances techniques sont intégrées (TB1).** La banque dépend des gardes postés, des caméras, de la balise et des intérieurs ; leur intégration suit les dépendances documentées.

6. **Les horaires des commerces** — **Prise le 07/11 par la session documents (« Décider soi-même ») : B.**
   - A : tout est ouvert tout le temps.
   - B : horaires selon l'heure du jeu.
     - Ouvert = gérant et clients. Fermé = rideau, cambriolage, caisse vide.
     - Cela lève l'interdit de PR §3 (« Ne pas coder ») ; seulement sur la ville neuve (décision 1).
   - **Recommandation : B.** Le jour et la nuit donnent deux façons de jouer.

7. **Les gardes et les 10 places de police** — **Prise le 07/11 par la session documents (« Décider soi-même ») : B.**
   - Le yacht demande 6 gardes. Au palier 4, 8 policiers IA poursuivent. Cela fait 14, plus que 10 (GD §3, « Les deux camps » ; GD §5, « La chaleur »).
   - A : les postes d'abord. Un grand coup est toujours gardé, et moins de policiers IA poursuivent.
   - B : la poursuite d'abord. Les gardes prennent seulement les places qui restent ; sinon, caméras, alarme et appel radio (TMF, décision 2). Un garde posté ne quitte pas son poste.
   - C : des gardes en plus des 10 places. Cela change GD l.31 et ta décision 2 de TMF.
   - **Recommandation : B, avec un seul lieu à la fois qui reçoit des policiers IA postés ; les lieux privés n'ont que leurs vigiles ; la banque a en plus 2 policiers postés (GD §6, « La carte vivante »).** La diversion entre bandits marche alors d'elle-même (GD §5, « Le central »).

8. **Les intérieurs** — **Prise le 07/11 par la session documents (« Décider soi-même ») : A.**
   - A : un intérieur simple par type de lieu ; on entre partout.
   - B : seulement la banque, la bijouterie, le commissariat et le yacht. Les petits commerces se volent depuis la porte.
   - C : aucun intérieur ; tout se fait depuis la rue.
   - **Recommandation : A, en 4 vagues (TM3i-1 à TM3i-4), avec des croquis avant chaque vague.** Un modèle par type, fait par le programme de la carte, et la police voit dedans.

**Le couteau** — **Prise le 07/11 par la session documents (« Décider soi-même »)** : le couteau en main est l'arme de repos, pas un objet illégal ; s'en servir pour braquer ou frapper est une violence (GD §8, « Objets illégaux » ; même règle que le code, `Source/HotPoint/Weapons/HotPointArmes.cpp`).

**Les questions qui viendront avec les fiches de système** (étape 2 de CC, posées en une fois par système ; ma recommandation entre parenthèses) :
- **Argent et sac** :
  - les 8 décisions d'ASR §5 (A partout ; les armes mises à l'abri sont comprises dans 5.7 A) ;
  - Q1 à Q8 de `TASKS/T06s-argent-sac-rangement.md` :
    - gros coups et plafond du sac : sans objet depuis le 07/11 (argent sans plafond, GD §4) ;
    - butin saisi au-delà des 5 000 des scellés (pas de plafond : rien n'est détruit) ;
    - passer son sac (le poser) ;
    - poussette (ne se vole pas) ;
    - poche et oubli : sans objet depuis le 07/11 (plus de poches : 6 emplacements du sac, GD §4) ;
    - coffre d'une voiture garée (saisissable, puis scellés après le délai) ;
    - durée du sac au sol (5 min, T06s Q10) ; sac caché dans une corbeille : 9 min (Q7) ;
    - prix (étudiés avec TE1, après T10a) ;
  - le garage payant est déjà validé pour repeindre (TMF l.147) ; réparer reste à GD §16.
- **Arrestation** : chaleur après l'arrestation (remise à 0) ; lieu de réapparition (une planque loin de la police) ; bandit plaqué ou menotté qui quitte le jeu (arrêté). Le butin porté à la déconnexion est posé par la session argent-sac (T06s L3 : il tombe au sol).
- **Commissariat** : peut-on reprendre sa voiture à la fourrière (non) ; un 2e poste de police, pour la réapparition seulement, loin des grands coups (non).
- **Commerces** :
  - bars montrés comme des cafés, sans alcool ni marque visibles, et clients tirés dans toute la palette (oui, GD §13) ;
  - nombre d'hypermarchés braquables (3 au plus, à confirmer par l'étude) ;
  - gérant qui reconnaît une tenue signalée (oui, en V1).
- **Distributeurs** : forcer, carte volée, ou les deux (les deux).
- **Banque** : agences bancaires (oui, en V1).
- **Grands coups** :
  - aucun policier humain requis pour ouvrir un coup (oui) ;
  - convoyeurs : civils qui fuient et appellent ; parfois l'un d'eux sort une arme et tire ; les blesser ou les tuer est une violence (TMF §4, « Le fourgon blindé ») (oui) ;
  - points de vie du fourgon (le même `vie_max` que les autres, GD §6, « Véhicules ») ;
  - yachts au mouillage (oui, avec les vedettes).
- **Carte vivante** : égouts, toits accessibles partout, grue qui soulève un conteneur (non) ; deux-roues (V1).
- **Police (Ibrahim)** : délits de figurants. Soit une exception à GD §6, « Les civils » (les civils ne sont jamais recherchés), soit le figurant s'enfuit et disparaît (la fuite). Cette réponse bloque aussi une 3e sorte d'annonce du directeur IA (TIA, IA15).
- **Interface (Ibrahim)** :
  - écrans permis malgré GD l.18 : écran titre, serveurs, options, pause (oui) ; salon d'attente (non) ;
  - téléphone dans le jeu (non, tout à l'écran) ;
  - traduction en anglais (oui, avant Steam).
- **Réseau (Ibrahim)** :
  - changer de camp (à chaleur 0, avec une attente) ;
  - progression comptée sur les serveurs officiels seulement (oui) ;
  - anti-triche : gratuit, trouvé sur GitHub, jamais au niveau noyau (décidé : GD §12, `AGENTS.md` §7 ; branché en V1-A).
- **Civils** : `CIVIL_15` « vigile » : **tranché** le 06/11 au soir : garde de sécurité armé (voir §4).
- **Heure et météo** (GD §16, « À décider », après ton essai sur la ville neuve) : la nuit, la police IA voit moins loin (oui) ; sous la pluie, le sol est glissant (non : une seule conduite).

---

## 8. Méthodes techniques retenues, avec sources

**D'où viennent les références :**
- Les en-têtes Unreal sont dans `C:\Program Files\Epic Games\UE_5.8\Engine\`.
- « vérifié » = ligne relue pour ce plan.

| Besoin | Méthode retenue | Sources |
| --- | --- | --- |
| Maj + E, un seul joueur à la fois, barre vue de tous | Le personnage passe « Maj tenue » en paramètre de sa demande ; le serveur le vérifie. `IHotPointInteractif` reçoit deux fonctions à corps vide, `DebutMaintien` et `FinMaintien` (T06a, E4). Le serveur chronomètre déjà. L'objectif réplique son occupant et l'heure de début ; chaque client dessine la barre (affichage seulement) | `Source/HotPoint/Player/HotPointInteractif.h` l.33-42 ; `HotPointPersonnage.cpp` l.455 ; `Engine/Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72 `GetServerWorldTimeSeconds` (vérifié). Idée de plusieurs options par objet : `FInteractionOption` de Lyra, idée seulement (https://x157.github.io/UE5/LyraStarterGame/Interactions) |
| Objectifs (caisse, coffre, distributeur, coffre du yacht) | Une seule classe, dont le type vient du CSV. Posée par le serveur et répliquée. `SetNetDormancy(DORM_DormantAll)` après la pose, `FlushNetDormancy()` à chaque changement. Pas `DORM_Initial`, qui ne vaut que pour un acteur placé dans la carte. Un distributeur est un vrai acteur, jamais une instance de maillage | `Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.3174, l.3178, l.4648 (`SetNetCullDistanceSquared`) ; `Engine/Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.3604, l.3607-3608 (vérifiés) ; https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-network-dormancy-in-unreal-engine |
| État des lieux (vidé, fermé, en recharge) | Chaque objectif est un acteur répliqué : le moteur rattrape seul qui arrive en cours de partie. La liste répliquée « comme la casse » est écartée (fiche T06a, « Hypothèses et écarts ») | `Source/HotPoint/VilleNeuve/CasseMonde.h` l.12, l.30 (modèle écarté) |
| Crime, chaleur, recherché | Aucun système nouveau : on diffuse un `FHotPointCrime`. Un nouveau délit = une ligne de `ChaleurActes.csv` | `Core/HotPointTypes.h` ; `Heat/HotPointChaleur.cpp` ; `Crime/HotPointCrimes.cpp` |
| Signalements nouveaux | Le « voir » (gardes, caméras) est dans `Police/`, avec la jauge de T07a. Le « signaler » est dans `Heat/` (`Signalements.csv`). Le témoin passe par un événement de Core, demandé à Ibrahim | T04b l.42, l.52-55 ; PR l.152 |
| Gérant IA | Contrôleur d'IA en C++ sur le serveur, comme `AHotPointPolicierIA`. Il réagit aux événements (arme sortie, caisse forcée) et teste une seule fois s'il voit le bandit. Pas d'AIPerception, pas de Mass, pas d'ouïe : les événements suffisent. StateTree en V1 seulement | `Police/HotPointPolicierIA.h` ; `Core/HotPointEvenements.h` ; `Engine/Source/Runtime/AIModule/Classes/Perception/AISense_Hearing.h` l.106 (vérifié, non retenu) ; `Engine/Plugins/Runtime/GameplayStateTree/Source/GameplayStateTreeModule/Public/Components/StateTreeAIComponent.h` l.16 (vérifié) ; `TASKS/TM2-methode-civils.md` l.88-102 |
| Clients assis au bar ou en terrasse | Smart Objects, sur le serveur seulement. Modèle : le banc du Game Animation Sample | `Engine/Plugins/Runtime/SmartObjects/Source/SmartObjectsModule/Public/SmartObjectSubsystem.h` l.295 (vérifié) ; `D:\Hot Point\Exemples\GameAnimationSample` ; https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine---overview |
| Coût des PNJ | Animations calculées seulement à l'écran. Commerçants immobiles : leur déplacement est coupé jusqu'à leur réaction. Création dans le rayon actif. Budget de 97 personnages (12 vigiles compris) ; mesure à 14 joueurs | `Engine/Source/Runtime/Engine/Classes/Components/SkinnedMeshComponent.h` l.113 ; `Engine/Source/Runtime/Engine/Classes/Components/ActorComponent.h` l.1002 `SetComponentTickEnabled` (vérifiés) ; TMF l.63 ; `TM2-methode-civils.md` l.102 |
| Horloge (horaires, yacht, recharges) | Une seule horloge : le temps du serveur, déjà lu par `HotPointCiel`. Il repart de zéro au démarrage. En V1, dates en temps universel sauvegardées (TR1) | `Source/HotPoint/VilleNeuve/HotPointCiel.cpp` l.192 ; `Engine/Source/Runtime/Core/Public/Misc/DateTime.h` l.756 `UtcNow` (vérifié) |
| Navigation de la police sur 2 km² | Deux méthodes à mesurer à l'étape 1 de TM3f : navigation World Partition construite dans l'éditeur (créneau Unreal), ou construite au démarrage du serveur, comme sur Paris (coût jamais mesuré à cette taille). Propriétaire : la session carte | `Engine/Source/Runtime/NavigationSystem/Public/NavMesh/RecastNavMesh.h` l.835 `bIsWorldPartitioned` ; `Engine/Source/Editor/UnrealEd/Public/WorldPartition/WorldPartitionNavigationDataBuilder.h` (présent) ; `TASKS/_JOURNAL_COLLAB.md` l.9 |
| Sauvegarde du monde (V1) | `USaveGame` sur le serveur, écrit toutes les 60 s et à l'arrêt, en alternance sur 2 emplacements. SQLite si le volume grossit. Pas de `LevelStreamingPersistence` (expérimental) | `Engine/Source/Runtime/Engine/Classes/GameFramework/SaveGame.h` l.23 ; `Engine/Source/Runtime/Engine/Classes/Kismet/GameplayStatics.h` l.1155 `AsyncSaveGameToSlot` ; `Engine/Plugins/Runtime/Database/SQLiteCore/Source/SQLiteCore/Public/SQLiteDatabase.h` l.29 (vérifiés) ; https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine |
| Joueurs sauvegardés (V1) | Nakama : seul le serveur écrit. Sur les serveurs communautaires : question (section 7) | https://heroiclabs.com/docs/nakama/concepts/storage/permissions/ ; https://heroiclabs.com/docs/nakama/server-framework/runtime-examples/server-to-server/ ; https://heroiclabs.com/docs/nakama/guides/concepts/headless-server-auth/ |
| Intérieurs | Dans le même monde, faits par le programme Blender de la carte. Objets de jeu posés par le serveur, à des positions relatives au lieu. Pas de cartes séparées avec téléportation : la police ne verrait plus dedans | `Tools/ville_neuve/blender/batiments.py` l.73 (`LIEUX`) ; https://dev.epicgames.com/documentation/en-us/unreal-engine/level-instancing-in-unreal-engine |
| Serveur dédié | Cible serveur dédiée compilée depuis le code source, créée avec le socle réseau et utilisée dès les premiers tests d'intégration. Le mode « Play As Client » reste un outil de test complémentaire, pas un substitut au processus serveur dédié. | `Engine/Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100 `PIE_Client`, l.380 `bLaunchSeparateServer` (vérifiés) ; `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.4, l.624-628 ; `HotPoint.Build.cs` l.64-67 |
| Anti-triche | Chaque demande d'un client est vérifiée par le serveur (distance, cadence, camp, état). Les refus sont écrits dans un journal. Un essai « client tricheur » par lot. Sanctions et anti-triche gratuit trouvé sur GitHub, jamais au niveau noyau (GD §12, `AGENTS.md` §7) : V1-A | `Engine/Source/Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1060 `WithValidation` (vérifié) ; modèle : T06a l.72 |
| Sons | MetaSounds ou sons calculés, comme le moteur des voitures. Portée réglée par l'atténuation | `Engine/Plugins/Runtime/Metasound` (présent) ; `Engine/Source/Runtime/Engine/Classes/Sound/SoundAttenuation.h` l.453 ; `Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture.*` |
| Jeu en ligne | Steam pour T09b ; serveur dédié utilisé dès le socle réseau. ReplicationGraph et Iris ne sont pas nécessaires pour la cible de 14 joueurs selon l'évaluation technique actuelle. | `Engine/Plugins/Online/OnlineSubsystemSteam` (présent) ; PR §7 |
| Ce qu'on ne prend pas | GAS et l'interaction de Lyra (elles remplaceraient T05a et T05b) ; Mass ; `GameplayInteractions`, `Mover`, `ContextualAnimation` (expérimentaux) | https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-sample-game-interaction-system-in-unreal-engine ; https://forums.unrealengine.com/t/client-side-support-of-smartobjects-in-a-networked-game/2647816 |

**Chiffres provisoires et ce qui les remplacera :**

| Chiffre | Source aujourd'hui | Fixé par |
| --- | --- | --- |
| Nombre de bars, tabacs, pharmacies, agences ; clients par commerce | hyp. sans source | étape 1 (commerces, banque) |
| Caisse du bar, du tabac, de la pharmacie : 100-300 | hyp. : même échelle que la supérette (`Butin.csv` l.2) | étape 1 (commerces) |
| Valeur des cartouches du tabac | hyp. sans source ; composition du butin : Lyon Capitale | étape 1 (commerces) |
| Réactions du gérant (alarme ou fuite) | hyp. à sourcer : Payday 2, GTA V | étape 1 (commerces) |
| Surveillance : bar 1, tabac 2 | TMF l.165 (terrasses), l.101 (une caméra) | étape 1 (commerces) |
| Distributeur : forcer en 5 s, montant | hyp. : Mad City ; montant sans source | étape 1 (distributeurs) |
| Horaires | hyp. : horaires usuels en France | étape 1 (commerces) |
| Alarme entendue à 100 m | hyp. : « Shop Robbery » de GTA Online | étape 1 (sons) |
| 6 emplacements du sac au départ (argent hors emplacements, sans plafond, mais sale) ; marche à 70/85/90 % (TMF) | GD §4 (07/11) ; ASR (avec ses sources) pour la marche | l'essai ; tes réponses à ASR pour la marche |
| Protection de 5 s à la réapparition ; chaleur à 0 après l'arrestation | hyp. : GD l.322 ; sans source | étape 1 (arrestation) |
| Butin lâché à la déconnexion ; attente pour changer de camp | hyp. : serveurs FiveM ; sans source | étape 1 (réseau) |
| Commerçants dans le plafond de 60 civils | hyp. : budget de TM2 | mesure de TM2 et de T11 |
| Séances de plus pour la décision 5 | hyp. : tailles de PR §5 | — |
| Tutoriel réussi en 10 min | hyp. sans source | étape 1 (interface) |

**Repères tirés des jeux et du réel** (sources des « hyp. »). Ils ne sont pas encore écrits dans le dépôt, sauf ASR. Chaque étude d'étape 1 les reprend avec la citation exacte (CC l.11, `AGENTS.md` §3).
- Braquage de commerce, gains, réactions du caissier, fermeture après le coup :
  - https://gta.wiki/w/Robberies
  - https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V
- Caisses, coffre, recharge de 30 min : https://qbcore.org/docs/qbcore-resources/qb-storerobbery
- Distributeur, maintenir E 5 s : https://mad-city.fandom.com/wiki/Mini_Heists
- Distributeur, recharge par joueur : https://forum.cfx.re/t/qbcore-free-x19-atm-robbery-advanced-atm-robbery/5371065
- Une banque à la fois : https://docs.wasabiscripts.com/crime-series/wasabi-fleecarobberies/configuration
- Braquages ouverts en même temps : https://jailbreak.fandom.com/wiki/Robberies_%26_Heists
- Délit de figurant, alarme entendue à 100 m : https://gta.wiki/w/Shop_Robbery
- Recharges et seuils des serveurs :
  - https://impulse-roleplay-1.gitbook.io/impulse-roleplay-rulebook/basics/section-9-heist-and-robbery-conduct
  - https://fivemotive.com/blog/fivem-server-rules-template-2026
- Déconnexion pendant une poursuite : https://lastlight.gitbook.io/lastlight/robbery
- Bouton d'alarme, civil qui appelle : https://payday.fandom.com/wiki/Stealth
- Zones publique, privée, sécurisée : https://payday.fandom.com/wiki/Social_Stealth
- Butin réel d'un bureau de tabac :
  - https://www.lyoncapitale.fr/?p=80461
  - https://www.objectifgard.com/a-la-une/nimes-plusieurs-bureaux-de-tabac-braques-dans-le-sud-5-arrestations-23149.php
- Argent, sac, rangement : `TASKS/JEU-argent-sac-rangement.md` (ASR, sources [1] à [97]).

---

**Critiques écartées**
- Complétude 48 (actes de violence absents de partout) : écartée en partie. `PERCUTER_POLICIER` et `VOL_VOITURE_POLICE` sont déjà prévus par T04b (l.45). Le plan les cite, sans lot nouveau.
- Complétude 35 (choix du personnage enregistré sur le PC) : écartée en partie. `HotPointProfilPersonnage.h` l.1 prévoit déjà Nakama en V1. Le PC ne vaut qu'dans le jeu complet.
- Complétude 24 (police qui attend devant les planques) : écartée en partie. GD l.152 veut une planque non invincible. Seule la réapparition des bandits est protégée.
- Cohérence 7 (traceur du yacht : question historique) : décision actuelle confirmée dans `GAME_DESIGN.md` ; la balise du yacht fait partie du système complet du yacht. Cette note ne constitue pas un jalon actif.
- Cohérence 29 (serveur dédié reporté à V1-A) : décision technique remplacée. La cible serveur dédiée réelle doit être construite avec le socle réseau et utilisée dès les premiers essais multijoueurs ; le mode éditeur reste un outil complémentaire.
- Cohérence 32 et complétude 3 (toutes les décisions dans la section 7) : écartées en partie. La section 7 garde 8 décisions, comme le veut la forme du plan. Les autres sont listées sous la section 7 et posées en une fois dans chaque fiche de système (CC, étape 2).