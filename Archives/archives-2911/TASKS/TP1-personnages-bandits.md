# TP1 — Personnages joueurs : tenue, peau, corpulence (personnalisation)

> **Note du 06/11/2026 (décision du créateur ; prime sur toute la suite de la fiche)** : la **décision n°2 du 20/10** (« Réaliste comme l'image […] MetaHuman ») est **annulée**. Le créateur, mot pour mot : « C'était une erreur "metahumain réaliste", non on ne cherche pas à faire du réalisme en terme de graphiste ». Les personnages joueurs, bandits compris, sont en **semi-réaliste stylisé**, comme tout le jeu (`STYLE.md` §1 à §3 ; style de référence : les packs police et militaire du projet). Les étapes 3 à 7 (MetaHuman) ne s'appliquent donc plus telles quelles, et le statut « en attente du QG » ci-dessous est dépassé.
> **Nouveau souhait du créateur (06/11)** : chaque joueur **choisit une fois** sa **tenue**, sa **couleur de peau** et sa **corpulence** (personnalisation du personnage). La méthode est à rechercher avant de faire (`AGENTS.md` §3) ; piste : Mutable d'Unreal (le Mutable Sample est dans la bibliothèque Fab du créateur). Une session « personnages joueurs » sera peut-être créée. Le reste de la fiche n'est pas revu ici.

> Fiche reprise le 06/11 (après-midi) par la session « personnages joueurs » (`TASKS/_ENCHAINEMENT.md` §4). Méthode retenue après recherche et **validée par le créateur** : `TASKS/TP1-methode-personnalisation.md`. Le plan est écrit ici (superpowers : plans dans la fiche). L'ancienne version (6 bandits en MetaHuman, 20/10) reste dans Git ; ce qui en sert encore est gardé plus bas (tenues de l'image, objets rigides).

| Champ | Valeur |
| --- | --- |
| Statut | **en cours** (mis à jour le 07/11) : méthode validée (06/11) ; tâches 1 à 8 faites (12 essais verts), peau et corpulence **validées** par le créateur, cheveux et barbe faits, drapeaux retirés, défaut du pull corrigé ; **restent** : l'essai à 2 du créateur (note sur 20), la mesure d'images/s hors éditeur, les décalages des armes sur photos (pack d'armes du créateur) ; mise d'accord avec les règles du 07/11 ci-dessous (« Règles du 07/11 ») |
| Agent | Claude Code, session « personnages joueurs », ordinateur d'Ahrmad (dossier partagé, `_ENCHAINEMENT.md` §4) |
| Modèle | Opus 5.5 |
| Réseau | **Oui** : le serveur valide le choix et le range ; chaque client construit le personnage ; test réseau automatique à 2 joueurs simulés (tâche 3) |
| Branche | `agent/claude/TM3-ville-neuve`, enregistrée par `python -I -B Tools/ville_neuve/enregistrer.py "msg" --seulement=<mes chemins> --pousser` ; aucun `checkout` |
| Dépend de | Packs `Content/Modular_Police` et `Content/Soldier_03` (hors Git, déjà là) ; `Content/Personnages` ajouté à l'enregistrement (demandé à la session d'origine) |
| Taille | L, découpée en 8 tâches ; arrêt et compte rendu au créateur après les tâches 5 (peau) et 6 (corpulence) : ses yeux jugent |
| Budget prévu | ≈ 4 à 6 séances d'Opus 5.5 (estimation) ; aucune dépense |

## Objectif

À sa première arrivée, le joueur choisit sa **tenue**, sa **peau** (8 teintes) et sa **corpulence** (curseur de mince à fort) sur un écran de création ; les autres joueurs le voient ainsi, en multijoueur (test réseau vert), dans le style des packs police et militaire ; le créateur l'a essayé.

## Décisions du créateur

- 20/10 (gardées) : **noms par tenue**, jamais par une origine (`GAME_DESIGN.md` §13) ; Blender 5.2 sur le PC si besoin.
- 06/11 : semi-réaliste stylisé, pas de MetaHuman réaliste (note ci-dessus) ; choix fait **une fois** ; méthode « **à pièces** », Mutable en réserve ; corpulence au **curseur libre** ; **hommes d'abord** ; corpulence **seulement visuelle** (même zone de tir pour tous).
- 06/11 (session d'origine) : **points d'accroche d'arme** prévus dès maintenant ; armes du futur pack du créateur, en attendant `Content/InfimaGames/ModernGunsBundle`.
- 06/11 (créateur, transmis par la session d'origine) : « on peut prendre que 2 armes », « Couteau compris » : 2 armes au plus sur le corps ; couteau et pistolet au départ et à chaque réapparition.
- 06/11 (créateur, après les photos) : peau et corpulence **validées** (« Oui ça me convient ») ; ajouter **la barbe et les cheveux** (« il faut pas oublier dans tout ça, il y a la barbe aussi et les cheveux ») ; fait dans cette session (même système), méthode étape 8.
- 07/11 (règles du QG fusionnées, `GAME_DESIGN.md` §3, §4, §6, §13, §15) : s'accroupir, ramper, sauter, grimper ; **armure** (gilet porté) ; **récompenses visibles** (tatouages, brassards ; plaques de voiture, hors de ce système) ; **se cacher** ; boutique qui vend tenues, masques et accessoires ; tenues sans drapeau ni insigne d'un groupe réel (l.385). Ce que cela change ici : section « Règles du 07/11 » ci-dessous. La règle la plus récente gagne (`CLAUDE.md`, « Priorité »).

## Décisions prises (règle du créateur « Décider soi-même », 07/11)

Le créateur est informé, pas interrogé (`TASKS/SESSIONS-SYSTEME.md`, « Décider soi-même »). Restent à lui : l'essai à 2 de l'écran de création (essai de sensation, note sur 20) et tout achat (packs proposés dans le fichier des demandes d'assets).

| Décision | Raison | Jeu de référence |
| --- | --- | --- |
| « À terre ! » sur la touche **F** | libre dans notre jeu (relevé des touches, section « À terre ! ») et voisine de E | *Payday 2* (crier sur les civils : F), *Ready or Not* (« Yell for compliance » : F) |
| **Le couteau en main compte comme arme** pour « À terre ! » et pour braquer | même règle que les objets illégaux (`GAME_DESIGN.md` l.332) ; accord de la banque | *GTA Online* (on braque une supérette au couteau comme au pistolet) |
| **Un cri à la fois** : pas de nouveau cri tant que le geste du précédent n'est pas fini | le cri se répète à volonté sans devenir une rafale de gestes ; aucun chiffre inventé (la durée est celle du geste) | *Payday 2* (le cri se répète autant qu'on veut) |
| **Gilets visibles par niveau** (vus sur photo le 07/11, `Saved/Claude/TP1/photos/accessoires/`) : bandit niveaux 1 et 2 = gilet pare-balles du pack police (`SKM_Bulletproof_Vest_Black` ou `_Bege`, au choix) ; niveau 3 = gilet lourd du pack militaire (`SK_Armor`), plus épais avec ses poches ; **police** = gilet pare-balles noir + panneau dos « POLICE » (`SKM_Police_Back_Black`) ; gilet de police récupéré = ce même ensemble, et « repeint » = sans le panneau dos, en gris. Le gilet jaune fluo `SKM_Police_Vest` n'est pas une armure : gardé pour un futur agent de circulation | un policier doit voir de loin si un bandit est très protégé, et un policier se reconnaît de dos | *Payday 2* (armures de plus en plus massives), *Escape from Tarkov* (gilets lourds reconnaissables), *Ready or Not* (gilets « POLICE » marqués au dos) |
| **Sac à dos visible selon sa taille** (sac à 6 emplacements au départ, améliorable, `GAME_DESIGN.md` §4 ; système de la session argent-sac) : petit = poche militaire (`SK_Back_Bag`), moyen = sac plat du pack police (`SKM_Backpack_Molly_1_Black`), grand = sac militaire (`SK_Backpack`) ; tous vus sur photo le 07/11, ils vont sur un bandit. La demande d'un sac « de rue » n'est plus nécessaire. **08/11** : `Content/YI_Luggage` apporte deux sacs à dos civils articulés (`SK_Backpack01`, `SK_Backpack02`) : variantes « de rue » du sac moyen et du grand, pour les bandits en vêtements de rue ; ses sacs de sport (`SK_Dufflebag01/02`) sont pour le sac de butin (session argent-sac) | qui porte un gros sac se voit de loin : la police repère le bandit chargé | *Payday 2* (sacs de butin visibles sur le dos), *Escape from Tarkov* (taille du sac lisible) |
| **Création une seule fois** (peau, corpulence, cheveux, barbe) ; **tenue changeable** en boutique et en planque, validée par le serveur | décision du 06/11 (« choisir une fois ») et règles du 07/11 (boutique, changer de tenue fait baisser la chaleur) | *GTA Online* (personnage créé une fois, vêtements changés en boutique ou chez soi) |
| **Écusson de la chemise de police** (photo de près le 07/11, `Saved/Claude/TP1/photos/ecusson/`) : « POLICE » et une étoile, génériques, gardés ; mais le **nom d'une vraie société** est brodé en bas. Il sera effacé dans une copie à nous de la texture ou de la matière, au prochain tour d'Unreal ; méthode : lire d'abord la matière de la chemise (`analyser_matiere.py`), comme pour le drapeau | `GAME_DESIGN.md` l.385-387 (aucune vraie marque, aucun insigne d'un groupe réel) | — (règle du jeu) |

## Règles du 07/11 : ce qu'elles changent pour les personnages joueurs

Lu dans `GAME_DESIGN.md` (l.43, l.59, l.91, l.144-162, l.183-187, l.273, l.308, l.385) et `TASKS/SESSIONS-SYSTEME.md` (« Nouveautés du 07/11 »). Le mouvement, l'armure, les soins et les cachettes sont du **jeu** décidé par le serveur, codé par les sessions qui en ont la charge (à confirmer par la session d'origine). Ce système fournit **ce qui se voit** : les pièces, les gestes vus par les autres et leur bonne tenue dans ces poses.

| Règle (07/11) | Ce que fait ce système | Quand | Source des pièces ou gestes |
| --- | --- | --- | --- |
| **S'accroupir** (1,8 m/s), **ramper** (0,9 m/s), **sauter**, **grimper** jusqu'à 2,5 m en 1,2 s ; les policiers IA ne grimpent ni ne rampent (l.43, l.59) | Gestes vus par les autres (TA1). Vérifier que les pièces tiennent dans ces poses : photos accroupi, couché, en escalade, en corpulence « fort » et « mince » ; armes rangées au dos et à la hanche qui ne traversent pas le sol en rampant (points d'arme, tâche 7). La corpulence reste seulement visuelle : même capsule pour tous | TA1 (J3) ; photos de contrôle dès que les gestes existent. **Partage décidé le 07/11 avec la session arrestation** : elle code les modes prédits (vitesses, capsule, endurance, plaquage, détection et validation de l'escalade par le serveur) dans `Prison/UHotPointMouvement`, déjà prédit chez le joueur et corrigé par le serveur, pour éviter les saccades en réseau ; ce système lit son état répliqué (`GetModeDeplacement()` : debout, accroupi, rampe, grimpe ; pour l'escalade : hauteur, point d'arrivée, début en temps du serveur) et joue le geste sur chaque machine (escalade calée par Motion Warping, comme le Game Animation Sample) ; **interface convenue avec arrestation le 07/11** (fiche T08a, élément A20) : sur `AHotPointPersonnage`, lisible sur toutes les machines, `EHotPointModeDeplacement GetModeDeplacement() const` (Debout, Accroupi, Rampe, Grimpe ; enum dans `Prison/HotPointMouvement.h`) et `const FHotPointEscalade& GetEscalade() const` (DebutS en heure du serveur, Depart et Arrivee aux pieds en cm, HauteurCm, DureeS = 1,2) ; capsule commune, demi-hauteur 60 cm accroupi et couché ; touches C (accroupi), X (ramper), Espace devant un obstacle de 0,6 à 2,5 m (grimper) ; remarque faite le 07/11 : couché, la capsule garde 1,2 m de haut, et le tir (T05b) rejoue les capsules ; suite donnée par arrestation (demande dans la liste pour Ibrahim, `Weapons/` : couché, ne compter que le bas de la capsule ou l'enveloppe du mannequin) | Game Animation Sample (`D:\Hot Point\Assette\Exemples\GameAnimationSample`) : accroupi (plus de 500 fichiers), escalade à 2,5 m (`AM_M_Neutral_Traversal_Climb_Start_2_5_*`, la hauteur de la règle), passage par-dessus (`*_Mantle_*`, `*_Vault_*`, `*_Hurdle_*`) ; à recibler une fois vers `SK_Mannequin` dans `/Game/Animations/Reciblees/GameAnimationSample/` (accord avec pnj-civils du 06/11), méthode de reciblage à vérifier dans les en-têtes 5.8 avant. **Ramper n'y est pas** : demandé au créateur (fichier des demandes d'assets, 07/11 : « Free Crawl Animation » gratuit, ou deux packs payants). **08/11** : le pack `Content/IRAP` (squelette UE4, à recibler ; catalogue `Saved/Claude/Ressources/Packs_0811/IRAP.md`) apporte le ramper **blessé** (`Front_Crawl_Forward/Left/Right`), la mise à terre (`*_Knocked`), se relever (`*_Revive`), relever un coéquipier (`Revive_Normal`, `Revive_Injection`) et se soigner (`SelfHeal`, `SelfHeal2`). **Décision** : ces gestes servent à la mise à terre, au relevage et aux soins (TA1, partagés avec arrestation et pnj-civils, versions sans `_RM` puisque le serveur pilote le déplacement) ; le ramper **volontaire** (discrétion, 0,9 m/s) prend le ramper blessé en attendant « Free Crawl Animation » (gratuit), car un bandit qui rampe exprès ne doit pas avoir l'air blessé (comme *PUBG* et *DayZ*, où ramper et ramper blessé sont deux gestes distincts) |
| **Armure : un gilet porté** (police +100 ; bandit +30/+50/+70 ; gilet de police récupéré +50, objet illégal tant qu'il n'est pas repeint ; plaques ; un seul gilet) (l.183-187) | Nouvel **emplacement « Gilet »** par-dessus le haut, visible de tous : un champ de plus dans `FHotPointApparence`, posé par le serveur quand l'armure change (le système d'armure appelle `ServeurDefinir`) ; pièces avec leurs formes de corpulence ; contrôle que les armes au dos restent par-dessus (point `DOS_SUR_GILET` si besoin, comme `DOS_SUR_SAC`) | V1 du système d'armure ; pièces préparées dès qu'il est codé | Déjà dans le projet : `Modular_Police/Mesh/Male/Chest_Modules/Police_Vest/SKM_Police_Vest` (police, et gilet récupéré), `Bulletproof_Vest/SKM_Bulletproof_Vest_Black` et `_Bege` (gilets civils), `Soldier_03/Mesh/Modular_Parts/SK_Armor` (gilet lourd, niveau 3 ?) ; « repeint » = une instance de matière grise à nous, comme pour le drapeau |
| **Récompenses visibles** : tatouages, brassards (et plaques de voiture, hors de ce système), seuils enregistrés dès la V1, objets en **V2**, purement visuels (l.308) | Emplacements « Tatouage » (bras tatoué à la place du bras du corps) et « Brassard », dans le même système de pièces ; jamais liés à une origine (§13) | V2 | Bras tatoués déjà dans le pack police : `Arms_Modules/SKM_Hands_Tatto`, `SKM_Hands_Ornament` (« Hands » = le bras dans ce pack) ; à passer par notre matière de peau. Brassards : aucun dans le projet (demande d'assets) |
| **Boutique** : tenues, masques, accessoires achetés avec l'argent (l.91) ; **changer de tenue** en planque ou en boutique fait baisser la chaleur (+1/3 de barre, l.162) ; la description d'un signalement note la tenue (V1, l.144) | Séparer **la création** (peau, corpulence, cheveux, barbe : une fois) **du changement de tenue** (boutique, planque : autant de fois que permis, validé par le serveur). Aujourd'hui `ServeurChoisir` refuse un second choix : il faudra une demande `ServeurChangerTenue` réservée à la boutique et à la planque. La session piste lit la tenue répliquée (`UHotPointApparenceEtat::GetApparence().Tenue`) pour comparer à la description | V1 | Accessoires déjà dans le pack police : lunettes (`Face_Modules/SKM_Glasses_SunGlass`, `_Aviator`, `_Classic`, `_Combat_*`), cagoules (`SKM_Balaclava_*`), sacs à dos (`Backpacks_Modules/SKM_Backpack_*`), montres (`Arms_Modules/SKM_Watches_*`), casquettes et bérets (`Head_Modules`), ceintures, holsters. Vêtements de rue : demande d'assets (Modular Casual Bundle - Male / Female, 89,05 €, au choix du créateur) |
| **Se cacher** dans un arbre, un buisson, un conteneur, une benne (l.273) | Cacher chez tous les autres les pièces et les armes portées du joueur caché (fonction à ajouter à `HotPointAssemblage`, appelée d'après l'état répliqué que donnera le système des cachettes) | V1 du système des cachettes | — |
| **Aucun drapeau, texte religieux, insigne ou symbole d'un groupe réel** sur les tenues (l.385) | Drapeaux retirés (06/11, `sans_drapeau.py`). **À vérifier** : l'écusson d'épaule de la chemise de police (`CHEMISE_POLICE_BLEUE`), photo de près au prochain tour d'Unreal ; s'il porte un texte ou l'emblème d'une vraie police, on le coupe de la même façon (instance de matière à nous) | prochain tour d'Unreal | — |
| **Jamais d'anti-triche au niveau noyau** (07/11) | Rien à faire : le serveur valide déjà chaque choix | — | — |

Animations déjà dans `Content/` : `Vendors_And_Customers` (environ 300 gestes de caissiers et de clients : mains en l'air, se cacher, manger, boire ; squelette du mannequin UE4), à recibler une fois vers `SK_Mannequin` dans `/Game/Animations/Reciblees/Vendors_And_Customers/`. Les gestes « manger » (commerces) et « mains en l'air » (civils) peuvent en venir.

## Plan (exécution)

**But** : un écran de création qui marche en réseau avec quelques pièces, puis la peau et la corpulence, puis plus de tenues.
**Architecture** : pièces des packs en Leader Pose sur le mannequin du joueur ; un composant à nous posé par le serveur sur l'état du joueur garde le choix (répliqué) ; chaque client construit les pièces, jamais le serveur dédié. Tout le code dans `Source/HotPoint/Personnages`, aucun fichier d'une autre session modifié.
**Outils** : C++ Unreal 5.8 (Slate pour l'écran), CSV de `Data/Personnages` lus par `FHotPointTableCsv`, Python d'Unreal + Geometry Script pour la peau et les morphs.
**Méthode** : `TASKS/TP1-methode-personnalisation.md` (à lire avec ce plan).

### Contraintes pour toutes les tâches

- Le serveur décide. Le client ne fait que demander (`ServeurChoisir`) et dessiner.
- Fichiers : seulement `Tools/personnages/`, `Data/Personnages/`, `Source/HotPoint/Personnages/`, `Content/Personnages/`, `TASKS/TP1-*.md` et une ligne par étape dans `TASKS/_JOURNAL_TM3.md`. Les packs et `SK_Mannequin` ne sont **jamais** modifiés : copies dans `Content/Personnages/`. `.uasset` verrouillés (`git lfs lock`) avant modification.
- Tenues nommées par la tenue ; toute peau va avec toute tenue, dans les deux camps.
- Peau : Custom Primitive Data cases 0-2 = teinte (RGB linéaire), case 3 = mélange clair/foncé (accord avec la session civils).
- Corpulence : octet 0-255 ; curseur = octet / 255 × 2 − 1 ; morph `Corpulence_Mince` = max(0, −curseur), `Corpulence_Fort` = max(0, curseur).
- Un seul Unreal à la fois (`Tools/ville_neuve/lancer_unreal.py`) ; compilation `Build.bat HotPointEditor Win64 Development -Project=... -WaitMutex -NoHotReloadFromIDE` (par PowerShell) seulement quand aucun Unreal ni aucune compilation ne tourne ; tests `Tools/lancer_tests.ps1 -Filtre "HotPoint.TP1" -Dossier "Saved\Claude\TP1"`.
- Toute classe ou fonction Unreal vérifiée dans les en-têtes 5.8 (chemin cité dans le rapport). Noms du code en français, comme le reste du projet.

### Ce qui peut casser sans qu'un essai de tâche le voie (à tester quand même)

1. **Joueur arrivé après les autres** : il doit voir l'apparence déjà choisie des autres (données reçues avant ou après leur pion) → tâche 3, essai « ordre d'arrivée ».
2. **Réapparition ou nouveau pion** : les pièces se reconstruisent sur le nouveau pion → tâche 3, essai « réapparition ».
3. **Profil enregistré abîmé ou tenue retirée du tableau** : le client rouvre l'écran, le serveur refuse l'identifiant inconnu → tâches 2 et 4.
4. **Joueur qui ne confirme jamais** : les autres le voient avec la tenue par défaut de son camp → tâche 3.
5. **Changement de camp** après le choix : tenue interdite au nouveau camp → le serveur met la tenue par défaut du camp, garde peau et corpulence → tâches 2 et 3.

### Tâche 1 — Inventaire des packs et premiers tableaux

**Fichiers** : créer `Tools/personnages/inventaire.py` (Python d'Unreal), `Data/Personnages/Pieces.csv`, `Tenues.csv`, `Peaux.csv`, `PointsArme.csv` ; sorties `Saved/Claude/TP1/`.
**Produit** : les 4 tableaux (colonnes ci-dessous), le verdict de la vérification 1.

- [x] Écrire `inventaire.py` : positions de repos (espace du composant) des os communs à `SK_Mannequin`, `SK_Male_Character_Skeleton`, `SKEL_Soldier_03` → `Saved/Claude/TP1/squelettes.csv` (os, écart en cm) ; nombre de points de `SKM_Head` et `SKM_Head_Afro` (même tête ou pas) ; une image par pièce candidate (`Saved/Claude/TP1/pieces/`).
- [x] Lancer (un seul Unreal) ; lire le verdict : écart ≤ 2 cm sur tronc et membres → Leader Pose direct sur le mannequin ; sinon « Retarget Pose From Mesh » (méthode, étape 2). Noter le verdict ici.
  - **Verdict (06/11, `Saved/Claude/TP1/squelettes.csv`)** : les corps des packs police et soldat ont **exactement** les proportions de Manny (écart 0,0 et 0,01 cm sur les 25 os) ; Quinn, le mannequin du joueur jusqu'ici, s'en écarte jusqu'à 3,05 cm (bras). Donc **Leader Pose direct, corps meneur = Manny** (`HotPointAssemblage::PreparerMeneur`, sur toutes les machines : même zone de tir partout).
  - Têtes « European » et « Afro » : deux maillages différents (49 541 et 49 537 points, même taille) ; on garde la tête « European » pour tous, la peau vient de la matière (tâche 5). Un choix de visage pourra venir plus tard.
  - Matières de peau du pack : 3 emplacements nommés (`M_Quantum_Head`, `M_Quantum_Arms`, `M_Quantum_Body`), textures « European » et « Afro » (`Saved/Claude/TP1/matieres*.csv`) : la peau ne remplace que ces emplacements (`Data/Personnages/MatieresPeau.csv`).
- [ ] Choisir sur les images, sans insigne ni texte « POLICE » sur les tenues de bandits : 1 tenue police (`Uniforme`), 2 tenues bandits faites de pièces existantes (pack soldat recoloré : pull ou veste, pantalon, chaussures ; cagoule pour l'une).
- [x] Écrire les tableaux. `Pieces.csv` : `Name,emplacement,maillage,matiere,peau,cache,zones` (`peau` = 1 pour une pièce de corps qui reçoit la teinte ; `cache` et `zones` = listes séparées par `|`). `Tenues.csv` : `Name,camp,pieces,etiquettes,defaut` (`camp` = Bandit, Police ou Tous ; une tenue `defaut`=1 par camp). `Peaux.csv` : `Name,nom,melange,r,g,b` (8 lignes). `PointsArme.csv` : `Name,os,x,y,z,tangage,lacet,roulis,zone,remplacement,armes` (main droite sur `hand_r` ; étui du pistolet à la hanche droite et étui du couteau à la ceinture à gauche sur `pelvis` ; dos sur `spine_05` pour mitraillette et mitrailleuse ; `armes` = armes de `Data/Armes.csv` rangées là).
- [ ] Enregistrer (`--seulement=Tools/personnages,Data/Personnages,TASKS/TP1-personnages-bandits.md,TASKS/_JOURNAL_TM3.md`).

### Tâche 2 — Les données en C++ et leur contrôle

**Fichiers** : créer `Source/HotPoint/Personnages/HotPointPersonnagesDonnees.h/.cpp`, `Source/HotPoint/Personnages/Tests/HotPointTP1DonneesTest.cpp` ; Data Tables livrées `/Game/Personnages/Donnees/DT_Pieces`, `DT_Tenues`, `DT_Peaux`, `DT_PointsArme`.
**Consomme** : `FHotPointTableCsv` (`Source/HotPoint/Data/HotPointTableCsv.h`), `EHotPointEquipe` (`Core/HotPointTypes.h`).
**Produit** :
- `USTRUCT FHotPointApparence { FName Tenue; uint8 Peau = 0; uint8 Corpulence = 128; }` (`operator==`) ;
- lignes `FHotPointLignePiece`, `FHotPointLigneTenue`, `FHotPointLignePeau`, `FHotPointLignePointArme` (champs = colonnes de la tâche 1) ;
- `namespace HotPointPersonnages` : `bool Valider(const FHotPointApparence&, EHotPointEquipe, FString& Raison)`, `FHotPointApparence ParDefaut(EHotPointEquipe)`, `FHotPointApparence AccorderAuCamp(const FHotPointApparence&, EHotPointEquipe)`, `float Curseur(uint8)`, `uint8 Octet(float Curseur)`, `void PoidsMorphs(uint8 Corpulence, float& Mince, float& Fort)`, `TArray<FHotPointLignePiece> PiecesDe(const FHotPointApparence&)` (pièces de la tenue + pièces de corps non cachées) ; tables par `FHotPointTableCsv`.

- [x] Écrire les essais `HotPoint.TP1.Donnees.*` : chaque tenue ne cite que des pièces connues ; chaque maillage et matière se charge ; 8 peaux ; une tenue par défaut par camp ; `Valider` refuse tenue inconnue, peau 8, uniforme pour un bandit, tenue bandit pour un policier ; `AccorderAuCamp` d'un bandit devenu policier = `Uniforme`, même peau et corpulence ; `Curseur(0)` = −1, `Curseur(255)` = 1, `PoidsMorphs(0)` = (1, 0), `PoidsMorphs(255)` = (0, 1), `Octet(Curseur(n))` = n pour tout n ; aucune tenue n'a une pièce dans la `zone` d'un point d'arme sans `remplacement` ; CSV identique à la table livrée (comme les autres tables du projet).
- [ ] Compiler, lancer : les essais échouent (rien d'écrit).
- [x] Écrire le code, compiler, créer les tables livrées, relancer : tout vert (06/11).
- [ ] Enregistrer (+ `Source/HotPoint/Personnages`, `Content/Personnages` une fois autorisé).

### Tâche 3 — Le choix sur le serveur et l'assemblage chez les clients (premier test réseau)

**Fichiers** : créer `Source/HotPoint/Personnages/HotPointApparenceEtat.h/.cpp` (composant répliqué), `HotPointPersonnagesSousSysteme.h/.cpp` (`UWorldSubsystem`), `HotPointAssemblage.h/.cpp`, `Tests/HotPointTP1ReseauTest.cpp`.
**Consomme** : tâche 2 ; `FGameModeEvents::OnGameModePostLoginEvent()` (`GameModeBase.h:655`) ; `APlayerState::OnPawnSet` (`PlayerState.h:135`) ; `SetLeaderPoseComponent` ; `SetCustomPrimitiveDataVector4` (`PrimitiveComponent.h:1203`) ; `EFirstPersonPrimitiveType` (`PrimitiveComponent.h:153`).
**Produit** :
- `UHotPointApparenceEtat : UActorComponent` sur l'état du joueur : `static UHotPointApparenceEtat* De(const AActor*)` ; `const FHotPointApparence& GetApparence()`, `bool EstChoisie()` ; `UFUNCTION(Server, Reliable) void ServeurChoisir(FHotPointApparence)` ; `bool ServeurAppliquer(const FHotPointApparence&, FString& Raison)` (refuse un 2e choix) ; `UFUNCTION(Client, Reliable) void ClientRefus(const FString&)` ; délégué `OnApparenceChangee` ;
- le sous-système pose le composant (répliqué) sur l'état de chaque joueur qui arrive (serveur) ;
- `HotPointAssemblage::Construire(ACharacter*, const FHotPointApparence&)` : pièces `USkeletalMeshComponent` nommées `Piece_<emplacement>`, attachées au mannequin, `SetLeaderPoseComponent(GetMesh())`, mode `WorldSpaceRepresentation`, teinte sur les pièces `peau`, morphs posés sur le mannequin (recopiés par le moteur) ; le mannequin cesse d'être dessiné mais s'anime toujours (`AlwaysTickPoseAndRefreshBones`) ; rien en `NM_DedicatedServer` ; `Retirer(ACharacter*)`.

- [x] Écrire `HotPoint.TP1.Reseau` (écoute + 2 clients, retard réseau, comme `HotPoint.T05a.Reseau`) : le client 1 choisit (tenue bandit 2, peau 5, corpulence 230) → sur le client 2 et l'hôte, le pion du client 1 a les pièces de la tenue, la teinte de `Peaux.csv` ligne 5 sur chaque pièce de peau, les poids `PoidsMorphs(230)` ; un 2e choix est refusé (`ClientRefus` reçu) ; une tenue inconnue et l'uniforme sont refusés ; le client 2 qui ne choisit rien est vu avec la tenue par défaut ; après réapparition (nouveau pion), les pièces sont reconstruites ; après un passage en voiture, l'apparence reste ; ordre d'arrivée : apparence reçue avant puis après le pion → mêmes pièces.
- [x] Écrire `HotPoint.TP1.ServeurDedie` (serveur dédié simulé, `PIE_Client`) : le monde du serveur n'a aucune `Piece_*` ; le client en a.
- [x] Compiler, lancer : vert (06/11, au premier lancement ; le code avait été écrit avant, Unreal étant occupé).
- [x] Vérification 2 (photos repos, marche, course, saut, de face et de profil) : aucune pièce décalée (`Saved/Claude/TP1/photos/tenues/`, 06/11). Enregistrer.

### Tâche 4 — L'écran de création et le profil du joueur

**Fichiers** : créer `Source/HotPoint/Personnages/HotPointEcranCreation.h/.cpp` (Slate), `HotPointVitrine.h/.cpp` (acteur local : mannequin + pièces + caméra), `HotPointProfilPersonnage.h/.cpp` (`USaveGame`, emplacement `ProfilPersonnage`), `Tests/HotPointTP1EcranTest.cpp`.
**Consomme** : tâches 2 et 3.
**Produit** : à l'arrivée du composant chez le joueur local : profil valide → `ServeurChoisir(profil)` ; sinon l'écran. Tenue (flèches, tenues de son camp), Peau (8 pastilles), Corpulence (curseur), rotation à la souris, « Confirmer » → `ServeurChoisir`, profil enregistré, écran fermé ; `ClientRefus` → l'écran se rouvre avec le message. Commande `HotPoint.Personnage.Recreer` (efface le profil). Mise en page d'après `vision_jeu_3_menu.webp`.

- [x] Écrire `HotPoint.TP1.Ecran` (3 essais : `.Neuf`, `.Profil`, `.Abime` ; une seule partie par essai en 5.8) : sans profil, l'écran s'ouvre ; changer de tenue change les pièces de la vitrine ; « Confirmer » envoie, enregistre, ferme ; avec un profil valide, pas d'écran et l'apparence est appliquée ; profil abîmé ou tenue retirée → écran.
- [x] Vert (06/11). Capture de l'écran → `Saved/Claude/TP1/ecran.png` : à prendre pendant l'essai du créateur.
- [ ] Enregistrer.

### Tâche 5 — La peau (arrêt : jugement du créateur)

**Fichiers** : créer `Tools/personnages/peau.py` (Python d'Unreal), `/Game/Personnages/Materiaux/M_Personnage_Peau` et une instance par pièce de corps (textures « European » et « Afro » du pack) ; mettre `matiere` à jour dans `Pieces.csv` ; `Tools/personnages/photos.py`.
- [x] Essai (dans `HotPoint.TP1.Donnees.Tables`) : les 3 matières de peau (`Data/Personnages/MatieresPeau.csv`) viennent de `M_Personnage_Peau` ; la peau ne remplace que les emplacements `M_Quantum_Head/Arms/Body` (yeux, dents gardés).
- [x] Matière (`Tools/personnages/peau.py`) : couleur = mélange (case 3) des deux textures × teinte (cases 0-2) / moyenne de la texture (lue par la carte graphique au plus petit niveau) ; relief et rugosité du pack.
- [ ] Vérification 3 : planche des 8 teintes, lumière de fin de journée → `Saved/Claude/TP1/peaux.png` ; **montrer au créateur** ; régler `Peaux.csv` d'après son avis. Enregistrer.

### Tâche 6 — La corpulence (arrêt : jugement du créateur)

**Fichiers** : créer `Tools/personnages/corpulence.py` (Python d'Unreal, Geometry Script), `Data/Personnages/Corpulence.csv` (gonflement par zone en cm), `Tools/personnages/traversee.py` ; copies des pièces dans `/Game/Personnages/Pieces/` ; `maillage` de `Pieces.csv` pointé vers les copies.
- [x] Essai (dans `HotPoint.TP1.Donnees.Tables`) : chaque pièce du corps a `Corpulence_Mince` et `Corpulence_Fort` ; une pièce sans forme (casquette) garde le maillage du pack.
- [x] Outil (06/11 : `sortir_maillages.py` → `corpulence.py` dans Blender 5.2 → `morphs.py` ; réglages `Data/Personnages/Corpulence.csv`) : forme forte et mince de `SKM_Body_Full` (déplacement le long de la surface, zones par les poids de peau, mains, pieds et visage à zéro) ; chaque pièce reçoit le déplacement du point le plus proche (interpolé dans le triangle) ; vêtements +0,3 cm en « fort » ; écriture par `CopyMorphTargetToSkeletalMesh` (`MeshAssetFunctions.h:433-445`).
- [ ] Vérification 4 : `traversee.py` (rayons, 5 positions du curseur × chaque tenue, repos et poses extrêmes) → 0 point de peau visible ; planche → `Saved/Claude/TP1/corpulence.png` ; **montrer au créateur**. Enregistrer.

### Tâche 7 — Les points d'arme

**Fichiers** : `HotPointAssemblage` (ajout), `Tools/personnages/photos.py` (ajout).
**Règle du créateur (06/11)** : 2 armes au plus sur le corps, couteau compris (une en main et une rangée, ou les deux rangées) ; au départ et à chaque réapparition, couteau et pistolet. La règle est écrite dans `GAME_DESIGN.md` §6 par la session documents ; le serveur décide de ce que porte chacun (T05b).
**Produit** : `HotPointPersonnages::PlacerArmes(Tenue, ArmeEnMain, ArmesRangees, Places, Raison)` (fait à la tâche 2 : refuse une 3e arme, une arme sans place, deux armes dans la même zone ; prend le point de remplacement si la tenue occupe la zone) ; `bool HotPointAssemblage::AccrocherArme(ACharacter*, USceneComponent* Arme, FName Point)` (os + décalage de `PointsArme.csv`) ; pour la fiche T05b.
- [x] Essais `HotPoint.TP1.Donnees.Armes` (tâche 2) : chaque arme du jeu a une place ; pour chaque tenue, chaque paire tient (rangées, ou l'une en main), jamais plus de 2 armes affichées. `HotPoint.TP1.Armes` : `AccrocherArme` met l'arme à l'os et au décalage du tableau ; point inconnu refusé.
- [ ] Régler les décalages de `PointsArme.csv` sur photos, puis vérification 4 bis : chaque tenue avec couteau et pistolet rangés, puis chaque paire, à mince et à fort (armes de `ModernGunsBundle`). Enregistrer.

### Tâche 7 bis — Cheveux et barbe (demande du créateur, 06/11)

**Fichiers** : `Data/Personnages/Pieces.csv` (5 coupes, 5 barbes ; casquette et cagoule qui les cachent), `Data/Personnages/CouleursCheveux.csv` (8 couleurs) ; `FHotPointApparence` (coupe, barbe, couleur), `Valider`, `AccorderAuCamp`, `PiecesDe` ; `HotPointAssemblage` (couleur par matière dynamique : `RootColor`, `TipColor`) ; écran (Cheveux et Barbe à flèches, « rasé » compris ; Couleur en pastilles).
- [x] Code et essais écrits (`HotPoint.TP1.Donnees.Regles` : coupe ou barbe inconnue refusée, barbe à la place des cheveux refusée, couleur hors liste refusée, ce qui les cache ; `HotPoint.TP1.Reseau` : couleur vue par l'autre joueur ; `HotPoint.TP1.Ecran.Neuf` : coupe, barbe et couleur dans la vitrine).
- [x] Compiler, morphs de corpulence des barbes (et des cheveux qui touchent la nuque ; moustache sans forme), essais verts (06/11 : 12 essais TP1).
- [x] Photos de chaque coupe et de chaque barbe (`TP1_SCENE=cheveux`, `Saved/Claude/TP1/photos/cheveux/`, gros plan `tetes_zoom.png`) ; à montrer au créateur.

### Tâche 8 — Coût, essai du créateur, relecture

- [~] Vérification 6 (06/11, `TP1_SCENE=cout`, `Saved/Claude/TP1/photos/cout/cout.txt`) : 15 personnages qui courent, 119,7 images/s en mannequins simples contre 119,1 habillés (115 pièces), perte 0,5 %. Mais l'éditeur plafonne à 120 images/s (`Engine/Config/BaseEngine.ini:2060`, `SmoothedFrameRateRange` de l'éditeur ; `EditorEngine.cpp:2540-2550`) : la mesure dit seulement « aucune perte jusqu'au plafond ». Mesure sans plafond à faire en jeu (`-game`, CsvProfile, comme `Tools/ville_neuve/mesurer_fps.py`).
- [x] Relecture par un agent neuf (`AGENTS.md`) ; corrections (ci-dessus, « Relecture indépendante »).
- [ ] Vérification 7 : le créateur crée son personnage et joue à 2 (`Tools/personnages/Essayer_personnages.bat`, un profil par fenêtre) : note sur 20 et une phrase.
- [ ] Rapport ci-dessous, journal, enregistrement.

### Relecture indépendante (06/11, agent neuf) et suites données

1. **Critique — version livrée** : tables, pièces, matières et Manny ne sont cités que par leur chemin : pas emballés dans une version préparée. → toutes les pièces recopiées dans `/Game/Personnages` (casquette et moustache comprises) ; ajout de `/Game/Personnages` et des maillages du mannequin à `DirectoriesToAlwaysCook` (`Config/DefaultGame.ini`, fichier d'une autre session) **demandé à la session d'origine**.
2. « Une seule fois » contournable en se reconnectant → le serveur retient le choix accepté par joueur pour la partie (`UHotPointPersonnagesSousSysteme::Retenir`), rendu à la reconnexion.
3. Vitrine : caméra dans le corps du joueur, ou derrière lui contre un mur → direction choisie parmi 4 avec 3 m libres (poitrine et genou), personnage du joueur caché chez lui seul pendant l'écran.
4. Vêtements qui rentraient plus que la peau en « mince » (× 1,08) → × 0,92 en mince (× 1,08 en fort).
5. Essai réseau : seul l'hôte contrôlé → **3 joueurs** : l'invité 1 choisit, l'hôte et l'invité 2 doivent le voir (chemin du réseau). La réouverture de l'écran après un refus reste non essayée (écran coupé pendant l'essai réseau).
6. Faux positifs possibles (paramètre de couleur, morphs lus sur le meneur) → `RootColor` / `TipColor` existent bien dans la matière du pack (lu dans `MI_Hair_Short`, `MI_Beard`) ; morphs vérifiés sur chaque pièce du corps par `HotPoint.TP1.Donnees.Tables`.
7. Armes : sacoche et étui du couteau sur la même hanche sous deux noms ; la même arme acceptée en main et rangée → étui du couteau en `hanche_gauche` avec remplacement au dos de la ceinture ; essai : chaque zone d'une pièce est une zone d'arme ; doublon refusé. Décalages encore à 0 (réglés sur photos, tâche 7).
8. Milieu du curseur pas neutre (morph à 0,004) → zone morte au milieu ; essai.
9. Choix vu jusqu'à 1 s plus tard (état du joueur envoyé 1 fois/s) → `ForceNetUpdate` ; reconstruction inutile à chaque sortie de voiture → rien n'est refait si le personnage porte déjà cette apparence.
10. Profil enregistré avant l'accord du serveur → enregistré seulement quand le serveur a accepté (`OnRep_Choisie`). Essai à 2 : `Tools/personnages/Essayer_personnages.bat` (un profil par fenêtre), pas `Tools/Jouer_a_2_simule.bat`.
11. Outils : Blender lancé avec `--python-exit-code 1`, dossier des déplacements vidé à chaque calcul, `morphs.py` compare les points à ceux de la sortie (ordre compris).

### Ensuite (après cette fiche)

Plus de tenues de bandits (packs proposés par la session ressources, achat sur oui du créateur ; ou vêtements générés par TRELLIS.2 avec les poids du mannequin) ; corps de femme ; bras vus à la première personne (avec les armes) ; changer de tenue en boutique et en planque (version 1) ; apparence des policiers IA.

Gestes vus par les autres, pour **TA1** (`TASKS/JEU-COMPLET.md`, J3 ; pas avant J2/J3) : demande de la session distributeurs du 06/11 (`TASKS/T06d-distributeurs.md`, D15) : **forcer un distributeur** (Maj + E, 5 s) et **retirer au distributeur** (E, 10 s ; le même geste que les civils si possible : gestes `am_Vend_*` du MC Sample, pris par pnj-civils). S'ajoutent à la liste de TA1 (porter à deux mains, menotté, plaqué, à terre, relever, crocheter, forcer, sauter d'une voiture), avec, depuis le 07/11, **s'accroupir, ramper, grimper** et se cacher (section « Règles du 07/11 »).

Geste de fouille pour **TA1** : demande de la session fouille du 06/11 (`TASKS/T06a-lieux-fouille-butin.md`, E17). Chaque objectif (caisse, coffre, réserve…) réplique `Occupant` (le personnage qui fouille), `bForce` (vrai = forcer, faux = crocheter) et `DebutServeurS` (début, en temps du serveur). Pendant qu'un personnage est `Occupant`, tous les joueurs voient le geste : **crocheter** (penché, lent, 6 à 8 s) ou **forcer** (brusque, 2 s). Un joueur qui arrive en cours de fouille reprend le geste au bon moment grâce à `DebutServeurS`. En J1, la barre au-dessus du point le remplace.

Geste « manger » pour **TA1** : demande de la session commerces du 06/11 (T06c ; décision du créateur : manger soigne, dès J2). Le geste dure **1,6 s** et s'arrête si le joueur court ou reçoit un coup. Deux variantes : aliment en main (petit en-cas ou sandwich) ou repas debout au comptoir. Tous les joueurs le voient, à partir d'un état répliqué fourni par commerces (« en train de manger », début en temps du serveur). Gestes gratuits repérés par la session ressources : Motifect `eat_with_fork`, `drink_from_cup`. Le payant conseillé (Eat Animation Pack, 2,66 € HT) ne s'achète que sur le « oui » écrit du créateur. En J2 (gris), la barre seule suffit.

Gestes « comme un vrai criminel » pour **TA1** (décision du créateur du 06/11, 21 h 40, transmise par la session d'origine ; `GAME_DESIGN.md` §5, §6, §13). Côté joueur : **viser quelqu'un pour le braquer**, **frapper**, **fouiller un corps** (E 4 s, `TASKS/TM2-circulation-pietons.md`). Les gestes des PNJ (mains en l'air, remplir le sac, sortir une arme, tomber) sont faits par pnj-civils. **Un seul jeu d'animations** pour les deux :
- les civils et les joueurs sont sur le même squelette (`SK_Mannequin`), donc aucun reciblage entre eux ;
- les animations extérieures (Game Animation Sample, Motifect) sont reciblées **une seule fois** vers `SK_Mannequin`, par la première session qui en a besoin ;
- les gestes vont par paires, réglées ensemble (braqueur qui vise ↔ civil mains en l'air ; coup ↔ civil touché ; fouille ↔ corps à terre) ;
- chaque geste est joué chez tous d'après un état répliqué (le serveur décide), comme la fouille et le repas.

Accord de pnj-civils le 06/11 sur ces quatre points. Rangement convenu :
- animations reciblées partagées (Game Animation Sample, Motifect, Run Like Hell) : `/Game/Animations/Reciblees/<Source>/` ; la première session qui recible ajoute ce dossier aux chemins d'`enregistrer.py` et prévient l'autre ;
- gestes des civils : `/Game/PNJ/Animations/` ;
- gestes des joueurs : `/Game/Personnages/Animations/`.

Rien n'est encore reciblé ni créé (06/11).

Commande « **À terre !** » pour **TA1** : demande de la session banque du 06/11 (`TASKS/TB1-banque.md`, B24, choix du créateur QB7 = B, « tenir la foule »). Le bandit, arme sortie, crie et pointe son arme ; les PNJ proches se couchent et n'appellent pas tant qu'un bandit armé reste là ; 10 s après son départ, ils fuient et appellent.
- **Touche : F** (décidée le 07/11, voir « Décisions prises »), libre dans le jeu à pied et en voiture. Les autres touches du joueur à pied : ZQSD/WA et flèches, Espace, Maj, E et Maj + E, clic gauche, 1, 2, R, F2 ; F8, F10 et V servent seulement aux essais. C'est aussi l'usage des jeux du genre : F pour crier sur les civils dans PAYDAY 2 et pour « Yell for compliance » dans Ready or Not.
- **Le serveur valide** : le bandit a une arme en main, **couteau compris** (accord de la banque : `GAME_DESIGN.md` l.332, « arme à feu ou couteau sorti » ; même règle que pour braquer un PNJ) ; un nouveau cri n'est pas accepté tant que le geste du précédent n'est pas fini (décision du 07/11). L'animation (cri, arme pointée) est jouée chez tous et rangée dans `/Game/Personnages/Animations/`.
- **L'événement** : `OnOrdreATerre(Bandit, Position)` dans **Core** (nom changé le 07/11 pour ne pas le confondre avec `OnMisATerre`, qui existe déjà dans Core, `HotPointEvenements.h` l.61 ; demande dans la liste unique pour Ibrahim, T08a) (`Core/HotPointEvenements.h`), car les modules ne se parlent que par Core (`ARCHITECTURE.md` §1 point 4, l.27 et l.70). Core est à Ibrahim : la banque a mis la demande dans sa liste pour lui, que le créateur transmet (note `banque-demandes.md` du dossier partagé). Mon sous-système le diffuse sur le serveur ; en attendant qu'il existe, un délégué interne `UHotPointPersonnagesSousSysteme::OnOrdreATerre`, relayé vers Core ensuite.
- **Qui obéit** (accord de pnj-civils et de la banque, 06/11) : pnj-civils écoute pour tous les civils, clients de la banque compris. Obéissent ceux qui sont à moins de 15 m et voient ou entendent le bandit, ou qui sont dans la même zone d'intérieur (`ZONE_HALL` de `Data/Interieurs/Volumes_Interieurs.csv` pour la banque). Commerces écoute pour les gérants et les guichetiers.
- **Viser un seul civil** (braquage à 15 m) : pas d'événement « vise quelqu'un » chez moi. pnj-civils le calcule sur le serveur d'après l'arme en main et `APawn::GetBaseAimRotation()`, qui rend la vue du contrôleur du joueur sur le serveur (`Engine/Source/Runtime/Engine/Private/Pawn.cpp` l.1005-1015, 5.8).

**Policier prêté** (06/11, demande du commissariat T08c, accord de pnj-civils) : l'agent d'accueil du commissariat, un PNJ de la classe du civil, porte la tenue `UNIFORME`.
- pnj-civils l'habille avec `HotPointAssemblage::PreparerMeneur` puis `Construire`, sur chaque machine qui dessine (rien sur le serveur dédié), d'après une apparence répliquée.
- Peau, corpulence, cheveux et barbe sont tirés au hasard (`GAME_DESIGN.md` §13).
- Hommes seulement pour l'instant. Premier pas vers « apparence des policiers IA ».

**Packs du créateur** (`D:\Hot Point\Assette`, 06/11 au soir). Sa règle : on utilise, on sépare et on déforme le contenu comme on veut dans le projet ; on ne cherche pas d'où il vient, et on n'ouvre pas les `.rar`. Inventaire : `Saved/Claude/Ressources/ASSETTE-inventaire.md`.
- **Corps de femme** : le pack police déjà dans le projet (5.8, à ne pas recopier) a des maillages de femmes (`SKM_Modular_Police_Preset_Female_01` à `08`). C'est la base des joueuses et des policières, après les hommes.
- **Gestes à la première personne (TA1)** : les sources du pack d'armes (animations `A_FPP_*`, squelettes `RIG_*`, en `.blend` et FBX) sont à importer à la demande. C'est la base de « tenir, viser, recharger ». Le contenu Unreal du pack est déjà dans `Content/InfimaGames`.
- **Drapeaux** (consigne du 06/11) : les matières noires du pack Soldier_03 que portent nos bandits (`MI_Jacket_Black` pour `VESTE_SOLDAT`, `MI_Pulover_Black` pour `PULL_SOLDAT`) contiennent une texture de drapeau (`Flag_Texture` : `T_Jacket_Flag1`, `T_Pullover_Flag`). Outil `Tools/personnages/sans_drapeau.py` : il crée deux instances enfants sans drapeau dans `/Game/Personnages/Materiaux`. Pour cela, il suit le graphe de la matière mère depuis `Flag_Texture` jusqu'à l'interrupteur ou au mélange qui la coupe, sans rien deviner. La colonne `matiere` de `Pieces.csv` les donnera aux deux pièces. **Fait le 06/11 au soir** :
  - chemin trouvé dans `MM_Jacket` et `MM_Pulover` : `Flag_Texture` → … → mélange (entrée B) → interrupteur statique « Emblem » (entrée True). « Emblem » valait True dans les matières du pack ; il est mis à False dans `MI_Veste_Soldat_SansDrapeau` et `MI_Pull_Soldat_SansDrapeau` ;
  - défaut du moteur : `SetMaterialInstanceStaticSwitchParameterValue` renvoie toujours faux, même quand il a réussi (`MaterialEditingLibrary.cpp` l.1596-1614). L'outil relit donc la valeur ;
  - `Pieces.csv` et `DT_Pieces` mis à jour ; les 11 essais TP1 passent ;
  - photos de près `Saved/Claude/TP1/photos/drapeau/` (avant : matière du pack ; après : la nôtre). Le drapeau américain de la manche gauche (vue de face) et de la manche droite (profil droit) a disparu, la poche de manche reste unie ;
  - pour que les photos se fassent même quand quelqu'un utilise l'ordinateur, `lancer.py` coupe « Use Less CPU when in Background » pendant ce lancement (`EditorEngine.cpp` l.1803-1815).
- **Défaut vu sur ces photos, qui existait déjà** (photos `tenues/repos_dos.png` du 06/11 après-midi) : le pull sombre (`PULL_SOLDAT`, tenue par défaut des bandits) montre des **taches orangées au dos des coudes et des avant-bras**, avec la matière du pack comme avec la nôtre ; la veste n'en a pas. Hypothèse à vérifier : le pull du pack a des trous ou une « usure » (`Imperfection_Intensity`, `T_Pullover_Imperfection`, matière avec masque d'opacité) qui laissent voir ce qui est dessous, alors que nous cachons le corps sous le pull (`cache` = `Corps_Torse|Corps_Bras`). **Corrigé le 06/11 au soir** :
  - lecture du graphe (`Tools/personnages/analyser_matiere.py`) : la matière du pull est opaque, double face, sans masque, donc ce n'était pas un trou. Une première hypothèse (zone de couleur F laissée brute) a été essayée puis écartée : la photo ne changeait pas ;
  - vraie cause, mesurée sur les points des maillages (`Saved/Claude/TP1/corpulence/maillages/`) : dans le pack police, `SKM_Hands` (notre `CORPS_MAINS`, emplacement `Corps_Mains`) est **le bras**, de l'épaule au poignet (hauteur 102 à 138 cm), et `SKM_Wrist` (`CORPS_POIGNETS`) est **la main** (89 à 106 cm). Nos hauts ne cachaient que `Corps_Torse|Corps_Bras` : le bras du corps restait dessous et dépassait au dos des coudes du pull, qui est plus près du corps. La veste ne le montrait pas parce que la tenue cagoule a des gants, et nos gants cachaient `Corps_Mains`, c'est-à-dire le bras ;
  - `Pieces.csv` : chemise, pull et veste cachent `Corps_Torse|Corps_Bras|Corps_Mains` ; les gants cachent `Corps_Poignets` (la main ; gants de 89 à 109 cm, manches jusqu'à environ 100 cm, donc ni trou ni dépassement) ;
  - nouvel essai dans `HotPoint.TP1.Donnees.Tables` (`HotPointTP1DonneesTest.cpp`) : sous un haut, ni torse ni bras du corps ; sous des gants, pas de main ;
  - photos `drapeau/` et `tenues/` refaites : plus aucune tache, mains et poignets intacts, à l'arrêt comme en course. Tables refaites, 12 essais TP1 verts (binaires d'avant) ;
  - **reste** : le nouvel essai est compilé seul (`-SingleFile`, réussi) mais pas encore dans l'éditeur. La compilation complète du projet est bloquée par une collision qui n'est pas à moi (`VilleNeuve/CasseMonde.cpp` l.554 et 557 : `EnVecteur` ambigu avec celui de `Vehicles/Voiture/HotPointVoiture.cpp` l.130, quand les deux tombent dans le même fichier groupé) ; signalée à la session d'origine. Ma propre collision (`LignesDe`, aussi dans `Data/HotPointTablesJeu.cpp`) est corrigée : ma fonction s'appelle maintenant `LignesPersonnages`. Une fois la compilation réparée, relancer les essais TP1.
- **Logos** : jamais de mannequin de démonstration qui porte un logo (nos pièces sont des pièces séparées, pas ces mannequins).

## Les tenues de l'image du créateur (20/10, à faire quand les vêtements existeront)

Noms par tenue ; n'importe quelle peau. Logos réels ou fictifs autorisés sur les vêtements et accessoires.

| N° | Tenue | Ce qu'il porte | Objets rigides déjà faits (étape 1 du 20/10) |
| --- | --- | --- | --- |
| 1 | **Survêt noir** | casquette noire, sweat à capuche noir, sacoche en bandoulière, pantalon de survêtement noir à bande, baskets blanches | casquette, sacoche |
| 2 | **Tee-shirt et chaîne** | tee-shirt blanc, chaîne en or, petite sacoche à la hanche, jean bleu clair, baskets blanches | chaîne, sacoche |
| 3 | **Pull gris** | pull gris clair, pantalon cargo gris foncé, baskets blanches et noires | — |
| 4 | **Thobe blanc** | thobe blanc, keffieh blanc et agal noir, lunettes de soleil, chaîne en or, chaussures marron | agal, lunettes, chaîne |
| 5 | **Thobe noir** | thobe noir, keffieh rouge et blanc et agal noir, lunettes de soleil, chaussures marron | agal, lunettes |
| 6 | **Cagoulé** | sweat à capuche noir, capuche relevée sur une casquette noire, cagoule noire sur le bas du visage, pantalon noir, baskets blanches | casquette |

Les thobes existent aussi chez les civils (TM2) : aucune tenue n'est liée à un camp par une origine.

## Objets rigides faits le 20/10 (session web)

Script `Tools/blender/accessoires_bandits.py` (lanceur `Tools\Fabriquer_accessoires_bandits.bat`), sortie `Saved/Blender/TP1/` (un `.fbx` par objet, en mètres, pivot au point d'accroche). Ils deviendront des pièces rigides accrochées à un os de la tête ou du cou.

| Objet | Largeur × profondeur × hauteur (cm) | Triangles | Point d'accroche |
| --- | --- | --- | --- |
| `SM_Lunettes_Soleil` | 16,2 × 14,8 × 5,2 | 4 472 | haut du nez |
| `SM_Chaine_Or` | 17,1 × 16,9 × 16,8 | 11 232 | base du cou, derrière |
| `SM_Agal` | 19,2 × 23,2 × 5,4 | 14 080 | centre du cordon du bas |
| `SM_Casquette` | 18,3 × 27,6 × 13,8 | 6 764 | centre de l'ouverture |
| `SM_Sacoche` | 22,0 × 7,8 × 22,0 | 2 624 | milieu de la face contre le corps |

## Fichiers autorisés

- `Tools/personnages/`, `Data/Personnages/`, `Source/HotPoint/Personnages/`, `Content/Personnages/` (nouveau ; enregistrement demandé), `TASKS/TP1-personnages-bandits.md`, `TASKS/TP1-methode-personnalisation.md`, une ligne par étape dans `TASKS/_JOURNAL_TM3.md`
- Sorties : `Saved/Claude/TP1/` (jamais dans Git)

## Fichiers interdits

- Tout fichier d'une autre session (`Source/HotPoint/Core`, `Player`, `Weapons`…, cartes, `Tools/ville_neuve`), les packs hors Git (`Content/Modular_Police`, `Content/Soldier_03`, `Content/InfimaGames`) et `Content/Characters/Mannequins` (lus, jamais modifiés)
- Tout `.fbx` dans `Content/`

## Critères de fin (tous obligatoires)

- [x] Méthode recherchée, écrite et validée par le créateur (06/11)
- [x] Vérification 1 notée (squelettes) ; tableaux de la tâche 1
- [ ] `HotPoint.TP1.Donnees`, `HotPoint.TP1.Reseau`, `HotPoint.TP1.ServeurDedie`, `HotPoint.TP1.Ecran`, `HotPoint.TP1.Armes` verts
- [x] Peau et corpulence jugées par le créateur (vérifications 3 et 4) : « Oui ça me convient » (06/11)
- [ ] Cheveux et barbe (tâche 7 bis) : essais verts, photos jugées par le créateur
- [ ] 0 point de peau visible à travers les vêtements (contrôle chiffré)
- [ ] Coût mesuré (vérification 6)
- [ ] Essai du créateur à 2 joueurs : note sur 20
- [ ] `Build.bat` code 0

## Rapport de l'agent (10 lignes maximum)

- 06/11 : recherche (Mutable, MetaHuman, système à pièces, studios), méthode écrite et validée (`TASKS/TP1-methode-personnalisation.md`) ; plan ci-dessus.
