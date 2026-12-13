# Civils PNJ : la méthode retenue (06/11/2026)

> Fiche sortie des archives le 08/12 (étiquette `archives-2911`) pour y ajouter le §8 ; texte des §1 à §7 inchangé.

> Ce document vient seulement de recherches : rien n'a été installé, lancé ni modifié. Pour chaque étape, il donne l'outil, la raison de ce choix (avec sources), ce qui peut rater et la parade. Certitude d'ensemble : **élevée** pour la partie Unreal (vérifiée dans le moteur 5.8 du PC et dans la doc Epic), **moyenne** pour la qualité finale des corps TRELLIS.2 (aucun test public sur des humains stylisés).

## 1. La méthode retenue

Règle : on fait passer **2 civils** (un en costume, un en qamis) par toute la chaîne avant de lancer les 15 autres.

**Étape 1 — Réparer TRELLIS.2 avant toute génération** (certitude : moyenne à élevée)
- Outil : la brique CuMesh de TRELLIS.2 (`D:\Maestro\_outils\trellis2\ext\CuMesh`). On y ajoute deux correctifs publics : le #41 (bouchage des trous) et le #39 (remaillage). Ensuite on recompile.
- Pourquoi :
  - Les « rideaux » correspondent exactement au bug #41 : certains points reçoivent une hauteur énorme, ce qui crée des nappes verticales de triangles fins.
  - Sur notre essai, avec la même image et la même graine, on compte 65 121 faces étirées en mode 1024_cascade et seulement 12 en mode 1024. L'image n'est donc pas en cause : c'est l'étape de calcul.
  - La copie installée sur le PC n'a pas la correction (lu dans `src/dtypes.cuh`).
  - Je n'ai rien relancé pour le prouver : c'est la vérification 1 qui confirmera.
- Risque : les correctifs ont été écrits pour Python 3.13 / CUDA 13, alors que le PC est en 3.11 / CUDA 12.4.
  - Parade : on les recopie à la main (6 + 9 lignes) et on note le commit d'origine `12289e10` pour pouvoir revenir en arrière.

**Étape 2 — Générer chaque civil** (certitude : moyenne)
- Outil : TRELLIS.2 avec ses réglages officiels :
  - mode `1024_cascade`, 12 pas, guidages 7,5 / 7,5 / 1,0 ;
  - 3 ou 4 graines par civil ;
  - sortie dense : environ 500 000 faces, texture 2048.
- Pourquoi :
  - Personne n'a publié de meilleur réglage (la question #92 est restée sans réponse).
  - Le résultat change d'une graine à l'autre : on fait plusieurs tirages et on garde le meilleur.
  - Il ne faut pas demander directement 30 000 faces à TRELLIS.2 : le maillage se casse (#105).
- Image d'entrée : fond transparent avec un bord net, pas d'ombre au sol, personnage d'environ 1024 px de haut, bras écartés avec du jour sous l'aisselle. Nos 17 images remplissent déjà ces conditions.
- Risques :
  - Coque intérieure en double (#25), trous, dessous des bras et entrejambe à refaire (revue Trify3D). On les règle à l'étape 3.
  - La carte graphique est partagée. On ne génère que lorsque la session Carrosseries l'a libérée (fichier `cache\GPU_TRELLIS2_EN_COURS.txt`).

**Étape 3 — Nettoyer et alléger dans Blender 5.2 (déjà installé)** (certitude : moyenne)
- Ordre des opérations :
  1. Enlever les morceaux flottants sous une taille minimale. On ne garde pas seulement le plus gros morceau, sinon lunettes et boucles d'oreilles partent aussi.
  2. Enlever la coque intérieure (script « visibilité par rayons » de la #140).
  3. Boucher les trous.
  4. Réduire à environ 30 000 faces (chiffre déjà choisi dans `habiller.py`, à confirmer par la mesure).
  5. Déplier le maillage, puis recuire la couleur du maillage dense sur le maillage léger (« Selected to Active »).
- Mise en place : 1 unité = 1 cm, pieds au sol, même taille et même A-pose que SKM_Manny (ou Quinn). L'étape 4 en dépend.
- Risque : le Voxel Remesh de Blender ne donne pas un maillage animable (manuel Blender). Il sert seulement au nettoyage, jamais pour le maillage final.

**Étape 4 — Poser le squelette du mannequin, dans Unreal 5.8** (certitude : élevée pour l'outil, moyenne pour le résultat)
- Outil : l'« Action Utility » documentée par Epic pour transférer les poids de peau.
  - Le civil est importé en Static Mesh, sans Nanite.
  - Enchaînement : `Copy Mesh From Static Mesh`, puis `Transfer Bone Weights From Mesh` depuis SKM_Manny_Simple ou SKM_Quinn_Simple (méthode **Inpaint Weights**, rayon 0,05, angle 30°), puis `Create New Skeletal Mesh Asset From Mesh` sur **SK_Mannequin**.
- Pourquoi :
  - Le civil a les mêmes os, avec les mêmes noms, que Manny : toutes les animations du mannequin marchent sans reciblage.
  - L'Inpaint vient d'une publication d'Epic (SIGGRAPH Asia 2023). Il ne copie que les points qui correspondent vraiment (distance et angle) et calcule le reste en lissant. Le « nearest face » de notre premier essai, lui, copie tout.
  - Geometry Script est déjà disponible : le module Skeletal Mesh Editing Tools, actif par défaut, en a besoin (vérifié dans les `.uplugin` 5.8).
- Risques :
  - Le bouton « Transfer Weights » du mode Skin ne permet de régler ni le rayon ni l'angle. On passe donc par Geometry Script.
  - Tenues longues (qamis, abaya, robe) : le tissu entre les jambes s'étire. Parade : un masque d'inpainting et un lissage sur cette zone, testés sur le qamis avant la série.
  - Epic marque encore cette page « Beta ».
  - On ne touche ni aux os ni aux réglages de SK_Mannequin : ce squelette est partagé avec les autres personnages.

**Étape 5 — Animations** (certitude : élevée)
- Déjà dans le projet (`Content/Characters/Mannequins/Anims/Unarmed`) : `MM_Idle`, Walk, Jog et `BS_Idle_Walk_Run`. C'est assez pour marcher et fuir.
- Game Animation Sample (facultatif, pour les démarrages, arrêts et demi-tours) : ses animations sont faites sur UEFN_Mannequin (doc Epic). On les recible **une seule fois**, en lot, vers SK_Mannequin.
- Peur, mains levées, téléphone à l'oreille : ces animations n'existent ni dans le projet ni dans le GASP. On les crée dans Unreal : poses avec `CR_Mannequin_Body` dans Sequencer, puis « Bake Animation Sequence » (méthode Epic).
- Un seul Animation Blueprint simple pour tous les civils : le blend space et des montages. Pour tenir un objet pendant la marche : « Layered Blend per Bone ». Pas de motion matching pour les PNJ (saccades signalées en réseau).

**Étape 6 — Variété** (certitude : moyenne)
- Principe « archétype + couches », utilisé par Disney pour les foules du film Raya : 17 modèles de base, auxquels on ajoute des teintes de tenue, des objets portés et une petite variation de taille (on change l'échelle de l'acteur).
- Teintes :
  - une texture-masque par archétype et un seul matériau commun ;
  - les couleurs passent par `SetCustomPrimitiveDataVector4` (vérifié dans `PrimitiveComponent.h`), avec des palettes choisies à l'avance ;
  - pas de bleu ni d'orange vifs : ils sont réservés à la police et aux bandits (`STYLE.md` §4).
- Réseau : le serveur envoie seulement trois choses (archétype, graine, objets portés), et chaque PC dessine le civil, comme le font les pièces de personnage de Lyra.
- Rendu : le même que pour les voitures et le décor. Le Toon de Substrate (expérimental en 5.8) sert seulement dans une scène de comparaison.
- Risque : l'éclairage de l'image ChatGPT est peut-être resté dans la couleur. On le contrôle dans cette même scène.

**Étape 7 — Objets à voler** (certitude : élevée)
- Les objets sont des modèles séparés : sac, mallette, téléphone, appareil photo, cabas.
  - Ils sont faits avec TRELLIS.2, avec l'origine placée à la poignée dans Blender.
  - Ils s'accrochent aux points du squelette (`hand_r`, `hand_l`, `clavicle_l`, `spine_03`, `spine_05`) avec `AttachToComponent` en mode `SnapToTargetNotIncludingScale`.
  - Le portefeuille et la montre sont de simples données, sans 3D.
- Réseau, le serveur décide :
  - chaque civil porte une petite liste d'objets, partagée par le réseau, et chaque PC crée les modèles chez lui ;
  - le serveur vérifie : bandit, distance d'environ 1,5 m, de dos ou de face, objet encore porté, délai par civil ;
  - il retire l'objet, crédite le sac (contenu envoyé au seul propriétaire) et envoie l'événement qu'écoutent Crime et Heat ;
  - seul un objet tombé au sol devient un vrai objet réseau (mis en sommeil).
  - Tous les réglages vont dans un nouveau fichier `Data/PNJ/ObjetsPortes.csv`.
- Risques :
  - Un nom de point faux colle l'objet à l'origine du personnage. Parade : contrôler les noms dans l'éditeur.
  - Sur le serveur, ne jamais se fier à la position des os : ils ne sont pas recalculés quand le civil n'est pas à l'écran.

**Étape 8 — Faire marcher la foule** (certitude : élevée pour le choix, moyenne pour les chiffres)
- Outil : des personnages Unreal classiques, comme la police IA du projet (`HotPointPolicierIA`).
  - Character et CharacterMovement, contrôleur IA uniquement sur le serveur.
  - Zone de marche (navmesh) et évitement Detour Crowd.
  - Les civils apparaissent et sont recyclés près des joueurs, hors de leur vue.
  - Densité de la fiche TM2 : 6 par joueur, 60 au total.
- Réactions, décidées par le serveur :
  - suite d'états : Marche → Alerté → Fuite → Appel → Calme ;
  - un seul « bruit de crime » (`ReportNoiseEvent`) prévient les témoins, au lieu de faire regarder chaque PNJ à chaque image ;
  - le témoin appelle en 15 s avec son propre téléphone (`GAME_DESIGN.md` §5), et le bandit peut le lui prendre.
- Allègement : environ 10 envois réseau par seconde, distance de visibilité calée sur le rayon d'apparition, Animation Budget Allocator et URO.
- Pourquoi pas Mass :
  - Mass, MassCrowd et ZoneGraph sont marqués expérimentaux dans les fichiers 5.8 du PC.
  - Epic dit que la réplication de Mass est expérimentale et ne sera plus mise à jour, et que rien n'a été fait pour un serveur hébergé par un joueur.
- Risque : selon les forums, CharacterMovement devient lourd vers 100 personnages. Nous serons à 60 civils plus 10 policiers IA : il faut mesurer avant de fixer la densité.

## 2. Ce qu'on n'utilise pas, et pourquoi
- **« Data Transfer, nearest face » de Blender** (premier essai) : il copie aussi les mauvais points (cheveux, ventre, vêtements amples).
- **AccuRIG** : compte obligatoire, squelette UE4 avec des os en plus, donc reciblage. Gardé seulement en secours.
- **Mixamo** : chaque modèle part chez Adobe, et son squelette n'a pas d'os racine.
- **Rigify, UniRig et les autres IA de rig** : ils ne donnent pas les noms d'os d'UE5, c'est du code de recherche, et la carte graphique est déjà pleine.
- **Mass, ZoneGraph, MetaHuman Crowd, AnimToTexture** : expérimentaux, réplication abandonnée par Epic, faits pour le décor ou pour des MetaHumans réalistes.
- **Mutable et son Sample** : faits pour des pièces séparées, alors que nos civils sont d'un seul bloc. À revoir plus tard.
- **Motion matching pour les PNJ** et **Animation Sharing** (utile seulement au-delà de plusieurs centaines de personnages).
- **Hunyuan3D 2.1** (sa licence exclut l'UE) et **TripoSG** (pas choisi, installation incomplète).

## 3. Ce qu'il faut au créateur
- **Comptes** : aucun nouveau.
- **À ajouter** : le Game Animation Sample (gratuit, dans ta bibliothèque Fab, via « Créer un projet » dans le lanceur), seulement si tu veux des démarrages, arrêts et demi-tours. Le Mutable Sample ne sert pas pour l'instant.
- **Dans le projet** :
  - activer le module Animation Budget Allocator (il est inactif par défaut, vérifié) ;
  - une navmesh sur les trottoirs de la nouvelle carte (travail de la session carte).
- **Questions (oui / non)** :
  1. Es-tu d'accord pour que je répare CuMesh (2 correctifs publics, recompilation dans `D:\Maestro\_outils\trellis2`) ?
  2. On valide toute la chaîne sur 2 civils (costume et qamis) avant de faire les 15 autres ?
  3. Le bandit peut-il voler de deux façons : en douce de dos (E maintenu) et en arrachant de face ?
  4. Pour la peur et l'appel, des animations simples faites dans Unreal te suffisent-elles pour la première version ?
  5. On garde le rendu normal (comme les voitures et le décor) et on met `STYLE.md` à jour (« semi-réaliste stylisé » au lieu de « low-poly à facettes ») ?

## 4. Vérifications (fixées à l'avance, une par étape)
1. **CuMesh** : 3 générations de suite dans le même programme (le bug touche surtout les appels suivants). Aucun point hors de la boîte [-0,5 ; 0,5], aucune arête de plus de 0,1.
2. **Génération** : pour chaque graine, la silhouette de face recouvre le masque de l'image à au moins 90 % (seuil de départ). On garde la meilleure.
3. **Nettoyage** : aucun morceau sous la taille minimale, aucune face intérieure (test par rayons), aucun trou, nombre de faces dans le budget. Une image du maillage dense et du léger côte à côte doit montrer le même personnage.
4. **Poids** : aucun poids sur les os `ik_*`, 4 os au plus par point. Repos, marche, course et saut joués sur les 2 civils, avec captures aux poses extrêmes (coudes, genoux, aisselles, bas du qamis) jugées par le créateur.
5. **Animations** : chaque clip, reciblé ou fait dans Unreal, joue sur SKM_Manny sans pied qui glisse et sans bras qui traverse le corps.
6. **Variété** : 10 recettes d'un même archétype côte à côte. La même graine donne le même civil sur 2 PC. Une scène « civil + voiture + façade » jugée par le créateur.
7. **Objets** : test réseau automatique à 2 joueurs simulés. L'objet disparaît chez l'autre joueur ; un E à 5 m est refusé ; le bandit devient recherché ; le témoin appelle en 15 s ; un civil sans téléphone n'appelle pas ; un objet tombé n'est ramassé qu'une fois.
8. **Foule** : banc à 15 joueurs simulés, 60 civils et 10 policiers IA. Chaque client reste sous 10 % de la limite réseau (100 000 octets/s), et le temps serveur par civil est mesuré (Networking Insights, Unreal Insights). La densité est fixée d'après ces chiffres.

## 5. Sources
- **TRELLIS.2** :
  - https://github.com/microsoft/TRELLIS.2
  - https://huggingface.co/microsoft/TRELLIS.2-4B
  - https://arxiv.org/html/2512.14692
  - Défauts connus : https://github.com/microsoft/TRELLIS.2/issues/25 · https://github.com/microsoft/TRELLIS.2/issues/92 · https://github.com/microsoft/TRELLIS.2/issues/105 · https://github.com/microsoft/TRELLIS.2/issues/140
  - Bug des rideaux : https://github.com/microsoft/TRELLIS.2/pull/185 · https://github.com/JeffreyXiang/CuMesh/pull/41 · https://github.com/JeffreyXiang/CuMesh/pull/39
  - Revue Trify3D : https://trify3d.com/blog/trellis-2-vfx-production-review
- **Blender** : https://docs.blender.org/manual/en/latest/modeling/meshes/retopology.html
- **Poids de peau** :
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/create-an-action-utility-for-transferring-skin-weights-in-unreal-engine
  - https://dgp.toronto.edu/~rinat/projects/RobustSkinWeightsTransfer/index.html
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/skeleton-editing-in-unreal-engine
- **Animations** :
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/game-animation-sample-project-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/metahuman/animating-metahumans-with-control-rig-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/using-layered-animations-in-unreal-engine
  - https://forums.unrealengine.com/t/updated-game-animation-sample-project-5-5-client-jitter-on-multiplayer-latency/2127597
- **Variété** :
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/storing-custom-data-in-unreal-engine-materials-per-primitive
  - https://history.siggraph.org/?p=137359
  - https://x157.github.io/UE5/LyraStarterGame/CharacterParts
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-modular-characters-in-unreal-engine
- **Objets** :
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-sockets-in-unreal-engine
  - https://forums.unrealengine.com/t/attach-to-component-replicated/438461
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-network-dormancy-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-inventory-and-equipment-in-unreal-engine
- **Foule** :
  - https://forums.unrealengine.com/t/massai-replication-state-in-5-7-and-future-roadmap/2684012
  - https://forums.unrealengine.com/t/three-mass-replication-regressions-in-ue-5-8-1/2743854
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-budget-allocator-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-optimization-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/understanding-networked-movement-in-the-character-movement-component-for-unreal-engine
  - https://forums.unrealengine.com/t/how-to-gain-more-performance-with-100s-of-ai-actors/635539
  - https://dev.epicgames.com/documentation/unreal-engine/networking-insights-in-unreal-engine
- **Lus sur le PC** :
  - Moteur : `C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Animation\SkeletalMeshModelingTools\SkeletalMeshModelingTools.uplugin` (actif par défaut, a besoin de GeometryScripting) ; `...\Plugins\Runtime\GeometryScripting\Source\GeometryScriptingCore\Public\GeometryScript\MeshBoneWeightFunctions.h` (lignes 449 et 464) ; `...\GeometryScriptingEditor\Public\GeometryScript\CreateNewAssetUtilityFunctions.h` (ligne 203) ; `...\Plugins\Runtime\AnimationBudgetAllocator\AnimationBudgetAllocator.uplugin` (inactif par défaut).
  - TRELLIS.2 : `D:\Maestro\_outils\trellis2\ext\CuMesh\src\dtypes.cuh`.
  - Projet : `D:\Hot Point\HotPoint\Content\Characters\Mannequins\Anims\Unarmed` et `D:\Hot Point\HotPoint\Content\Characters\Mannequins\Rigs\CR_Mannequin_Body.uasset`.


## 6. Mise en œuvre : ce que le civil n°1 a appris (06/11, session PNJ)

La chaîne a d'abord été passée sur le civil n°1 (polo bleu marine, TRELLIS.2 en mode `1024`) avant les 2 civils de validation. Quatre trous de la méthode sont apparus ; chacun est corrigé par une méthode connue, sans tâtonner :

- **Étape 3, soudure** : l'import glTF de Blender garde les points dédoublés le long des coutures de texture. Le civil arrivait en **7 625 morceaux** (20 après soudure) : l'étape « morceaux flottants » enlevait donc de vraies parties du corps, et le transfert Inpaint d'Unreal échouait (un morceau sans aucun point apparié rend le calcul impossible : `TransferBoneWeights.cpp`, `SolveWithFixedConstraints`). Correction : soudure à 0,01 mm et faces plates retirées, juste après la mise à la taille (`Tools/pnj/nettoyer.py`, étape 1 bis).
- **Étape 3, même A-pose** : la méthode demande la même pose que SKM_Manny, mais TRELLIS.2 rend des bras droits, plus levés et plus loin que ceux du mannequin, qui a le coude plié vers l'avant (mains du civil n°1 : 15 cm plus loin). Correction par la méthode des scans 3D (« canonicalisation » : ARCH 2020, SCANimate 2021, avec le corps SMPL ; ici le corps est le mannequin) : la chaîne du bras du mannequin est posée sur celle du civil (épaule, coude, une échelle ; plus proches points dans les deux sens ; torsions retirées), puis la peau inverse ramène le civil dans la pose de repos du mannequin. Civil n°1 : bras tourné de 15°, avant-bras de 57°, échelle 1,03 ; écart moyen au mannequin 4,3 → 3,2 cm, pire écart 24 → 12 cm (`nettoyer.py`, étape 5 bis, `caler_bras`). Les os et la pose de SK_Mannequin ne changent pas.
- **Étape 3, morceaux sans appui** : après la coque intérieure et l'allègement restaient ~170 petits morceaux. Le critère exact d'Epic (point le plus proche de la peau du mannequin à moins de 0,05 × la diagonale du civil, normales à moins de 30° ou retournées : `TransferBoneWeights.cpp` l. 655-700, `MeshBoneWeightFunctions.cpp` l. 738) est repris avec une marge ; tout morceau qui ne le passe pas, et tout débris de moins de 3 cm, est retiré (étape 5 ter). Civil n°1 : 158 retirés, 18 gardés.
- **Texture** : l'import FBX d'Unreal (Interchange) refuse l'image incluse dans le FBX. La texture sort en PNG à part, et le civil reçoit une instance de **`/Game/PNJ/Materiaux/M_PNJ_Civil`** (une seule matière pour tous, paramètre « Couleur » : la base de l'étape 6).

**Étape 4 faite sur le civil n°1** (`Tools/pnj/poids_unreal.py`, Geometry Script, Inpaint 0,05 / 30° / couches) : `/Game/PNJ/Civils/Civil_01/SKM_Civil_01` sur SK_Mannequin ; 15 562 points, tous pesés (9 points minuscules repris du voisin), 4 os au plus (2 517 points réduits), aucun poids sur `ik_*`, tête → `head`, pieds → `foot`/`ball`. Le script refuse le civil si plus de 0,5 % des points restent sans poids.

**Vérification 4, partie chiffrée, sans écran** : l'export FBX d'un Skeletal Mesh plante sans écran (le moteur prépare toujours la cuisson des matières : `FbxSkeletalMeshExport.cpp`). On sort donc d'Unreal ce qui est vraiment enregistré (points, triangles, poids) et les matrices de peau de chaque os, calculées par Unreal pour 12 instants du repos, de la marche, de la course et du saut (`AnimPose.h` : `GetAnimPoseAtTime`, `GetBonePose`, `GetRefBonePose`) : `Tools/pnj/sortir_poids.py`. `Tools/pnj/etirement.py` refait la peau comme le moteur et mesure les arêtes déformées de plus de 50 %, sur le civil et sur le mannequin (témoin : au repos, écart 0,002 cm). Civil n°1 : 0,8 / 1,8 / 2,8 / 3,8 % des arêtes (repos, marche, course, saut) contre 0,2 / 0,4 / 1,5 / 2,1 % pour le mannequin, surtout bassin, haut du torse et pieds ; images de profil et de face aux poses les plus fortes. Les photos dans Unreal (texture, lumière) restent à faire à l'écran, puis le jugement du créateur.

**Vérification 2** : `Tools/pnj/choisir_graine.py` (silhouette de face contre le masque de l'image, mêmes hauteurs) ; civil n°1 : 98 % de recouvrement, IoU 0,93.

**Les 2 civils de validation (06/11, 12 h - 13 h)** : costume (`civil_04`) et qamis (`civil_12`), 3 graines chacun en mode `1024`, passés par `Tools/pnj/enchainer.sh` entre deux voitures de la session carrosseries (choix du créateur).
- Graines : costume, graine 123 (recouvrement 98 %, IoU 0,95) ; la graine 7 avait des « rideaux » sous les bras que le contrôle des arêtes ne voit pas : **seuil d'IoU ≥ 0,85 ajouté** à `choisir_graine.py`. Qamis, graine 123 (98,5 %, IoU 0,95) ; la graine 7 est partie en 39 millions de faces (40 min, carte graphique pleine) : arrêtée ; prévoir une limite de temps par génération.
- Calage des bras : costume 9° / 30° / ×1,05 (écart moyen 2,3 cm, pire 8,5 cm) ; qamis 12-16° / 29-35° / ×1,10 (3,8 cm ; pire 24 cm : la robe, loin des jambes, normal).
- Poids : `SKM_Civil_04` (14 865 points) et `SKM_Civil_12` (17 936 points), tous pesés, 4 os au plus, rien sur `ik_*`.
- Arêtes déformées de plus de 50 % (repos / marche / course / saut) : mannequin 0,2 / 0,4 / 1,5 / 2,1 % ; civil n°1 0,8 / 1,8 / 2,8 / 3,8 % ; costume 0,9 / 2,7 / 4,3 / 6,6 % (bas de la veste sur les cuisses) ; qamis 2,6 / 5,8 / 8,7 / 8,9 % (la robe suit chaque jambe et s'étire entre elles à la course ; la pointe du keffieh suit le bras).
- **Parade de la méthode pour les tenues longues, testée sur le qamis** (masque d'Inpaint, option `InpaintMask` ; `poids_unreal.py`, `PNJ_TENUE_LONGUE`) : variante A, tissu sous l'entrejambe à plus de 3 cm de la peau du mannequin (3 859 points recalculés) : pire étirement en baisse (1,42 → 1,21 à la marche) mais plus d'arêtes déformées (5,8 → 6,6 %) et plus de plis à l'image ; variante B, tout tissu décollé (10 462 points, 58 %) : 99 points sans poids, refusée. **Non retenue** : le qamis reste sans masque pour le jugement du créateur. Si la robe déplaît, la voie connue suivante est la simulation de tissu de Chaos sur le bas de la robe (coût à mesurer pour 60 civils) ou des os de jupe ; à décider avec le créateur.
- `poids_unreal.py` ne touche plus au dossier du civil avant la réussite (Static Mesh de transfert dans `/Game/PNJ/Civils/_Transfert`, retiré à la fin) : un échec laissait le qamis sans matière.

**Photos dans Unreal (vérification 4, 06/11, 13 h 40)** : civils n°1, 04 et 12 à côté du mannequin, repos, marche, course, saut, de face, de profil et de dos (`Tools/pnj/photos_civils.py`, carte `/Game/PNJ/Tests/L_PNJ_Essai`) : les trois suivent les animations du mannequin sans reciblage, textures en place ; planche `Saved/Claude/PNJ/planche_civils_validation.jpg`. Jugement du créateur attendu avant les 15 autres.

**Série des 14 autres (06/11, 13 h 46 - 17 h)** : choix du créateur « Bien, lance les 14 ». Générations : IoU 0,93 à 0,96 ; deux graines du gilet jaune ont saturé la carte graphique (50 M de faces), une graine du sans-abri a été coupée par la limite de 15 min ; chaque civil a eu au moins une graine valide. **Défaut trouvé au contrôle de l'ouvrier (très costaud)** : le calage des bras gonflait le ventre et les jambes en ballon. Cause : la main du civil était cherchée comme « le point le plus loin de l'épaule », qui est le haut de la cuisse chez un civil corpulent ; le bras du mannequin partait le long du corps. Corrections (`nettoyer.py`) : main = point le plus écarté sur le côté (A-pose) ; départ « bras tendu » ; ajustement fin seulement sur le bras à plus de 25 cm de l'épaule, à moins de 13 cm de la chaîne posée, et pas plus de 15° du départ ; points sous 0,6 m jamais pesés au bras ; refus du civil si l'écart du bras dépasse 4 cm. Ouvrier : écart du bras 29 → 2 cm, jambes intactes. Les 14 sont renettoyés avec ces corrections ; les 3 civils validés ne changent pas.

**Inpaint rendu sûr (06/11, 17 h)** : après le nouveau nettoyage, l'Inpaint échouait sur les 14 (et sur le costume repassé : la réussite de midi tenait de la chance). Cause : Unreal ne voit pas le maillage comme Blender ; l'import le coupe en 146 à 217 morceaux (Blender : 10 à 20), et un seul petit morceau sans point apparié au mannequin rend tout le calcul impossible. Correction dans `poids_unreal.py`, juste avant le transfert : arêtes ressoudées (`WeldMeshEdges`), sommets « nœud papillon » séparés, triangles dégénérés réparés, puis **le critère d'Epic refait morceau par morceau dans Unreal** (3 points au moins à 0,8 × le rayon et 25°) : les morceaux sans appui sont retirés (civil 02 : 57 éclats, 100 triangles sur 30 000, invisibles). Costume repassé et civil 02 : transfert réussi.

**Décision du créateur du 06/11 au soir (« Comme un vrai criminel », `GAME_DESIGN.md` §6)** : elle élargit les étapes 5, 7 et 8. Les civils se volent, se braquent, se frappent et se tuent ; un vol est remarqué tout de suite ; parfois le volé frappe ou tire. Conséquences pour la méthode : points de vie et corps physique (`PA_Mannequin`, même squelette) dans la classe du civil ; suite d'états du serveur élargie (Marche → Alerté → Fuite / Mains levées / Défense → Appel → Calme ; À terre) ; fouille du corps ; chiffres (part des volés qui se défendent, armes) dans les CSV de `Data/PNJ/`. Détail et besoins des autres sessions : `TASKS/TM2-circulation-pietons.md`, bloc « Comme un vrai criminel ».

Chaîne pour un civil : `trellis2_objet.py --type 1024` (3-4 graines) → `choisir_graine.py` → `nettoyer.py` → `poids_unreal.py` → `sortir_poids.py` → `etirement.py` → `photos_civils.py` (écran).

## 7. Animations reciblées (07/11, session PNJ ; vérifié dans les en-têtes d'Unreal 5.8)

**Le besoin** : les 246 animations de `Content/Vendors_And_Customers` (mains levées, se cacher, donner, montrer, parler, faire la queue, s'asseoir) sont sur le squelette du mannequin d'Unreal 4 ; quelques séquences du Game Animation Sample sont sur le squelette UEFN. Les civils sont sur Manny (`SK_Mannequin` du projet). Il faut des copies sur Manny, faites une fois, sans reciblage pendant le jeu (coût nul par civil).

**La méthode** : l'outil officiel d'Epic, le même que « Recibler les animations » de l'éditeur (clic droit, recibleur fait automatiquement), lancé par script pour être refait à l'identique :
1. **Deux IK Rig faits automatiquement** : `UIKRigDefinitionFactory` (`Engine/Plugins/Animation/IKRig/Source/IKRigEditor/Public/RigEditor/IKRigDefinitionFactory.h`) crée l'asset ; `UIKRigController::GetController`, `SetSkeletalMesh` puis `ApplyAutoGeneratedRetargetDefinition` (`RigEditor/IKRigController.h` l.57, 62, 367). Les deux squelettes sont des modèles connus d'Epic : « UE4 Mannequin » et « UE5 Mannequin » (`IKRigEditor/Private/RigEditor/IKRigAutoCharacterizer.cpp` l.472 et 530) : chaînes et bassin posés par Epic, rien à la main.
2. **Le recibleur** : `UIKRetargetFactory` (`RetargetEditor/IKRetargetFactory.h`) ; `UIKRetargeterController` (`RetargetEditor/IKRetargeterController.h`) : `SetIKRig` source et cible (l.77), `SetPreviewMesh` (l.94), `AddDefaultOps` (bassin, chaînes FK, chaînes IK, résolution IK, mouvement de la racine, l.161), `AssignIKRigToAllOps` (l.174), `AutoMapChains(Exact)` (l.286), puis `AutoAlignAllBones(Target, ChainToChain)` (l.439 ; `ERetargetAutoAlignMethod`, `RetargetEditor/IKRetargeterPoseGenerator.h` l.29) : Manny prend la pose de repos du vieux mannequin, bras compris.
3. **Le lot** : `UIKRetargetBatchOperation::RunBatchRetarget(FIKRetargetBatchOperationInputs)` (`RetargetEditor/IKRetargetBatchOperation.h` l.194 ; `DuplicateAndRetarget` est dépréciée en 5.8, l.205) : source `Vendors_And_Customers/Demo/Mannequin/Character/Mesh/SK_Mannequin`, cible `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`, dossier `/Game/Animations/Reciblees/Vendors_And_Customers/` (accord avec TP1 du 06/11), `bOverwriteExistingFiles` vrai (le lot se refait à l'identique), noms gardés. Le pack d'origine n'est pas modifié (il reste hors Git).
4. **Game Animation Sample** : son recibleur d'Epic `RTG_UEFN_to_UE5_Mannequin` (`Characters/UE5_Mannequins/Rigs`) et les séquences choisies sont migrés dans le projet (migration de l'éditeur, qui suit les dépendances), puis même lot vers `/Game/Animations/Reciblees/GameAnimationSample/`.
- **Repli** si l'automatique donne un mauvais résultat sur le vieux mannequin : les IK Rig faits à la main par Epic dans le Game Animation Sample 5.8, `IK_UE4_Mannequin_Retarget` et `IK_UE5_Mannequin_Retarget` (`Characters/UE4_Mannequin/Rigs`, `Characters/UE5_Mannequins/Rigs`). Les IK Rig de `Soldier_03` ne servent pas (pack écarté).
- **Le module** : IKRig est activé d'office dans 5.8 (`IKRig.uplugin`, `EnabledByDefault`) ; rien à ajouter au projet.

**Les contrôles, fixés à l'avance** (même idée que l'étirement du §6 ; sans écran, par `AnimPose` : `GetAnimPoseAtTime`, `GetBonePose`, comme `Tools/pnj/sortir_poids.py`) :
- sur 8 animations témoins (mains levées, se cacher, donner, montrer, faire la queue, parler, assis sur une chaise, sur un tabouret), à 12 instants : positions des mains, des pieds et de la tête sur la source (vieux mannequin) et sur la copie (Manny), rapportées à la taille de chacun : écart au plus 5 % de la taille (hypothèse, à confirmer à la photo) ;
- pieds : au-dessus du sol (au moins −1 cm) et sans glisser quand ils portent le poids (moins de 2 cm/s) ;
- « mains levées » : les deux mains au-dessus de la tête dans la boucle ; « se cacher » : bassin à moins de 60 % de sa hauteur debout ;
- puis photos dans Unreal (écran) de 2 civils dans ces poses, au jugement du créateur.

**Résultat (07/11, 14 h 33 - 14 h 45, tour d'Unreal donné par la session d'origine)** : `Tools/pnj/recibler.py` (`PNJ_RECIBLER_TOUT=1`) : les deux IK Rig reconnus par Epic, recibleur fait, **224 copies en 28 s** dans `/Game/Animations/Reciblees/Vendors_And_Customers` (les 246 sans les 22 gestes de boisson et d'ivresse : réponse A du créateur aux commerces) ; pack d'origine non touché (0 fichier modifié). Contrôles fixés à l'avance : **4 témoins verts sur 8**. Analyse sans rien changer (`Tools/pnj/diagnostic_reciblage.py`, `Saved/Claude/PNJ/reciblage/diagnostic.json`) :
- deux rouges venaient de **mes critères**, pas du reciblage : la source elle-même ne les remplit pas (« mains levées » : mains 0,2 cm sous l'os de la tête dans la source, 2,4 cm dans la copie ; « se cacher » : bassin à 0,611 de sa hauteur debout dans la source **et** dans la copie) ;
- les écarts de position (4 à 6 % de la taille) viennent des **proportions** : au repos, les mains des deux mannequins sont déjà à 11 % de la taille l'une de l'autre (pose A différente) ; `spine_03` ne désigne pas le même os chez les deux (5 os de dos chez Manny, 3 chez le vieux mannequin) ;
- par segment (angle de direction, insensible aux proportions) : bras, cuisses, épaules **0°**, dos 0 à 3°, cou 4°, jambes 1 à 2°, **avant-bras 8 à 11°, constant dans chaque animation** : un décalage fixe du coude, pas une erreur qui suit le mouvement. Le recibleur fait par la fenêtre de l'éditeur suit les mêmes étapes (`IKRigEditor/Private/RetargetEditor/SRetargetAnimAssetsWindow.cpp` l.669-751 : opérations par défaut, chaînes au même nom, alignement automatique ; en plus : pieds gardés à plat, passe IK coupée, racine, os IK épinglés, sans effet sur l'avant-bras) ; le mode de rotation des chaînes y reste « Interpolated » (`Retargeter/RetargetOps/FKChainsOp.h` l.193-203). Piste si le créateur voit un coude faux : mode « One to One » pour les bras (mêmes 3 os des deux côtés), à mesurer avec ce même diagnostic, rien d'autre changé ;
- **photos** (`Saved/Claude/PNJ/photos/reactions`, 2 civils et Manny, 6 poses, 3 vues) : poses justes à l'œil ; planche `Saved/Claude/PNJ/planche_civils_07-11.jpg` ; jugement du créateur attendu.
**Leçon pour les contrôles suivants** : un critère se mesure sur la source **et** sur la copie (la source dit ce qui est juste) ; la fidélité du mouvement se lit en angles de segments, pas en positions (sensibles aux proportions).

**Contrôles, version 2 (08/11, fixés avant le reciblage d'IRAP, d'après la leçon du 07/11 ; `Tools/pnj/recibler_pack.py`)** : sur 6 animations témoins, 24 instants, la copie est comparée à l'animation d'origine : angle moyen entre les directions de chaque segment (bras, cuisses, jambes, dos, épaules) au plus 5° ; avant-bras au plus 12° (décalage fixe du coude, connu et accepté le 07/11) ; hauteur du bassin rapportée à sa hauteur debout : écart au plus 0,05 entre copie et source ; point le plus bas de la copie pas plus de 2 cm sous celui de la source, à l'échelle (rien sous le sol pour les poses couchées). Puis photos, comme avant.
**Piège du lot (08/11)** : avec `bOverwriteExistingFiles` vrai, `OverwriteExistingAssets` renomme et supprime des assets pendant le lot quand deux sources portent le même nom (`IKRigEditor/Private/RetargetEditor/IKRetargetBatchOperation.cpp` l.763-807), puis `RunBatchRetarget` lit un objet détruit (l.1003) : Unreal plante. Règle : vider le dossier de sortie, « écraser » coupé, comparer les noms rendus aux noms attendus (`Tools/pnj/recibler_pack.py`).

**Les accessoires** des employés (`BP_*_Mann` : verre, plat, balai…) sont accrochés à la main du vieux mannequin ; chez Manny, l'os `hand_r` existe mais il est orienté autrement : position à recaler (une seule fois, par accessoire), photo à l'appui. Choix des animations d'employés : session commerces.

## 8. Outils 3D : trellis.cpp et Pixal3D installés et comparés à TRELLIS.2 (08-09/12, session outils-3d)

08/12 : installation seule (arrêt à 98 % avant toute génération). 09/12 : comparaison faite, résultats et verdict au bloc « Résultats du 09/12 » plus bas.

**Installé** (rien dans le dépôt ; sources officielles seulement) :
- **trellis.cpp v0.8.1** (pwilkin, MIT) : `D:\Maestro\_outils\trellis_cpp\bin` (`trellis-cli.exe`, `trellis-server.exe`, CUDA 13, DLL fournies), source et outils `...\trellis_cpp\source`, poids GGUF `...\trellis_cpp\poids` (les 10 fichiers d'`ilintar/trellis2-gguf`, ~16,5 Go). **Trellis Studio** portable : `...\trellis_cpp\studio\trellis-studio.exe` (jonctions `runtime` → bin, `models` → poids) ; pas encore lancé.
- **Pixal3D** (TencentARC) : code `D:\Maestro\_outils\pixal3d\depot`, poids officiels `...\pixal3d\poids` (7 ckpts, sans les variantes multi-vues), NAF officiel `...\pixal3d\naf` (valeoai, Apache-2.0), MoGe-2 (`Ruicheng/moge-2-vitl`, MIT) dans `...\pixal3d\cache\hf`, venv `...\pixal3d\venv`.
- **Pixal3D en Python ne s'installe pas sous Windows** : `natten==0.21.0` (exigé par NAF, backend `cutlass-fna`) échoue à la compilation, cause exacte : la CMake de natten passe l'option GCC `-Wconversion` à MSVC → `cl : error D8021: argument numérique non valide '/Wconversion'` (VS 2019 14.29, CUDA 12.4 ; journal `D:\Maestro\_outils\comparaison_3d\natten.log`). Un seul essai, pas d'insistance.
- **Voie de repli prête** : trellis.cpp porte Pixal3D (`--model pixal3d`, NAF porté, écart 2,3e-6 au code d'origine selon `source/docs/pixal3d/README.md`). Les poids officiels de TencentARC et NAF ont été convertis ici avec `source/tools/convert.py` (5 fichiers `pixal3d_*.gguf` dans `...\trellis_cpp\poids`, ~11 Go). Seule différence : MoGe-2 (champ de vision) n'est pas porté ; `D:\Maestro\_outils\comparaison_3d\scripts\pixal3d_fov.py` le calcule en Python comme `inference.py` pour le passer en `--fov`.

**Licence de Pixal3D** (fichiers `LICENSE` et `NOTICE` lus) : **MIT** (code et poids, « Copyright (c) 2026 Tencent ») ; composants tiers sous leurs licences (TRELLIS.2, Direct3D-S2, MoGe : MIT ; dinov2 : Apache-2.0). **Usage dans un jeu vendu : permis** (garder la mention MIT). Réserves : la page du modèle porte `extra_gated_eu_disallowed` (accès refusé depuis l'UE sur Hugging Face — à vérifier pour un créateur en France, téléchargement passé ici sans compte) ; DINOv3 a sa propre licence (pas relue, déjà le cas pour TRELLIS.2) ; RMBG-2.0 (non commercial), appelé par le code d'origine, n'est jamais chargé (nos images ont leur transparence ; même parade que `trellis2_objet.py`).

**Constat important : TRELLIS.2 actuel ne se lance plus.** Le Python de base de son venv (`pyvenv.cfg` : `home = D:\Maestro\_outils\trellis\cache\python\cpython-3.11-windows-x86_64-none`) n'existe plus (`D:\Maestro\_outils\trellis` absent). Parade sans toucher à `trellis2` : `D:\Maestro\_outils\comparaison_3d\venv_trellis2` (Python 3.11.17 de uv + un `.pth` qui lit les paquets de `trellis2\venv`) ; imports de TRELLIS.2 vérifiés, génération non essayée.

**Prêt pour reprendre** (`D:\Maestro\_outils\comparaison_3d\scripts\`) : `comparer.sh trellis2|cpp|pixal3d` (3 civils, graine 42, mode 1024, 120 000 faces, texture 2048, PNG), `mesurer_gpu.py` (temps et pic de nvidia-smi moins le repos), `rendre.py` (Blender : triangles, face et 3/4, essayé sur le costume TRELLIS.2), `planche.py`. Civils choisis : 04 costume, 08 ouvrier, 12 qamis (entrées copiées dans `Saved/Claude/PNJ/comparaison_outils_3d/`) ; sorties TRELLIS.2 existantes (graine 42) : IoU 0,947 / 0,957 / 0,912, 2,8-3,1 Go (pic torch), 43-74 s chargement compris. Reprise : s'inscrire dans la file, `comparer.sh` ×3 (+ `pixal3d_fov.py` avant pixal3d), `choisir_graine.py` sur chaque dossier d'outil, rendus, planche, notes.

### Résultats du 09/12 (18 h 15 - 22 h)

Méthode : civils 04 (costume), 08 (ouvrier) et 12 (qamis), graine 42, mode 1024 (cascade 1024 pour trellis.cpp), image RGBA de la chaîne. Temps = processus entier (chargement compris). Mémoire = pic nvidia-smi moins le repos (`mesurer_gpu.py`) ; entre parenthèses, le pic interne de torch pour TRELLIS.2. Faces = triangles comptés dans Blender. Contrôle = `Tools/pnj/choisir_graine.py` (recouvrement ≥ 0,90 et IoU ≥ 0,85). Images de face et de 3/4 (Blender, Workbench) regardées : `Saved/Claude/PNJ/comparaison_outils_3d/planche_comparaison.jpg` et `zoom_visages_3outils.jpg`.

| | TRELLIS.2 (venv de secours) | trellis.cpp 0.8.1 | Pixal3D (par trellis.cpp) |
|---|---|---|---|
| Temps 04 / 08 / 12 | 93 / 90 / 87 s (chargement 52 s, calcul 19-22 s) | 74 / 128 / 79 s | 217 / 193 s / non fait |
| Mémoire au pic | 6,9 / 6,2 / 6,3 Go (torch : 3,1 / 2,8 / 2,8) | 3,3 / 11,3 / 3,5 Go | non fiable (+9,9 Go mesurés avec le jeu du créateur ouvert) |
| Faces | 118 944 / 119 137 / 116 632 (demandé : 120 000) | 282 624 / 269 636 / 292 660 (300 000 imposé) | 297 070 / 279 808 |
| Recouvrement / IoU | 98,5 / 0,947 ; 98,7 / 0,957 ; 96,5 / 0,912 | 98,3 / 0,942 ; 96,9 / 0,919 ; 96,6 / 0,901 | 96,1 / 0,886 ; 96,5 / 0,908 (largeur 0,92-0,94 de l'image) |
| Contrôle | 3/3 valides | 3/3 valides | 2/2 valides, après redressement |

Ce que j'ai vu sur les images :
- **TRELLIS.2** : formes justes. Couleurs ternies : costume noir au lieu de bleu, cravate brun sombre, gilet orange terne. Points rouges parasites sur la robe du qamis. Le keffieh est bien marqué.
- **trellis.cpp** : même modèle, formes presque identiques. Texture plus propre : aucun point parasite, cravate rouge, agal noir du qamis présent comme sur l'image. Yeux un peu trop clairs. Keffieh plus pâle que l'image.
- **Pixal3D** : couleurs les plus fidèles (costume bleu, gilet orange vif) et visages les mieux dessinés (yeux, nez). Mais :
  - la perspective (champ de vision estimé par MoGe-2 : 31°, 44°, 35°) rétrécit les bras : silhouette plus étroite de 6 à 8 %, IoU plus bas ;
  - le personnage sort **couché** (hauteur sur Y) : `scripts/redresser.py` le remet debout (rotation X +90°) ;
  - 2,5 à 3 fois plus lent.

**Notes sur 20** :
- **trellis.cpp 16/20** : même qualité de forme que TRELLIS.2, texture plus propre, un seul exécutable sans Python ni compilation, serveur HTTP pour l'automatiser, plus rapide pour 2 civils sur 3. Moins : la version 0.8.1 refuse `--faces` (300 000 faces imposées, à alléger dans `nettoyer.py`) et son pic de mémoire varie (11,3 Go sur l'ouvrier).
- **TRELLIS.2 15/20** : fiable et mesuré, 120 000 faces réglables. Moins : couleurs ternies, points parasites. Ne se lance plus que par le venv de secours (son Python de base a disparu), et il faut en plus `CC` = le `tcc.exe` fourni avec triton.
- **Pixal3D 14/20** : meilleures couleurs et meilleurs visages. Moins : silhouette déformée par la perspective, sort couché, lent. La version Python officielle ne s'installe pas sous Windows (natten). Qamis non fait, mémoire non mesurée proprement.

**Verdict** : **trellis.cpp devient l'outil des civils et des objets** : mêmes poids que TRELLIS.2, mêmes formes, texture plus propre, sans l'environnement Python fragile. On garde le mode 1024 et les 3 graines, et `choisir_graine.py` reste le contrôle. Pixal3D reste une option pour un civil « vedette » dont les couleurs comptent ; il faudrait d'abord régler sa caméra (champ de vision faible, presque orthographique, d'après nos images de face) avant de l'adopter. TRELLIS.2 Python reste en secours.

**Pas vérifié** :
- aucune sortie de trellis.cpp n'est passée par `nettoyer.py`, `poids_unreal.py` ni les photos dans Unreal ;
- les mesures de Pixal3D ont été faussées par le jeu du créateur, ouvert pendant les générations ;
- le Pixal3D du qamis n'a pas été fait (arrêt : le créateur jouait) ;
- Trellis Studio n'a pas été ouvert ;
- un seul tirage par outil (graine 42) ;
- la mesure de trellis.cpp sur le qamis a été refaite : au premier passage, 11 Go étaient déjà pris au départ (`premier_passage_cpp_fausse`).

Pièges notés :
- `--faces` est absent de la version 0.8.1 ;
- Pixal3D sort couché ;
- MoGe-2 exige `utils3d_moge` (installé dans le venv de Pixal3D) ;
- dans le venv de secours, triton ne trouve pas son compilateur (`CC` à fixer, fait dans `scripts/env.sh`).

### Décision du chef (10/12) : trellis.cpp pour les objets, pas pour les bâtiments

Suggestion du créateur : faire par TRELLIS tous les objets, structures et intérieurs du jeu.
- **Objets (oui)** : petits et moyens objets absents de ses packs (coffre, distributeur, caisse enregistreuse, mobilier de commissariat, butin). Chaîne : image dans le style de `STYLE.md` → trellis.cpp → nettoyage léger (voir « Budget » ci-dessous) → collision simple → Unreal (Nanite) → photo regardée. Trois choix notés sur 20 au créateur avant chaque lot (règle des assets).
- **Bâtiments et intérieurs (non)** : un générateur 3D à partir d'image sort un bloc d'une seule pièce, aux mesures approximatives, sans portes praticables ni murs droits : on ne peut ni y marcher proprement ni y faire passer les policiers IA. Les bâtiments restent faits par l'outil de la Ville Neuve et les kits des packs du créateur ; les intérieurs se meublent avec ses packs, complétés par des objets trellis.cpp.
- **Essai à faire** : 3 objets du commissariat (comptoir, casier d'armes, bureau), mesures (temps, faces après allègement, image de face et 3/4), note sur 20.

**Budget des objets (créateur, 10/12 : « léger et fluide, mais la meilleure combinaison possible », décidé par le chef)** — comme *Fortnite* sous Unreal 5 et les démos Nanite d'Epic : avec **Nanite**, le nombre de triangles d'un objet fixe coûte peu ; ce qui coûte, ce sont la **mémoire des textures**, le **nombre de matériaux** et les objets **qui bougent**.
- **Objets fixes (Nanite activé)** : on garde le détail. Petit objet ~**30 000** triangles, objet moyen (comptoir, bureau) ~**80 000**, grand objet de vitrine ~**150 000**. On n'enlève que le « bruit » de trellis.cpp (surfaces bosselées, morceaux flottants), pas les formes.
- **Objets qui bougent ou se ramassent** (butin, portes, objets physiques ; Nanite ne s'y prête pas) : **5 000 à 15 000** triangles, avec 3 niveaux de détail (LOD).
- **Textures** : 2048 px pour les objets de vitrine, 1024 px pour les autres, 512 px pour les petits ; **un seul matériau** par objet quand c'est possible ; un matériau de base partagé (style dessin animé de `STYLE.md`).
- **Contrôle** : chaque lot mesuré dans une rue chargée de la Ville Neuve (images par seconde, mémoire des textures) avant d'en faire d'autres.

### Essai de la chaîne d'objets : 3 meubles du commissariat (10/12, session Objets 3D)

Skills utilisés : `ue-assets` (revue des sorties générées : unités en cm, pivot au sol, Nanite, collision simple écrite à la main en `UCX_`, sRGB coupé sur les masques) ; `ue-mcp` (éditeur piloté par ses outils, enregistrement immédiat, carte d'essai non enregistrée) ; `ue-materials-rendering` (un matériau maître `M_ObjetStylise`, une instance par objet, drapeau Nanite).

**Chaîne** : image ChatGPT/Codex (`codex exec -m gpt-5.6-terra` : le modèle réglé par défaut est refusé) → transparence coupée à 200 → `Tools/objets3d/generer.sh` (trellis.cpp, 1024, graine 42, un seul tirage) → `Tools/objets3d/nettoyer_objet.py` → import par le MCP dans `/Game/Commissariat/Objets3D` → photos sur `Template_Default` (non enregistrée). Rien n'est posé dans une carte du jeu.

| | Comptoir `SM_PosteAccueil` | Casier `SM_CasierArmes` | Bureau `SM_BureauPolice` |
|---|---|---|---|
| Génération (chargement compris) | 132 s | 221 s | 258 s |
| Mémoire graphique au pic | 4,7 Go | 5,6 Go | 6,1 Go |
| Triangles bruts → gardés (Nanite) | 282 446 → 80 000 | 290 648 → 30 000 | 279 654 → 80 000 |
| Repli Nanite d'Unreal | 4 736 | 7 688 | 4 022 |
| Taille (L × P × H, cm) | 360 × 167 × 151 (plateau 94) | 90 × 83 × 200 | 200 × 94 × 139 (plateau 74) |
| Textures (couleur + rugosité/métal) | 2048 | 1024 | 1024 |
| Mémoire des textures (calculée, BC avec mips ; non mesurée) | ~8 Mo | ~1,4 Mo | ~1,4 Mo |
| **Note** | **14/20** | **17/20** | **17/20** |

**Vu sur les photos** (`Saved/Claude/Objets3D/planche_objets3d.jpg`) : style conforme (couleurs pleines, formes nettes, aucun texte ni marque), avant et côtés fidèles à l'image. **Comptoir** : l'arrière (côté agent), invisible sur l'image de départ, est inventé de travers (vide au milieu, deux pieds sans sens) ; bon seulement contre un mur ou à refaire avec une vue qui montre l'arrière. **Bureau** : touches du clavier molles. Un matériau par objet, collision en une boîte jusqu'au plateau (on tire par-dessus).

**Pas vérifié** : en jeu et en réseau (rien n'est posé) ; images par seconde et mémoire des textures dans une rue chargée ; l'arrière du casier et du bureau n'a pas été photographié ; les `.uasset` restent sur ce PC (quota LFS).

**Suite, 3 choix** (règle du créateur avant de créer d'autres objets) :
1. **18/20** : lot suivant d'objets vus surtout de face ou contre un mur (coffre, distributeur, caisse enregistreuse, armoires), avec cette chaîne telle quelle ; comptoir refait à partir d'une image vue du côté agent ou posé contre une cloison.
2. **15/20** : deux images par objet (avant et arrière) et essai du mode multi-vues pour les meubles visibles de tous côtés : à essayer d'abord, pas encore porté ni mesuré dans trellis.cpp.
3. **12/20** : ne prendre que le mobilier des packs du créateur et réserver trellis.cpp au butin : plus sûr de dos, mais style moins accordé.

**Verdict du créateur (10/12, transmis par le chef) : les 3 meubles ne sont pas validés** : trop simples, pas assez modernes ni affinés, taille non calée sur les PNJ. Les notes ci-dessus (14 à 17/20) et les 3 choix de suite sont caducs.
**Manqué** : il fallait lui montrer 3 exemples d'images à valider **avant** toute génération 3D.
**Reprise** : d'abord 3 images (plus modernes, plus détaillées) à son choix, puis tailles mesurées sur les PNJ, et seulement ensuite la chaîne `Tools/objets3d/`.
**État** : rien n'est posé dans la carte ; les assets de `Content/Commissariat/Objets3D/` et les sorties de `Saved/Claude/Objets3D/` restent en local, non effacés.

**Verdict du créateur (10/12, soir) sur les 3 meubles** : non validés : pas assez modernes ni affinés, taille non calée sur les PNJ. Règle ajoutée, **avant toute génération** : 3 images d'exemple différentes faites par ChatGPT (Codex CLI sur son PC), modernes et détaillées, avec un PNJ ou une mesure à côté pour l'échelle → planche au créateur, notes sur 20 → son choix → seulement ensuite trellis.cpp. Les 3 meubles actuels ne sont posés nulle part.

### 3 images à valider avant toute génération 3D : mobilier central du commissariat (11/12, session Objets 3D)

Skills utilisés : `ue-assets` (échelle en cm, pivot, une pièce à la fois pour le 3D généré).
Faites par ChatGPT (`codex exec -m gpt-5.6-terra`, consigne `Saved/Claude/Objets3D/choix/consigne.txt`), aucune génération 3D, aucune dépense. **Planche : `Saved/Claude/Objets3D/planche_choix_images.jpg`** (images seules : `Saved/Claude/Objets3D/choix/`). Chaque image : comptoir vu **du côté agent** (face publique et arrière visibles), 3 casiers d'armes, bureau, et **un PNJ de 180 cm** à côté.

**Échelle** : `Data/Joueur.csv` : capsule 2 × 90 = **180 cm**, yeux **165 cm**, rayon 34 cm (les civils sont de la même taille adulte). Repères demandés à l'image : comptoir ~105 cm (poitrine), bureau 75 cm, casiers 200 cm. Vérifié à l'œil sur la planche : comptoir à la poitrine, bureau à la hanche, casiers un peu plus hauts que le PNJ ; à re-mesurer au moment du 3D.

| | Parti pris | Note |
|---|---|---|
| **A** | Clair, civique : chêne pâle, stratifié blanc, alu, bande turquoise, casiers gris-vert perforés | **13/20** |
| **B** | Tactique sombre : acier anthracite, verre pare-balles, lumière ambre, casiers anguleux | **16/20** |
| **C** | Chaud premium : laque bleu marine, noyer, laiton, socle terrazzo, casiers vitrés avec armes | **18/20** |

- **A 13/20** : très propre et lisible, mais on dirait un bureau d'entreprise : loin du noir et or du jeu ; les casiers perforés demanderont des trous durs à générer.
- **B 16/20** : forme la plus forte et la plus lisible en jeu, bon arrière du comptoir ; mais tout est noir (peu de contraste en intérieur sombre) et la lumière ambre suppose un matériau émissif.
- **C 18/20** : colle à l'identité (marine, bois, or comme les menus), arrière du comptoir riche et cohérent, casiers qui racontent l'armurerie ; risque : beaucoup de détails fins (fusils, laiton) à simplifier avant 3D.

**Réserves franches** : les 3 images sont plus **réalistes que « dessin animé stylisé »** (STYLE.md §1) : elles guident la forme et les matières, le matériau maître devra aplatir les couleurs. Petits objets (plante, radios, téléphone, classeurs, fauteuil) à **ne pas** générer avec le meuble : modèles séparés ou packs. Le comptoir est un demi-cercle d'un seul bloc : le générer **seul, avec cette vue arrière**, à l'échelle (≈ 360 cm), pas sur la même image que les autres.
**Pas vérifié** : aucune mesure sur modèle 3D ; un seul tirage par style ; le détail du texte/logo : rien de lisible vu à l'œil, à recontrôler en zoom avant génération.
**Attendu** : le créateur choisit A, B ou C (ou mélange, ex. forme de B avec matières de C). Rien n'est généré avant.

### Reprise des 3 images (11/12) : « moins travaillé, plus fin, plus grand, comme ROB RUN en mieux »

Retour du créateur sur la 1re planche : trop chargée. Nouvelle consigne : `Saved/Claude/Objets3D/choix2/consigne.txt` ; planche `Saved/Claude/Objets3D/planche_choix_images_v2.jpg`. Formes épaisses et simples, plateaux fins, pieds minces, **plus aucun petit objet** (ni câbles, imprimante, plante, téléphone, classeurs, armes), ensemble qui remplit l'image. Les anciennes (A/B/C 13, 16, 18/20) sont caduques.
- **C2 marine et bois : 17/20** : le plus proche de l'identité (marine, bois, un filet or) ; lisible ; pieds un peu fins pour un comptoir.
- **B2 sombre : 15/20** : sobre, mais graphite + noyer sombre = peu de contraste en intérieur.
- **A2 clair : 14/20** : très lisible (bande turquoise), mais « bureau de mairie » : peu d'identité.
Vu : le comptoir en U est simple, avec l'arrière visible (écran, siège, 2 tiroirs) ; le bureau est petit à côté du comptoir (à recaler à 75 cm de haut) ; échelle PNJ 180 cm respectée à l'œil. Pas vérifié : mesures sur modèle 3D (aucun fait). Attendu : choix du créateur ; rien n'est généré.

### 3e série d'images (11/12) : « trop enfantin, trop petit face au PNJ, pas cohérent »

Retour du créateur sur la série 2 : style enfantin, meubles trop petits par rapport au PNJ, ensemble incohérent. Cause : PNJ à grosse tête agrandi au premier plan, meubles ronds « jouet ». Nouvelle consigne `Saved/Claude/Objets3D/choix3/consigne.txt` ; planche `Saved/Claude/Objets3D/planche_choix_images_v3.jpg`. Style adulte (finition *The Division* / *GTA Online*), PNJ aux proportions réelles (180 cm), **ligne du haut : vue de face sans perspective, tout sur le même sol et à la même échelle** ; ligne du bas : comptoir vu côté agent (arrière visible), casiers, bureau. Les séries 1 et 2 sont caduques.
Mesure sur la vue de face (pixels, PNJ = 180 cm) : **A** casiers 208, comptoir 107, bureau 81 ; **B** casiers 201, comptoir 109, bureau 83 ; **C** casiers 194, comptoir ~119 (socle de pierre compris), bureau ~88 (trop haut : à ramener à 75). Comptoir ≈ 460 cm de long sur A.
- **B3 sombre : 17/20** : le plus sérieux et le mieux proportionné, arrière du comptoir clair (tiroirs, étagère, 2 écrans) ; noir sur noir, la ligne ambre fait le contraste.
- **C3 marine et laiton : 16/20** : le plus proche du noir et or ; casiers étroits et un peu hauts de plateau, bureau trop haut ; panneaux à cadres plus « mobilier classique ».
- **A3 clair : 14/20** : propre et bien proportionné, mais le plus banal.
Réserves : le bas de chaque image n'est pas à la même échelle que le haut (PNJ plus grand au premier plan) : se fier à la **ligne du haut**. Pas de mesure sur modèle 3D. Attendu : choix du créateur ; rien n'est généré.

**VALIDÉ par le créateur (11/12) : style A (clair), image `Saved/Claude/Objets3D/choix3/A3_clair.png`.** Chêne pâle, corps blanc et gris clair, alu brossé, un filet turquoise, casiers gris-vert. Mesures de référence (PNJ 180 cm) : comptoir ≈ 460 × 80 cm, plateau à 107 cm, étagère arrière ≈ 125 cm ; bureau 160 cm, plateau 75 cm (la note A3 le donnait à 81 : à caler à 75) ; casiers 200 cm. Étape suivante (pas faite) : une image par objet depuis A3 (comptoir seul avec vue arrière, casier, bureau), puis `Tools/objets3d/` à l'échelle en cm. Je n'ai rien généré en 3D.

### Images par objet depuis le style A validé (11/12, « go » du créateur)

Faites par ChatGPT/Codex avec A3 en référence (`Saved/Claude/Objets3D/choix4/` : `comptoir_A.png`, `casier_A.png`, `bureau_A.png` ; planche `Saved/Claude/Objets3D/planche_objets_A.jpg`). Même matières et proportions que A3, un seul objet, sans PNJ ni petits objets.
- **Comptoir 17/20** : arrière bien dessiné (2 écrans, 2 blocs de tiroirs, étagères, placard central), rien d'inventé ; à générer **seul**. Petits défauts : fils d'écran visibles, une boîte de prise au plateau.
- **Casier 18/20** : net, simple, fidèle à A3 ; casier unique (le jeu en alignera 3).
- **Bureau 16/20** : fidèle ; l'écran paraît grand pour un plateau de 75 cm ; arrière du bureau non montré (on le posera contre un mur ou on le refera avec une vue arrière).
Pas vérifié : aucune mesure sur 3D. Attendu : accord du créateur sur ces 3 images, puis seulement trellis.cpp (`Tools/objets3d/`, échelle en cm : comptoir 460 × 80 × 107, casier 90 × 50 × 200, bureau 160 × 75 × 75).

### Génération 3D du style A (11/12, « ok lance » du créateur)

Chaîne : images `choix4/` → détourage (`Saved/Claude/Objets3D/choix4/detourer.py`, fond gris par remplissage) → `generer.sh` (trellis.cpp, 1024, graine 42, un tirage ; mesures 168 s bureau, ~220 s casier, ~110 s comptoir, pic mémoire graphique ~6,7 Go) → **`Tools/objets3d/retirer_dalle.py`** (nouveau : l'ombre de contact de l'image devenait une dalle plate au sol, 2 000 à 28 000 sommets, et faussait les tailles) → `nettoyer_objet.py` (nouveaux arguments optionnels `profondeur_m plateau_m` : recale la profondeur et la hauteur du plus grand plateau, car l'image en perspective trompe trellis). Sorties dans `Saved/Claude/Objets3D/A/<objet>/propre/` (FBX + 2 textures + aperçus).
| | Taille (L × P × H, cm) | Triangles | Textures | Note |
|---|---|---|---|---|
| Casier `SM_CasierArmes` | 90 × 58 × 200 | 30 000 | 1024 | 15/20 |
| Bureau `SM_BureauPolice` | 160 × 75 × 120 (écran compris) ; plateau 75 | 80 000 | 1024 | 15/20 |
| Comptoir `SM_PosteAccueil` | 460 × 80 × 127 ; plan de travail 76 | 80 000 | 2048 | 14/20 |
Regardé (`planche_3d.jpg`, `textures.jpg`) : formes fidèles aux images, couleurs et filet turquoise bons. **Casier : texture sortie trop sombre (92 contre 149 sur l'image), éclaircie ×1,6 à la main** (à refaire dans la chaîne). **Comptoir** : profondeur trompée par trellis (1,73 m brut), recalée à 80 cm par étirement non uniforme : les tiroirs paraissent un peu étirés, à juger en jeu ; l'arrière (étagères, 2 écrans) est présent mais flou sur les détails.
**Pas fait / pas vérifié** : import dans Unreal (éditeur fermé, MCP non joignable ; file Unreal libérée), collision `UCX_` regardée, photos dans Unreal, images par seconde, mémoire des textures ; les 3 objets ne sont posés dans aucune carte. Résultat un tirage unique.
