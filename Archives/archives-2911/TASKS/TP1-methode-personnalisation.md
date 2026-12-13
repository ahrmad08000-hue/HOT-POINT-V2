# Personnalisation des personnages joueurs : la méthode retenue (06/11/2026)

> Écrite par la session « personnages joueurs » après recherche (3 recherches en parallèle : Mutable, MetaHuman, système à pièces et façon des studios ; lecture du moteur 5.8.3 du PC et des deux packs). Rien n'a encore été installé, lancé ni modifié dans le projet.
> **Décisions du créateur (06/11, après lecture)** : méthode « à pièces », Mutable en réserve ; corpulence au **curseur libre** (de mince à fort) ; **hommes d'abord**, femmes ensuite ; corpulence **seulement visuelle** (même zone de tir pour tous). Sans réponse contraire : choix gardé sur le PC du joueur pour le prototype, sur Nakama en version 1. Ajout de la session d'origine (06/11) : **points d'accroche d'arme** prévus dès maintenant (étape 7). Après les photos (06/11), le créateur valide la peau et la corpulence et demande **les cheveux et la barbe** (« il faut pas oublier dans tout ça, il y a la barbe aussi et les cheveux ») : étape 8.
> Demande du créateur (06/11, mot pour mot) : « pour les joueurs qui vont venir, j'aimerais qu'ils choisissent eux-mêmes leurs tenues, leurs couleurs de peau, leur corpulence une fois lorsqu'ils vont incarner leur propre joueur ». Style : semi-réaliste stylisé, celui des packs police et militaire (`STYLE.md` §1 à §3) ; pas de MetaHuman réaliste.
> Certitude d'ensemble : **élevée** pour l'assemblage et le réseau (méthode d'Epic, de Lyra et du vendeur du pack police, vérifiée dans le code 5.8) ; **moyenne** pour la beauté de la corpulence « forte » (forme fabriquée par programme, sans artiste : jugée sur images avant toute série).

## En bref

- **Un système « à pièces »**, comme Lyra (le jeu d'exemple d'Epic) et comme le constructeur fourni avec le pack police : un corps invisible porte l'animation ; les pièces visibles (tête, mains, haut, bas, chaussures, accessoires) le suivent.
- **Peau** : une matière à nous qui mélange les deux peaux du pack (claire et foncée) et ajoute une teinte : 8 teintes au choix, **palette commune avec les civils** (`Data/Personnages/Peaux.csv`).
- **Corpulence** : un curseur de mince à fort, par 2 « morphs » (formes enregistrées dans le modèle) fabriqués par programme dans Unreal sur chaque pièce, corps **et** vêtements, à partir d'une seule forme du corps entier.
- **Réseau** : le joueur envoie son choix (quelques nombres) ; le serveur vérifie et le range dans l'état du joueur, envoyé à tous ; chaque PC construit le personnage ; le serveur ne construit rien de visible.
- **Écran de création** à la première arrivée : le personnage en vitrine ; Tenue (flèches), Peau (8 pastilles), Corpulence (curseur) ; « Confirmer ». Tenues nommées **par la tenue**, jamais par une origine (`GAME_DESIGN.md` §13) : toute peau va avec toute tenue, dans les deux camps.

## 1. La méthode, étape par étape

**Étape 1 — La bibliothèque de pièces, en tableaux** (certitude : élevée)
- Fichiers (lisibles, règle du projet) :
  - `Data/Personnages/Pieces.csv` : identifiant, emplacement (tête, mains, haut, bas, pieds, visage, couvre-chef, sac…), maillage, matière, couleurs permises, **les pièces du corps qu'elle cache** (un haut à manches longues cache les bras nus) et **les zones qu'elle occupe** (dos, hanche…, pour les armes : étape 7) ;
  - `Data/Personnages/Tenues.csv` : identifiant, camp (bandit, police, les deux), liste de pièces et couleurs, **étiquettes** pour la description de la police (couleur dominante, cagoule, capuche…) ;
  - `Data/Personnages/Peaux.csv` : 8 teintes (mélange clair/foncé, teinte), lue aussi par la session civils ;
  - `Data/Personnages/Corpulence.csv` : les réglages de la forme du corps (gonflement par zone, en cm), lus par l'outil qui fabrique les morphs ;
  - `Data/Personnages/PointsArme.csv` : les points d'accroche d'arme (étape 7).
- Pourquoi : le serveur ne vérifie que des identifiants ; plus tard, la police comparera la tenue signalée par identifiant et étiquettes (`GAME_DESIGN.md` §5, « La description »), jamais par l'image.
- Pièces du premier écran, **déjà dans le projet** : pack police (corps découpé en tête, torse, bras, mains, jambes, pieds ; chemises, pantalons, casquettes, cagoule, lunettes, sacoche de hanche, sac à dos, barbes, coupes) et pack soldat (pull, veste, pantalon, chaussures, cagoule), recolorés ; les 5 accessoires rigides de TP1 étape 1 (casquette, sacoche, chaîne, lunettes, agal) accrochés à des points d'accroche de la tête et du cou.
- Les 6 bandits de l'image du créateur deviennent des **tenues** (Survêt noir, Tee-shirt et chaîne, Pull gris, Thobe blanc, Thobe noir, Cagoulé), portables avec n'importe quelle peau ; il leur manque des vêtements (§3).

**Étape 2 — Assembler les pièces : le « Leader Pose »** (certitude : élevée)
- Outil : `SetLeaderPoseComponent` (pièces qui recopient la pose d'un corps meneur). Doc Epic « Working with Modular Characters » : la méthode conseillée pour commencer, peu coûteuse pour le processeur, morphs gardés. Le constructeur de personnage livré avec le pack police fait pareil (`Content/Modular_Police/Demo/Blueprint/CBP_Male_Character` appelle `SetLeaderPoseComponent`).
- Corps meneur : le mannequin déjà utilisé par le joueur (invisible, `ABP_Unarmed`) ; ce sont aussi les animations des civils (`SK_Mannequin`) : un seul jeu d'animations pour tout le monde. **Vérification 1 faite (06/11)** : les corps des deux packs ont exactement les proportions de Manny (0,0 cm) ; le joueur était sur Quinn (jusqu'à 3 cm d'écart) : le corps meneur devient Manny, sur toutes les machines (même zone de tir partout).
- Les packs ont leurs propres squelettes (`SK_Male_Character_Skeleton`, `SKEL_Soldier_03`) mais les **noms d'os du mannequin** (lu dans les fichiers) ; le Leader Pose apparie les os **par leur nom** (`SkinnedMeshComponent.cpp:3493-3498`) : les pièces des deux packs suivent le mannequin.
- Risque : si les os du pack n'ont pas la même longueur que ceux du mannequin, les pièces se décalent (la pièce combine la pose du meneur avec sa propre pose de repos : `SkeletalRender.cpp:557`). Parade **fixée à l'avance** (vérification 1) : écart de plus de 2 cm sur un os du tronc ou des membres → le corps visible devient le corps du pack, animé depuis le mannequin par le nœud « Retarget Pose From Mesh » (`Plugins/Animation/IKRig/.../AnimNode_RetargetPoseFromMesh.h:28`), et toutes les pièces suivent ce corps.
- Peau cachée : une pièce du corps couverte par un vêtement n'est pas affichée (le pack est déjà découpé pour ça) ; colonne « cache » de `Pieces.csv`.
- Les morphs se règlent au début du jeu de l'acteur, jamais pendant sa construction (`SkeletalMeshComponent.h:1346`, « UnsafeDuringActorConstruction »).

**Étape 3 — La peau** (certitude : élevée pour l'outil, moyenne pour le rendu des tons foncés)
- Une matière à nous, `M_Personnage_Peau` : couleur de base = mélange des textures « European » et « Afro » du pack selon un nombre, puis teinte ; relief et rugosité du pack.
- Les valeurs passent par « Custom Primitive Data » (`SetCustomPrimitiveDataVector4`, `PrimitiveComponent.h:1203`) : **cases 0 à 2 = teinte de peau, comme chez les civils** (accord avec la session civils, 06/11), case 3 = mélange clair/foncé. Pas de matière dynamique par joueur : les dessins restent regroupés.
- Pourquoi deux textures de base et pas une seule teintée : une seule texture claire teintée donne une peau terne dans les tons foncés ; MetaHuman lui-même part de 9 textures de base plus une teinte (`Plugins/MetaHuman/.../MetaHumanCharacterSkin.h:18-51`).
- 8 teintes préréglées plutôt qu'un curseur libre (toutes belles, comparables d'un joueur à l'autre).
- Risques : raccord au cou ou aux poignets (tête, mains et corps ont des textures séparées) → mêmes valeurs sur toutes les pièces de peau, photos (vérification 3) ; peau peinte dans quelques vêtements du pack (gants courts « _Afro ») → ces pièces sont classées par peau ou laissées de côté.

**Étape 4 — La corpulence, au curseur** (certitude : élevée pour l'outil, moyenne pour la beauté)
- Deux morphs, `Corpulence_Mince` et `Corpulence_Fort`, sur **chaque** pièce (corps et vêtements). Le curseur va de −1 (mince) à +1 (fort) : à gauche du milieu, Mince prend la valeur ; à droite, Fort ; au milieu, rien. Envoyé par le réseau comme un nombre de 0 à 255.
- Fabrication **par programme dans Unreal** (Geometry Script, déjà actif dans le projet), sans aller-retour par un autre logiciel :
  1. une forme « forte » et une forme « mince » du **corps entier** du pack (`SKM_Body_Full`) : la surface gonfle ou se creuse, plus au ventre, à la taille, aux cuisses et aux bras, rien aux mains, aux pieds ni au visage ; les zones viennent des poids de peau des os (`spine_01` à `spine_03`, `thigh`, `upperarm`…) ;
  2. chaque pièce (corps ou vêtement) reçoit le déplacement du point le plus proche de ce corps entier : même principe que « Surface Deform » de Blender et que le nœud « Reshape » de Mutable. Deux pièces qui se touchent bougent pareil : pas de fente au cou ni aux poignets ;
  3. le morph est écrit dans **une copie** de la pièce (`Content/Personnages/`), jamais dans le pack : `CopyMeshFromSkeletalMesh` puis `CopyMorphTargetToSkeletalMesh` (`Plugins/Runtime/GeometryScripting/.../MeshAssetFunctions.h:433-445`).
- Un seul réglage par personnage : le morph posé sur le corps meneur est recopié par le moteur sur chaque pièce qui a un morph du même nom (`SkeletalMeshComponent.cpp:2501-2507`).
- Corpulence **seulement visuelle** : même capsule et même zone de tir pour tous (équitable). Décision du créateur (§3).
- Risques :
  - la forme « forte » faite par programme peut faire « gonflé » au lieu de « fort » → images (mince, milieu, fort) jugées par le créateur avant de traiter les autres pièces ; si refusées : chercher une forme de corps libre de droits (cibles « weight » de MakeHuman/MPFB, CC0) et la transférer de la même façon ;
  - un curseur donne des valeurs entre deux : on contrôle 5 positions (−1, −0,5, 0, 0,5, 1), pas seulement les bouts ;
  - peau qui traverse en « fort » → vêtements gonflés de 3 mm de plus que le corps, contrôle par rayons (vérification 4).

**Étape 5 — Le réseau : le serveur décide** (certitude : élevée)
- Une petite structure `FHotPointApparence` : tenue (identifiant), peau (0 à 7), corpulence (0 à 255, le curseur). Quelques octets.
- Le client envoie son choix au serveur ; le serveur vérifie (identifiants connus ; tenue permise pour son camp : la police porte l'uniforme et choisit peau et corpulence ; **une seule fois** — plus tard aussi à la boutique et en planque, pour changer de tenue) puis range le choix dans un composant à nous **posé sur l'état du joueur** (`AHotPointEtatJoueur` : envoyé à tous, il survit à la mort et aux voitures).
- Aucun fichier d'une autre session n'est modifié : le composant est ajouté par le serveur à l'arrivée du joueur (`FGameModeEvents::OnGameModePostLoginEvent`, `GameModeBase.h:655`) et suit les changements de pion (`APlayerState::OnPawnSet`, `PlayerState.h:135`) ; en voiture, le personnage est caché tout entier (`SetActorHiddenInGame`, `HotPointPersonnage.cpp:507`), pièces comprises.
- Chaque client construit les pièces quand il reçoit le choix ; **le serveur dédié ne construit rien de visible** (comme Lyra : `SpawnActorForEntry` ne fait rien en `NM_DedicatedServer`, pièces envoyées comme identifiants par `FLyraCharacterPartList`). Le corps meneur reste sur le serveur pour les zones de tir.
- Changer de tenue en jeu (boutique, planque, linge des balcons : version 1) = changer les maillages des pièces : instantané, aucune régénération.
- Sauvegarde : **prototype** : fichier sur le PC du joueur, renvoyé à chaque arrivée ; **version 1** : Nakama, écrit par le serveur seulement (`GAME_DESIGN.md` §12).
- Première personne : les pièces sont « vues par les autres » (`EFirstPersonPrimitiveType::WorldSpaceRepresentation`, `PrimitiveComponent.h:153-161` : invisibles pour leur propriétaire, ombre gardée), comme le mannequin aujourd'hui. Les bras vus par le joueur, avec sa peau et ses manches, viendront avec les armes : mêmes pièces en mode « FirstPerson », mêmes valeurs de peau.

**Étape 6 — L'écran de création** (certitude : élevée)
- À la première arrivée (aucun choix enregistré) : le personnage construit chez ce seul joueur, en vitrine devant une caméra, à la lumière de fin de journée ; **Tenue** (flèches), **Peau** (8 pastilles), **Corpulence** (curseur) ; on le fait tourner à la souris ; **Confirmer**. Mise en page d'après l'image du créateur (`Saved/Claude/TM3/croquis/references/vision_jeu_3_menu.webp`).
- Écran écrit en Slate C++, comme le message de la touche E (`Source/HotPoint/UI/HotPointMessageInteraction.h`) : aucun fichier binaire d'interface, il se fusionne dans Git comme le reste.
- Ensuite le joueur apparaît dans la ville avec son personnage.

**Étape 7 — Les points d'accroche d'arme** (demande de la session d'origine, 06/11 ; certitude : élevée)
- Un emplacement **« arme »** à part, distinct des accessoires : **main droite** (arme tenue), **étui à la hanche droite** (pistolet rangé), **étui à la ceinture, à gauche** (couteau rangé), **dos** (mitraillette ou mitrailleuse rangée).
- Règle du créateur (06/11, « on peut prendre que 2 armes », « Couteau compris ») : **2 armes au plus sur le corps** (une en main et une rangée, ou les deux rangées) ; au départ et à chaque réapparition, couteau et pistolet. Les places sont choisies pour que chaque paire tienne sans se gêner (couteau + pistolet, couteau + arme longue, pistolet + arme longue) : `HotPointPersonnages::PlacerArmes` place les armes portées et refuse une 3e arme ou deux armes dans la même zone.
- Chaque point = un os du mannequin et un décalage, dans `Data/Personnages/PointsArme.csv` (identifiant, os, position en cm, rotation en degrés). Aucun point n'est ajouté au squelette partagé `SK_Mannequin` (il sert aussi aux civils) : l'arme s'accroche à l'os (`AttachToComponent` avec le nom de l'os), puis le décalage du tableau s'applique.
- Chaque pièce déclare les zones qu'elle occupe (`Pieces.csv`, colonne « zones » : dos, hanche droite…). Un essai automatique refuse toute tenue dont une pièce occupe la zone d'un point d'arme (sac à dos et arme longue, sacoche et étui) ; si une tenue en a besoin, elle déclare un point de remplacement (ex. « dos sur sac », plus écarté).
- Les armes viendront du pack que le créateur fournira ; en attendant, celles de `Content/InfimaGames/ModernGunsBundle` servent aux essais. Le tir reste à la fiche T05b : ici, seulement l'endroit où l'arme se tient et se range.

**Accord avec les civils** (session pnj-civils, 06/11)
- Même palette de peaux (`Data/Personnages/Peaux.csv`), même case de teinte (Custom Primitive Data 0 à 2), mêmes animations (`SK_Mannequin`), même rendu (`STYLE.md` §3).
- Les civils restent d'un seul bloc (TRELLIS.2, `TASKS/TM2-methode-civils.md`) ; à terme, les vêtements des joueurs pourront habiller des civils, pas l'inverse.

**Étape 8 — Cheveux et barbe** (demande du créateur, 06/11 ; certitude : élevée)
- Deux emplacements de pièces de plus, **Cheveux** et **Barbe**, pris dans le pack police (5 coupes : courte, rase, longue, arrière, crête ; 4 barbes et une moustache), sur le même squelette ; « rasé » et « sans barbe » sont permis. Choix gardés dans `FHotPointApparence` (coupe, barbe, couleur), vérifiés par le serveur comme le reste.
- **Couleur** : 8 couleurs (`Data/Personnages/CouleursCheveux.csv`, palette commune avec les civils), même couleur pour les cheveux et la barbe. La matière du pack (`M_Hair_Master`) a deux couleurs réglables, la racine et la pointe (`RootColor`, `TipColor`, lues dans `MI_Hair_Short` et `MI_Beard`) : une matière dynamique par pièce (2 au plus par joueur), la racine un peu plus sombre.
- Ce qui les cache : la casquette cache les cheveux, la cagoule cache les cheveux et la barbe (colonne « cache » de `Pieces.csv`).
- La barbe suit la corpulence (le cou bouge en « fort ») : mêmes morphs que les vêtements (`Tools/personnages/morphs.py`) ; les cheveux, sur le crâne, ne bougent pas.

## 2. Ce qu'on n'utilise pas, et pourquoi

- **Mutable** (réserve, « plan B ») : Epic l'annonce « prêt pour la production » en 5.8 (27/10/2026) et son Sample fait exactement corpulence au curseur, vêtements qui suivent, teinte de peau et retrait de la peau cachée. Mais :
  - le fichier du moteur du PC le dit encore bêta (`Plugins/Mutable/Mutable.uplugin:50`) et Epic reconnaît des bugs dans la refonte 5.8 (forum, juin 2026) ;
  - le graphe se construit **à la main dans l'éditeur** (nœuds dans des fichiers privés du plugin : pas de programme possible), dans un fichier binaire à verrouiller ;
  - changer de tenue en jeu = régénérer le personnage (à-coup), alors que changer de tenue sert à semer la police ;
  - les choix enregistrés ne sont pas garantis d'une version à l'autre ;
  - la forme du corps reste à fabriquer de toute façon.
  On y revient si la peau traverse trop les vêtements, ou si les appels de dessin coûtent trop (vérification 6).
- **MetaHuman** : la création ne marche que dans l'éditeur (module `MetaHumanCharacterEditor` de type Editor, `Plugins/MetaHuman/MetaHumanCharacter/MetaHumanCharacter.uplugin:20-22`), par le cloud et un compte Epic ; le catalogue en jeu est expérimental ; ~342 os contre 89 ; tenues de nos packs pas faites pour ses corps ; trop réaliste (décision du 06/11). **Sentinel** : peau MetaHuman et textures virtuelles obligatoires, « usage avec IA : non » sur Fab.
- **Fusion des pièces en un seul maillage au moment de jouer** (`SkeletalMergingLibrary`) : perd les morphs ; gardée pour plus tard sur les pièces sans morph si le coût l'exige.
- **Copy Pose from Mesh** : plus cher que le Leader Pose (doc Epic).
- **Corpulence par l'échelle des os** : change les proportions, pas le ventre ; grossit mains et tête ; déplace l'arme et la caméra. **Un modèle entier par corpulence** : chaque vêtement × 3.
- **Une seule texture de peau teintée** : terne dans les tons foncés.

## 3. Ce qu'il faut au créateur

- **Comptes, achats** : aucun pour le premier écran (packs déjà dans le projet).
- **Tenues de bandits complètes** : le pack police n'a que des tenues de police ; le pack soldat a pull, veste, pantalon, chaussures. Sweat à capuche, survêtement, jean, tee-shirt, baskets, thobe manquent. Liste de la session ressources (06/11, détail : `Saved/Claude/Ressources/vetements_joueurs.md`) :
  - le pack police vient du vendeur **Quantum** (textures `T_Quantum_Basemesh_*`) : ses autres packs ont le **même corps et le même squelette** ; **Quantum Modular Casual Bundle – Male / Female** (89,05 € HT, licence personnelle ; https://www.fab.com/listings/a9a850b4-5d44-4731-8b84-ab20eeac5992) : plus de 900 pièces, sweats, vestes, jeans, pulls, homme et femme ; survêtement, baskets, casquettes non confirmés ; pas de niveaux de détail ;
  - essai d'abord, gratuit : **Quantum Modular Character Free Sample** (déjà dans ta bibliothèque) pour vérifier que les pièces Quantum vont sur le corps du pack police ;
  - en plus si besoin : Tacko3D Drip and Swag (44,52 €, squelette d'Epic, logos à vérifier) ; thobe : Quantum « Kandura – Metahuman » (8,89 €, à réajuster, à tester) ;
  - tout achat attend ton oui. Autre source : générer un vêtement seul avec TRELLIS.2 et lui poser les poids du mannequin, comme les civils.
- **Réponses du créateur (06/11)** : à pièces, Mutable en réserve ; corpulence au curseur libre ; hommes d'abord ; corpulence seulement visuelle.
- **Fichiers d'autres sessions** : aucun n'est modifié (étape 5). `Content/Personnages` (nouveau, à cette session) est à ajouter à la liste d'enregistrement (`Tools/ville_neuve/enregistrer.py`) : demandé à la session d'origine.

## 4. Vérifications (fixées à l'avance)

1. **Squelettes** : positions de repos des os du mannequin, de `SK_Male_Character_Skeleton` et de `SKEL_Soldier_03` comparées (tronc, bras, jambes). Écart ≤ 2 cm → Leader Pose direct sur le mannequin ; sinon « Retarget Pose From Mesh » (étape 2).
2. **Assemblage** : un personnage par tenue en repos, marche, course, saut ; photos de face et de profil aux poses extrêmes : aucune pièce décalée, aucun trou entre les pièces.
3. **Peau** : les 8 teintes côte à côte, de face, à la lumière de fin de journée : aucun raccord visible au cou ni aux poignets ; jugé par le créateur.
4. **Corpulence** : 5 positions du curseur (−1, −0,5, 0, 0,5, 1) côte à côte pour chaque tenue ; contrôle par rayons : aucun point de peau visible à travers un vêtement qui le couvre, au repos et aux poses extrêmes ; jugé par le créateur avant toute série.
4 bis. **Armes** : essai automatique sur les tableaux : pour chaque tenue, chaque arme du jeu a une place, chaque paire d'armes tient (rangées, ou l'une en main), jamais 2 armes dans la même zone ni plus de 2 armes affichées ; photos de chaque tenue avec couteau et pistolet rangés, puis chaque paire, à mince et à fort : l'arme ne traverse ni le corps ni une pièce.
5. **Réseau** (test automatique, 2 joueurs simulés, comme `HotPoint.T05a.Reseau`) : le joueur 1 choisit tenue, peau, corpulence → le joueur 2 voit les bonnes pièces, la bonne teinte, le bon morph ; un deuxième choix est refusé ; un identifiant inconnu est refusé ; un bandit qui demande l'uniforme est refusé ; l'apparence reste après mort et réapparition et après un passage en voiture ; un serveur dédié ne crée aucune pièce visible.
6. **Coût** : 15 personnages différents à l'écran, images par seconde et appels de dessin mesurés contre 15 mannequins simples. Plus de 10 % d'images par seconde perdues → fusion des pièces sans morph, ou Mutable.
7. **Essai du créateur** : il crée son personnage et joue à 2 (lanceur `Tools/Jouer_a_2_simule.bat`), avec sa note sur 20.

## 5. Sources

- **Lu sur le PC** (moteur `C:\Program Files\Epic Games\UE_5.8\Engine\`) :
  - `Source/Runtime/Engine/Private/Components/SkinnedMeshComponent.cpp:3485-3498` (os appariés par nom) ; `Private/SkeletalRender.cpp:491-557` (pose du meneur, pose de repos de la pièce) ; `Private/Components/SkeletalMeshComponent.cpp:2501-2507` (morphs du meneur recopiés) ; `Classes/Components/SkeletalMeshComponent.h:1346` (SetMorphTarget pas pendant la construction) ; `Classes/Components/PrimitiveComponent.h:153-161` (première personne), `:1203` (Custom Primitive Data) ;
  - `Plugins/Runtime/GeometryScripting/Source/GeometryScriptingCore/Public/GeometryScript/MeshAssetFunctions.h:189, 433-445` (écrire un morph dans un personnage) ;
  - `Plugins/Animation/IKRig/Source/IKRig/Public/AnimNodes/AnimNode_RetargetPoseFromMesh.h:28-46` ;
  - `Plugins/Mutable/Mutable.uplugin` (1.8.0, `IsBetaVersion` true) et les nœuds `CONodeSkeletalMeshMorph.h`, `CONodeSkeletalMeshReshape.h`, `CONodeRemoveMesh.h` ; `Source/CustomizableObject/Private/MuCO/CustomizableObjectSystem.cpp:3016-3018` (rien n'est généré sur un serveur) ;
  - `Plugins/MetaHuman/MetaHumanCharacter/MetaHumanCharacter.uplugin:14, 20-42` ; `.../MetaHumanCharacterSkin.h:18-51` ;
  - projet : `Content/Modular_Police/Mesh/Male/` (squelette `SK_Male_Character_Skeleton`, noms d'os du mannequin, corps découpé, peaux `European` et `Afro`, aucun morph de corpulence), `Content/Modular_Police/Materials/MasterMaterial/M_Master_Material` (une matière mère, textures de couleur par variante), `Content/Modular_Police/Demo/Blueprint/CBP_Male_Character` (Leader Pose), `Content/Soldier_03/Mesh/SKEL_Soldier_03` ; `Source/HotPoint/Player/HotPointPersonnage.cpp:40-45` (le joueur : `SKM_Quinn_Simple`, invisible pour lui-même).
- **Epic** :
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-modular-characters-in-unreal-engine
  - https://dev.epicgames.com/documentation/unreal-engine/first-person-rendering
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/storing-custom-data-in-unreal-engine-materials-per-primitive
  - https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-8-release-notes
  - https://www.unrealengine.com/news/mutable-sample-for-runtime-character-customization-now-updated-for-ue-5-8 (27/10/2026)
  - Mutable : https://github.com/anticto/Mutable-Documentation/wiki (FAQ, Replication, Skeletons-and-Mutable, Resource-Usage, Skeletal-Mesh-Reshape) ; tutoriels https://dev.epicgames.com/community/learning/tutorials/33v6 (teinte de peau), /bZOV (corpulence), /DPO8 (parties cachées) ; Sample https://www.fab.com/listings/209e82f6-ad40-4253-b565-d2f65b12efe7
  - MetaHuman : https://dev.epicgames.com/documentation/metahuman/metahuman-instances-in-unreal-engine · https://dev.epicgames.com/documentation/metahuman/metahuman-collections-in-unreal-engine · https://dev.epicgames.com/documentation/en-us/metahuman/platform-support-and-lod-specifications-for-metahumans
- **Lyra** : https://x157.github.io/UE5/LyraStarterGame/CharacterParts · https://bytefries.github.io/posts/unreal22 · https://bytefries.github.io/posts/unreal23
- **Forum Epic** : morphs et Leader Pose https://forums.unrealengine.com/t/morph-target-application-during-actor-construction-with-leader-pose-components/2670921 · Mutable 5.8 https://forums.unrealengine.com/t/mutable-crashes-customizableobjectmeshupdate-leveltick-cpp/2738421 · https://forums.unrealengine.com/t/mutable-replication/2311836
- **Blender** (principe du transfert de forme) : https://docs.blender.org/manual/en/latest/modeling/modifiers/deform/surface_deform.html
- **Studios** : GTA (emplacements numérotés, modèle + texture + palette) https://docs.altv.mp/gta/articles/ped/appearance.html ; Rust (peau tirée du compte) https://www.pcgamer.com/uk/rust-update-assigns-skin-color-and-face-to-players ; Nakama (écriture par le serveur seul) https://heroiclabs.com/docs/nakama/concepts/storage/permissions/
