# TM3e — La casse des objets de la ville neuve

| Champ | Valeur |
| --- | --- |
| Statut | **Faite côté code (06/11, après-midi)** : 9 essais `HotPoint.TM3.*` verts (dont le réseau à 2 joueurs et la vraie carte) ; images par seconde mesurées. **Attendu : l'essai du créateur (note sur 20 et une phrase)** |
| Agent | Claude Code, ordinateur d'Ahrmad, session « casse » (lancée par la session PNJ), Opus 5.5 |
| Fiche mère | `TASKS/TM3-ville-neuve.md` (étape TM3e, jamais commencée avant le 06/11) |
| Réseau | Le serveur décide (qui casse quoi, quand ça revient) ; l'invité casse et ralentit tout de suite chez lui au même pas ; test réseau à 2 joueurs |
| Fichiers | `Source/HotPoint/VilleNeuve/Casse*` (code), `Source/HotPoint/VilleNeuve/Tests/Casse*` (essais), `Data/VilleNeuve/Cassables.csv` (réglages), cette fiche, une ligne par étape dans `TASKS/_JOURNAL_TM3.md` |
| Ne touche pas | Le code de la conduite (`Vehicles/`), `construire.py` (session carte-tm3), `Build.cs`, `Config/` |

## La demande du créateur (mot pour mot)

- 03/11 : « comme Forza Horizon 5 lorsqu'on fonce sur les arbres ou sur des poteaux cela nous ralentit, mais on n'est pas stoppé, on voit que c'est détruit » ; « pas que Forza, c'est pareil sur GTA 5 ».
- 05/11 : « il va y avoir des poubelles, des poteaux, des objets qui pourront être cassés lorsqu'on roulera dessus comme dans GTA 5 ou dans Forza Horizon ».
- 06/11 (règle) : se renseigner et choisir une méthode éprouvée **avant** de faire.

## Ce que font les jeux (recherche du 06/11 ; notes complètes et liens : `Saved/Claude/TM3/casse/recherche_casse_web.md`)

| Jeu | Ce qu'on sait | Source |
| --- | --- | --- |
| Forza Horizon 4, 5, 6 | Clôtures, murs, buissons, petits et moyens arbres cassent ; ils **coûtent un peu de vitesse sans arrêter**. Quelques objets restent solides (FH6 : cerisiers, temples) et arrêtent net. Les débris sont des objets physiques. Les objets ne vivent qu'autour de la voiture du joueur et reviennent à chaque tour. **Aucun chiffre publié** de perte de vitesse. | news.xbox.com (E3 2018, FH4) ; kotaku.com (FH6, Torben Ellert) ; forums.forza.net |
| GTA V | Lampadaires, panneaux, bornes = objets « fragments » : une force de rupture et une masse par morceau ; la casse dépend de la vitesse ; la presse note qu'on traverse un lampadaire **presque sans perdre de vitesse**. Un objet cassé revient quand la zone se recharge (on s'éloigne). **Aucun chiffre publié.** | docs.sollumz.org ; CodeWalker `Frag.cs` (format décodé, aucune valeur lue dans le jeu) ; citizenfx natives ; gamingbolt.com |
| Réseau (BeamMP, forums Unreal, Glenn Fiedler) | Seul **le déclenchement** se transmet ; chaque machine fait voler ses propres débris (pas identiques, sans importance) ; le joueur qui touche un objet le casse tout de suite chez lui. | forum.beammp.com ; forums.unrealengine.com ; gafferongames.com |
| Unreal (Epic) | Le schéma connu : on cache l'instance touchée et on lance à sa place un objet soumis à la physique. Les corps de collision de milliers d'instances coûtent cher (support Epic : « collision seulement de près ») ; Chaos Destruction demande un module que le projet n'a pas et se réplique mal. Liste des objets détruits : `FFastArraySerializer` (le plugin InstancedActors d'Epic fait pareil). | forums.unrealengine.com (EPS) ; dev.epicgames.com (FFastArraySerializer, InstancedActors) |

## Méthode retenue

1. **Les objets restent les instances posées par `construire.py`** (aucun changement de la carte). À l'ouverture d'une partie, chaque machine range les mêmes objets dans le même ordre (types et noms des maillages : `Cassables.csv` ; seulement les acteurs étiquetés « VilleNeuve », les autres cartes ne changent pas) dans une **grille de cases de 8 m**. Un poteau ou un arbre est un cercle au pied (rayon du tronc × échelle) ; un banc, une poubelle, un abribus : des cercles qui couvrent sa boîte.
2. **Aucun corps de collision pour les instances** (conseil d'Epic ; 40 000 objets) : le contact est calculé par notre code à **chaque pas de la physique** (60 par seconde), la boîte de la voiture balayée d'un pas au suivant contre les cercles proches, avec les hauteurs (un lampadaire sur un pont ne touche pas la voiture qui passe dessous). Rien n'est manqué à 400 km/h. La voiture ne cogne donc jamais l'objet : **pas de choc, pas de dégâts** (un petit objet ne casse pas le moteur, règle T02h).
3. **La perte de vitesse** est retirée au corps de la voiture dans le même pas : le plus petit d'un pourcentage et d'un plafond en km/h par type (`Cassables.csv`), puis un limiteur par voiture (une perte toutes les 0,3 s, 30 % de la vitesse par seconde au plus) : **ralenti, jamais arrêté**, même dans une forêt. Les jeux ne publient aucun chiffre : départ modéré (poteau 3 % / 6 km/h … platane 12 % / 25 km/h), réglé ensuite d'après la note du créateur.
4. **Le serveur décide** : il calcule toutes les voitures, casse, ralentit, et réplique la liste des objets cassés (acteur `AHotPointCasseReseau` toujours pertinent, liste à deltas `FFastArraySerializer` : un joueur qui arrive en cours de partie la reçoit). Il fait revenir un objet après `retour_s` (180 s) quand personne n'est à moins de 100 m.
5. **L'invité** calcule seulement la voiture qu'il conduit (il la prédit depuis T02t) : il casse et ralentit chez lui **au même pas que le serveur** (même grille, même CSV, même limiteur), donc sans correction de position. Notre calcul passe **avant** celui de la voiture dans chaque pas sur toutes les machines (les composants passent avant les acteurs : `PhysScene_Chaos.cpp`, `FAsyncPhysicsTickCallback::OnPreSimulate_Internal`). Un objet cassé chez lui que le serveur ne confirme pas en 2 s revient.
6. **On voit que c'est détruit** (façon GTA V) : l'objet disparaît de sa place (son instance rapetisse à presque rien **sur place** : le moteur la met à jour sans refaire l'arbre des instances, `HierarchicalInstancedStaticMesh.cpp`, `UpdateInstanceTransform`, cas « bDoInPlaceUpdate ») et un double, soumis à la physique, est lancé dans le sens de la voiture, vers son côté, en basculant, avec de petits éclats de sa couleur (façon Forza). Doubles et éclats : décor local (jamais répliqué), ne touchent que le sol et les murs, 40 et 120 au plus, à moins de 250 m de la caméra, 6 s puis ils rapetissent et disparaissent.
7. **Ce qui ne casse pas** : barrières des quais et barrières Vauban (elles retiennent les voitures au bord de l'eau), voitures garées (solides), immeubles, baigneurs et personnes allongées (des personnes), serviettes, poste de secours.

## En-têtes 5.8 vérifiés

- `Engine/Source/Runtime/Engine/Classes/Components/InstancedStaticMeshComponent.h` l. 338 (`GetInstanceTransform`), 375 (`UpdateInstanceTransform`), 435 (`GetInstanceCount`) ; `Private/HierarchicalInstancedStaticMesh.cpp` (`UpdateInstanceTransform` : mise à jour sur place quand la position ne change pas).
- `Classes/Components/ActorComponent.h` l. 407 (`bAsyncPhysicsTickEnabled`), 985 (`AsyncPhysicsTickComponent`) ; `Private/PhysicsEngine/Experimental/PhysScene_Chaos.cpp` l. 146-245 (composants puis acteurs, « RunOnFrozenGameThread »).
- `Classes/Components/PrimitiveComponent.h` l. 2349 (`GetBodyInstanceAsyncPhysicsTickHandle`) ; `Classes/PhysicsEngine/BodyInstance.h` l. 336.
- `Runtime/Net/Core/Classes/Net/Serialization/FastArraySerializer.h` (module NetCore, dépendance publique d'Engine : aucun module ajouté).
- `Classes/GameFramework/GameStateBase.h` l. 72 (`GetServerWorldTimeSeconds`) ; `Classes/GameFramework/Actor.h` l. 4624 (`SetNetUpdateFrequency`).

## Vérifications prévues

| Essai | Ce qu'il prouve |
| --- | --- |
| `HotPoint.TM3.Casse.Reglages` | `Cassables.csv` se lit sans erreur ; chaque type a un maillage ; pertes, plafonds, retours plausibles |
| `HotPoint.TM3.Casse.Perte` | min(%, plafond) ; limiteur (0,3 s ; 30 %/s) ; 100 objets d'affilée à 200 km/h : la voiture garde de la vitesse |
| `HotPoint.TM3.Casse.Contact` | boîte balayée contre cercle : choc de face, de côté, frôlé, manqué ; 400 km/h sans traverser ; objet sur un pont au-dessus ; cercles d'un banc |
| `HotPoint.TM3.Casse.Grille` | la grille rend tout ce qui est près, rien de loin |
| `HotPoint.TM3.Reseau` | 2 joueurs simulés (hôte + invité, 50 ms par sens, 1 % de pertes) : l'invité fonce à ~150-200 km/h dans 10 objets : tous cassés sur le serveur et chez lui, voiture ralentie mais jamais sous la moitié de sa vitesse, correction de l'invité ≤ 30 cm, aucun saut > 1 m ; objets revenus (retour forcé à 3 s) chez les deux ; un objet cassé par l'hôte disparaît chez l'invité |
| Images par seconde | `mesurer_fps.py` sur `L_VilleNeuve` (avant / après) et un passage qui casse une rangée d'objets |
| Essai du créateur | `Tools\Essayer_ville_neuve.bat` : note sur 20 et une phrase |

## Résultats (06/11, après-midi)

| Essai | Résultat |
| --- | --- |
| `HotPoint.TM3.Casse.Reglages`, `.Perte`, `.Contact`, `.Grille` | verts (100 objets d'affilée puis 20 s de forêt : jamais plus de 30 % de la vitesse perdus en une seconde) |
| `HotPoint.TM3.Reseau` (hôte + invité, 50 ms par sens, 1 % de pertes) | **vert** : 10/10 objets de l'invité cassés sur le serveur et chez lui (10 prédits, 10 confirmés, 0 non confirmé) ; 5/5 objets de la voiture du serveur vus cassés chez l'invité ; 247 km/h avant les objets, 163 au plus bas (66 % gardés, 10 lampadaires en 3 s) ; écart invité-serveur au même pas **6,9 cm** au plus (5,9 avant les objets), plus grand saut d'une image **5,9 cm** ; objets revenus chez les deux (retour forcé à 3 s). Bilan : `Saved/Claude/TM3/casse/reseau.txt` |
| `HotPoint.TM3.Casse.Ville` (vraie carte) | **vert** : **37 528 objets cassables** reconnus (31 148 arbres, 1 302 lampadaires, 1 972 potelets, 1 020 corbeilles, 361 bornes, 255 bancs…) ; rangée de 8 lampadaires fauchée à 120 km/h : 7 cassés, la voiture garde 112 km/h au plus bas et repart à 141 ; 29 doubles et 162 éclats lancés ; 30 sapins et 20 platanes cassés d'un coup sans erreur. Photos (éditeur) : `Saved/Claude/TM3/casse/ville_1.png`, `ville_2.png` |
| Images par seconde dans le jeu (3440 × 1440, `HotPoint.Casse.Essai quitter`) | à pied 58 (44 au pire 1 %, mise en route) ; en voiture avant le premier choc **69** (38) ; les 3 s où l'on fauche la rangée **71** (56) ; 30 sapins cassés d'un coup **73** (57) ; 20 platanes d'un coup **74** (50) : **casser ne coûte rien de visible**. `Saved/Claude/TM3/casse/fps_casse.txt` |
| Contrôle avant l'essai du créateur (06/11, 16 h 31, carte du tour 24, `HotPoint.Casse.Essai quitter`) | **26 582 objets cassables**, les 21 types du tableau présents (le décor a moins d'arbres qu'à midi) ; 6 objets fauchés au passage ; à pied **92** images/s (79 au pire 1 %), en voiture **100** (49), en fauchant **103** (62), 30 sapins d'un coup **107** (87), 20 platanes **108** (70). Journal : `Saved/Claude/TM3/casse/jeu_mesure_t24.log` |
| `mesurer_fps.py` (mesure habituelle de la carte, casse en service) | **76 images/s, 54 au pire 1 %** ; fil du jeu 2,7 ms, rendu 14 ms, carte graphique 11,3 ms : c'est le rendu de la carte qui limite (cible de la fiche mère : 90 et 60), pas la casse |

Écarts et pièges :
- `FFastArraySerializer` demande le module NetCore dans `HotPoint.Build.cs` (fichier partagé, édition des liens refusée sans lui) : remplacé par un **tableau répliqué** (Unreal n'envoie que les cases changées), 2 000 objets cassés à la fois au plus (au-delà, le plus ancien revient).
- Composant de pas de la physique : il doit être actif (`bAutoActivate`), sinon le moteur s'arrête (`PhysScene_Chaos.cpp`, check `IsActive`).
- **Éditeur complet + `Editor.AsyncStaticMeshCompilation=0`** : l'enregistrement des composants passe en parallèle et la boîte des voitures garées est créée hors du fil du jeu : plantage (`ShowFlags.cpp`, `IsInGameThread`). Le lanceur du jeu (`-game`) n'est pas touché ; l'essai de la ville se lance sans ce réglage et attend lui-même les maillages (`FAssetCompilingManager::FinishAllCompilation`).
- Images de l'éditeur pendant un essai : 1 par seconde (préparation des ombrages) : les images par seconde se mesurent dans le jeu.
- Premier essai sur la carte : un lampadaire lancé moins vite que la voiture était rattrapé et traversé ; les objets partent maintenant **un peu plus vite que la voiture et sur le côté** (`envol` 1,05 à 1,4, 30 à 50 % de côté), plafond 70 m/s.
- Matière `MI_VN_Beton` sans « utilisée avec des instances » (message du moteur au chargement) : signalé à la session carte.
- `HotPoint.TM3.Casse.Ville` rouge dans la suite complète de 16 h (fusion de `main`) : seul le seuil « plus de 30 000 objets » échouait, car la carte du tour 24 en a 26 582 ; tout le reste était vert. Le seuil dépendait des arbres du décor. Il est remplacé par « plus de 1 000 objets, et chaque type cassable du tableau posé sur la carte », ce qui attrape un modèle renommé. Compilé et relancé à 18 h 30 sur la carte du tour 27 : seuils des objets et des types **verts**, mais l'essai reste rouge sur un autre point. Seuls **6 lampadaires sur 8** ont été fauchés, contre 7 attendus (7 sur 8 à 16 h). Même rangée, mais la voiture arrive à 102 km/h au premier choc au lieu de 119 : la conduite a changé avec la fusion de `main`. Ses 8 pertes de vitesse, son plus bas à 98 km/h, ses 29 doubles et 161 éclats sont normaux. Cause probable : la rangée admet des lampadaires jusqu'à 1,5 m hors de la ligne, et la voiture, qui roule sans volant, en manque un ou deux si elle dévie un peu. À faire après l'essai du créateur, avec une méthode écrite d'abord : mesurer l'écart de chaque lampadaire à la trajectoire réelle, et n'attendre que ceux qui sont dans le couloir de la voiture.
  - **Cause réelle** (relecture du code, 06/11 soir) : `Casses` ne comptait pas les lampadaires de la rangée. Il comptait **tous les chocs des 3,2 s suivant le premier**, car le passage s'arrêtait à 3,2 s pour la mesure des images par seconde. Or la rangée fait 231 m, soit environ 8 s de route. Le « 7 sur 8 » de midi était donc un hasard de vitesse : à 119 km/h, la voiture parcourt 106 m en 3,2 s ; à 102 km/h, seulement 90 m, soit un lampadaire de moins. Après ce point, la voiture continuait de faucher en freinant (8 pertes pour 6 chocs comptés).
  - **Méthode de la correction** (essai seulement, le code du jeu ne change pas) :
    1. Le passage va jusqu'à 10 m après le dernier lampadaire, gaz tenu, avec 30 s au plus. La mesure des images des 3 s après le premier choc reste à part.
    2. La trajectoire réelle du centre de la voiture est relevée à chaque image.
    3. Pour chaque lampadaire de la rangée, on mesure son écart à cette trajectoire (distance d'un point à un segment, `FMath::PointDistToSegment`, `Core/Public/Math/UnrealMathUtility.h` l.2017). Le couloir de contact vaut la demi-largeur de la boîte de la voiture (`GetCorps()->GetScaledBoxExtent().Y`, la même boîte que la casse) plus le rayon du lampadaire (`Cassables.csv`), moins 20 cm de marge.
    4. La voiture penchée en lacet ne fait qu'élargir ce qu'elle balaie : un lampadaire dans le couloir doit donc être touché.
    5. À la fin, on regarde l'état de chaque lampadaire (`EstCasse`). On exige que tous ceux du couloir soient cassés, et que la voiture ait longé au moins la moitié de la rangée (sinon, l'essai le dit). Le détail par lampadaire (écart, cassé ou non) va dans `ville.txt`.
  - **Résultat** (06/11, 21 h 44, carte du tour 27) : **vert**.
    - Couloir de 0,87 m de chaque côté de la trajectoire (demi-largeur 0,92 m + rayon 0,15 m − 0,20 m).
    - Les 8 lampadaires sont dans le couloir (écart de 2 à 17 cm) et les **8 sont cassés**.
    - 13 objets cassés sur le passage ; 103 km/h au premier choc, 98 au plus bas, **144 au bout de la rangée** ; 35 doubles et 189 éclats.
    - Les 5 autres essais de la casse (`Reglages`, `Perte`, `Contact`, `Grille`, `Reseau`) sont verts eux aussi.
- **Compilation groupée** (unity build, 06/11 soir, signalée par la session d'origine) : `CasseMonde.cpp` et `HotPointVoiture.cpp` définissent tous les deux une fonction `EnVecteur(const Chaos::FVec3&)`. La mienne est dans `HotPointCassePrive`, appelée sous `using namespace` ; l'autre est dans un espace sans nom. Quand Unreal range les deux fichiers dans le même fichier groupé (le cas d'une compilation complète), l'appel devient ambigu (C2668).
  - Correction : la mienne s'appelle maintenant `VecteurCasse`.
  - Recherche des autres noms en commun : un petit programme lit tous les noms privés de mes 5 fichiers et les compare à ceux visibles au niveau d'un fichier ailleurs (espace sans nom, global, ou `using namespace` au niveau du fichier). Il n'a rien trouvé d'autre ; `Choc`, `Noter` et `PoserVoiture` ailleurs sont des fonctions membres, sans risque.
  - Contrôle : compilation de tout le module avec `-DisableAdaptiveUnity` (le regroupement d'une compilation complète, fichiers modifiés compris ; `TargetRules.cs` l.1875) : réussie.
  - Piège : sans cette option, Unreal compile à part les fichiers modifiés (« adaptive unity »). C'est pour ça que mes compilations du jour n'avaient jamais vu la collision. Le jeu (`HotPoint.Casse.Essai`, carte du tour 27, 18 h 29) casse normalement : en fauchant, **110** images/s (87 au pire 1 %) ; 30 sapins d'un coup **110** ; 20 platanes **112**.
- **`TM3.Reseau` rouge le 07/11 (saut de 160 cm)** : ce n'est pas un défaut.
  - Preuves : les recalages du réseau restent sous 14 cm. Tous les sauts de plus de 15 cm suivent une image longue du processus d'essai (25 à 59 ms ; hôte, invité et éditeur ensemble). Le rapport d'accrocs (`stat dumphitches`) y montre l'outil Mass de l'éditeur, l'interface et l'animation ; le code de HotPoint y compte peu.
  - Un saut vaut environ un pas de physique de déplacement : pas fixe de 1/60 s, soit 114 cm à 247 km/h. Le seuil de 100 cm était donc plus petit qu'un pas à pleine vitesse.
  - Correction, dans l'essai seulement : le seuil vaut pour les images régulières (l'image et les deux d'avant à moins de 1,35 fois la durée moyenne), où un recalage se verrait aussi. Les sauts après une image longue sont mesurés à part, et l'essai exige au moins 80 % d'images régulières.
  - Résultat : 2 passages verts. Sur les images régulières, 4,2 et 7,6 cm ; après une image longue, 110 et 66 cm ; 1 à 5 % d'images irrégulières.
- **Version livrée** (contrôle du 06/11, lecture de code) : deux choses ne partent pas seules dans le paquet, et la session d'origine (seule à modifier `Config/DefaultGame.ini`) les a reçues.
  - Les éclats chargent `/Engine/BasicShapes/Cube` et `BasicShapeMaterial` par leur chemin : il faut `+DirectoriesToAlwaysCook=(Path="/Engine/BasicShapes")`. Sans cette ligne, il n'y a pas d'éclats, mais pas de plantage.
  - `Cassables.csv` est lu sur le disque : il faut `+DirectoriesToAlwaysStageAsUFS=(Path="../Data")`. C'est pareil pour tous les CSV de `Data/` lus en jeu. Sans cette ligne, la casse se coupe toute seule (avertissement).

## Secousse de caméra au choc (07/11 : méthode écrite avant le code, validée par la coordinatrice)

But : une petite secousse quand on fauche un objet, plus forte quand le choc freine plus, comme dans *Forza Horizon 5* et *GTA V*. Elle ne touche ni `Vehicles/` ni la caméra 20/20 du créateur.

1. **Le serveur décide.** Quand le limiteur applique une perte de vitesse à une voiture (`PasPhysique`, serveur), la perte en km/h est gardée pour cette voiture. À l'image suivante (`Tick`, fil du jeu), si un joueur la conduit, le serveur appelle `APlayerController::ClientStartCameraShake(classe, échelle)` sur son contrôleur (`GameFramework/PlayerController.h` l.1087 ; appel vers ce client, non garanti, comme une sensation). Corps de l'appel : `PlayerCameraManager->StartCameraShake` (`PlayerController.cpp` l.4884).
   - Une secousse au plus par perte, donc au plus une toutes les 0,3 s (le limiteur).
   - Chez l'invité, elle arrive une demi-aller-retour après le choc (25 à 50 ms) ; chez l'hôte, tout de suite.
2. **Par-dessus la caméra, sans la changer.** Le gestionnaire de caméra applique ses « modificateurs » dans l'ordre de leur priorité.
   - La secousse passe par celui des secousses, priorité 127, posé d'office (`PlayerCameraManager.cpp` l.74).
   - La caméra 20/20 (`UHotPointCameraVoiture`) a aussi 127 ; ajoutée plus tard, elle se range devant (`AddCameraModifierToList` l.577, « <= »). Elle pose donc la vue, puis la secousse s'y ajoute.
   - Limite acceptée : dans les vues de remplacement du pack (touche C, `UHotPointCameraPack`, priorité 130, qui repose la vue en entier), la secousse ne se voit pas.
3. **La secousse elle-même** (mes fichiers `VilleNeuve/CasseSecousse.*`).
   - `UHotPointCasseSecousse` hérite de `UCameraShakeBase` ; un seul exemplaire à la fois, et un nouveau choc la relance au lieu de l'empiler.
   - Son motif `UHotPointCasseMotif` hérite de `UCameraShakePattern` (module Engine). Les motifs tout faits d'Epic sont dans l'extension EngineCameras, absente de `HotPoint.Build.cs`, qui est un fichier commun.
   - Pose du motif comme le fait Epic : `SetDefaultSubobjectClass<…>(TEXT("RootShakePattern"))`, vu dans `DefaultCameraShakeBase.cpp` l.10 ; le constructeur de base crée « RootShakePattern » (`CameraShakeBase.cpp` l.30).
   - Forme : une onde qui s'éteint vite. Hauteur de l'onde × (1 − t/durée)², sur le tangage, le roulis (fréquence × 1,37, décalée) et la hauteur. L'échelle reçue est appliquée par le moteur.
   - Calcul pur dans `HotPointCasseCalcul::Secousse`, essayé à part.
4. **Réglages** dans `Cassables.csv` (lignes `_secousse_*`) :

   | Réglage | Valeur |
   | --- | --- |
   | échelle | 1 (**0 coupe tout**) |
   | perte qui donne la secousse pleine | 15 km/h |
   | durée | 0,25 s |
   | fréquence | 16 Hz |
   | tangage | 0,5° |
   | roulis | 0,35° |
   | hauteur | 1,5 cm |

   Échelle envoyée = échelle × min(1, perte ÷ 15 km/h) : c'est le plafond. Les chiffres sont petits exprès ; le créateur les jugera à son essai de conduite.
5. **Essais.**
   - `HotPoint.TM3.Casse.Secousse` (calcul pur) : la secousse ne dépasse jamais ses hauteurs × échelle, et elle vaut 0 après sa durée et à l'échelle 0.
   - `HotPoint.TM3.Reseau` : le serveur envoie des secousses au contrôleur de l'invité, au plus une par perte, et la secousse démarre bien dans le monde de l'invité. Le compteur est tenu par monde dans le motif.
6. **Résultat** (07/11, 15 h 17) : compilation complète (`-DisableAdaptiveUnity`) réussie, et **7 essais verts** (`Casse.Contact`, `.Grille`, `.Perte`, `.Reglages`, `.Secousse`, `.Ville`, `TM3.Reseau`).
   - Réseau : le serveur a envoyé **10 secousses pour 13 pertes**. Les 3 pertes de la voiture sans joueur n'en ont pas reçu.
   - Les 10 secousses ont démarré chez l'invité, aucune chez l'hôte, et l'échelle n'a jamais dépassé 1.
   - Reste le jugement du créateur, à son essai de conduite dans la ville neuve.

## Vitres cassables (demande du créateur, 07/11 : « les vitres doivent être cassables »)

Décision de la coordinatrice :
- toutes les vitres cassent : tours vitrées, vitrines, fenêtres des rez-de-chaussée, abribus ;
- elles cassent aux balles, aux coups et aux chocs de voiture ;
- le serveur décide et l'état est répliqué ;
- une vitre cassée le reste, puis se répare comme le mobilier ;
- pas de fracture Chaos.

Méthode (07/11 ; à vérifier en 5.8 au moment du code, comme le reste de la fiche) :

1. **Un coup suffit**, sans étape « fêlée ».
   - Référence : *Payday 2* et *3*, où une balle brise une vitre ; *GTA V*, où un coup brise une vitrine (*The Jewel Store Job*).
   - Raison : c'est lisible tout de suite.
2. **Où sont les vitres.** Les fenêtres sont peintes dans les textures des façades (matière `M_VN_Vitres`, masque des vitres, `facades.py`), sans pièce 3D à elles.
   - La **session carte** exporte leurs rectangles au moment où elle peint les façades : `Data/VilleNeuve/Vitres.csv`, une ligne par vitre (centre, normale, largeur, hauteur, type TOUR, VITRINE ou RDC).
   - Les abribus cassent déjà comme mobilier : on garde leur ligne `ABRIBUS`.
3. **Dans la casse.** Chaque vitre devient un objet du catalogue : même liste répliquée, même empreinte, même retour (180 s, personne à moins de 100 m).
   - Dans la grille, une vitre est une suite de petits cercles le long de son bas, avec sa hauteur. C'est la méthode déjà faite pour les bancs (`CerclesBoite`).
   - Nouvelles lignes `VITRE_*` dans `Cassables.csv`, avec une perte de vitesse de 0 : c'est le mur qui arrête la voiture.
4. **Balles et coups.** Une fonction du serveur, `UHotPointCasseSousSysteme::FrapperVitre(point, direction, cause, auteur)`, casse la vitre dont le rectangle contient le point touché (à 30 cm près de la façade). Aucune collision n'est ajoutée.
   - Elle est appelée par le code du tir et des coups, après leur propre trace.
   - Un invité ne peut rien casser sans le serveur.
5. **L'image.**
   - La vitre cassée devient une plaque « verre brisé » posée sur la fenêtre (trou sombre, bords en éclats). C'est une instance d'un HISM, tirée d'une réserve de 2 000, comme la liste répliquée.
   - La texture et la matière seront faites par la session carte, qui fabrique déjà celles des façades.
   - Les éclats : tout de suite, mes petits morceaux, plats et bleu clair ; un effet Niagara de verre quand le créateur le fournira (« Impacts FX », déjà demandé, en a un).
6. **Bruit et crime** (décision de la piste, relayée le 07/11). Un bris de vitre est un bruit suspect : dans *Payday 3*, les gardes à environ 13 m viennent voir. La casse n'appelle pas la piste directement ; elle passe par le signal de crime commun.
   - Sur le serveur : `UHotPointEvenements::DiffuserCrime` (`Core/HotPointEvenements.h` l.89), avec `Acte = VITRE_BRISEE`, `Auteur` = le bandit, `Lieu` = la vitre, `Type = Coup`. L'acte décide de la chaleur ; les auteurs policiers sont écartés en aval, comme pour les tirs.
   - Seulement pour une **vitrine de commerce** (`VITRE_VITRINE`) brisée **à pied** par un joueur : au coude (E), ou par une balle tirée à pied à moins de 20 m. Le tir lui-même est déjà un crime (`ServeurTirer`).
   - Rien n'est envoyé pour une vitre cassée par une voiture, par une balle tirée de loin ou depuis une voiture (balle perdue), ni pour les autres vitres.
   - La ligne `VITRE_BRISEE` de `Data/ChaleurActes.csv` est à la piste : demandée dans le dossier de notes.
   - Le son de verre est dans les sons par matière déjà demandés.
7. **Une seule règle avec les intérieurs.** La vitrine de bijouterie (le « casse-vitrine » des intérieurs) suit les mêmes chiffres (ligne `VITRE_VITRINE`) et le même effet (fonction commune).
   - Son état reste dans l'acteur des intérieurs, répliqué.
   - Autre possibilité : elle entre dans le catalogue, si elle est posée au chargement à la même place sur toutes les machines.
8. **Essais prévus.**
   - Calcul pur : point dans le rectangle, devant ou derrière.
   - Réseau à 2 joueurs (50 ms, 1 % de pertes) : la balle de l'invité casse la vitre chez les deux ; une vitre cassée par l'invité seul, sans le serveur, est refusée.
   - Vraie carte : nombre de vitres, et images par seconde avec 500 vitres cassées.
9. **Ce qu'il faut des autres sessions** : la carte (`Vitres.csv` et la matière du verre brisé), le tir et les coups (appeler `FrapperVitre`), la piste (l'événement de bruit), les intérieurs (la règle commune).
10. **Précisions de la coordinatrice (07/11), lues dans le code.**
    - **Balles.** `UHotPointArmes::ServeurTirer` lance sa trace sur le monde par le canal `ECC_Visibility` (`Weapons/HotPointArmes.cpp` l.589). Il appelle `IHotPointCibleBalle::RecevoirBalle(…, Impact)` sur l'acteur touché, si l'arme a `degats_vehicule_pct > 0` (l.657-664, vrai pour toutes les armes à feu).
      - Donc l'acteur de la casse porte, pour les vitres intactes, un ISM de plaques fines à 2 cm devant la façade. Collision en requête seulement, qui bloque `ECC_Visibility` et ignore le reste : les voitures et les personnages passent par la grille comme avant.
      - Cet acteur implémente `IHotPointCibleBalle`. `Impact.Item` donne l'instance, donc la vitre, et le serveur la casse.
      - La balle s'arrête sur la vitre. La plaque d'une vitre cassée est réduite (comme le mobilier), donc le tir suivant passe. Une balle qui traverse le verre : plus tard, à demander à Ibrahim, par la coordinatrice.
      - Pour J2.
    - **Coups.** Le couteau et les poings ne visent que les personnages (`ECC_Pawn`, l.468). La vitre se casse donc par l'interaction E, maintenue 1 s (« E maintenu — Casser la vitre », coude ou crosse, comme *Payday 2*), avec `IHotPointInteractif` (`Player/HotPointInteractif.h`, de la session fouille, prévenue).
      - Piège lu dans `AHotPointPersonnage::TrouverCibleInteraction` (l.531-590) : la cible se choisit par la boîte de tout l'acteur. Un acteur qui porterait toutes les vitres de la ville serait « à portée » partout.
      - Donc, sur le serveur, un petit acteur répliqué par joueur à pied (`AHotPointVitreProche`, visible de son seul joueur) se pose à 5 cm devant la vitre intacte la plus proche, à moins de 2 m. C'est lui qui répond à E ; ailleurs, il est caché.
      - Conseils de la fouille (07/11, tirés de son lot 2), à respecter :
        - l'acteur est posé par le serveur et répliqué, car la cible voyage dans `ServeurDebutInteraction` ;
        - il n'est envoyé qu'à son joueur (`bOnlyRelevantToOwner`) ;
        - sa collision est en requête seule, sans blocage, à 2 cm devant la façade (le trajet de vue ignore la cible, pas la façade) ;
        - **jamais déplacé pendant un maintien** (`GetCibleMaintenue()` == lui) : sinon le maintien est coupé (« ELOIGNE ») ou vise une autre vitre ;
        - s'il est créé pendant le chargement de la carte : `bNetLoadOnClient = false`, sinon il n'arrive jamais chez les invités (`Level.cpp` l.3663-3714 ; même correction chez la fouille, commit 4fa7974).
    - **Fait le 07/11 au soir** (code : `VilleNeuve/CasseVitres.*`, et les vitres dans `CasseMonde`, `CasseCalcul` et `Cassables.csv`) :
      - 27 563 vitres de la carte au catalogue (18 894 de tours, 6 019 de rez-de-chaussée, 2 650 vitrines), après le mobilier : 54 143 objets en tout. Lignes `VITRE_TOUR`, `VITRE_RDC` et `VITRE_VITRINE` (forme `vitre`, aucune perte de vitesse, éclats bleu clair, retour 180 s).
      - Collision des balles sur le serveur seulement : un ISM invisible de plaques de 2 cm, qui ne bloque que `ECC_Visibility`. Plaques de verre brisé sur toutes les machines, tirées d'une réserve. Le modèle `SM_VN_Mob_Verre_brise` de la carte n'est pas encore dans Unreal : en attendant, un cube sombre aplati.
      - Coupure pour mesurer : `-dpcvars=HotPoint.Casse.Vitres=0`.
      - Essais : `HotPoint.TM3.Casse.Vitres` (calcul pur et vrai fichier) **vert**. `HotPoint.TM3.Vitres.Reseau` : tous ses contrôles passent :
        - même catalogue sur les deux machines ;
        - la balle s'arrête sur la vitre, et la suivante passe jusqu'au mur ;
        - l'invité voit les 4 vitres cassées en 0,1 s ;
        - sa cible de E n'existe que chez lui et vise W2 ;
        - un invité seul ne casse rien ;
        - 2 crimes : la vitrine à 6 m et le coude, aucun pour le rez-de-chaussée ni de loin ;
        - retour au bout de 3,6 s, et la balle s'arrête de nouveau.
        Il reste **rouge** pour une seule raison : la chaleur ne connaît pas encore l'acte `VITRE_BRISEE` (« Ligne introuvable dans Data/ChaleurActes.csv »). La ligne est à la piste, demandée.
      - Images par seconde dans le jeu (même carte, A/B coupé par `HotPoint.Casse.Vitres`) : au repos 39 sans les vitres, 40 avec. En fauchant : 39 sans, 48 avec. 500 vitres cassées d'un coup : 45 en moyenne, 20 au pire 1 % (l'accroc de l'instant où elles cassent toutes).
        Les vitres ne coûtent rien de visible. La baisse générale depuis 18 h 29 (110 images/s) vient d'ailleurs : un programme « ROB RUN » prenait beaucoup de processeur pendant la mesure.
      - Version livrée : le modèle de verre brisé est chargé par son chemin. Comme aucun objet de la carte ne le cite, il faut qu'il soit cuit (`/Game/VilleNeuve/Modeles`, ou un exemplaire posé par la carte) : à voir avec la coordinatrice, qui seule modifie `DefaultGame.ini`.
    - **Format de `Data/VilleNeuve/Vitres.csv`** (session carte), une ligne par vitre : `x_cm,y_cm,z_cm` (centre de la vitre), `nx,ny` (normale horizontale, vers la rue), `largeur_cm,hauteur_cm`, `type` (`VITRE_TOUR`, `VITRE_VITRINE`, `VITRE_RDC`).

## Laissé de côté : décisions prises (07/11, règle du créateur « Décider soi-même »)

- **Solides à pied** (la fiche mère le prévoyait) : **décidé, oui**.
  - Ce qu'on fait : on ne traverse plus un lampadaire, une poubelle ou un banc à pied, comme dans *GTA V* ou *Watch Dogs 2* (en voiture, ils cassent toujours).
  - Méthode (à écrire en détail avant de coder) : pas de collision sur les 26 000 objets (trop coûteux, conseil d'Epic). La casse pose elle-même des formes simples, cylindre pour un poteau et boîte pour le reste, seulement autour de chaque joueur à pied (environ 15 m), tirées d'une réserve. Chaque machine les pose chez elle, puisque le pas du personnage est prédit des deux côtés. `construire.py` (session carte) ne change pas.
  - Quand : après l'essai du créateur, pour ne pas changer ce qu'il va juger. **Revu le 08/11** : ça ne change rien en voiture (les formes ne bloquent que les personnages), donc c'est fait maintenant.
  - **Méthode détaillée (08/11)** :
    1. **Qui.** Le serveur entoure chaque joueur à pied ; un invité, seulement son propre personnage (son pas est prédit chez lui, puis vérifié par le serveur). Les personnages des autres joueurs ne sont que montrés : rien à faire pour eux. Les policiers IA et les civils marchent sur la navigation, qui ignore le mobilier : pas de formes pour eux, sinon ils resteraient bloqués.
    2. **Quoi.** Toutes les 0,2 s, les objets intacts à moins de 12 m (`_solide_rayon_m`) de ce personnage, cherchés dans la grille. Un poteau devient une boîte de son rayon, de toute sa hauteur. Un objet « boîte » reçoit la boîte de son maillage, à sa place et à son échelle. Les vitres sont exclues : le mur est déjà solide.
    3. **Comment.** Une réserve de boîtes (`UBoxComponent`, au plus `_solide_max` = 256 par machine), sur l'acteur local de la casse. Elles ne bloquent que `ECC_Pawn`, le canal des personnages, et ignorent tout le reste : la voiture casse toujours l'objet, et les balles et la caméra ne changent pas. Une boîte n'est déplacée que si son objet change. Un objet cassé perd sa boîte tout de suite.
    4. **Pas de piège au retour.** Un objet ne revient que si aucun joueur n'est à moins de 100 m (règle du 08/11) ; personne ne peut donc se retrouver coincé dedans.
    5. **Essais.** Réseau à 2 joueurs (50 ms, 1 % de pertes) : l'invité marche vers un lampadaire ; il s'arrête devant, chez lui comme sur le serveur, sans le traverser, et sans gros recalage. Puis une voiture du serveur fauche ce lampadaire, et la boîte disparaît.
- **Secousse de caméra au choc** : **décidé, oui**, petite et proportionnelle à la perte de vitesse. *Forza Horizon 5* et *GTA V* en font une légère quand on fauche un objet. C'est le code de la caméra de la voiture (`Vehicles/`, pas à moi) : signalé à la coordinatrice. La casse lui fournira la perte de chaque choc.
- **Sons de casse : méthode (08/11)**, avec le pack fourni par le créateur, `/Game/Crash_and_Smash-Designed/cues` : 50 « Cue » par matière (verre, bois, métal, plastique, pierre). Catalogue de la session ressources : `Saved/Claude/Ressources/Packs_0811/Crash_and_Smash-Designed.md`. Le pack est hors Git, comme les autres packs du créateur.
  1. Nouvelle colonne `son` dans `Cassables.csv` : la famille de sons du type.
     - bois : arbres, bancs, terrasses, transats, parasols ;
     - métal : lampadaires, feux, panneaux, potelets, bornes ;
     - plastique : corbeilles, conteneurs, scooters ;
     - pierre : blocs, jardinières ;
     - verre : abribus, vitres.
     Les sons d'effondrement (100) ne servent pas : rien de ce qui casse dans la rue ne s'effondre.
  2. Au début de la partie, chaque machine qui a un son (pas un serveur sans écran) charge 8 variantes par famille, réparties de 001 à 050 (`_son_variantes`). C'est assez pour ne pas entendre de répétition, et ça garde peu de mémoire.
  3. Un son par objet cassé, joué là où il casse, quand ses débris partent (près de la caméra) : `UGameplayStatics::PlaySoundAtLocation` (`Kismet/GameplayStatics.h` l.734).
     - Variante tirée au hasard, hauteur de son ±8 %.
     - Volume selon la vitesse du choc : de 0,4 à 1 entre 0 et 30 m/s.
     - Atténuation propre à la casse : sphère pleine sur 5 m, puis baisse jusqu'à `_son_distance_m` (60 m) ; `USoundAttenuation`, `Sound/SoundAttenuation.h` l.154-158 et `Engine/Attenuation.h` l.68-95.
     - Au plus `_son_simultanes` (6) sons de casse à la fois, les plus faibles coupés : `USoundConcurrency`, `MaxCount` l.89, `StopQuietest` l.51. Les 30 sapins d'un coup ne font donc pas 30 sons.
  4. Le son reste local à chaque machine (comme les débris), donc rien de plus ne passe par le réseau, à 15 joueurs comme à deux.
  5. Version livrée : les Cue sont chargés par leur chemin, il faut les cuire. C'est à demander à la coordinatrice : le dossier `cues` avec ses sons fait 432 Mo ; mieux vaut ne cuire que les variantes utilisées.
  6. **Fait le 08/11** : 40 sons chargés (8 variantes × 5 familles). Dans `HotPoint.TM3.Reseau`, l'invité joue 15 sons pour 15 objets cassés près de lui. Les 10 essais de la casse sont verts, dont `TM3.Vitres.Reseau` maintenant que la piste a ajouté `VITRE_BRISEE` : 2 crimes, retour au bout de 3,9 s.
  7. **Décision du 08/11 (retour des objets)** : seuls les **joueurs** à moins de 100 m empêchent un objet de revenir ; les policiers IA et les civils ne comptent pas. Avant cela, la police IA venue après un crime « vitre brisée » empêchait tout retour. Référence : *GTA V*, où un objet revient hors de la vue des joueurs.
- **Son de choc** : **décidé**, un son par matière, joué chez chaque joueur près du choc. Provisoire pour le métal : les 3 sons `SW_Impact_*` de MyProject2, à migrer au prochain créneau d'Unreal. Le définitif viendra des fichiers fournis par le créateur : c'est lui qui décide d'un achat ou d'un téléchargement.
  - **Demandé au créateur le 06/11 au soir** (sa règle : un seul fichier, `Bureau\POINT CHAUD - Demandes d'assets\DEMANDES-ASSETS.txt`, partie « casse-objets », 3 propositions par objet, prix lus sur Fab).
  - Sons par matière : « 384 Game SFX » (17,80 € HT), « Impacts & Breaks SFX Pack - Vol. 1 » (8,89 € HT), « Impact Sounds » de Kenney (gratuit, CC0).
  - Effet de poussière et de morceaux (Niagara) : « Niagara Examples Pack » d'Epic (gratuit), « Impacts FX » (11,56 € HT), « Destruction VFX » (35,61 € HT).
  - En attendant : les 3 sons `SW_Impact_*` de MyProject2 (dans `D:\Hot Point\Assette`) peuvent servir pour le métal.
  - Quand le créateur aura fourni les fichiers : un son par matière (colonne à ajouter au tableau `Cassables.csv`), joué chez chaque joueur près du choc, sans passer par le serveur.
- **Jet d'eau de la borne d'incendie** (07/11 au soir, « pour aller plus loin ») : **décidé, oui**, comme dans *GTA V* et *Watch Dogs 2*, où la borne fauchée crache un jet.
  - L'eau jaillit 30 s du pied de la borne, puis s'arrête. Elle sert au décor seulement : pas de poussée sur les voitures ni sur les gens, donc rien à faire passer par le serveur. Chaque machine la lance quand elle voit la borne cassée.
  - Le bruit d'eau sera fabriqué par nous (bruit filtré, comme le son calculé du moteur).
  - L'effet est demandé au créateur dans `DEMANDES-ASSETS.txt` : « Realistic Water VFX » (49,32 € HT, effet de borne tout fait), « Game Ready Water Splash Fx Pack » (18,82 € HT), ou le modèle « Fountain » livré avec Niagara (gratuit, rien à fournir).
  - Ce sera fait avec les solides à pied, après l'essai du créateur.
- **Petit dégât à la voiture** (0,2 à 1 % de `vie_max` prévus par la fiche mère) : **décidé, non**. Le mobilier de rue n'abîme jamais le moteur, comme les objets cassables de *Forza Horizon 5*, qui ne comptent pas dans les dégâts ; dans *GTA V*, un poteau ne casse pas le moteur non plus. Raison : la règle « moteur cassé » reste réservée aux vrais chocs (murs, voitures, tirs). Faucher une rangée de poteaux pour fuir ne doit pas se payer en panne. Des rayures seulement visibles regarderaient la conduite. Piste pour l'aspect (06/11 soir, packs du créateur, inventaire `Saved/Claude/Ressources/ASSETTE-inventaire.md`) : matières de tôle froissée et de casse (`CrumpleCarMetal_*`, `*_Fractured`) dans le projet à part MyProject2, à n'ouvrir qu'avec l'Unreal libre. C'est plutôt l'affaire de la conduite. Les vitres et stores cassés de `Content/QAPoliceStation` vont aux vitrines des intérieurs (TM3i), pas au mobilier de rue.
