# Les voitures du dossier MODELES_3D : ce que font les jeux appréciés, et comment les mettre dans le jeu (06/11)

> Étude de la session **voitures-3d** (fiche `TASKS/TC1-voitures-3d.md`), écrite le 06/11/2026 au soir, sans Unreal. Demandes du créateur, mot pour mot : « C:\Users\Ahramd\Desktop\MODELES_3D ici aussi nous avons énormément de voitures qui peuvent être utilisées par une session à part qui a les mêmes ordres et règles que les assets » ; à son essai de la ville neuve : « la carrosserie des voitures sont trop moches, pas assez détaillées (en tout cas celle que j'ai conduite) ».
>
> Règle des assets du créateur : on les utilise, on les sépare, on les déforme ; aucune recherche de provenance, aucun readme, licence ni journal lu. Seuls les fichiers techniques qui décrivent le contenu (matières, pièces, peintures) ont servi. Contrôle `AGENTS.md` §7 fait sur les 16 760 noms de fichiers.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

| Règle | Où | Conséquence pour les carrosseries |
| --- | --- | --- |
| Conduite des voitures | `GAME_DESIGN.md`, `PRODUCTION.md` | Les véhicules peuvent partager une conduite ou disposer de comportements distincts ; les modèles et réglages sont choisis selon les besoins du jeu |
| 20 carrosseries : 10 de police, 10 de bandits, taille proche | GD §6 « Véhicules » (l.198) | Les 20 voitures sont déjà choisies par le créateur (`D:\Maestro\Selection_Voitures\Top20\top20.csv`, colonne `fichier_3d`) : **toutes les 20 sont dans MODELES_3D** |
| Moteur cassé : l'état se voit avant la panne (fumée, vitres cassées, carrosserie abîmée) | GD §6 (l.199-200), fiche T02h | Vitres, portes, capot et pare-chocs doivent être des morceaux à part |
| Le serveur décide | `CLAUDE.md`, GD §12 | Le serveur choisit la carrosserie (`CarrosserieChoisie`, déjà répliqué, `HotPointVoiture.h:385`) ; rien de visuel sur un serveur dédié |
| Marques, logos et noms réels ou fictifs autorisés | GD §13, `STYLE.md` §3 | Choix libre selon le modèle et la direction artistique |
| Couleurs des camps : bleu police #1F4FB8, orange bandits #F26A1B ; pas de grandes surfaces bleues ou orange vives hors police | `STYLE.md` §4 | Voitures des bandits et de la circulation : peintures d'usine sans bleu vif ni orange vif |
| 15 joueurs, circulation légère, images par seconde tenues | `CLAUDE.md`, GD §6 | Budget de triangles et de matières à fixer (§5) ; 3 569 voitures garées sur la ville neuve (`Data/VilleNeuve/VoituresGarees_VilleNeuve.csv`) |

**À décider par le créateur** (questions de la fiche TC1) : l'allure des voitures des bandits (d'origine ou préparées), les livrées de la police, les modèles de la circulation et des voitures garées, les sons de moteur, les plaques, le rangement des fichiers lourds (Git LFS ou hors Git).

## 2. Ce que contient MODELES_3D (inventaire du 06/11)

Outil : `Tools/voitures_3d/inventaire.py` (lit l'en-tête des `.glb`, `.wav` et `.png`, ne modifie rien). Résultats : `Data/Voitures3D/Inventaire_Vehicules.csv` (une ligne par voiture), `Data/Voitures3D/Inventaire_Resume.md` ; listes complètes des 3 470 pièces et 7 584 sons dans `Saved/Claude/TC1/` (hors Git).

| Dossier | Contenu | Ce qu'on en retient |
| --- | --- | --- |
| `Vehicules/` | 79 voitures `.glb` (775 Mo), plus les textures de `TEXTURES/` qu'elles appellent par un chemin relatif (`../TEXTURES/Vehicles/<voiture>/...`, aucune absente) | **Voitures détaillées** (57) : 177 000 à 527 000 triangles, 20 à 36 matières, 24 à 48 textures de 2048 px (deux en 4096), 25 à 80 Mo de textures chacune. **Voitures légères** (14) : 21 000 à 120 000 triangles, 3 à 10 matières, 3 à 9 textures |
| Pièces séparées des voitures détaillées | Nœuds nommés de la même façon partout : `WHEEL_*` (jante, pneu, disque), `DOOR_L/R` (avec vitre, rétroviseur, panneau intérieur), `HOOD`, `TRUNK`, `FRONT/REAR_BUMPER`, `FRONT/REAR_FENDERS`, `HEADLIGHTS`, `TAILLIGHTS`, `REAR_SPOILER`, `INTERIOR_HQ`, `STEERING_WHEEL_HQ`, aiguilles du tableau de bord | Portes, capot, pare-chocs, vitres et roues peuvent être des morceaux à part : c'est ce qu'il faut pour les dégâts visibles (T02h) et la casse |
| Les 20 voitures choisies | Empattement du modèle = empattement de sa voiture du paquet à 0,4 % près (19 sur 20) ; la 20e (`GT_Coupe_A` sur `RoebuckStriker`) à 1,1 % | **Échelle 1** : la caisse tombe sur les roues de la conduite sans être étirée. La voie diffère parfois (−10 % à +25 %) : seules les roues visibles se placent d'après le modèle, la physique garde les siennes |
| `Police/` | La voiture de police du dossier (`Vehicule_Police_Import.glb` = `Toyota_Crown_Police.glb`, 110 000 triangles) et un gyrophare seul (1 364 triangles) | **Une seule voiture de police** dans le dossier. Sa rampe lumineuse (nœuds `POLICE_BEACON_LEFT/RIGHT`) se détache et se pose sur les 10 voitures de police (essai fait, planche C) ; sa texture de rampe ne porte aucun texte |
| `Pieces/` | 3 470 pièces `.glb` (1,8 Go) rangées par voiture et par catégorie : pare-chocs, ailes, capots, ailerons, bas de caisse, rétroviseurs, sièges ; dans `Common/` : 531 jantes, 296 pneus, 14 échappements, 19 pommeaux, 9 volants | Les pièces sont **déjà à leur place** dans le repère de leur voiture (mesuré : pare-chocs avant du S15 à 1 cm près) : on cache la pièce d'origine, on pose la nouvelle. 330 fichiers portent un nom de logo ou de marque (`Badges/`, `Stickers/`) : jamais utilisés. 39 fichiers d'essai (`test`, `KOPIA`) : écartés |
| `Peintures/` | `couleurs.csv` : 512 peintures d'usine (couleur sRGB, métal, vernis, paillettes) pour 60 voitures ; 3 voitures repeintes d'exemple | Les couleurs « d'origine » que le créateur aime (préférence du 21/10) existent pour 19 des 20 voitures (seule l'Embrun Masque, de la police, n'en a pas) |
| `Echappements/` | 18 sorties d'échappement | Pour la flamme du turbo (T02q) et la version préparée |
| `TEXTURES/` | 1 636 images (1,8 Go), dont 1 500 sous `Vehicles/` | Textures des voitures ; 120 textures lumineuses (`_emissive`) |
| `SONS_VEHICULE/` | 7 584 sons `.wav` (1 Go, 182 min) : moteur (30 moteurs enregistrés **régime par régime**, en charge et sans charge, intérieur et extérieur), échappement (9 jeux), turbo et nitro, pétarades, embrayage, freins, dérapages, chocs, surfaces, portes, klaxons, pluie dans l'habitacle | Le son de moteur à couches par régime est la méthode des jeux de course (§3.5) ; 97 % des sons sont en 44,1 kHz mono 16 bits |

**Points techniques relevés à l'inventaire** (vérifiés au rendu dans Blender, `Saved/Claude/TC1/essai/`) :

- **Normales du fichier inutilisables** : avec elles, toute la voiture sort noire ; recalculées, elle s'éclaire (essai `n_all.png` : telles quelles, effacées, retournées). Dans Unreal : `bRecomputeNormals` vrai à l'import (`InterchangeGenericAssetsPipelineSharedSettings.h:127`), à contrôler à la première voiture.
- **Logos** (gardés tels quels : décision du créateur du 06/11, « c'est des logos inventés » ; seules les plaques en matière à part sont remplacées) : sur les plaques (matières `*licence*`, `*plate*`), en petits objets (`*emblem*`, `*badge*`) et **peints dans certaines textures** (calandre, volant, jantes, logos de jantes `MI_400Z_wheel_logo`, textures `T_*_Logo_*`, `T_R35_Decals`). Les deux premiers se retirent par la matière ; les logos peints se retouchent sur une copie de la texture dans le projet (permis : « déformer »). Liste par voiture : colonne `logos_a_cacher` de l'inventaire, complétée à l'œil sur chaque rendu.
- **Repère** : glTF, Y vers le haut, l'avant vers +Z (−Y après l'import dans Blender) ; en Unreal, X vers l'avant comme `DVK_CarGeometry.csv`.

## 3. Ce que font les jeux appréciés

Recherche du 06/11 au soir (un agent de recherche, sources ouvertes). Les éditeurs publient peu de chiffres : ceux de GTA V viennent de la documentation des moddeurs, ceux de Forza de modèles extraits ou convertis par des fans. « Non trouvé » quand aucune source sérieuse n'a été trouvée.

### 3.1 Triangles et niveaux de détail

| Jeu | Chiffre ou méthode | Source |
| --- | --- | --- |
| GTA V, voitures d'origine | Niveau 0 : 60 000 à 120 000 triangles, dans un fichier à part chargé seulement de près ; niveau 1 : 20 à 30 000 ; niveau 2 : 10 à 15 000 ; niveau 3 : 5 à 10 000 ; niveau 4 : 500 à 1 000. Bascules vers 15, 30, 60-70 et 120-140 m | [1] |
| GTA V, voitures ajoutées (serveurs FiveM) | Niveau 0 de 100 à 150 000 (un autre guide : moins de 200 000), niveau 1 de 30 à 50 000 | [1] [2] |
| Forza Motorsport 3 et 4 | FM3 : niveau 0 de 172 753 triangles, niveau 1 de 45 074 (modèle extrait) ; FM4 : 800 000 polygones par voiture (record Guinness) | [3] [4] |
| Gran Turismo 7 | 500 000 polygones par voiture | [5] |
| Forza Horizon 5 | Pas de chiffre officiel ; modèles convertis par des fans : 241 000 à 342 000 au total | [6] |
| NFS The Run (2011) | Environ 25 000 triangles, roues et pilote compris | [7] |
| BeamNG.drive | Aucun niveau de détail pour les véhicules ; voitures officielles d'environ 30 à 40 000 triangles avec intérieur | [8] [9] |
| City Sample (démo Matrix, Unreal 5) | Nanite seulement sur la carrosserie sans roues ; la voiture complète (maillage déformable) n'est pas en Nanite | [10] |
| NFS Heat / Unbound, CarX Street, The Crew Motorfest, Watch Dogs 2 / Legion, Mafia DE, Cyberpunk 2077 | Non trouvé | — |

**Avis des joueurs** : sur un forum, des joueurs jugent les voitures de GTA V « sans doute meilleures » que celles de Watch Dogs [11] ; les voitures très détaillées de Gran Turismo et Forza sont un argument de vente (record Guinness de FM4). Nos 20 voitures (177 000 à 527 000 triangles) sont au niveau de Forza et Gran Turismo, au-dessus de GTA V.

### 3.2 Pièces séparées et dégâts visibles

| Jeu | Méthode | Source |
| --- | --- | --- |
| GTA V | Vitres cassables, chacune avec sa forme de choc et sa carte de bris ; pneus crevés ; pare-chocs et ailes qui se détachent ; déformation de la caisse par couleur de sommet, volontairement limitée pour la vue intérieure | [12] [13] [14] [15] [16] |
| Cyberpunk 2077 | Pièces détachables (pare-chocs…), vitres qui disparaissent en cassant, zones de dégâts en grille 2 × 4 | [17] |
| BeamNG.drive | Chaque pièce détachable est un objet à part, sans trou quand elle part | [8] |
| City Sample | Déformation par os pilotés (Control Rig) ; 14 corps physiques servent de capteurs | [18] |
| NFS Heat | Bosses, rayures, vitres fêlées (dégâts d'apparence seulement) | [19] |
| Watch Dogs 1 | Dégâts proportionnels au choc | [20] |

**Avis des joueurs** : ils ajoutent des mods à GTA V pour plus de dégâts [15] ; sur NFS Heat, certains demandent au contraire une option pour retirer les dégâts visibles [19]. **Retenu pour nous** : portes, capot, coffre, pare-chocs et vitres à part (méthode GTA V, Cyberpunk, BeamNG), sans déformation de la caisse (GD §6 : pas de déformation avant la version 1, fiche T02h).

### 3.3 Textures et matières

| Jeu | Chiffre ou méthode | Source |
| --- | --- | --- |
| GTA V (FiveM) | Plafond de 16 Mo par fichier de textures d'une voiture ; conseillé : moins de 10 Mo, textures de 1024 ou 2048 au plus ; au plus environ 4 textures 4K par voiture | [21] [2] [22] |
| GTA V | Environ 34 matières spécialisées pour les voitures (peinture, vitre, phares, intérieur, pneu, plaque…) ; livrées sur une 2e couche d'UV (textures `sign_1` à `sign_25`) ; couleur de peinture = simple réglage de la matière | [12] [23] |
| NFS Heat | Jeux de textures séparés pour le jour et la nuit | [24] |

**Nos modèles** : 24 à 48 textures de 2048 par voiture détaillée. Une 2048 compressée avec ses niveaux pèse environ 2,8 Mo (BC1) à 5,6 Mo (BC5, BC7) en mémoire vidéo : 35 textures font donc 100 à 195 Mo par voiture (calcul). C'est trop pour 15 voitures différentes à l'écran : il faut regrouper (§5).

### 3.4 Variété de la circulation

| Jeu | Chiffre | Source |
| --- | --- | --- |
| GTA V (Online, 2024) | 738 véhicules au total ; nombre chargé à la fois : non trouvé (un mod l'augmente, au prix de mémoire vidéo) | [25] [26] |
| Démo Matrix (City Sample) | 13 modèles roulables ; 45 073 voitures garées dont 38 146 roulables ; 17 000 en circulation | [27] [28] |
| Cyberpunk 2077 | Circulation réduite sur PS4 (mise à jour 1.23) ; densité selon l'heure depuis la 2.0 | [29] |

**Avis des joueurs** : ils reprochent surtout les **rues vides** (Cyberpunk [29], Forza Horizon 6 [30]), pas le manque de modèles. Une ville entière tient avec une douzaine de modèles bien variés en couleur (Matrix, [27]).

### 3.5 Son du moteur

| Jeu | Méthode | Source |
| --- | --- | --- |
| GTA V | Moteur « granulaire » (son découpé en petits grains) ; moteur et échappement séparés ; voitures de la circulation : boucles simples ; couches proche, moyenne et lointaine | [31] |
| Forza Horizon 5 | Boucles mêlées au granulaire pour toutes les voitures ; au moins 8 micros par voiture, plus de 320 voitures enregistrées | [32] |
| Forza Motorsport | 14 pistes enregistrées par voiture, lues avec FMOD | [33] |
| Assetto Corsa | Son intérieur et extérieur, pied sur l'accélérateur et pied levé, plus une piste d'échappement | [34] |
| rFactor | Toute la plage de régimes avec 4 à 5 enregistrements | [35] |
| CarX | Non trouvé | — |

**Nos sons** : 30 moteurs enregistrés régime par régime, en charge et sans charge, intérieur et extérieur, plus 9 jeux d'échappement (§2) : c'est la méthode d'Assetto Corsa, avec plus de régimes que rFactor.

## 4. Méthode technique dans UE 5.8 (en-têtes vérifiés)

Chemins relatifs à `C:\Program Files\Epic Games\UE_5.8\Engine\`.

| Étape | Méthode | En-tête |
| --- | --- | --- |
| Import du `.glb` | Interchange, traducteur glTF (`UInterchangeGLTFTranslator`) ; textures externes trouvées par leur chemin relatif | `Plugins/Interchange/Runtime/Source/Import/Public/Gltf/InterchangeGltfTranslator.h:26` |
| Un maillage par morceau | `CombineStaticMeshesBehavior = DoNotCombine` (défaut), puis regroupement par notre outil : caisse, vitres, 4 roues, 2 portes, capot, coffre, 2 pare-chocs, phares, feux, intérieur | `Plugins/Interchange/Runtime/Source/Pipelines/Public/InterchangeGenericMeshPipeline.h:80` |
| Normales | Recalculées (`bRecomputeNormals`), tangentes MikkTSpace (`bUseMikkTSpace`) | `.../Pipelines/Public/InterchangeGenericAssetsPipelineSharedSettings.h:127, 135` |
| Nanite pour les morceaux opaques | `bBuildNanite` à l'import ; réglage après coup par `UStaticMeshEditorSubsystem::SetNaniteSettings` ; structure `FMeshNaniteSettings` | `InterchangeGenericMeshPipeline.h:134` ; `Source/Editor/StaticMeshEditor/Public/StaticMeshEditorSubsystem.h:226` ; `Source/Runtime/Engine/Classes/Engine/EngineTypes.h:3280` |
| Niveaux de détail des morceaux non Nanite (vitres translucides) | `SetLods` (réduction automatique), `SetLodScreenSizes` ; `FMeshReductionSettings` | `StaticMeshEditorSubsystem.h:51, 177` ; `Source/Runtime/Engine/Public/MeshReductionSettings.h:34` |
| Peinture de caisse | Une matière maîtresse à vernis (modèle d'ombrage `MSM_ClearCoat`), la couleur par donnée de primitive (`SetCustomPrimitiveDataVector4`, déjà la méthode de T02r) ou par instance dynamique (`SetVectorParameterValue`) | `EngineTypes.h:713` ; `Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h:1203` ; `Source/Runtime/Engine/Public/Materials/MaterialInstanceDynamic.h:109` |
| Voitures garées (des milliers) | Instances (`UInstancedStaticMeshComponent`, ou `UHierarchicalInstancedStaticMeshComponent`), rendues par Nanite (`CreateStaticMeshSceneProxy(..., bCreateNanite)`) ; couleur par instance (`SetCustomDataValue`, `NumCustomDataFloats`) ; vitres opaques teintées (une vitre translucide par voiture garée coûterait un passage de transparence chacune) ; collisions : les boîtes solides d'aujourd'hui | `Source/Runtime/Engine/Classes/Components/InstancedStaticMeshComponent.h:158, 181, 323, 580` ; `.../HierarchicalInstancedStaticMeshComponent.h:135` |
| Carrosserie choisie par le serveur | Inchangé : `Data/Carrosseries.csv` → `HotPointCarrosserie::Pour`, `PlacementPoursuite` ; seul le contenu des lignes change (maillages neufs, roues et morceaux en colonnes nouvelles) | `Source/HotPoint/Vehicles/Voiture/HotPointCarrosserie.h` (fichier de la branche conduite : modification demandée à la session d'origine) |

**Chaîne retenue** (outil `Tools/voitures_3d/`, une voiture à la fois, jamais deux Unreal) :

1. Blender sans écran (`blender -b`, déjà sur le PC, 5.2) : import du `.glb`, normales recalculées, logos retirés (matière noire neutre ou objet caché), pièces regroupées en morceaux nommés, repère tourné (X vers l'avant), export d'un `.glb` propre par voiture dans `Saved/Claude/TC1/propres/`. Avantage : tout est vérifiable en image avant Unreal (planches).
2. Unreal (à mon tour) : import Interchange de ces `.glb` propres dans `Content/Vehicules/Modeles3D/<Nom>/`, Nanite sur les morceaux opaques, matière maîtresse à vernis.
3. `Data/Voitures3D/Voitures3D.csv` : une ligne par voiture (morceaux, roues, couleurs permises, livrée, points des vues de T02q : gyrophare, échappement, halos), lue par le jeu à la place des colonnes de `Data/Carrosseries.csv` (structure de ligne dans un fichier à moi, règle de la session d'origine).

## 5. Budget pour 15 joueurs et la circulation (calcul)

**Nanite ou niveaux de détail ?** Nos voitures ne se déforment pas (dégâts par morceaux qui tombent, §3.2) : chaque morceau est un maillage **rigide** qui bouge en bloc, ce que Nanite rend sans réserve. La limite citée pour City Sample [10] et pour les maillages animés en 5.8 [36] vient des maillages **déformables** (squelette), que nous n'utilisons pas. Donc : Nanite sur tous les morceaux opaques (caisse, portes, capot, roues, intérieur) ; niveaux de détail classiques seulement pour les vitres translucides, aux seuils de taille à l'écran 0,30 / 0,15 / 0,07 / 0,035 (distances de GTA V [1] — 15, 30, 65, 130 m — pour une voiture de 5 m et un champ de 90°, calcul de la recherche). Avec la caméra à 5,25 m, la voiture du joueur reste toujours au plus détaillé.

| Poste | Chiffre retenu | D'où il vient |
| --- | --- | --- |
| Matières par voiture détaillée | **12 au plus** (peinture, peinture secondaire ou livrée, vitre extérieure, vitre intérieure, phares et feux lumineux, chrome, plastique noir, intérieur, mécanique, pneu, jante, plaque) au lieu de 20 à 36 | Familles de matières de GTA V [12] [23] ; moins de matières = moins de passes Nanite |
| Textures par voiture détaillée | **≤ 16 Mo en mémoire vidéo** : peinture sans texture (réglage de la matière, comme GTA V [23]) ; 2048 seulement pour l'extérieur et les phares [2] ; intérieur, dessous et freins en 1024 ; pneus, disques et cuirs partagés entre toutes les voitures | Plafond de 16 Mo par voiture des serveurs FiveM [21], textures 1024 ou 2048 au plus [2] ; nos 100-195 Mo actuels (§3.3) sont 6 à 12 fois trop |
| Textures par voiture légère (garées, circulation) | **≤ 16 Mo**, comme les autres (elles ont déjà 3 à 9 textures, 0,4 à 13 Mo sur disque) | [21] |
| Vitres | Translucides sur les 20 voitures jouables (conduites ou dans la cour) et sur la circulation (on voit son conducteur, TM2) ; opaques teintées sur les 3 569 voitures garées | Une vitre translucide = un passage de transparence par voiture ; GTA V garde des formes de vitre simples [13] |
| Modèles de circulation chargés en même temps | **12** (planche D), couleurs variées | Matrix : 13 modèles pour toute la ville [27] ; la recherche propose 8 à 12 |
| Voitures garées | 3 569 instances Nanite de modèles de voitures particulières légères (`VoituresGarees_VilleNeuve.csv`) ; aucune camionnette, mini-camion, camion-snack, bus ou camion dans la V1 | Instances : méthode de Matrix (45 073 voitures garées [28]) |
| Couleurs des voitures garées et de la circulation | Blanc 29 %, noir 23 %, gris 22 %, argent 7 % ; le bleu (6 %) passe au gris (interdit hors police) ; les 13 % restants à parts égales entre rouge, bordeaux, vert, beige et jaune | Voitures vendues dans le monde en 2025 (Axalta [37]) |
| Seuil d'images par seconde | Celui de la ville neuve : ≥ 90 en moyenne, ≥ 75 au pire 1 % (fiche TM3i), mesuré avant et après | Règle commune des sessions |

**Taille des fichiers (estimation, à mesurer à la première voiture)** : une voiture détaillée de 300 000 triangles en Nanite fait de l'ordre de 30 à 60 Mo de `.uasset` de maillages, plus ses textures sources (25 à 80 Mo de PNG aujourd'hui, 10 à 25 Mo après regroupement) : environ **50 à 80 Mo par voiture**, soit **1 à 1,6 Go pour les 20** ; les 12 légères environ 150 Mo. D'où la question 6 (Git LFS ou hors Git).

## 6. Ce qu'on retient

1. **Les 20 voitures du créateur, telles qu'il les a choisies**, à l'échelle 1 sur les roues de leur voiture du paquet ; la physique ne bouge pas.
2. **Morceaux à part** : caisse, 2 ou 4 portes, capot, coffre, 2 pare-chocs, vitres, 4 roues (jante + pneu + disque), étriers, phares, feux, intérieur.
3. **Nanite** sur tout ce qui est opaque ; vitres en niveaux de détail classiques ; **12 matières** et **≤ 16 Mo de textures** par voiture.
4. **Logos** gardés tels quels (décision du créateur du 06/11 : « c'est des logos inventés ») ; plaques en matière à part remplacées par des plaques inventées ; noms de modèles du jeu.
5. **Police** : livrées marquées ou banalisées autorisées ; rampes et gyrophares selon les besoins du jeu.
6. **Circulation et voitures garées** : 12 modèles légers, couleurs variées, vitres opaques, instances Nanite.
7. **Sons** : les 30 moteurs du dossier conviennent à la méthode des jeux de course (en charge / sans charge, intérieur / extérieur) ; la conduite décide (question 4).
8. **Contrôle en image avant Unreal** pour chaque voiture (logos, peinture, pièces), puis mesure des images par seconde sur la ville neuve.

## Sources

1. https://www.modding-forum.com/guide/1-lod-models/
2. https://fivecache.site/blog/optimizing-fivem-assets
3. https://polycount.com/discussion/comment/1931464/
4. https://www.guinnessworldrecords.com/world-records/99099-most-polygons-per-car-in-a-racing-videogame
5. https://www.gtplanet.net/forum/threads/gran-turismo-7s-car-models-use-500-000-polygons-each.404567
6. https://xchxexitus.gumroad.com/l/dharn ; https://www.patreon.com/posts/73024049
7. https://www.speedhunters.com/?p=8920
8. https://documentation.beamng.com/modding/vehicle/vehicle-art/modeling/
9. https://www.beamng.com/threads/how-do-i-make-a-high-poly-car-mod.67584/
10. https://forums.unrealengine.com/t/city-sample-vehicle-meshes-are-not-nanite-enabled-and-look-low-poly-when-converted/2002432
11. https://neogaf.com/threads/watch_dogs-downgradeaton-confirmed.780290/post-103444811
12. https://docs.sollumz.org/documentation/fragments.yft/vehicle-shaders
13. https://docs.sollumz.org/documentation/fragments.yft/vehicle-setup/vehicle-windows
14. https://www.lcpdfr.com/resources/nativedb/index/vehicle/page/3/?d=39
15. https://www.gta5-mods.com/cs/vehicles/realistic-car-damage-with-better-deformation-for-dlc-vehicles
16. https://www.gta5-mods.com/no/scripts/lowerdamagelimits
17. https://wiki.redmodding.org/cyberpunk-2077-modding/modding-guides/vehicles/vehicle-destruction
18. https://forums.unrealengine.com/t/ue5-city-sample-vehicles/791519
19. https://forums.ea.com/discussions/need-for-speed-franchise-discussion-en/still-no-visual-damage-remove-option-/9413882
20. https://gamingbolt.com/?p=197211
21. https://forum.cfx.re/t/how-to-split-vehicle-ytd-files-to-avoid-16mb-stream-limit-no-texture-compression/142734
22. https://www.modding-forum.com/forums/thread/1072-addon-cars-combine-dlcpacks-limitations-experience
23. https://www.modding-forum.com/guide/14-materials-and-shaders/
24. https://www.mintlify.com/CadeEvs/FrostyToolsuite/games/need-for-speed
25. https://www.gtabase.com/grand-theft-auto-v/vehicles/
26. https://www.gta5-mods.com/el/scripts/resource-extensions
27. https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f
28. https://gamingbolt.com/?p=502630
29. https://www.gfinityesports.com/cyberpunk-2077/cyberpunk-2077-123-update-took-out-pedestrians-and-traffic-on-ps4/
30. https://insider-gaming.com/forza-horizon-6-gameplay-low-traffic-numbers/
31. https://gdcvault.com/play/1020247/The-Sound-of-Grand-Theft
32. https://racinggames.gg/article/forza-horizon-5-to-feature-new-engine-audio-for-each-car
33. https://forza.net/news/in-the-garage-audio-discord-ama
34. https://assettocorsamods.net/goto/post?id=8266
35. https://www.overtake.gg/threads/thinking-about-making-a-gtr2-sound-mod.198995/
36. https://forums.unrealengine.com/t/status-of-skinned-meshes-and-metahuman-and-nanite-support/2835575 ; https://issues.unrealengine.com/issue/UE-347708
37. https://www.pcimag.com/articles/114283-axalta-releases-2025-global-automotive-color-popularity-report
38. https://www.gtaboom.com/Exotic_Exports_List_Locations_-_Los_Santos_Tuners ; https://www.gtabase.com/gta-online/jobs/exotic-exports (liste de 10 voitures renouvelée chaque jour, à livrer au port ; paiement selon l'état)
