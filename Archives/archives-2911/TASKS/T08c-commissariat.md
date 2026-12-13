# T08c — Le commissariat qui fonctionne

> Fiche de la session **commissariat**, écrite le 06/11/2026 (étapes 1 et 2 du cycle complet, `TASKS/_CYCLE_COMPLET.md`). Brief : `TASKS/SESSIONS-SYSTEME.md` §5 ; plan : `TASKS/JEU-COMPLET.md` l.227, l.686-700 (abrégé « plan »).
> Étude : `TASKS/JEU-commissariat.md` (abrégée « étude » ; sources [n] en §6). Les **7 questions** au créateur (étude 5.1, 5.2, 5.3, 5.5, 5.6 ; 5.8 et 5.9, nées de sa décision « comme un vrai criminel » du 06/11, 21 h 40) ont été posées le 06/11. **Le créateur a répondu « Oui, toutes » le 06/11 au soir** : 5.1 B, 5.2 A, 5.3 A, 5.5 A, 5.6 A, 5.8 A, 5.9 A.
> Autres abréviations : GD = `GAME_DESIGN.md` ; TMF = `TASKS/TM3-fonctions-elements.md` ; ASR = `TASKS/JEU-argent-sac-rangement.md` ; T06s = `TASKS/T06s-argent-sac-rangement.md` ; T08a = `TASKS/T08a-arrestation.md` ; T04b = `TASKS/T04b-piste.md` ; TM3i = `TASKS/TM3i-interieurs.md` ; « l. » = ligne.

| Champ | Valeur |
| --- | --- |
| Statut | **11/11 (sous-session S10 police-swat)** : fiche mise d'accord avec les règles du 08/11 et du 11/11 (section suivante) ; E1 à E4, E6, E7, E11 et E17 codés (`Source/HotPoint/Police/HotPointCommissariat.*`, mode de jeu), données (`Data/PoliceCommissariat*.csv`), essais `HotPoint.T08c.*` **verts** (Pose, Reapparition, Armoire, Voitures, Reseau, ServeurDedie : 11/11, tour d'Unreal n° 25, commit caaf6b15). **Tour n° 33 (11/11 soir)** : corrections de la relecture (place de la cour jugée dans son repère, reflet de protection reposé sur les pièces arrivées après, fin de protection qui ne rend pas touchable un menotté, policier qui réapparaît par le moteur si le commissariat échoue) ; T08c 6/6 verts de nouveau (`Saved/Claude/S10/essais/final5/tests.log`). Avant : étapes 1 et 2 (06/11, 21 points relus), 7 réponses du créateur (« Oui, toutes »), pack importé et repeint (E18), règles du 07/11 reportées (E19 à E22) |
| Agent | Claude Code d'Ahrmad, session commissariat (06-07/11), puis sous-session S10 police-swat (11/11) |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout : point de réapparition, protection, recharge, voitures et leur retour, zones, portes, signalements. Le client ne fait que demander (touche E). Essais de chaque élément : solo, réseau à 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur refusé, joueur qui arrive en cours de partie ; charge : 10 policiers qui réapparaissent ensemble |
| Branche | tout sur la branche TM3, qui contient la conduite, `main` et la ville neuve, et compile seule (fusion d194f68f, réponse de la session d'origine du 06/11) : `Tools/ville_neuve/enregistrer.py --seulement=<mes chemins> --pousser`. La compilation se fait à tour de rôle : créneau demandé à la session d'origine, qui fusionne ensuite dans `main` après compilation et essais |
| Dépend de | J2 : T06a (ligne de lieu), T08a (arrestation), T09a (choix du camp, Ibrahim), T04b (signalements), TM3i vague 1 (accueil, vestiaire, cour sur la ville neuve). Retour des voitures : T02h (épave, Ibrahim), T08b (saisie). Version 1 : T08d (prison), T06g (grands coups), TR1 (sauvegarde) |
| Taille | J2 : M estimée (2 à 3 séances). Version 1 : M supplémentaire selon le périmètre d'intégration |

## Mise d'accord avec les règles du 08/11 et du 11/11 (S10, 11/11)

Règle centrale (`CLAUDE.md`, « Priorité ») : `GAME_DESIGN.md` gagne sur la fiche. Ce qui change ici :

| Règle | Source | Effet sur cette fiche |
| --- | --- | --- |
| **Plus de prison ni de fourgon** : l'arrêté reste menotté sur place 2 min 30, libérable, sinon il succombe | GD §8 et §9 (08/11) ; T08a (S5) | **E12 (cellules) écarté** : il n'y a plus personne à enfermer. Le bloc des cellules du pack (`BP_Cell`, `BP_DoorCell`) n'est pas posé ; la sortie par le hall et le sauvetage par piratage disparaissent avec lui |
| **7 policiers au plus** (14 joueurs, 7 contre 7) ; places sans joueur = policiers IA | GD §1, §3, §12 (08/11) | 10 points de réapparition et 10 voitures restent (marge, et une voiture de chaque modèle) ; `Data/Police.csv` passe à **7 places** (paliers 2 / 4 / 6 / 7 : le 4e palier ne peut pas dépasser les places) |
| Arrestation confirmée : **90 % du butin saisi par la police**, 10 % et les armes gardés | GD §8 (11/11) ; S5, S6 | E13 : la saisie vient de la confirmation (S5 appelle `SaisirButin`, S6 l'inscrit au registre des scellés) ; plus d'« arrêté conduit en cellule » |
| **Le butin n'est gardé qu'à l'extraction** | GD §1 (08/11) | E13 : ce qui est repris aux scellés n'est à l'abri qu'une fois extrait |
| **Tous les bâtiments sont exploitables** | GD §17 (11/11) | Le commissariat doit avoir son intérieur : demande à S9 (bâtiment ouvert au rez-de-chaussée) ; S10 le meuble avec QAPoliceStation (E17). En attendant, l'armoire et des casiers sont dans la cour, contre le mur de la porte du vestiaire |
| **Salle des scellés de S4** | `TASKS/SOUS-SESSIONS-ASSETS-1111.md` (demandes en attente) | E13 : décor `SM_Evidence_Box_1` à `_5`, boîtes ouvertes, sachets fermés (familles `BOITE`, `BOITE_OUVERTE`, `SACHET_FERME` de `Data/Indices_Assets.csv`), dans la salle des scellés de l'intérieur |
| Policiers IA et SWAT en IA ; militaires à 44:00 | GD §1, §3 | E11 : un policier IA à terre n'est plus refait au point de départ (fait) ; l'allure, les SWAT et les militaires : fiche `TASKS/T07s-swat-militaires.md` |
| Les décisions du créateur sont des suggestions | `CLAUDE.md` (11/11) | E4 : un voleur qui force l'armoire (choix 5.9 A gardé) maintient E 2 s et déclenche l'alarme (cambriolage) : l'armoire est dans la cour publique, pas dans une zone où il serait déjà recherché. Repère : *Jailbreak* (armurerie de la police volable avec une carte d'accès, étude §2.2 [37]) |

### Ce qui est fait le 11/11 (code de S10)

- **E1** `UHotPointCommissariat` (sous-système du monde, serveur) : au départ de `L_VilleNeuve`, lit le repère du mur de la cour (`COMMISSARIAT_1_COUR_MUR_BATIMENT`) et les 10 places (`COMMISSARIAT_1_PLACE_1` à `_10`) dans `Data/VilleNeuve/Reperes_VilleNeuve.csv` ; pose les points de `Data/PoliceCommissariat_Points.csv` (dans le repère du mur : x vers la cour, y à droite vu de la cour) ; un essai peut le poser n'importe où (`ServeurPoser`).
- **E2** le mode de jeu (`AHotPointJeuGameMode::RestartPlayer`) : un **policier humain** (ré)apparaît sur un point libre du commissariat, dans l'allée de la cour, face à la cour ; un voleur jamais (choix du moteur, et planques de S5).
- **E3** protection de **15 s** (`UHotPointProtectionPolice`, répliquée) : aucun dégât ; perdue dès qu'il tire ou frappe, ou au bout du délai ; **reflet bleu qui pulse** sur toutes ses pièces, vu de tous (`/Game/Police/Materiaux/M_ProtectionPolice`, fait par `Tools/police/materiaux.py`).
- **E4** l'armoire de service (`AHotPointArmoirePolice`, maillage `SM_StorageShelvingWeapon` de QAPoliceStation) : « E — Se réarmer » (instantané) remet la réserve au plafond de `Munitions.csv` ; « Munitions au plein » sinon ; un voleur : « E (maintenir) — Forcer l'armoire » (2 s), puis alarme : recherché (`CAMBRIOLAGE`). Son : `RATELIER.OUVERTURE` de la bibliothèque de S7.
- **E6** 10 voitures de police **garées** dans la cour, une de chaque modèle de police de `Data/Carrosseries.csv` (patrouilles près de la sortie, intercepteurs, la classique, la banalisée), type `POLICE` ; un voleur la vole (E maintenu, alarme).
- **E7** retour : une voiture de la cour vide, sans joueur à moins de 150 m pendant 3 min, revient **intacte** à sa place ; une épave aussi ; si sa place est occupée, elle attend.
- **E11** un policier IA (ou un SWAT) resté à terre n'est jamais refait au point de départ de la carte : le central le retire, un autre viendra près de la zone.
- **E17** décor du pack dans la cour : casiers (`SM_LockerRooms`), caméra (`SM_CCTV`), extincteur, poubelle.
- Essais : `HotPoint.T08c.Pose`, `.Reapparition`, `.Armoire`, `.Voitures`, `.Reseau`, `.ServeurDedie` (`Source/HotPoint/Police/Tests/HotPointForcesTest.cpp`).

### Demandes du 11/11 (notes partagées `s10-police-swat-pour-*.md`)

- **S9 decor-ville** : le bâtiment `COMMISSARIAT_1` ouvert au rez-de-chaussée (hall sur la rue, porte du vestiaire sur la cour, 3,3 m sous plafond) ; S10 y pose l'intérieur avec le kit modulaire de QAPoliceStation (murs de 3 et 6 m, portes, fenêtres intérieures, comptoir, vestiaire `SM_LockerRooms`, armurerie `SM_StorageShelvingWeapon`, salle de réunion, scellés avec les boîtes de S4) dès que le volume est libre ; l'armoire et les casiers passent alors de la cour au vestiaire (une ligne de `PoliceCommissariat_Points.csv`).
- **S2 voitures-police** : sur une voiture de police **garée**, un policier lit « E — Monter » (sans maintien ni alarme) ; aujourd'hui `AHotPointVoiture::DonnerInfoInteraction` propose « Voler la voiture » à tous.
- **S6 sacs** : le total des scellés (affichage de l'accueil, E13) ; la cible « coffre » d'une voiture de police propose « Se réarmer » au policier (E5, accord du 07/11).

## Objectif

**J2.** Un policier humain arrive dans la police, ou se fait mettre à terre : 30 s plus tard, il réapparaît au **commissariat**, dans un vestiaire réservé à la police, protégé quelques secondes. Il se réarme à l'**armoire** (ou au coffre de sa voiture de police) et part en **voiture de police** depuis la **cour**. Un bandit peut entrer dans le **hall d'accueil**, mais pas dans les couloirs. Tout cela d'abord sur le quartier gris (`L_Quartier_Proto`, boîte grise), puis sur la ville neuve (`COMMISSARIAT_1`) si le créateur la choisit (plan, décision 1).

**Version 1.** Les cellules (avec la prison de T08d), la salle des scellés (le butin saisi, qu'un grand coup permet de reprendre), la réparation des voitures de police en 30 s, les caméras et l'alarme ; la fourrière selon la réponse du créateur.

## Tableau de suivi (cycle complet)

Légende : ✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur (date, numéro) ; · pas commencé. Étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais automatiques, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture.

| Élément | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| E1 Le lieu et son repère | ✅ étude §1, §4 | ✅ 11/11 (ville neuve : repère du mur de la cour et 10 places) | ✅ `PoliceCommissariat*.csv` | ✅ `UHotPointCommissariat` | ✅ QAPoliceStation (cour) | — | — | ✅ carte (repères de S9) | ✅ `.Pose`, `.Tables` | ❓ à l'essai | ⏳ | ⏳ |
| E2 Arriver, quitter, changer de camp | ✅ étude §2.1, §4 | ✅ fiche E2 | — | ✅ `AHotPointJeuGameMode::RestartPlayer` | — | — | ✅ voleur jamais au commissariat | ✅ S5 (planques), T09a (camp) | ✅ `.Reapparition`, `.Reseau`, `.ServeurDedie` | ❓ | ⏳ | ⏳ |
| E3 Réapparition et protection | ✅ étude §2.1, §3 ; recherche du 11/11 | ✅ 5.1 B (06/11) | ✅ `protection_s` | ✅ `UHotPointProtectionPolice` | ✅ reflet (`/Game/Police/Materiaux/M_ProtectionPolice`) | ✅ reflet vu de tous | ✅ | ✅ S5 (`ServeurDefinirIntouchable`), armes (tirs, coups) | ✅ `.Reapparition`, `.Reseau` | ❓ | ⏳ | ⏳ |
| E4 Armoire | ✅ étude §2.2 | ✅ 5.9 A (06/11) ; 11/11 : voleur 2 s et alarme | ✅ `armoire_*` | ✅ `AHotPointArmoirePolice` | ✅ `SM_StorageShelvingWeapon` | ✅ message, son de S7 | ✅ voleur recherché | ✅ armes (`ServeurAjouterMunitions`), piste (alarme) | ✅ `.Armoire`, `.Reseau` | ❓ | ⏳ | ⏳ |
| E5 Coffre de la voiture de police | ✅ étude §2.2 | ✅ 07/11 (décidé : cible « coffre » d'argent-sac, T06s C1) | · | · | · | · | · | · | · | · | · | · |
| E6 Départ des voitures | ✅ étude §2.3 | ✅ 5.2 A (06/11) ; 11/11 : 10 modèles de police | ✅ `voitures`, `type_voiture` | ✅ pose au départ | ✅ voitures de S2 | ⏳ « E — Monter » pour un policier (demande à S2) | ✅ voleur : vol, alarme | ✅ S2 (`ChoisirVoiture`) | ✅ `.Pose` | ❓ | ⏳ | ⏳ |
| E7 Retour des voitures (dont la voiture saisie) | ✅ étude §2.3, §2.8 | ✅ 5.2 A, 5.5 A | ✅ `voiture_abandon_*` | ✅ `UHotPointCommissariat::Avancer` | — | — | ✅ | ⏳ voiture saisie (T08b) : son propre point de départ, hors de la cour | ✅ `.Voitures` | ❓ | ⏳ | ⏳ |
| E8 La cour | ✅ étude §2.7 | ✅ 5.2 A (06/11, « Oui, toutes ») | · | · | · | · | · | · | · | · | · | · |
| E9 L'accueil et l'agent d'accueil | ✅ étude §2.4 | ❓ 06/11 (5.3 A, 5.8 A (06/11, « Oui, toutes ») ; reste plan, décision 8) | · | · | · | · | · | · | · | · | · | · |
| E10 Le bandit au commissariat | ✅ étude §2.1, §2.4 | ✅ 5.1 B, 5.3 A, 5.8 A (06/11, « Oui, toutes ») | · | · | · | · | · | · | · | · | · | · |
| E11 Les policiers IA et le commissariat | ✅ étude §2.1 [35] et calcul (E11) | ✅ fiche E11 | — | ✅ mode de jeu → `UHotPointPolice::ServeurRemplacerAgent` | — | — | ✅ | ✅ S5 (santé : 30 s à terre) | ✅ `.Reapparition` | — | ⏳ | ⏳ |
| E12 Cellules (V1) | — | **écarté le 11/11** : plus de prison (GD §8-9, 08/11) | — | — | — | — | — | — | — | — | — | — |
| E13 Salle des scellés (V1) | ✅ étude §2.6 | ✅ fiche E13 ; 11/11 : saisie à la confirmation (90 %), décor de S4 | · | · | ⏳ boîtes et sachets de S4, dans l'intérieur (S9) | · | · | ⏳ S6 (registre, total) | · | · | · | · |
| E14 Fourrière (V1) | ✅ étude §2.8 | ✅ 5.5 A (06/11, « Oui, toutes ») | · | · | · | · | · | · | · | · | · | · |
| E15 Réparation (V1) | ✅ étude §2.9 | ✅ fiche E15 | · | · | · | · | · | · | · | · | · | · |
| E16 Caméras et alarme (V1) | ✅ étude §2.10 | ✅ fiche E16 | · | · | · | · | · | · | · | · | · | · |
| E17 Habillage | ✅ étude 5.7 | ✅ 11/11 : QAPoliceStation (cour maintenant, intérieur dès que S9 ouvre le bâtiment) | ✅ `PoliceCommissariat_Points.csv` (DECOR) | ✅ décor posé par le serveur | ✅ casiers, caméra, extincteur, poubelle | — | — | ⏳ S9 (bâtiment ouvert) | ✅ `.Pose` | ❓ | ⏳ | ⏳ |
| E18 Pack du poste de police (import) | ✅ fiche E18 (06/11) | ✅ fiche E18 | — | — | ✅ 06/11 (copie, vérification, 16 textures) | — | — | ✅ 07/11 (intérieurs, banque, fouille, argent-sac, casse prévenus ; carte le 06/11) | ⏳ relance de `tailles` | · | · | · |
| E18a Copie et vérification (0 asset refusé, 0 dépendance manquante) | ✅ fiche E18 | ✅ fiche E18 | — | — | ✅ 06/11 | — | — | · | ✅ 06/11 (`verifier` : 0 refusé, 0 manquant) | · | · | · |
| E18b Taille des textures (densité d'UV × 10,24 px/cm) | ✅ fiche E18, [90] | ✅ fiche E18 | — | — | ✅ 06/11 (54 réduites) | — | — | · | ⏳ relance (06/11 : compilation d'une autre session en cours) | · | · | · |
| E18c Drapeaux Californie et États-Unis (`T_Flag_bc`) → tricolore de la ville neuve | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18d Insigne d'une police réelle (`T_PoliceBadge_bc`) → insigne « POLICE » inventé | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18e Noms propres et plaques en anglais (`T_Nameplate_bc`) → plaques en français | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18f « EXIT » (`T_SignExit_bc`) → « SORTIE » en vert | ✅ aperçu du 06/11, [92] | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18g Consignes en anglais (`T_FireSafety_bc`) → en français | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18h Photos réalistes de personnes, plan de ville réelle (`T_InformationBoard_bc`) | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18i Photos réalistes de victime et de personnes (`T_Evidence_bc`) | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18j Marque de piles et étiquettes (`T_Props_bc`, dossier `Props`) | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18k Étoile de shérif et « I ♥ my job » (`T_Cups_bc`) | ✅ aperçu du 06/11 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E18l À voir dans l'éditeur (`T_Banner_bc`, `T_CapSheriff*_bc`, `T_Rubik_sCube_bc`, `T_BottleWater_bc`, `T_CoffeeToGo_bc`, `T_CaseFile_bc`, `T_Decal_bc`, `T_Frame_bc`) ; `SM_Rubik_sCube` renommé | ✅ fiche E18 | ✅ fiche E18 | — | — | ✅ 06/11 (repeint, réimporté) | — | — | · | ✅ 06/11 (aperçu contrôlé) | · | · | · |
| E19 Carrière de police (QG, V1) | ⏳ après le J2 (décision du 07/11, GD l.459-461) | ⏳ | · | · | · | · | · | · | · | · | · | · |
| E20 Grades et points de service (V1) | ⏳ après le J2 (décision du 07/11, GD l.459-461) | ⏳ | · | · | · | · | · | · | · | · | · | · |
| E21 Matériel à l'armoire selon le grade (V1) | ⏳ après le J2 (décision du 07/11, GD l.459-461) | ⏳ | · | · | · | · | · | · | · | · | · | · |
| E22 Budget du jour commun (V1) | ⏳ après le J2 (décision du 07/11, GD l.459-461) | ⏳ | · | · | · | · | · | · | · | · | · | · |

## Les éléments

Pour chaque élément : ce que font la police, le bandit et les PNJ ; ce que chacun voit et entend ; ce qui se passe si ça rate ; les chiffres et leur source ; la place sur la carte ; les liens. Les essais sont réunis dans le tableau « Essais par élément ». Quand un chiffre dépend d'une question, la valeur écrite est celle de la **recommandation** ; elle change si le créateur choisit autrement.

### E1 — Le lieu et son repère (J2)

- **Ce que c'est** : un acteur répliqué `AHotPointCommissariat`, posé **par le serveur** au démarrage. Aucune carte n'est modifiée (comme T06a, règle 1).
- **Où** :
  - quartier gris (J2) : une boîte grise de 30 × 20 m (la taille de `COMMISSARIAT_1`) et sa cour de 30 × 12 m (E8). Elle est posée d'après la ligne `COMMISSARIAT` de `Lieux.csv`, que la session fouille a acceptée le 06/11 (`TASKS/T06a-lieux-fouille-butin.md`, « Partage ») ;
  - ville neuve : `COMMISSARIAT_1` (−151,8 ; 351,3), tourné à 180° (`Lieux_VilleNeuve.csv` l.22), avec drapeau, enseigne « POLICE » et 4 barrières Vauban déjà posés (TMF l.105).
- **Les points** :
  - sur la ville neuve, ils viennent des repères de la session intérieurs (`Data/Interieurs/Reperes_Interieurs.csv`, noms convenus le 06/11 : `COMPTOIR_ACCUEIL`, `AGENT_ACCUEIL`, `PORTE_RESERVEE_POLICE`, `CAMERA_COULOIR`, `REAPPARITION_POLICE_1` à `_10`, `ARMOIRE_MUNITIONS`, `PORTE_VESTIAIRE_COUR`, `PLACE_VOITURE_1` à `_10`, et pour la version 1 `CELLULE_1` à `_5`, `PORTE_BLOC`, `POINT_PIRATAGE_BLOC`, `SCELLES`, `PORTE_SCELLES_ARRIERE`, `CAMERA_SCELLES_1` à `_3`, `AFFICHAGE_SCELLES`, `PLACE_REPARATION`) ;
  - sur le quartier gris, ils viennent de `Data/Commissariat_Points.csv`, avec les mêmes noms et le même repère (origine au centre du lieu, x vers la façade, y à droite vu de dedans, z en haut, en mètres).
- **Un seul commissariat** (étude 5.6 : choix A du créateur, 06/11) : le lieu à braquer le plus loin est à 1 133 m, la planque la plus loin à 1 556 m (étude §1).
- **Police et bandits** : tous le voient ; c'est un bâtiment public avec son enseigne.
- **Ce qu'on voit** : une icône bleue sur la mini-carte, pour les deux camps (`UI/`, Ibrahim). La nuit, les lumières restent allumées. Le commissariat est ouvert jour et nuit, sans horaires : la décision 6 ne vise que les commerces (plan l.450-460).
- **Si ça rate** : si la carte chargée n'a pas de ligne de commissariat, le serveur ne pose rien et l'écrit au journal ; la police réapparaît au point de départ de la carte, comme aujourd'hui (GD l.180).
- **Chiffres** : 30 × 20 m (`Lieux_VilleNeuve.csv` l.22) ; cour de 30 × 12 m (E8).
- **Liens** :
  - carte-tm3 : l'emprise et la cour sur la ville neuve, demandées le 06/11 ; aujourd'hui, 70 voitures garées de décor occupent les 40 m autour (`VoituresGarees_VilleNeuve.csv`) ; la colonne « nom affiché » (« Commissariat ») pour les appels radio (plan l.71) ;
  - interieurs : l'intérieur (TM3i, L20 à L25) ;
  - sauvegarde (TR1) : registre temporaire pendant les tests J1/J2 ; en V1, contenu des scellés persisté via TR1 (E13).

### E2 — Arriver, quitter, changer de camp (J2)

- **Arriver dans la police** : un joueur qui choisit la police (T09a, Ibrahim) apparaît au commissariat, sur un point libre du vestiaire (plan l.355). Il prend la place d'un policier IA (GD l.31, travail d'Ibrahim).
- **Bandit** : il n'apparaît **jamais** sur un point de la police. Il apparaît à une planque (accepté par la session arrestation, T08a l.301 ; sa question 2 : une planque sans policier à moins de 50 m).
- **Comment** :
  - le mode de jeu demande le point au commissariat : `ChoosePlayerStart` renvoie un point libre étiqueté « Police » pour un **joueur** de la police, et `ShouldSpawnAtStartSpot` renvoie faux pour lui (étude §4.1 : sinon le joueur revient toujours à son premier point) ;
  - deux fonctions de quelques lignes dans `Player/HotPointJeuGameMode`, écrites par cette session, ces deux-là seulement (réponse de la session d'origine, 06/11). La session personnages-joueurs y branche son écran de création (`OnGameModePostLoginEvent`) : elle est prévenue par message avant toute modification ;
  - le personnage apparaît avec le réglage « décaler si possible, toujours apparaître » (étude §4.2).
- **Changer de camp** :
  - de bandit à police : il réapparaît au commissariat ;
  - de police à bandit : il réapparaît à une planque, même s'il était dans la zone réservée (réapparaître le sort de là).
  - Il faut que T09a fasse réapparaître le joueur à chaque changement de camp (`RestartPlayer`). Aujourd'hui, seul le policier IA change de camp (`Police/HotPointPolicierIA.cpp` l.59). C'est une demande à Ibrahim, par le créateur (message du 06/11).
- **Quitter le jeu** (déconnexion d'un policier) :
  - sa place repasse à un policier IA (GD l.31, Ibrahim) ;
  - sa protection disparaît avec son personnage ;
  - s'il conduisait une voiture de police, elle reste vide où elle est (GD l.57), puis revient à sa place selon E7.
- **Ce qu'on voit** : on apparaît face à la porte de la cour.
- **Si ça rate** : si les 10 points sont occupés, le moteur prend un point occupé et le personnage est décalé à côté (étude §4.1, §4.2) ; sans commissariat sur la carte, le point de départ de la carte.
- **Chiffres** : 10 points, un par place de police (GD l.30).
- **Liens** : T09a (choix du camp) ; la question « changer de camp » d'Ibrahim (plan l.506) ; étude 5.3 B (prendre son service à l'accueil).

### E3 — Réapparition et protection (J2 ; question 5.1)

- **Police** : à terre, il attend 30 s qu'un collègue le relève (5 s). Sinon, il réapparaît dans le vestiaire, sur un point libre tiré au hasard, avec un couteau, un pistolet et 36 munitions légères (GD l.157, l.171), et un **gilet de service neuf, +100 d'armure** (décision du créateur du 07/11, GD §6 « Armure » : remis à chaque réapparition ; la barre d'armure est dans le code de santé d'Ibrahim).
- **Protection (choix B du créateur, 06/11)** :
  - 15 s dès la réapparition : il ne peut être ni blessé ni mis à terre ;
  - il la perd dès qu'il tire, frappe, plaque ou percute avec sa voiture.
  - Le plaquage n'est pas concerné : un policier n'est jamais recherché, donc jamais plaqué (GD l.304 ; message de la session arrestation, 06/11).
- **Bandit** : il ne peut pas entrer dans le vestiaire (porte réservée à la police, E10). Attendre devant la cour reste possible : la protection répond à cela.
- **PNJ** : aucun.
- **Ce qu'on voit et entend** :
  - le policier à terre lit « Réapparition au commissariat dans 30 s », avec un compte à rebours (écran d'Ibrahim) ;
  - pendant la protection, une icône de bouclier à l'écran du policier, et un léger reflet sur lui, que tout le monde voit (le bandit comprend pourquoi ses balles ne font rien).
- **Si ça rate** : le délai de 30 s est déjà codé (`Weapons/HotPointSante.cpp` l.123, l.164) ; sans commissariat, le point de départ de la carte.
- **Chiffres** :
  - 30 s (GD l.180 ; `Data/Sante.csv`) ;
  - 10 points (GD l.30) ;
  - 15 s de protection contre les tirs (SF-CnR [74]), perdue à la première attaque (Society [53]).
- **Sur la carte** : le vestiaire, dont la porte donne sur la cour (le départ loin des voitures est le plus détesté de Jailbreak [34]).
- **Liens** :
  - Ibrahim : une ligne dans `Weapons/HotPointSante.cpp` pour refuser les dégâts pendant la protection (choix B seulement ; demande du 06/11, par le créateur) ;
  - mesures (T10a) : temps entre la réapparition et le retour sur le terrain.

### E4 — L'armoire (J2)

- **Police** :
  - « E — Se réarmer », d'un appui : la réserve de munitions légères remonte à 90, les lourdes à 200 (le plafond) ;
  - aucun délai entre deux recharges ;
  - **soins** (décision du créateur du 07/11, GD §6 « Soins ») : la police prend gratuitement ses soins à l'armoire (pansements, autoinjecteurs, trousse, doses de relevage), dans les emplacements de son sac, une pile par type (hypothèse du GD : 5, 3, 1 et 2). Le même appui sur E remplit les piles ; la fonction « remplir » vient du code des soins et du sac (argent-sac) ;
  - pas d'arme en plus : les armes réservées à la police sont prévues pour la version 2 (GD l.394). Le **matériel choisi selon le grade** vient en version 1 (E21) ;
- **Bandit** (question 5.9, née de la décision « comme un vrai criminel » du 06/11, 21 h 40) : l'armoire est dans la zone réservée, où il est déjà recherché (`CAMBRIOLAGE`, E10).
  - choix 5.9 A du créateur (06/11) : il s'y sert comme un policier, comme le bandit muni d'une carte d'accès volée dans Jailbreak (étude §2.2 [37]) ;
  - avec 5.9 B : E n'y fait rien pour lui, aucun message, comme un policier devant un point de fouille (T06a).
- **PNJ** : aucun.
- **Ce qu'on voit et entend** : le bruit des boîtes de munitions (session sons, TS3), le compteur de munitions qui remonte et les piles de soins qui se remplissent.
- **Si ça rate** : la réserve est déjà pleine : « Munitions au plein », et rien ne se passe.
- **Chiffres** :
  - plafonds 90 et 200 (GD l.171 ; `Data/Munitions.csv`) ;
  - immédiat et sans délai : c'est le cas de tous les jeux étudiés (étude §2.2).
- **Sur la carte** : dans le vestiaire (`ARMOIRE_MUNITIONS`).
- **Liens** : `UHotPointArmes::ServeurAjouterMunitions` (`Weapons/HotPointArmes.h` l.72, Ibrahim) : un simple appel, rien à changer.

### E5 — Le coffre de la voiture de police (J2)

- **Police** : à l'arrière d'une voiture de police à l'arrêt, « E — Se réarmer », même effet que l'armoire (GD l.171).
- **Bandit** : à l'arrière d'une voiture de police, il voit ce que la session argent-sac propose pour toute voiture (« Ranger dans le coffre », T06s l.223-230 ; le coffre de police y est cité). Les deux messages ne visent pas le même camp : il n'y a pas de conflit sur la touche E.
- **Ce qu'on voit et entend** : le même son que l'armoire. Aucune fenêtre séparée n'est nécessaire : un compteur mis à jour au comptoir suffit.
- **Si ça rate** : la voiture roule (plus de 5 km/h) : pas de message. Une voiture au moteur cassé : le coffre marche encore, comme chez argent-sac (T06s l.226).
- **Chiffres** :
  - « à l'arrêt » = moins de 5 km/h, comme la voiture saisie (GD l.337) ;
  - immédiat et sans délai, comme l'armoire.
- **Sur la carte** : partout où se trouve une voiture de police.
- **Décision de cette session (07/11, règle « Décider soi-même »)** : « Se réarmer » passe par la **cible « coffre »** que la session argent-sac pose sur chaque voiture (T06s C1, « Ranger dans le coffre »). La même cible propose « Ranger » au bandit et « Se réarmer » au policier d'une voiture de police à l'arrêt, une cible par voiture et une action par camp. Le remplissage appelle la fonction de l'armoire (E4). Rien n'est ajouté au code de la voiture. Repère : *The Precinct*, où le coffre de la voiture sert d'armurerie mobile (étude §2.2 [11][12]). La cible elle-même attend la décision 2 du plan (qui possède `Player/`), comme C1.
- La question « qui le fait », posée au créateur le 06/11, est close par cette décision.

### E6 — Le départ des voitures (J2 ; question 5.2)

- **Choix A du créateur (06/11) : 10 voitures de police garées dans la cour.**
  - **Police** : il monte dans celle qu'il veut (E, comme toute voiture libre, GD l.55).
  - **Bandit** : il peut en voler une (E maintenu 2 s, GD l.49). L'alarme de la voiture part (`ALARME_VOITURE` : 0 s, 30 m) ; c'est une violence (`VOL_VOITURE_POLICE`, 20 points, T04b l.430) ; il devient « armé » (GD l.98).
- **Choix B** : une borne « E — Prendre une voiture » : une voiture par policier, sur la première place libre ; l'ancienne disparaît si elle est vide.
- **PNJ** : aucun.
- **Ce qu'on voit et entend** :
  - les voitures bleues alignées dans la cour ;
  - l'alarme d'une voiture volée ;
  - l'appel radio « [Alarme voiture] Voiture de police volée, Commissariat » (étiquette de `Signalements.csv` et nom affiché du lieu, message de la session piste du 06/11).
- **Si ça rate** : toutes les voitures sont parties (10 policiers en voiture) : la cour reste vide jusqu'au retour d'une voiture (E7).
- **Chiffres** :
  - 10 places, une par place de police (GD l.30) ;
  - voitures garées et volables, comme dans Jailbreak [38].
- **Sur la carte** : la cour (E8), construite par la carte (commit 7c3c58b) ; places `COMMISSARIAT_1_PLACE_1` à `_10` de `Data/VilleNeuve/Reperes_VilleNeuve.csv` (la place 1 est contre le bâtiment, l'avant vers la rue).
- **Liens** :
  - **modèle des voitures** (décision de coordination du 06/11 au soir) : la session voitures-3d (TC1, dossier `MODELES_3D` du créateur, modèles détaillés). C'est le même modèle que la voiture de police jouable ; livrée et modèles choisis par le créateur sur les planches de TC1. Ce n'est plus la session des carrosseries ni les packs `Vehicles_Vol1` et `MyProject2` ;
  - **pose** : le serveur du commissariat pose au démarrage une `AHotPointVoiture` de police garée sur chaque place (`SpawnActorDeferred`, type de police, `bGaree`, `FinishSpawning`, comme `HotPointPoursuiteEssai.cpp` l.353-361). Le type de voiture de police est celui que TC1 branche ;
  - piste : `ALARME_VOITURE`, `VOL_VOITURE_POLICE` (T04b A2, accepté) ;
  - mesures (T10a) : voitures de police volées par partie.
- **Coût** : 10 voitures garées de plus. On mesure les images par seconde sur la ville neuve avant et après (aujourd'hui 91 images/s, 80 au pire 1 %, `_JOURNAL_TM3.md`).

### E7 — Le retour des voitures, dont la voiture saisie (J2)

- **Voitures de police** : une voiture de police vide, sans aucun joueur à moins de 150 m pendant 3 min, disparaît et revient intacte sur sa place de la cour. Une épave aussi, au bout de ses 3 min (GD l.203). Une voiture volée par un bandit suit la même règle.
- **Places bloquées** : une voiture qui n'est pas de police, laissée vide sur une place de la cour, repart à son propre point de départ selon la même règle. Aucune place ne reste bloquée (le souci de Jailbreak [39]).
- **Si sa place est prise**, une voiture de police attend que la place se libère.
- **Voiture saisie** (plan l.692) :
  - une voiture de bandit saisie revient à son point de départ selon la même règle que l'épave (GD §6) : elle reste 3 min sur place, puis repart ;
  - le contenu de son coffre part aux scellés tout de suite (T06s C1, accord du 06/11) ;
  - son « point de départ » est la position où la voiture se trouvait au démarrage du serveur, ou à sa création. Pour une voiture garée de la ville neuve, c'est sa place dans `VoituresGarees_VilleNeuve.csv` ;
  - la saisie elle-même (moins de 5 km/h, une voiture de police à moins de 6 m pendant 5 s, GD l.337) est détectée par T08b, qui appelle la fonction de retour du commissariat.
- **Comment** : un sous-système du monde, sur le serveur, dans `Commissariat/`. Il note le point de départ de chaque voiture et la rend quand la règle le dit (étude §4.2). Rien n'est changé dans les fichiers des voitures.
- **Ce qu'on voit** : rien. La voiture disparaît hors de vue et réapparaît à sa place.
- **Si ça rate** : une voiture coincée (retournée, dans l'eau) est vide : la règle des 3 min s'applique.
- **Chiffres** :
  - 3 min (GD l.203, l'épave) ;
  - 150 m : la distance à laquelle la police IA apparaît et disparaît sans être vue (`Data/Police.csv`, `apparition_distance_max_m` ; T07a, hypothèse 2). C'est le même usage ici.
- **Liens** :
  - Ibrahim : l'épave et le « moteur cassé » (T02h ; `DefinirMoteurCasse` existe déjà, `HotPointVoiture.h` l.293-295) ;
  - T08b (conduite et arrestation) : appeler le retour d'une voiture saisie ;
  - argent-sac : le coffre saisi part aux scellés.

### E8 — La cour (J2 ; question 5.2)

- **Ce que c'est** : un espace ouvert sur la rue, sans portail (choix A de 5.2, 06/11), fermé sur les côtés par des murs bas et les barrières Vauban déjà posées (TMF l.105). Elle a 10 places, et la porte du vestiaire y donne.
- **Police** : elle part directement.
- **Bandit** : il peut entrer à pied ou en voiture, et voler une voiture (E6).
- **Ce qu'on voit** : des places peintes au sol (Road Markings, déjà dans le projet, `Saved/Claude/Ressources/interieurs.md` §1.13).
- **Si ça rate** : une voiture garée sur une place la bloque 3 min au plus (E7).
- **Chiffres** : 30 × 12 m. Calcul : 10 places de 2,6 m (26 m) ; une place de 5,2 m de profondeur et une allée de 6,5 m (11,7 m). Ce sont les écarts mesurés sur les parkings de la ville neuve : 2,6 m entre deux voitures, 5,2 m entre deux rangées dos à dos, 11,7 m entre deux rangées face à face (`VoituresGarees_VilleNeuve.csv`). Taille envoyée à la session fouille le 06/11.
- **Liens** :
  - carte-tm3 : **cour codée le 06/11** (commit 67c34ab2) :
    - 30 × 12 m contre le mur latéral nord-est de `COMMISSARIAT_1`, du côté opposé au drapeau, ouverte sur la rue sans portail ;
    - murs bas de 1,2 m au fond et au bout ; bordure abaissée devant l'ouverture ; 8 m libres jusqu'à la chaussée ;
    - 10 places de 2,6 × 5,2 m peintes, allée de 6,5 m côté rue ; 20 voitures de décor retirées ;
    - repères dans `Data/VilleNeuve/Reperes_VilleNeuve.csv` : `COMMISSARIAT_1_COUR`, `_COUR_ENTREE`, `_COUR_MUR_BATIMENT` (mur de la porte du vestiaire, lacet 90 vers la cour), `_PLACE_1` à `_PLACE_10` (lacet 180 : l'avant vers la rue ; la place 1 est contre le bâtiment). Ce sont eux que lit E6 sur la ville neuve ;
    - la carte d'Unreal sera reconstruite après l'essai du créateur ;
  - interieurs : la cour en vague 1 (J2), avec le hall et le vestiaire : accepté le 06/11 (TM3i L20 à L22 ; plan l.812). L'intérieur témoin, le bar-tabac (choix du créateur, 06/11), passe avant la vague 1.

### E9 — L'accueil et l'agent d'accueil (J2 ; question 5.3)

- **Choix A du créateur (06/11) : un hall public.**
  - **Bandit** : il entre et sort librement. Le hall sert à repérer les lieux (utile pour les scellés en version 1).
  - **Police** : elle passe par le hall ou par la cour.
- **Agent d'accueil (PNJ)** :
  - un policier ou une policière derrière le comptoir : le policier monté par la session personnages-joueurs (TP1, squelette `SK_Mannequin`, pièces en Leader Pose), que la classe du civil peut porter (proposition de pnj-civils le 06/11, dont la consigne exclut le pack `Modular_Police` ; accord de personnages-joueurs le 06/11 : tenue `UNIFORME` de TP1, posée par pnj-civils avec `HotPointAssemblage::PreparerMeneur` puis `Construire` ; un policier seulement pour l'instant, la policière viendra avec les corps de femme de TP1) ; teinte de peau tirée dans la palette commune (GD §13) ;
  - un PNJ de la classe des civils (session pnj-civils, accord du 06/11), avec un rôle « accueil » : immobile au comptoir, comme les commerçants (session commerces). Deux événements du serveur diffusés par la classe du civil : `OnCivilCede(Civil, Bandit)` quand il « donne » (mon code ouvre la porte réservée) et `OnArmeVue(Civil, Bandit, Position)` quand il voit une arme (mon code lance `ALARME_LIEU`). Ils passent par `Core/` comme `OnRapport` : demande à Ibrahim, par le créateur, portée par la session pnj-civils ;
  - il ne prend pas de place de police et ne dépend pas de la décision 7 ;
  - il réagit à un bandit qui sort une arme dans le hall : il appuie sur le bouton d'alarme du comptoir (E10), sauf s'il est tenu en joue à moins de 8 m (GD §4) ;
  - **décision « comme un vrai criminel »** (06/11, 21 h 40 ; GD §6) : il peut être braqué, frappé ou tué, comme tout PNJ ; il n'est plus « jamais blessé ». Sa réaction (choix 5.8 A du créateur, 06/11) suit la règle « Menacer l'employé » du `GAME_DESIGN.md` §4 (décision du créateur du 07/11, plus récente que 5.8 : elle gagne) : arme braquée sur lui à moins de **8 m**, il n'appuie pas sur l'alarme ; au bout de **6 s**, il ouvre la porte réservée (sa « clé ») ; si le bandit baisse l'arme, s'éloigne à plus de 8 m ou tire, il appuie sur l'alarme **3 s** plus tard ; acte `BRAQUAGE_GERANT` (braquer un employé, GD §4) ; blessé ou tué avant les 6 s, il n'ouvre rien. Frappé sans être tenu en joue, il riposte parfois : 15 % des fois, la part commune des civils de TM2. Tenu en joue, il ne riposte pas, comme les otages de *Payday 2*, le repère du GD §4. Décidé par cette session le 07/11 (règle « Décider soi-même »)) ;
  - tué : il est remplacé au bout de 30 s (`reapparition_police_s`, `Data/Sante.csv`), hors de la vue des joueurs, comme les civils (GD §6). Aucun réglage en plus. Son corps suit les règles des civils (TM2).
- **Porte réservée** : elle ne s'ouvre que pour un policier (E), ou pour un bandit qui braque l'agent (5.8 A), et se referme dès que plus personne n'est dans son passage. Aucune durée n'est réglée.
- **Ce qu'on voit et entend** : le comptoir, l'agent, la porte « Réservé à la police », un bip quand elle s'ouvre.
- **Si ça rate** :
  - un bandit reste planté dans le hall : rien ne se passe tant qu'il ne sort pas d'arme ;
  - un bandit tue l'agent et reste dans le hall : l'agent ne revient pas tant qu'un joueur voit le comptoir ; le corps reste.
- **Sur la carte** : la porte publique sur la rue, `COMPTOIR_ACCUEIL`, `AGENT_ACCUEIL`, `PORTE_RESERVEE_POLICE`.
- **Liens** :
  - interieurs : l'accueil (TM3i L20, vague 1) ; au quartier gris, une boîte grise avec un comptoir ;
  - plan, décision 8 : avec A ou B, le hall, le vestiaire et la cour sont en vague 1 (session intérieurs, 06/11). Avec C (« aucun intérieur »), il n'y a pas de hall, et le policier réapparaît dans la cour ;
  - étude 5.3 B : « prendre son service » au comptoir (Ibrahim, T09a).

### E10 — Le bandit au commissariat (J2 ; questions 5.1 et 5.3)

- **Trois zones** (le modèle des zones publique, privée et sécurisée de Payday, plan l.1090) :
  - **publique** : le hall et la cour, comptés « dehors » : `dedans` = 0, dernière colonne de `Data/Interieurs/Volumes_Interieurs.csv`, ajoutée par la session intérieurs le 06/11 (la cour est dehors : TM3i S7) ;
  - **réservée** : couloirs, vestiaire, armoire. Ses volumes sont les boîtes de `Data/Interieurs/Volumes_Interieurs.csv` avec `dedans` = 1 (accord avec intérieurs et fouille, 06/11) ;
  - **sécurisée** : la salle des scellés (version 1, E13).
- **Bandit** :
  - **arme sortie dans le hall** (choix 5.3 A du créateur, 06/11) : il devient recherché, par la règle commune : le hall est marqué « dehors » (`dedans` = 0), et une arme sortie dehors rend recherché (GD l.298). Aucune exception à coder. L'agent d'accueil appuie sur le bouton : `ALARME_LIEU` (0 s, 30 m, une fois ; GD l.110 ; plan l.250). Avec 5.3 C, le hall est fermé aux bandits et marqué `dedans` = 1 : dedans, pas recherché. La session piste fait alors un simple appel radio, sans cercle ni chaleur (message du 06/11) ;
  - **entré dans la zone réservée** (en se glissant derrière un policier) : il devient recherché, avec l'acte `CAMBRIOLAGE` (15 points, `Data/ChaleurActes.csv` ; entrer sans droit dans un lieu fermé, GD l.92). La caméra du couloir le signale : `CAMERA_LIEU` (2 s, 10 m ; la tenue n'est notée qu'en version 1, GD l.131 ; message de la session piste) ;
  - **tirer sur un policier** : violence, comme partout (GD l.98) ;
  - **braquer, frapper ou tuer l'agent d'accueil** (décision du 06/11, 21 h 40) : violence (GD §5), le bandit devient « armé ». Actes de la piste : `BRAQUAGE_GERANT` pour le tenir en joue (GD §4, « Menacer l'employé », 07/11), `CIVIL_TUE` (10) s'il est tué (T04b A8, « civil ou PNJ »). Un tir s'entend (règle de la piste).
- **Police** : elle reçoit l'appel radio, dont le texte vient de la session piste (« [Alarme] … , Commissariat »). Les policiers qui réapparaissent sont protégés 15 s (E3, choix B).
- **PNJ** : l'agent d'accueil appuie sur le bouton ; braqué, il réagit selon 5.8.
- **Ce qu'on voit et entend** : le bandit voit son point chaud apparaître au commissariat ; il entend la porte se refermer derrière lui et l'alarme.
- **Si ça rate** : un bandit sort son arme hors de la vue de l'agent : seule la règle « recherché » s'applique, sans signalement. La police ne l'apprend que par une autre source (GD l.106).
- **Chiffres** : `ALARME_LIEU` (GD l.110), `CAMERA_LIEU` (TMF l.43), `CAMBRIOLAGE` 15.
- **Liens** :
  - piste : `ALARME_LIEU`, `CAMERA_LIEU` (T04b ; changement de `VU_VIGILE` à `ALARME_LIEU` pour l'agent, annoncé à la session piste le 06/11) ; `BRAQUAGE_GERANT` (GD §4, 07/11) et `CIVIL_TUE` (T04b A8) pour l'agent ;
  - pnj-civils (06/11, acceptée) : l'agent d'accueil en rôle « accueil » de la classe des civils ; `OnCivilCede`, `OnArmeVue` ; sa ligne dans `Data/PNJ/Civils.csv` (colonne `part_defense`, frapper ou tirer : 15 %, la part commune des civils de TM2, pas celle du garde de sécurité) ; modèle : le policier de TP1 ;
  - Ibrahim : `EstDehors()` (T06b-1) lit les volumes « dedans » ; rien de plus pour le hall ;
  - intérieurs : la ligne du hall dans `Volumes_Interieurs.csv` (`dedans` = 0, 5.3 A choisi le 06/11), envoyée le 06/11 ; fouille : les volumes « dedans ».

### E11 — Les policiers IA et le commissariat (J2)

- **Règle** : les policiers IA ne partent pas du commissariat. Ils continuent d'apparaître à 60-150 m de la zone de recherche (`Data/Police.csv` ; T07a, hypothèse 2).
- **Pourquoi** :
  - à pied, à 3,5 m/s (`Police.csv`, `vitesse_marche_cm_s` 350), il faut 324 s pour rejoindre le lieu le plus loin (1 133 m) ;
  - or la piste est perdue après 90 s sans signalement (GD l.130) ;
  - Jailbreak a d'ailleurs centralisé la police pour qu'elle rejoigne vite l'action [35].
  - Cela répond à « plus tard, quand le commissariat existera » (T07a l.75).
- **Lu dans le code** :
  - un policier IA est un personnage dont le camp est Police (T07a l.80) ;
  - à terre, il réapparaît donc par `RestartPlayer`, comme un joueur (`Weapons/HotPointSante.cpp` l.155-165, l.172-187) : aujourd'hui, au point de départ de la carte.
- **Ce que fait le commissariat** : son choix de point ne vaut **que pour les joueurs**. Un policier IA ne reçoit jamais un point « Police » ; il garde le comportement d'aujourd'hui.
- **Gardes de sécurité** (décision du créateur, 06/11 au soir) : le vigile (`CIVIL_15`, session pnj-civils) devient un garde de sécurité armé, posté aux lieux à surveiller ; il défend le lieu, déclenche l'alerte et ne menotte pas.
  - ce n'est pas un policier : il ne prend pas de place de police et ne réapparaît jamais au commissariat (`ChoosePlayerStart` ne sert que le camp Police, E2) ;
  - aucun garde n'est posté au commissariat : la police y est ;
  - un bandit qu'il met à terre passe par l'arrestation de la police (T08a), donc en version 1 par les mêmes cellules (E12) ;
  - l'agent d'accueil n'a pas sa part de défense (E9).
- **Demande à Ibrahim** (par le créateur, message du 06/11) : qu'un policier IA à terre ne réapparaisse plus au point de départ de la carte. Proposition : il disparaît, et la police IA en fait apparaître un autre près de la zone, si une place reste libre (T07a, hypothèse 2).
- **Ce qu'on voit** : rien de nouveau.

### E12 — Les cellules (version 1) — **écarté le 11/11**

> Plus de prison ni de fourgon (GD §8 et §9, décision du créateur du 08/11) : l'arrêté reste menotté sur place 2 min 30 (T08a, S5). Le texte ci-dessous est gardé pour l'histoire de la décision ; rien n'est construit.

- **Partage**, accepté par la session arrestation le 06/11 (T08a l.301, ses lignes P1 à P5) :
  - la session arrestation fait la prison (T08d : fourgon, minuteur, sauvetage, trahison ; GD §9) ;
  - le commissariat fournit les 5 cellules, leurs portes, l'arrivée du fourgon dans la cour et la sortie par le hall.
- **Bandit** :
  - arrêté, il est conduit en cellule (fourgon, GD l.312), pour une peine de 90 s au plus (GD l.329) ;
  - **peine finie** : il sort par le hall. Sa chaleur suit la règle de T08d. Si elle est remise à 0 (l'hypothèse antérieure à valider dans T08d), il n'est plus recherché, et la police ne peut pas l'arrêter à la sortie (GD l.301). On évite ainsi le piège des sorties surveillées de Jailbreak [33] ;
  - **sauvetage** : un allié pirate 10 s la porte du bloc depuis la cour (`POINT_PIRATAGE_BLOC` ; GD l.330). Le piratage « fait monter l'alarme » (GD l.330) : `ALARME_LIEU` (0 s, 30 m) et l'appel radio « [Alarme] … , Commissariat ». L'évadé reste recherché : sa chaleur n'est pas remise à 0 ;
  - **déconnexion en cellule** : la cellule se libère ; ce que garde ou perd le prisonnier suit la règle de T08d (partage accepté).
- **Police** : elle conduit le fourgon jusqu'à la cour, et peut garder la porte du bloc.
- **PNJ** : aucun.
- **Ce qu'on voit et entend** : le minuteur du prisonnier (écran d'Ibrahim), la porte qui claque, l'alarme du piratage.
- **Si ça rate** : piratage interrompu : la barre repart de zéro (comme la fouille, T06a). Toutes les cellules prises : impossible, il y a 5 cellules pour 5 bandits au plus.
- **Chiffres** :
  - 5 cellules, une par bandit (GD l.30) ;
  - 90 s au plus ; sauvetage en 10 s (GD §9) ;
  - repères : Jailbreak est passé de 30 s à 5 s de cellule [36] ; ER:LC va de 90 s à 320 s [46] ; APB jusqu'à 45 s [27].
- **Sur la carte** : le bloc des cellules, dont la porte donne sur la cour (intérieur TM3i, vague 4).
- **Liens** : arrestation (T08d) ; intérieurs ; piste (`ALARME_LIEU`) ; sons (porte, alarme).

### E13 — La salle des scellés (version 1 ; étude 5.4, réglée le 06/11)

- **Partage**, accepté le 06/11 :
  - **argent-sac** tient le **registre** des scellés, sur le serveur, dès J1 (T06s, éléments L2 et C1). pendant les tests J1/J2, le registre est temporaire et non persisté après redémarrage ;
  - le **commissariat** tient la **salle** en version 1 : il reçoit l'événement de saisie (`OnButinSaisi`, diffusé par argent-sac), affiche le total et déclenche l'alarme ;
  - **grands-coups** fait le coup (crocheter, porter, fuir ; T06g, plan l.906) ;
  - **pas de plafond** (réponse du créateur à T06s Q2 : B, 06/11 au soir ; commit b94b3aa d'argent-sac) : rien n'est détruit, tout reste à reprendre en version 1. Les 5 000 de TMF l.298 tombent (correction demandée par argent-sac à carte-tm3).
- **Ce qui entre**, tout seul, au moment de la saisie (GD l.313) :
  - le butin d'un bandit arrêté ;
  - un sac ou un objet saisi au sol par la police ;
  - un objet lourd saisi ;
  - le coffre d'une voiture saisie ;
  - le butin laissé dans le coffre d'une voiture garée sans conducteur : la police peut le saisir (E, 2 s), et il part tout seul aux scellés au bout de **5 min** sans conducteur ni bandit à côté, comme un sac au sol (T06s Q6 : B, 06/11 ; délai du 07/11, fiche T06s S2, commit 7ef9d92) ;
  - un sac ou un objet resté au sol plus de **5 min** (réponse du créateur du 07/11, fiche T06s S2, commit 7ef9d92 ; `GAME_DESIGN.md` l.461 dit encore 180 s : signalé à la session d'origine pour la session documents) ;
  - un sac caché dans une corbeille plus de 3 min (T06s) ;
  - les armes saisies (T08a l.161).
- **Ce qu'un bandit reprend** : pièces, équipement et objets vont dans son sac ou ses mains, selon les règles d'argent-sac (un objet lourd se porte à deux mains). Une arme reprise suit la règle des 2 armes : elle remplace l'arme en main, qui tombe au sol (GD l.158).
- **Bandit** : la porte arrière se crochète en 15 s ; pas de forçage (TMF l.299). Niveau 9 (TMF l.302).
- **Police** : elle ne fait rien pour déposer. L'alarme alerte tout le commissariat (TMF l.301) : appel radio à tous les policiers. Les policiers qui réapparaissent sont à quelques mètres (TMF l.300).
- **PNJ** : aucun.
- **Ce qu'on voit** : le total des scellés, affiché au comptoir de l'accueil (`AFFICHAGE_SCELLES`, par exemple « Scellés : 2 350 »). Les bandits savent si le coup vaut le risque. La valeur doit être affichée (ASR §2, point 3) ; argent-sac fournit le total.
- **Si ça rate** : crochetage interrompu, la barre repart de zéro ; vu par une caméra, l'alarme part (E16).
- **Chiffres** :
  - aucun plafond (T06s Q2 B, 06/11) ;
  - 15 s ; 3 caméras (TMF l.299-300) ;
  - repères : qb-policejob, 500 places par tiroir [54] ; Battlefield Hardline, les preuves sont la pièce clé [24].
- **Sur la carte** : au fond du bâtiment, avec une porte arrière blindée (`PORTE_SCELLES_ARRIERE`), sur une ruelle ou sur la cour (session carte).
- **Liens** : sauvegarde (TR1, plan l.902 : le contenu des scellés) ; piste (`ALARME_GRAND_COUP`, 20 points, GD l.245) ; argent-sac ; grands-coups.

### E14 — La fourrière (version 1 ; question 5.5)

- **Choix A du créateur (06/11) : pas de fourrière.** Une voiture saisie revient à son point de départ au bout de 3 min (E7). L'élément est alors clos, sans rien à construire. La session argent-sac est d'accord (message du 06/11).
- **Avec B** : un enclos de la cour garde la voiture saisie 10 min (myImpound [68]). Un bandit peut la reprendre en crochetant le portail en 6 s, comme toute fouille discrète (GD l.77).
- **Avec C** : il faudrait des voitures à soi. Or la session argent-sac n'en prévoit pas : son garage ne fait que repeindre, enlever un traceur et réparer (message du 06/11).
- **Liens** : T08b (voiture saisie) ; argent-sac (coffre saisi, T06s C1).

### E15 — La réparation des voitures de police (version 1)

- **Police** : elle s'arrête sur la place de réparation de la cour (`PLACE_REPARATION`). Après 30 s sans bouger, la voiture retrouve tous ses points de vie (GD l.203).
- **Une épave ne vient pas se faire réparer** : elle ne roule plus (GD l.199). Elle revient intacte à sa place après 3 min (E7).
- **Bandit** : rien. La place ne répare que les voitures de police : réparer une voiture de bandit reste une question de GD §16 (l.409).
- **Ce qu'on voit et entend** : une barre de 30 s, un bruit d'outils, la fumée qui disparaît.
- **Si ça rate** : la voiture bouge : la barre repart de zéro.
- **Chiffres** :
  - 30 s (GD l.203) ;
  - pas de délai entre deux réparations : il faut revenir au commissariat, ce qui prend déjà du temps. Seul CarX Street en a un (60 s), pour une station en pleine ville (GD l.411) ;
  - repère : le Pay 'n' Spray de GTA IV, où l'on entre en voiture [8].
- **Liens** : Ibrahim (T02h : points de vie) ; sons.

### E16 — Les caméras et l'alarme du commissariat (version 1)

- **Ce que c'est** :
  - 3 caméras autour des scellés (TMF l.300) ;
  - la caméra du couloir de la zone réservée (E10), qui existe dès J2 ;
  - la sirène du bâtiment.
- **Bandit** : vu par une caméra, il est signalé (`CAMERA_LIEU`). L'alarme des scellés part au crochetage s'il est vu, sinon quand la porte s'ouvre.
- **Police** : l'appel radio à tous les policiers ; la sirène.
- **Ce qu'on entend** : la sirène du bâtiment, à 100 m autour, comme l'alarme d'un magasin dans GTA Online [87] (relu).
- **Dispositifs de surveillance** (GD §4, décision du créateur du 07/11) : l'agent d'accueil (parade `MENACE`), la caméra du couloir, les 3 caméras et l'alarme des scellés sont des dispositifs du commissariat. Ils sont neutralisables comme partout : couper les caméras au coffret, avec un retour au bout de 15 min (hypothèse du GD). Leurs lignes vont dans `Data/Dispositifs.csv`, créé avec T06a par la session fouille (demande du 07/11, note commissariat-0711.md du dossier partagé).
- **Liens** : piste (`CAMERA_LIEU`, `ALARME_GRAND_COUP`) ; Ibrahim (le « voir » des caméras, T07c) ; sons (TS3) ; fouille (`Dispositifs.csv`).

### E17 — L'habillage (plan, décision 8)

- **J2, quartier gris** : des boîtes grises, la porte `BP_DoorFrame` (`Content/LevelPrototyping`), des places peintes.
- **Ville neuve** :
  - l'accueil, le vestiaire et la cour en vague 1 (acceptés par la session intérieurs le 06/11 : TM3i L20 à L22), après l'intérieur témoin, le bar-tabac ;
  - les cellules et les scellés en vague 4 ;
  - des croquis d'abord (`STYLE.md` l.5), par la session intérieurs.
- **Contenu déjà là** : le policier monté par la session personnages-joueurs (TP1) pour l'agent d'accueil ; les barrières et les marquages (`Saved/Claude/Ressources/interieurs.md` §1.13).
- **Achats** : aucun. Le pack du poste de police est déjà sur le disque du créateur (E18 ; correction de la session ressources, 06/11).
- **Règles de contenu** : aucun insigne ni marquage réel (GD l.359), seulement « POLICE » et un insigne inventé (atelier « noms ») ; aucun élément de GTA (GD l.360).

### E19 à E22 — Le commissariat, QG de la carrière de police (version 1 ; décision du créateur du 07/11)

- **Décision** (`GAME_DESIGN.md`, tableau « à décider », lignes « Deux carrières séparées » et « Commissariat, receleur et cote du jour », 07/11 ; version 1, après T10) :
  - **E19 Carrière de police** : chaque joueur a un Commissariat comme QG de sa carrière de police, avec son niveau, son argent, ses compétences et ses objets, sans échange avec sa carrière de bandit (sa Planque) ;
  - **E20 Grades** : grades gagnés par des points de service ;
  - **E21 Matériel à l'armoire selon le grade** : matériel choisi à l'armoire, avec des emplacements par grade ; plaques renforcées du gilet par grade (GD §6, « Améliorer le gilet ») ;
  - **E22 Budget du jour commun** : alimenté par les saisies (le total vient du registre d'argent-sac), avec une « opération du soir » à un seuil.
- **Base de travail** : `Docs/Propositions/Progression-niveaux-competences.md` (24 compétences de police en 3 branches : enquête, poursuite, intervention ; matériel de l'armoire dans les emplacements) et `Docs/Propositions/Objets-du-jeu.md` §2. Ce sont des propositions du QG, et leurs chiffres sont des hypothèses.
- **Suite** : étapes 1 et 2 de ces quatre éléments (jeux comparés, sources, méthode, questions au créateur) une fois le J2 du commissariat fini. Elles sont dans le tableau de suivi.

### E18 — Le pack du poste de police : import (tâche donnée par la session d'origine le 06/11)

- **Quoi** : le pack **QAPoliceStation**, fourni par le créateur dans `D:\Hot Point\Assette\QAPoliceStation`. Il contient 915 `.uasset`, aucune carte et aucun programme. On y trouve les cellules (`BP_Cell`, `BP_DoorCell`, `SM_PrisonBed`), le vestiaire (`BP_LockerRooms`), l'armoire à armes (`BP_StorageShelvingWeapon_section`), les bureaux, la salle de briefing, les murs, les sols et les escaliers. Inventaire : `Saved/Claude/Ressources/ASSETTE-inventaire.md`, section « poste-police ».
- **Règle du créateur** (mot pour mot, transmise par la session d'origine) : « interdit de toucher au fichier rar, interdit de connaître leur provenance, interdit de chercher d'où elle vient, interdit de tracer les logs ou de comprendre comment et à qui elle a appartenu. Ce qui est autorisé seulement : utiliser le pack comme bon nous semble dans le projet, séparer des éléments ou les déformer ou les désorganiser afin de compléter la map ou les mécanismes de jeu. Pour toute autre autorisation, me demander. » Donc :
  - aucun `.rar` ;
  - aucun fichier texte du pack lu ;
  - aucune recherche de provenance.
  Le 06/11, seules des images sources ont été regardées, en aperçu réduit, pour la liste des textures à repeindre ci-dessous. Elles n'ont pas été copiées dans le projet.
- **Quand** : pendant mon tour d'Unreal, éditeur fermé pour la copie. Le tour est demandé à la session d'origine ; il viendra après l'arrêt du soir.
- **Méthode** (se renseigner d'abord : relevé du 06/11) :
  1. **Copie** : `robocopy "D:\Hot Point\Assette\QAPoliceStation" "Content\QAPoliceStation" /E /XF *.tga`, éditeur fermé.
     - Les 148 `.tga` (2,1 Go) restent hors du projet : les textures sont déjà importées, et une image source posée à côté pourrait lancer une réimportation.
     - Environ 1,1 Go copié. Le dossier est hors Git (`.gitignore` l.74-77, mis à jour par la session d'origine).
     - « Migrer » (l'outil d'Unreal) demande un projet source ; ce pack n'en a pas. La copie garde donc la même arborescence, seule condition pour que les liens entre assets tiennent [91].
  2. **Vérifier** à la première ouverture dans 5.8 :
     - chaque asset de `/Game/QAPoliceStation` se charge (`UEditorAssetSubsystem::ListAssets`, `LoadAsset` : `Editor/UnrealEd/Public/Subsystems/EditorAssetSubsystem.h` l.349, l.54). Un asset refusé voudrait dire un pack fait pour une version plus récente ;
     - chaque dépendance existe (`IAssetRegistry::GetDependencies`, `Runtime/AssetRegistry/Public/AssetRegistry/IAssetRegistry.h` l.536, l.564 ; `DoesAssetExist`, l.87).
  3. **Taille des textures** : la règle « limiter les 4K des petits objets » est appliquée par un calcul, sans liste faite à la main.
     - Pour chaque maillage et chaque emplacement de matière, on lit la densité d'UV mesurée par le moteur : `FStaticMaterial::UVChannelData`, `FMeshUVChannelInfo::LocalUVDensities` (`Runtime/Engine/Classes/Engine/StaticMesh.h` l.518-519 ; `Runtime/Engine/Public/MeshUVChannelInfo.h` l.54-58). Elle donne les centimètres couverts par une unité d'UV.
     - Taille utile = cette densité × **10,24 pixels par cm**, la cible de la première personne [90] : chez nous, on est à pied, en première personne, dans les intérieurs (GD l.29).
     - On l'arrondit à la puissance de 2 supérieure, au moins 256, au plus la taille actuelle. On garde la plus grande valeur parmi tous les maillages qui utilisent la texture : on trouve les textures d'une matière par ses dépendances (étape 2).
     - On l'écrit dans `MaxTextureSize` de la texture (`Runtime/Engine/Classes/Engine/Texture.h` l.1353-1355 : « 0 = taille maximale du format »), puis on enregistre.
     - Une densité absente (`bInitialized` faux, l.47) laisse la texture telle quelle et va dans le rapport.
     - Le rapport donne la mémoire des textures avant et après.
  4. **Retirer ou repeindre** (règles : aucune marque ni symbole réel, ville française, jamais de personnes réalistes ; GD §13, `STYLE.md`). Relevé sur les images sources le 06/11 :
     - `T_Flag_bc` : drapeaux de Californie et des États-Unis → le drapeau déjà posé sur la façade du commissariat de la ville neuve (TMF l.105). `SM_Flag_USA` n'est posé nulle part ;
     - `T_PoliceBadge_bc` : insigne « Los Angeles Police – S.W.A.T. » → insigne « POLICE » inventé, sans armoiries réelles. Les casquettes de shérif (`SM_CapSheriff`, `SM_CapSheriffA`) ne sont posées nulle part, puisque le projet a déjà sa casquette de police (`SKM_Police_Cap`) ;
     - `T_Nameplate_bc` : noms et grades en anglais, « Los Angeles Police Department » → plaques en français, noms inventés (« Enquêteur », « Brigade criminelle », « Salle de réunion ») ;
     - `T_SignExit_bc` : « EXIT », « EMERGENCY EXIT » → « SORTIE », « SORTIE DE SECOURS », en vert [92] ;
     - `T_FireSafety_bc` : « EMERGENCY » et des consignes en anglais → en français ;
     - `T_InformationBoard_bc` : photos de visages réalistes et un plan de ville réelle → nos images (plan de la ville neuve, avis de recherche sans visage réaliste) ;
     - `T_Evidence_bc` : photos réalistes (visages, une victime, des voitures réelles, un taxi new-yorkais) → nos images ;
     - `T_Props_bc` (dossier `Props`) : une marque de piles et des étiquettes de produits → étiquettes neutres ;
     - `T_Cups_bc` : « I ♥ my job » et une étoile de shérif → décor neutre ;
     - à voir dans l'éditeur, faute d'image source lisible : `T_Banner_bc`, `T_CapSheriff_bc`, `T_CapSheriffA_bc`, `T_Rubik_sCube_bc`, `T_BottleWater_bc`, `T_CoffeeToGo_bc`, `T_CaseFile_bc`, `T_Decal_bc`, `T_Frame_bc` (son `.tga` est incomplet : 1,9 Mo pour 2048 × 2048) ;
     - `SM_Rubik_sCube` est renommé `SM_CubeCasseTete` par `RenameAsset` (`EditorAssetSubsystem.h` l.215), qui corrige les références.
     Comment repeindre : même disposition que l'original. Le texte est dessiné par la méthode des enseignes de la carte (`Tools/ville_neuve/blender/facades.py`, `_mot`), puis l'image est réimportée **à la place** de la texture d'origine (`UAssetImportTask`, `bReplaceExisting`, `Editor/UnrealEd/Public/AssetImportTask.h` l.48), ce qui garde toutes les références.
  5. **Prévenir** les sessions intérieurs, banque, fouille, argent-sac et casse-objets quand c'est fait : chemin `/Game/QAPoliceStation`, rapport des tailles, liste des textures repeintes.
- **Fait le 06/11 au soir** (tour d'Unreal donné par la session d'origine ; scripts `Tools/commissariat/lancer.py`, `pack_police.py`, `repeindre_textures.py`) :
  - copie : 915 `.uasset` (1,1 Go) dans `Content/QAPoliceStation`, aucune image source, aucun `.rar`. Le dossier est hors Git ;
  - vérification dans 5.8 : **0 asset refusé, 0 dépendance manquante**, après deux corrections :
    - trois matières de base (`M_OpaqueColorMask`, `M_OpaqueColorMask_emissive`, `M_Opaque_2_noNormal`) avaient pour texture par défaut 9 textures d'un autre pack, absent (`/Game/QA_Office/...`). On y a mis les textures du moteur (`DefaultTexture`, `DefaultNormal`) ; recompilées sans erreur. Leurs instances gardent leurs propres textures ;
    - `SM_BoxBigC` : le nom de l'objet dans le fichier s'écrit avec un « С » cyrillique. Il se charge par le registre (`pack_police.py`, `charger`). Un script qui le charge par son nom latin échoue : chemin exact `/Game/QAPoliceStation/Meshes/Props/SM_BoxBigC.SM_BoxBigС` ;
  - tailles : 54 textures réduites, par exemple l'insigne de 2048 à 256 et le gobelet de 2048 à 512. Mémoire des textures concernées : au plus 1 348 → 1 100 Mo ;
  - repeint et réimporté (16 textures) :
    - drapeaux → tricolore de la ville neuve ;
    - insigne → « POLICE » ;
    - plaques → « SALLE DE RÉUNION », « LIEUTENANT », « BRIGADE CRIMINELLE », « POLICE JUDICIAIRE », « BRIGADIER » ; plaques blanches sans texte ;
    - « EXIT » → « SORTIE » en vert, lumière comprise (`T_SignExit_ao_r_m_e`) ;
    - « EMERGENCY » → « URGENCE » ;
    - photos du tableau, des preuves et des cadres rendues illisibles ;
    - marque de piles, marque d'eau, « I ♥ my job », étoile et « SHERIFF » des casquettes, écusson et texte du dossier effacés ;
    - bannières : drapeaux → tricolore, « BRIGADE CRIMINELLE », « POLICE », devise et sceaux effacés ;
  - vu dans l'éditeur et gardé tel quel : `T_CoffeeToGo_bc` (dessin de tasse, sans marque), `T_Decal_bc`, `T_Rubik_sCube_bc` (cases de couleur, sans logo) ; `SM_Rubik_sCube` renommé `SM_CubeCasseTete` ;
  - aperçus de contrôle : `Saved/Claude/Commissariat/repeint/apercus/` ; rapports : `Saved/Claude/Commissariat/pack_*.json`.
- **Reste** :
  - relancer `tailles` une fois, pour l'essai « ne change plus rien ». Le 06/11, la relance a trouvé une compilation d'une autre session en cours : elle se fera au prochain tour d'Unreal de cette session ;
  - (fait le 07/11) sessions intérieurs, banque, fouille, argent-sac et casse-objets prévenues par message ; la session carte a repris Unreal le 06/11.
- **Script** : `Tools/commissariat/pack_police.py`, avec trois commandes : `verifier`, `tailles`, `repeindre`. Il s'arrête sans rien changer si quelque chose ne va pas, et peut être relancé sans effet en double. Il est fait pour le PC d'Ibrahim aussi : le pack est hors Git, il le copie à la main puis lance le même script. Le chemin `Tools/commissariat` est demandé à la session d'origine pour `enregistrer.py` (06/11).
- **Pour le commissariat** : armoire à munitions (E4) = `BP_StorageShelvingWeapon_section` ; vestiaire (E3) = `BP_LockerRooms` ; cellules (E12) = `BP_Cell`, `BP_DoorCell`. La pose dans les intérieurs est faite par la session intérieurs (E17).
- **Voitures de police garées** (E6) : elles viennent de la session voitures-3d (TC1, dossier `MODELES_3D` du créateur), avec le même modèle que la voiture de police jouable ; leur aspect est choisi par le créateur sur les planches de TC1 (décision de coordination du 06/11 au soir, qui remplace les packs `Vehicles_Vol1` et `MyProject2` par la session des carrosseries).
- **Essais** : `verifier` dit 0 asset refusé et 0 dépendance manquante ; `tailles` est relancé et ne change plus rien ; les images par seconde sont mesurées dans le commissariat (seuil des intérieurs : 90 de moyenne, 75 au pire 1 %, TM3i) ; une photo de chaque texture repeinte dans le relevé.

## Essais par élément (étape 9)

Fichier : `Source/HotPoint/Tests/HotPointT08cTest.cpp`. Réseau = hôte et invité dans un seul programme, 50 ms par sens, 1 % de pertes (modèle `HotPointT02pTest.cpp` l.4510-4525). Dédié = serveur dédié simulé (modèle `HotPoint.TP1.ServeurDedie`). Tricheur = un client qui envoie une demande interdite : elle est refusée et écrite au journal. Rattrapage = un joueur qui arrive en cours de partie reçoit l'état.

| Élément | Solo | Réseau | Dédié | Tricheur | Rattrapage |
| --- | --- | --- | --- | --- | --- |
| E1 | `.Pose` : un seul commissariat, 10 points, 10 places, zones, sur les deux cartes | l'invité voit le même commissariat | idem | — (rien à demander) | `.Rattrapage` : même commissariat pour un arrivant |
| E2 | `.Arrivee` : police sur un point « Police », bandit jamais ; changement de camp dans les deux sens ; déconnexion d'un policier | l'invité mis dans la police apparaît au commissariat | idem | un client qui demande le camp Police est refusé (seul le serveur l'écrit) | l'arrivant voit les policiers déjà là |
| E3 | `.Reapparition` : 30 s, point libre ; 10 policiers ensemble sur 10 points ; `.Protection` : 15 s, perdue au premier tir | l'hôte voit l'invité réapparaître au même endroit, avec son reflet | idem | un client qui se dit protégé n'est pas protégé (seul le serveur décide) | l'arrivant voit le reflet d'un policier protégé |
| E4 | `.Armoire` : 10 munitions deviennent 90 ; un bandit dans le vestiaire, selon 5.9 | le compteur de l'invité monte | idem | demande d'un policier ou d'un bandit à 10 m : refusée ; avec 5.9 B, toute demande d'un bandit : refusée | — (rien de durable) |
| E5 | `.Coffre` : réarmement à l'arrêt ; refusé si la voiture roule, si elle est civile, ou pour un bandit | idem chez l'invité | idem | demande sur une voiture lointaine : refusée | — |
| E6 | `.Voitures` : 10 voitures au démarrage ; un policier part ; un bandit vole : alarme et 20 points | l'invité voit la place se vider | idem | demande de monter dans une voiture occupée : refusée | l'arrivant voit les places vides |
| E7 | `.RetourVoiture` : retour après 3 min à 200 m de tout joueur, pas à 100 m ; place prise ; voiture civile sur une place ; voiture saisie (appel direct) | l'invité voit la voiture revenir | idem | — (rien à demander) | l'arrivant voit la voiture revenue |
| E8 | dans `.Pose` et `.Voitures` | dans `.Voitures` | idem | — | dans `.Voitures` |
| E9 | `.Accueil` : un bandit entre et sort du hall sans devenir recherché ; la porte reste fermée pour lui ; `.Agent` : braqué (selon 5.8), frappé, tué : actes et violence ; remplacé après 30 s, jamais sous les yeux d'un joueur | l'invité bandit ne passe pas la porte | idem | demande d'ouverture par un bandit qui ne braque pas l'agent : refusée | l'arrivant voit la porte fermée |
| E10 | `.Intrus` : arme sortie dans le hall (selon 5.3) ; bandit dans le couloir : `CAMBRIOLAGE` et `CAMERA_LIEU` | l'appel radio arrive chez l'invité policier | idem | — (le serveur détecte, rien à demander) | — |
| E11 | dans `.Arrivee` : un policier IA à terre ne reçoit jamais un point « Police » | — | idem | — | — |
| E12 (V1) | `.Cellules` (avec T08d) : en cellule, sortie après la peine, sauvetage en 10 s, alarme | l'invité voit le prisonnier sortir | idem | piratage demandé loin de la porte : refusé | l'arrivant voit qui est en cellule |
| E13 (V1) | `.Scelles` (avec T06g) : une saisie s'ajoute au total ; le crochetage rend le butin ; alarme | l'invité voit le total changer | idem | crochetage demandé loin de la porte : refusé | l'arrivant voit le total |
| E14 (V1) | selon la réponse ; avec A, dans `.RetourVoiture` | — | — | — | — |
| E15 (V1) | `.Reparation` : 20 % → 100 % en 30 s ; refusée pour une voiture de bandit ; barre à zéro si la voiture bouge | l'invité voit la fumée disparaître | idem | demande de réparation en roulant : refusée | l'arrivant voit la voiture réparée |
| E16 (V1) | dans `.Scelles` et `.Intrus` | dans `.Scelles` | idem | — | — |
| E17 | photos du relevé de la session carte | — | — | — | — |

**Suites voisines qui doivent rester vertes** (le choix du point de départ change pour tous les joueurs) : `HotPoint.T02c.*`, `HotPoint.T05a.*`, `HotPoint.T07a.*`, `HotPoint.TP1.*`, `HotPoint.T02p.*`.

## Données (étape 3, après les réponses)

- `Data/Commissariat.csv`, une ligne `COMMISSARIAT` :

| Colonne | Valeur | Source |
| --- | --- | --- |
| `points_reapparition` | 10 | GD l.30 |
| `protection_s` | 15 (0 avec le choix A de 5.1) | SF-CnR [74] |
| `armoire_maintien_s`, `coffre_maintien_s` | 0 | étude §2.2 |
| `coffre_vitesse_max_kmh` | 5 | GD l.337 |
| `places_voiture` | 10 | GD l.30 |
| `voiture_abandon_s` | 180 | GD l.203 |
| `voiture_abandon_distance_m` | 150 | `Police.csv` |
| `cellules` (V1) | 5 | GD l.30 |
| `sauvetage_s` (V1) | 10 | GD l.330 |
| `scelles_crochetage_s` (V1) | 15 | TMF l.299 |
| `scelles_cameras` (V1) | 3 | TMF l.300 |
| `sirene_portee_m` (V1) | 100 | GTA Online [87] |
| `reparation_s` (V1) | 30 | GD l.203 |

- `Data/Commissariat_Points.csv` (ajouté à mes fichiers par la session d'origine le 06/11) :
  - colonnes : `Name, carte, dx_m, dy_m, dz_m, lacet_deg, longueur_m, largeur_m, hauteur_m, qui_ouvre, dedans` ;
  - mêmes noms que les repères de la session intérieurs (E1) ;
  - positions du quartier gris seulement ; sur la ville neuve, les positions viennent de `Data/Interieurs/Reperes_Interieurs.csv` ;
  - `qui_ouvre` : `POLICE` ou `TOUS`, pour les portes ;
  - `dedans` : 1 ou 0 pour les boîtes, comme la dernière colonne de `Volumes_Interieurs.csv` (le hall à 0 avec 5.3 A ou B).

## Fichiers

- **Les miens** : `Source/HotPoint/Commissariat/`, `Data/Commissariat.csv`, `Data/Commissariat_Points.csv`, `Source/HotPoint/Tests/HotPointT08cTest.cpp`, et dans `Player/HotPointJeuGameMode.*` les deux fonctions de E2 seulement ; `Tools/commissariat/` (`lancer.py`, `pack_police.py`, `repeindre_textures.py` ; chemin ajouté par la session d'origine le 06/11) ; `Content/QAPoliceStation` (hors Git, import confié par la session d'origine le 06/11), cette fiche et l'étude.
- **Demandés aux autres** (date de la demande) :
  - session d'origine (06/11, réponses reçues le même jour) :
    - `Player/HotPointJeuGameMode` : les deux fonctions de E2 sont écrites ici ;
    - `Data/Commissariat_Points.csv`, `Data/Commissariat.csv` et `Source/HotPoint/Commissariat` sont dans les chemins d'`enregistrer.py` ; la session documents l'écrit dans `_ENCHAINEMENT.md` §4 ;
    - cuisson : rien à faire, tout `Data/` est copié dans le paquet (`Config/DefaultGame.ini`) ;
    - branche : la branche TM3 ; créneau de compilation à demander ;
    - E5 et E6 : clos le 07/11. E6 : voitures de la session voitures-3d, posées par mon code (coordination). E5 : cible « coffre » d'argent-sac, décision de cette session ;
    - pack QAPoliceStation (06/11, au soir) : import confié à cette session (E18) ; demandés en retour : `Tools/commissariat` dans les chemins d'`enregistrer.py` et un tour d'Unreal après l'arrêt du soir ;
  - personnages-joueurs : prévenue par message avant de toucher au mode de jeu (son écran de création y est branché) ; son policier pour l'agent d'accueil (06/11, accepté : tenue `UNIFORME`, hommes seulement pour l'instant) ;
  - pnj-civils (06/11, acceptée) : l'agent d'accueil en rôle « accueil » de la classe des civils, `OnCivilCede` et `OnArmeVue`, sa ligne de `Civils.csv` ;
  - fouille (06/11, acceptée) : la ligne `COMMISSARIAT` de `Lieux.csv`, avec la cour de 30 × 12 m ;
  - intérieurs (06/11, acceptée) : les repères, les volumes « dedans » (colonne `dedans`, 1 ou 0, ajoutée le 06/11), l'accueil, et en vague 1 aussi le vestiaire et la cour (TM3i L20 à L22) ;
  - carte-tm3 (06/11) : l'emprise, la cour à la place des voitures de décor, le nom affiché ;
  - conduite : rien à demander depuis le 07/11 (E5 passe par la cible « coffre » d'argent-sac ; E6 : modèles de voitures-3d, pose par mon code) ;
  - argent-sac (07/11) : sa cible « coffre » (T06s C1) propose aussi « Se réarmer » au policier d'une voiture de police à l'arrêt, et appelle ma fonction de réarmement (note commissariat-0711.md du dossier partagé) ;
  - fouille (07/11) : les lignes du commissariat dans `Data/Dispositifs.csv` (agent `MENACE`, caméras, alarme des scellés ; E16) ;
  - piste (06/11, acceptée) : `ALARME_LIEU`, `CAMERA_LIEU`, `ALARME_VOITURE`, `VOL_VOITURE_POLICE`, `ALARME_GRAND_COUP` ;
  - arrestation (06/11, acceptée) : T08d ; jamais de réapparition d'un bandit au commissariat ; réponses du créateur reportées dans T08a (commit cabc3cb) : A19 (la saisie appelle E7, pas de fourrière), A14 (protection de 15 s pour les policiers seulement), P3 (l'agent braqué n'ouvre que la porte réservée du hall) ;
  - argent-sac (06/11, acceptée) : le registre, le total, le coffre saisi ; réponses du créateur du 06/11 au soir (commit b94b3aa) : pas de plafond (Q2 B), butin d'un coffre de voiture garée saisi ou envoyé aux scellés (Q6 B) ; 07/11 (S2, commit 7ef9d92) : sac ou objet au sol et coffre sans conducteur aux scellés au bout de 5 min ; en version 1, les saisies alimentent le budget du jour de la police (E22), le registre en donne le total ;
  - grands-coups : le coup des scellés (T06g), quand la session existera (plan l.555) ;
  - sons : armoire, porte réservée, alarme, outils, sirène (TS3, plan l.853) ;
  - Ibrahim, par le créateur (06/11) :
    - la protection dans `HotPointSante.cpp` (5.1 B choisi le 06/11) ;
    - l'écran de réapparition et les icônes (`UI/`) ;
    - le policier IA à terre (E11) ;
    - réapparaître à chaque changement de camp (T09a, E2) ;
    - l'épave (T02h) ;
    - `EstDehors()` lit les volumes « dedans » ; le hall y est à 0 (5.3 A choisi le 06/11) ;
  - créateur, fichier unique des demandes d'assets (`Bureau\POINT CHAUD - Demandes d'assets\DEMANDES-ASSETS.txt`, partie « commissariat », 06/11 au soir), 3 propositions par objet :
    - boîtes de munitions pour l'armoire et le coffre (E4, E5) ;
    - gilet pare-balles posé, pour le vestiaire (E3, E17) : couvert le 07/11 (gilets de Modular_Police) ;
    - 07/11 au soir (« 2 bis », après vérification de `Content/`, de `D:\Hot Point\Assette` et de son dossier `DEMANDE`) : sacs et cartons de scellés (E13), son de porte de cellule (E12), son de recharge à l'armoire et au coffre (E4, E5).
    - 08/11, couvert par les nouveaux packs (catalogues `Saved/Claude/Ressources/Packs_0811/`) ; choix de cette session :
      - scellés (E13) : `Content/Crime_Scenes`, boîtes `SM_Evidence_Box_1` à `_5` et sachets `SM_Evidence_Package_*` ;
      - porte de cellule (E12) : `Content/Interact_Sound_Effects`, une porte lourde `Door_N_Force`/`Close` et `Key_Interact_*` ;
      - porte réservée (E9) : `Computer_Button_Cue` (bip) et `Door_3_Open`/`Close` ;
      - armoire (E4) : `Cabinet_Door_Open`/`Close` ; le son du coffre vient des voitures (voitures-3d).
      La demande de sons de recharge est donc close ;
    - Déjà là pour le commissariat : grillage des scellés (`SM_FenceDoor`, `SM_FenceWall` de BankHeistBundlePack ; `SM_ChainlinkFence`) ; zone de piratage de la porte des cellules (`BP_HackingArea`, BankHeistBundlePack) ; alarme de façade (`BP_Alarm`) ; soins de l'armoire = modèles de la pharmacie (commerces) ; sirène et bips = sons demandés par les distributeurs.
    Rien à demander pour la cour (faite par la carte), les voitures garées (session voitures-3d, TC1), le mobilier (QAPoliceStation), l'atelier de réparation (demandé par intérieurs), ni les gestes de l'agent (demandés par commerces et pnj-civils) ;
  - documents : `GAME_DESIGN.md` à l'étape 12.
- **Interdits** : les dossiers des autres sessions ; tout `.uasset` ou `.umap` sans `git lfs lock`.

## Critères de fin

- [ ] Les 12 cases de chaque ligne du tableau de suivi sont ✅.
- [ ] `Build.bat` : code de sortie 0.
- [ ] Le tableau « Essais par élément » est tout vert, ainsi que les suites voisines.
- [ ] Charge : 10 policiers à terre ensemble réapparaissent sur 10 points distincts ; les images par seconde sont mesurées avec les 10 voitures de la cour.
- [ ] Essai du créateur à l'ARRÊT J2 (plan l.778) : une note sur 20 et une phrase ; vérification sur 2 PC (plan l.698).

## Rapport de l'agent

- **Fait (06/11)** :
  - l'étude `TASKS/JEU-commissariat.md` (87 sources, méthode UE 5.8 vérifiée dans les en-têtes) et cette fiche ;
  - une relecture par un agent neuf : 21 points, tous corrigés ;
  - des accords avec argent-sac, arrestation, piste, fouille et intérieurs ;
  - 7 questions au créateur (5.8 et 5.9 ajoutées le 06/11 au soir, après la décision « comme un vrai criminel ») ; réponse « Oui, toutes » le 06/11 au soir.
- **Trouvé** :
  - le moteur renvoie toujours le même point de départ à un joueur (`GameModeBase.cpp` l.1142) : il faut changer le mode de jeu, pas la santé ;
  - un policier IA à terre réapparaît comme un joueur, au point de départ de la carte (E11).
- **Reste** : les étapes 3 à 12, après les décisions générales 1, 5 et 8 du plan, la cible « coffre » d'argent-sac (E5) et un tour d'Unreal.
