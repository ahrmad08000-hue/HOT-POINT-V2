# TSA — Style semi-cartoon et allègement du projet

| Champ | Valeur |
| --- | --- |
| Statut | en pause (13/11, 0 h 30) : TSA-1 ter prêt, photos à refaire quand la carte de S9 est prête |
| Agent | S15 (sous-session de la session chef) pour TSA-0 et TSA-1 ; puis sous-sessions par dossier |
| Modèle | Opus 5.5 |
| Réseau | aucun changement de règle réseau ; les mesures se font en poursuite à 14 joueurs (bots) |
| Branche | `agent/claude/TSA-style-allege` |
| Dépend de | rien ; **passe avant** la vague 1 des bâtiments exploitables (`TASKS/TBE-batiments-exploitables.md`) et avant toute nouvelle série d'assets |

## Objectif

Tout le jeu passe en **3D stylisée semi-cartoon** (`STYLE.md` §1) et devient **le plus léger possible** : moins de disque, moins de mémoire vidéo, plus d'images/s, sans descendre sous 18/20 en beauté. Règles : `STYLE.md` §3 et §10.

## Rappels du créateur qui touchent cette tâche

- Qualité 18/20 minimum contre un triple A comparable (`AGENTS.md` §11).
- **Demander avant de créer** : pour chaque asset à refaire, demander d'abord au créateur 3 assets notés sur 20 ; créer seulement s'il ne peut pas les fournir (`AGENTS.md` §11).
- Croquis ou essai avant toute série (`STYLE.md` en-tête).
- Assets fournis : intégrés tels quels, **jamais fouillés pour trouver leur source** (`AGENTS.md` §7).
- Aucune copie sans nécessité ; rien de supprimé : un asset inutile retourne dans `D:\Hot Point\HotPoint_Assets\`.
- Outils uniquement par MCP (Unreal port 18765, Blender). C++ principal, Blueprints en complément.
- Compiler seulement si du C++ change. `git lfs lock` avant tout `.uasset` / `.umap`.

## Six questions (`TASKS/_METHODE.md` §2, S15, 12/11)

1. **Étape** : `PROCEDURE.md` étape 2 (le style) ; TSA-0 et TSA-1 jusqu'à l'arrêt bloquant.
2. **Règle** : `STYLE.md` §1, §3, §9, §10 (« très dessin animé et coloré », *ROB RUN* et *Fortnite*, budgets) ; la fiche suit (A/B/C).
3. **Existant** : carte `L_VilleNeuve`, ciel `HotPointCiel` (`HotPoint.Heure`, `HotPoint.Meteo`), personnages, voitures et commerces
   des autres sessions ; mes outils de mesure `Tools/perf/` (tour du 12/11, 77 images/s PC libre, fiche `TASKS/TP2-performances.md`).
4. **Fini quand** : les 3 versions ont chacune 4 photos (joueur, rue haute, voiture, intérieur), leurs images/s et leur mémoire
   vidéo à côté de l'état actuel, et sont envoyées à la session chef pour le créateur.
5. **Risques** : images/s (le post-traitement coûte : mesuré) ; style (un post-traitement sur des packs réalistes n'est pas le
   rendu final : dit dans `Docs/Style/References.md`) ; autres sessions (aucun fichier à elles touché : tout est neuf dans
   `/Game/HotPoint/Style` et `Tools/style`).
6. **Du créateur** : son choix A, B, C ou un mélange (arrêt bloquant), avec une note sur 20.

## Avancement (S15)

### TSA-0 — Mesure de départ

- Contenu (`python -I Tools/style/mesurer.py`, 12/11 18 h 50) : **`Content/` = 77,1 Go, 24 451 fichiers**. Les plus gros :
  `City` 29,2 Go (pack de la 3e vague, scans réalistes, non posé), `CityStreets` 10,9, `Modular_Police` 9,0, `Calysto` 5,5,
  `InfimaGames` 3,5, `Mega_Street_Props_Pack` 2,7, `Vehicules` 2,4, `Soldier_03` 2,3, `StorePropsCollection` 2,1, `ModularBank` 1,9,
  `Crime_Scenes` 1,6, `QAPoliceStation` 1,1 ; la carte elle-même (`VilleNeuve`) 0,34. Textures par taille et matériaux maîtres :
  `Tools/style/mesurer_registre.py` (registre des assets, éditeur sans écran).
- Rendu, centre de la ville neuve, vue de départ (`python -I Tools/perf/experiences.py`, 12/11 00 h 12, PC libre, 3440 × 1440) :
  **77 images/s** (pire 1 % 69), jeu 4,7 ms, rendu 13,0 ms, carte graphique 11,9 ms, mémoire vidéo ~5,8 Go (`GPUMem/LocalUsedMB`),
  8 631 appels de dessin. Détail par système : `TASKS/TP2-performances.md`.
- Registre (`python -I Tools/style/lancer.py mesurer_registre` puis `mesurer.py`, 12/11 20 h 49) : **24 272 assets**, 6 018 maillages
  statiques, **410 matériaux maîtres** (règle : un seul), textures **2 791 en 4096 ou plus**, 1 334 en 2048, 1 704 en 1024, 884
  plus petites. Plus lourds : `Calysto/.../Box_Offset_8558D831` 308 926 triangles, `CityStreets/.../SM_BeechTree01` 181 673,
  `Soldier_03/Demo/Mesh/SM_Curtain` 168 902, `Vehicules/Modeles3D/Legeres/Embrun_Sillage/Caisse` 138 748 (voiture de circulation :
  budget 12 000), `VilleNeuve/Maillages/SM_VN_Sol_12` 122 932.
- Pas encore mesurés : poursuite à 14 joueurs (aucune scène de bots n'existe ; à faire avec la carte à 2 km² de S9) et intérieur
  de banque.

### TSA-1 — Trois versions

- Références : `Docs/Style/References.md` (10 jeux, ce qu'on prend).
- Méthode : un matériau de post-traitement (contour par profondeur et normales, comme *Fortnite × Les Simpson* ; aplats de lumière ;
  saturation ; contraste) + étalonnage (ombres bleutées, lumière chaude, occlusion réduite) + textures aplaties
  (`r.MipMapLODBias`) ; outils `Tools/style/creer_style.py` (matériau et instances A/B/C) et `Tools/style/versions.py` (photos et
  images/s dans une partie, base mesurée juste avant chaque version).
- **Fait le 12/11 à 21 h** (`python -I Tools/style/versions.py`, puis `planche.py`) : 20 photos (actuel, A, B, C × rue, façades,
  voiture, voiture en gros plan, commerce) à 18 h 30, soleil ; **planche pour le créateur : `Saved/Claude/S15/style/planche.html`**.
  B adouci après le 1er passage (ciel en marches et ombres trop bleues) : saturation 1,38, 5 aplats mélangés à 55 %.
- Images/s, même vue, base juste avant (A/B/A/B), 3440 × 1440, un autre Unreal sans écran ouvert pendant la mesure :
  actuel 66-67 (pire 1 % 57-62), **A +1,4, B +0,1, C -0,3 images/s ; carte graphique +0,1 ms au plus** : le style ne coûte rien
  de mesurable. Mémoire vidéo inchangée (~5,98 Go) : `r.MipMapLODBias` n'allège pas tant que la réserve de textures n'est pas
  plafonnée (TSA-3).
- Notes proposées (barre 18/20, honnêtes : un post-traitement ne change pas les formes réalistes des packs) : **A 13/20**
  (propre, vivant, mais encore « réaliste coloré »), **B 14/20** (le plus dessin animé ; traits nets sur les silhouettes, quelques
  marches de couleur dans le ciel), **C 13,5/20**. Le 18/20 viendra du matériau maître (TSA-2) et des formes (TSA-6).
- **Voitures** (note du créateur du 12/11 soir) : gros plan dans chaque version (voiture de départ la plus proche,
  `HotPointVoiture` à 10 m). Verdict : **le style seul ne suffit pas** ; carrosserie trop détaillée (prises d'air, phares en verre,
  intérieur visible), peinture noire réaliste. Il faut **changer les formes** : packs de voitures dessin animé (S2, `ASSETS-A-FOURNIR.md`)
  ou carrosseries simplifiées dans Blender (moins de pièces, phares peints, vitres teintées opaques, couleurs franches).
- Vu en passant : la vue « commerce » (le plus proche, `HotPointCommerce_4`, à 266 m) montre des étagères posées dehors sur
  l'herbe : à vérifier par S13/S9.
- **Arrêt bloquant : le créateur choisit A, B, C ou un mélange (note sur 20)**, via la session chef.
- **12/11, 21 h 30 : calage du créateur** (`SOUS-SESSIONS-ASSETS-1111.md` §6) : la cible est le **réalisme stylisé** de *ROB RUN*
  (plein soleil, couleurs vives, matières propres et brillantes, proportions réelles), pas le dessin animé ; **B et C écartées**
  (traits, aplats) ; coin de rue Kenney annulé par la session chef (bâti puis retiré, rien enregistré).
- **TSA-1 ter** : 3 ambiances de lumière sur nos vrais assets, étalonnage seul (saturation 1,30-1,35, contraste 1,08-1,10,
  gain 1,05-1,08, ombres légèrement froides, lumière chaude, occlusion réduite, `r.MipMapLODBias 1` contre le grain du bitume) :
  **A « Plein soleil » 13 h**, **B « Après-midi chaud » 16 h 30**, **C « Fin de journée dorée » 18 h 30** ; vues : rue, façades,
  voiture, voiture en gros plan, **intérieur de la banque**. Passage du 12/11 21 h 13 : rues justes (A : ciel bleu franc, façades
  claires, l'image la plus proche des références), coût nul (+0,1 à +5 images/s), **banque toute noire** (aucune lumière
  intérieure : vue à contre-jour vers la vitrine ; à éclairer par S13).
- **BLOQUÉ (13/11, 0 h 15)** : la carte `L_VilleNeuve` est en reconstruction (2 km², S9) : sols et bâtiments absents du disque
  (`SM_VN_Sol_*` « was not available », journal `Saved/Claude/S15/style/jeu_20261113_001213.log`), le joueur part sous la ville ;
  photos effacées. À refaire dès que S9 a fini : `python -I Tools/style/versions.py` puis `planche.py` (~4 min, sans compilation).
- Outil : `Tools/style/lancer.py` respecte la file (lignes « COMPILATION en cours », gel « GEL D'UNREAL ») et ne voit une
  compilation que par le nom du programme (le 12/11 à 21 h 13, un jeu ouvert par S15 a bloqué l'édition de liens de S16 : corrigé).

## PAUSE 13/11 (0 h 30, S15)

- **Fait** : TSA-0 (contenu 77,1 Go, 24 272 assets, 410 matériaux maîtres, 2 791 textures ≥ 4096 ; rendu 77 images/s PC libre,
  5,8 Go de mémoire vidéo) ; TSA-1 (A/B/C post-traitement, montré au créateur) ; calage « réalisme stylisé ROB RUN » ; TSA-1 ter
  prêt : 3 ambiances (A plein soleil 13 h, B 16 h 30, C 18 h 30) + vue banque dans `Tools/style/versions.py` ; outils
  `Tools/style/` et `Tools/perf/` poussés (f9b27b6e).
- **Photos TSA-1 ter faites le 13/11 à 0 h 47** (carte de S9 prête à 0 h 46) : planche `Saved/Claude/S15/style/planche.html`
  (`versions_20261113_004645.txt`) ; images/s : actuel 80-88, **A 90,7 (pire 1 % 84,5)**, B 91,0, C 88,0 : l'étalonnage ne coûte
  rien. Vue « banque » : `HotPointBanque_0` (619 m du départ) est posée **à l'air libre** (comptoirs à l'ombre devant une barre,
  aucun bâtiment autour) : pas de vraie vue d'intérieur possible tant que S13/S9 ne l'ont pas logée dans un bâtiment. Vu aussi par
  S9 : « réserve de textures dépassée de 281,52 Mo » au lanceur (TSA-3).
- **Reste** :
  lumière intérieure de la banque (S13) ; choix du créateur ; puis TSA-2 à TSA-8 (matières nettoyées : bitume, façades,
  peinture des voitures ; plafonds de textures ; budgets).
- **Prochaine étape** : choix du créateur sur la planche ; puis TSA-2. (Pour refaire les photos : `python -I Tools/style/versions.py` puis `python -I Tools/style/planche.py`
  (~4 min, sans compilation ; `lancer.py` attend seul les compilations et le gel), regarder les 20 photos, envoyer la planche
  `Saved/Claude/S15/style/planche.html` à la session chef.)

## Ciel « Good SKY » (décision du créateur, 13/11 : « utilise, c'est décidé, Good SKY »)

Le pack n'est pas encore sur le disque (le créateur l'ajoute depuis sa bibliothèque Fab). Branchement préparé hors d'Unreal (S15) :

- **Ce que pilote `AHotPointCiel` aujourd'hui** (`Source/HotPoint/VilleNeuve/HotPointCiel.h/.cpp`) : le serveur garde l'heure de
  référence et la suite des météos (propriétés répliquées `HeureReference`, `TempsReference`, `MeteoAvant/Apres`,
  `DebutTransition`, `ProchainChangement`) ; chaque machine en déduit la même heure et le même mélange, puis règle **à chaque image**
  : rotation, intensité et température du soleil (`ADirectionalLight`), intensité de la lumière du ciel (`ASkyLight`), brume
  (`AExponentialHeightFog`), matière des nuages (`AVolumetricCloud` : couverture, densité, ou échange clair/couvert), exposition
  (`APostProcessVolume`), sol mouillé et fenêtres allumées (`MPC_VN_Meteo` : Humidite, Pluie, Nuit), rideau de pluie, éclairs,
  horloge à l'écran. Commandes : `HotPoint.Heure`, `HotPoint.Meteo` (serveur). Météos : `Data/VilleNeuve/Meteo.csv`.
- **Branchement prévu** : rien ne change côté serveur ni réseau (mêmes propriétés répliquées, mêmes commandes, même horloge
  `Data/HotPointHorloge`) ; à l'affichage, si un acteur Good SKY est sur la carte, `HotPointCiel` lui passe l'heure et la météo
  (ses réglages exposés : heure du jour, couverture et densité des nuages, brume, pluie s'il en a) par leurs noms
  (réflexion : `FindPropertyByName`, pas de dépendance de compilation au pack), et cesse de régler lui-même soleil, lumière du
  ciel, nuages et brume ; il garde la pluie, le sol mouillé, les fenêtres allumées, les éclairs, l'exposition et l'horloge.
  Sans Good SKY sur la carte : l'ancien ciel, comme aujourd'hui (retour en arrière immédiat).
- **Coût visé** : ≤ +1 ms de carte graphique contre le ciel actuel (nuages en volume compris), mesuré en A/B par
  `Tools/perf/experiences.py` ; **soleil par pas** (mise à jour quand il a bougé de 0,25° au moins, au lieu de chaque image : prépare
  le cache des ombres).
- **Départ en plein jour** : l'heure de départ vient de la carte (`Tools/ville_neuve/construire.py`, `HEURE_DE_DEPART = 19.9`,
  heure dorée : d'où les troncs orange des captures) ; demandé à S9 : 13 h.
- **Fait (13/11, 11 h 57)** : `HotPointCiel` pose Good SKY sur chaque machine qui dessine (chargement sans blocage,
  `RequestAsyncLoad`), lui donne l'heure du serveur (`SetTimeOfDay`, `TimeOfDayHours`, `Use Manual Time`, cycle propre du pack coupé)
  et la couverture (`SetCloudCoverage(int32 Step)`, 6 crans) et l'orage (`SetSkyEffect`, 4 = Storm ; sinon 2 = soleil, étoiles et
  lune) ; nos nuages en volume sont cachés le jour. **La nuit (soleil sous -2°), l'ancien ciel revient** : le dôme du pack restait
  clair la nuit (essais de 11 h 35 et 11 h 41) ; le ciel de nuit d'avant est réussi. Soleil par pas de 0,25°. Commande
  `HotPoint.Ciel.GoodSky 0|1|2` (0 = ancien ciel, en pleine partie). Coût : **plus léger** (+1 à +10 images/s, carte graphique
  -0,2 à -0,8 ms). Compilation verte (R54, 11 h 57). Preuve : `Saved/Claude/S15/ciel/planche.html` (jour, couchant, nuit, avant /
  après). Décision et jeu de référence : ciel de *ROB RUN* (plein soleil, ciel bleu, nuages blancs dessinés).
- **À l'arrivée du pack** (fait) : pas d'essai du pack ; poser l'acteur sur la carte (avec S9), brancher, compiler, puis captures du vrai
  lanceur avant / après en plein jour, au couchant et de nuit, pour la session chef. Référence : *ROB RUN* (plein soleil, ciel bleu
  franc, nuages blancs nets), *Fortnite* (nuages en volume, couchers colorés).

### Rue témoin de S9 (13/11, 12 h 10)

`python -I Tools/style/versions.py --rue` puis `planche.py --rue` : vues 18 (rue du centre), 35 (façade), 33 (quai) de S9, ciel Good SKY,
13 h ; **planche `Saved/Claude/S15/rue/planche.html`**. « Aujourd'hui » (packs du créateur, corniches et bandeaux City, grillage,
Good SKY, mes réglages) contre la même chose + étalonnage A « plein soleil » : l'étalonnage n'ajoute que peu (couleurs un peu plus
vives, bitume moins granuleux) ; ce qui rapproche vraiment de *ROB RUN* : plein soleil et ciel bleu (Good SKY), volumes des
façades (corniches de S9), matières propres (à faire : bitume, vitrines, peinture des voitures). Images/s à la vue de départ :
**89,5 (pire 1 % 82)**, étalonnage sans coût. Coût des ajouts de S9 depuis la vue 18 : corniches, bandeaux, grillage ≈ 0 ; hêtres
CityStreets -2,0 ms avant leur passage en Nanite.

## Rendu cartoon par les fonctions d'Unreal (consigne §16, créateur 13/11 12 h 30 : « dessin animé comme Fortnite / ROB RUN »)

**Méthode retenue (S15, 13/11)**, références *Fortnite* (ombrage doux en 2-3 tons, couleurs pleines, pas de gros contours) et
*ROB RUN* (couleurs vives, lisibilité) :

1. **Ce soir : ombrage cartoon en post-traitement** (`Tools/style/creer_toon.py`, `/Game/HotPoint/Style/M_PP_Toon`) : éclairage de
   chaque pixel = image / couleur de base de sa matière (`PPI_BaseColor`) ; remplacé par 3 tons à bords doux (ombre, mi-teinte,
   lumière) puis la couleur de base remise : **tout** ce qui est dessiné (immeubles du kit A, arbres, voitures, personnages, objets)
   passe en dessin animé sans toucher une matière ; ciel, lampes et vitres allumées gardés ; trait très fin et coloré aux grands
   sauts de profondeur seulement, effacé au-delà de 25 m ; saturation 1,18. Branché par l'enveloppe de post-traitement de la carte
   (comme un étalonnage) : retour en arrière immédiat. Coût mesuré (planche).
2. **Ensuite, si le créateur le veut plus marqué : le rendu Toon de Substrate** (5.8, « Substrate Toon BSDF »,
   `Engine/Source/Runtime/Engine/Public/Materials/MaterialExpressionSubstrate.h` l.860 ; profils `Engine/Classes/Engine/ToonProfile.h` :
   rampe de diffus, rampe de reflet, part de l'éclairage global) dans une **matière maîtresse** `M_HP_Toon` reprise par les familles
   (immeubles S19, voitures S2, personnages S11/S16) avec leurs textures. **Risque franc** : marqué « Experimental » ; la variable
   `r.Substrate.Experimental.ToonUnifiedDiffuse` est en lecture seule au démarrage (`RenderCore/Private/RenderUtils.cpp` l.2214) et
   recompile **tous** les shaders du projet ; chaque famille doit passer à la matière Toon. À essayer d'abord sur une copie de la
   rue témoin, jamais la veille d'un essai.
- **Fait (13/11, 12 h 32)** : `M_PP_Toon` calculé avant l'étalonnage (image linéaire, exposition de la caméra par le nœud
  `EyeAdaptation`) : le 1er passage, après l'étalonnage, faisait des taches sur les façades (texture prise pour de la lumière).
  Planche `Saved/Claude/S15/toon/planche.html` (départ, voiture, vues 18, 35, 33 de S9, 13 h, Good SKY) : grands aplats de lumière
  nets, ombres propres, bitume moins granuleux ; **coût nul** (±0 image/s ; 88,7 images/s, pire 1 % 82). En jeu : réglage
  `HotPoint.Rendu.Toon 1` (HotPointCiel, compilé 12 h 37 ; éteint par défaut ; une ligne dans `Config/DefaultEngine.ini`
  `[ConsoleVariables]` l'allume pour tous).
- **3 forces (13/11, 13 h, demande du chef)** : `HotPoint.Rendu.Toon` 1 LÉGER (3 tons doux), 2 MOYEN (+ textures aplaties
  `r.MipMapLODBias 1,5`, ombres bleu-violet, saturation 1,3, trait fin jusqu'à 18 m), 3 FORT (tons plus marqués, textures
  aplaties 2,5, ombres colorées, saturation 1,45, trait jusqu'à 15 m) ; instances `MI_PP_Toon`, `_Moyen`, `_Fort`. Planche
  `Saved/Claude/S15/toon3/planche.html` (départ, voiture, rue 18, quai 33). Coût : **nul pour les trois** (80,6-81,6 images/s
  contre 80,6-81,6 sans, mesures avec 2 autres Unreal ouverts ; 88 images/s quand le PC est libre). Compilé vert à 12 h 58.
- **13/11, 14 h 30 (rue du départ habillée par S9, kit A)** : FORT corrigé (lumière lissée sur 5 points avant les tons : plus de
  marches sur le trottoir ni l'herbe) ; **touche F8** en jeu (0 normal, 1, 2, 3 ; niveau affiché 2 s ; compilée verte 14 h 13) ;
  **MOYEN allumé** pour l'essai du soir (`HotPoint.Rendu.Toon=2`, décision du chef). Images/s au départ : **98 (pire 1 % 90)**
  pour les 4 niveaux (coût nul ; hêtres de S9 passés en Nanite). Planche `Saved/Claude/S15/toon3/planche.html`.
- **13/11, 15 h 30 (contrôle du chef à 14 h 39 : taches en vue rasante, arbres sans feuilles à 1600 × 900)** : **LÉGER par défaut**
  (`HotPoint.Rendu.Toon=1`, décision du chef ; MOYEN et FORT par F8) ; lumière mesurée **avant l'étalonnage** (image linéaire +
  exposition de la caméra, `BL_SceneColorAfterDOF`) et lissée sur 6 px pour MOYEN et FORT ; trait coupé (contours autour des troncs) ;
  **biais de mip à 0** pour tous les niveaux (il effaçait le masque d'opacité des feuilles). Compilé vert 15 h 28. À 1600 × 900 :
  **~118 images/s, pire 1 % 96-100**, carte graphique 6,8 ms, mémoire vidéo 4,5 Go ; arbres feuillus aux 4 niveaux. Reste : les
  pavés photo du départ font du grain blanc en vue rasante en MOYEN/FORT (texture, pas filtre) : traité par les sols lisses ci-dessous.
- **Suite (ordre du chef, 15 h 30)** : on ne règle plus les seuils. (1) **Sols** : matière maîtresse `M_HP_Sol` sans texture photo
  (`Tools/style/creer_sols.py` : couleur franche, variation douce en coordonnées du monde, joints dessinés ; instances bitume,
  trottoir, dalle, bordure, pavés, herbe), captures avant / après du vrai lanceur (`versions.py --sols`) ; si validé, S9 les pose dans
  sa construction. (2) **Arbres** : feuillage en masses simples aux couleurs franches, sans perte de feuilles à 1600 × 900.
- **Sols, 16 h 30** (`Saved/Claude/S15/sols/planche.html`, vrai lanceur 1600 × 900, 13 h, météo fixée au soleil) : 2e série, bitume gris
  neutre-chaud (le 1er, trop clair, virait au lilas), trottoirs et dalles moins blancs, herbe moins fluo ; coût nul (96,6 contre 96-97
  images/s). Restes : herbe du quai (autre matière, non remplacée), plaques de réparation photo sur la chaussée. Envoyé au chef ; si
  validé, S9 remplace ses matières de sol par `MI_HP_Sol_*` (table : `Tools/style/versions.py --sols`). Le ciel noir de la 1re série
  venait de la météo qui tourne pendant la prise (orage de Good SKY), pas des sols.
- **Arbres** : `Tools/style/creer_feuillage.py` (normales en boule autour du houppier, dégradé franc, transparence d'origine) et
  `versions.py --arbres` prêts ; relevé des textures de feuilles (`lire_arbres.py`) à lancer au prochain créneau de la file.
- **13/11, 17 h 15 (urgent, chef)** : sur les sols lisses posés par S9 à 17 h 05, le rendu dessin animé (même LÉGER) fait des plaques
  sombres à bord dur sur la chaussée, des aplats d'herbe et des ombres d'arbres en paliers (les paliers de lumière, cachés par le grain
  des anciens sols, se voient sur un sol uni). Confirmé dans le vrai lanceur (`Saved/Claude/S15/lanceur/jeu_niveau0.png` contre
  `jeu_niveau1.png`). **Défaut à 0 (rendu normal)** dans `Config/DefaultEngine.ini`, F8 garde 1 à 3 ; herbe `MI_HP_Sol_Herbe` en vert
  plus sourd (mise à jour sur place : `creer_sols.py` n'efface plus ce que la carte utilise). Capture propre : `jeu_final0.png`. Suite :
  le cartoon passera par les matières (sols, feuillage, façades du kit), pas par un filtre sur la lumière.
- **14/11, rue témoin en pente VIEILLE_VILLE_004 (consigne §22 ; note du chef : vue 51 ≈ 9/20)**. Plan de lumière, d'après les
  cotes de S9 (bas -143 ; -537, haut 25 ; -574, basilique 175 ; -575) : axe de la rue vers le haut = lacet -12,4° (vue 52 : -8°).
  Image cible_3 : on monte, soleil bas devant à gauche, façade de gauche au soleil, ombres longues vers la droite et vers nous.
  Soleil voulu : élévation 20-27° (18 h 30-19 h, `PositionSoleil`), placé à ~45° à gauche de l'axe = lacet ≈ -57° (303°). Notre
  course à 18 h 30 met le soleil à 230° (`Azimut`, lumière tournée de +180°) : il faut tourner la course de ≈ +75°. Nouveau réglage
  `HotPoint.Lumiere.DecalageAzimut` (brouillon de HotPointCiel, à compiler après la mise à jour 5.8.4 et la recompilation de S16) ;
  essais 0 / 60 / 90 / 120° aux vues 51 et 52 (`Tools/style/versions.py --pente`), puis valeur posée dans `DefaultEngine.ini`.
  Pavés : `Tools/style/creer_paves.py` (M_HP_Paves, MI_HP_Paves_Granit : bruit cellulaire de Worley en coordonnées du monde, pavés
  de 13 cm étirés de 1,35 en rangs, granit sombre 0,05-0,11, joints 0,02, dos usé +35 %, rugosité 0,55 / joints 0,95). Pierre :
  proposition à S19 (`s15-pierre-douce-pour-s19-1411.md`). Après la 5.8.4 : mesure de référence des images/s avant tout réglage.
3. Écarté : contours noirs épais, aplats sans matière, packs « cozy cartoon » (consigne §16, STYLE.md §1) ; `Content/StylizedMaterials`
   (gravure, hachures, trame) : style « croquis », pas Fortnite.

## Plan (une étape = un commit)

### TSA-0 — Mesure de départ

- [ ] Script `Tools/style/mesurer.py` (Python éditeur, par MCP) : taille de `Content/` par dossier, nombre d'assets, textures par taille (≥ 4096, 2048, ≤ 1024), nombre de matériaux maîtres, triangles des 50 maillages les plus lourds.
- [ ] Images/s, mémoire vidéo et temps de chargement dans 3 scènes : centre dense de la ville neuve, poursuite à 14 joueurs (bots), intérieur de banque.
- [ ] Résultat dans `Docs/Style/Mesure-depart.md` (tableau). **Preuve :** les chiffres, avec la commande qui les donne.

### TSA-1 — Trois versions du style (décision du créateur)

- [ ] Regarder 10 jeux du `STYLE.md` §1 ; écrire pour chacun ce qu'on prend (couleurs, ombres, proportions, matières) dans `Docs/Style/References.md`.
- [ ] Construire la scène de test (`STYLE.md` §9) en **trois versions** : A « Fortnite » (couleurs vives, ombres colorées), B « ROB RUN » (dessin animé simple, très coloré), C mélange des deux. Repères imposés par le créateur le 12/11 : *ROB RUN* et *Fortnite*, très dessin animé et colorés (les versions « Sea of Thieves » et « Valorant » sont retirées).
- [ ] Pour chaque version : captures (rue, 1re personne, voiture), note sur 20 proposée, images/s et mémoire vidéo.
- [ ] **Arrêt bloquant** : le créateur choisit (ou mélange). Inscrire le choix dans `STYLE.md` §1 et §3, sans historique.

### TSA-2 — Matériau maître stylisé

- [ ] Créer `Content/HotPoint/Materiaux/M_HP_Stylise` et ses variantes `M_HP_Stylise_Verre`, `_Eau`, `_Feuillage`, `_Emissif`, réglés sur la version choisie.
- [ ] Paramètres exposés (pas plus) : couleur de base, texture couleur, masque regroupé (rugosité / usure / émissif), force du dégradé, couleur d'usure, reflet peint.
- [ ] Script `Tools/style/convertir_materiaux.py <dossier>` : pour chaque maillage du dossier, crée une instance de `M_HP_Stylise` qui reprend sa texture couleur et la lui assigne ; ne modifie pas le pack d'origine s'il sert ailleurs ; écrit un rapport (assets convertis, ceux à reprendre à la main).
- [ ] Essai sur un bâtiment, une voiture, un policier : rendu ≥ 18/20 avant la suite.

### TSA-3 — Plafonds de textures

- [ ] Dans `Config/DefaultDeviceProfiles.ini` (à créer), imposer les tailles max du `STYLE.md` §10 par groupe de textures (personnages, véhicules, décor, interface, petits objets).
- [ ] Script `Tools/style/classer_textures.py` : range chaque texture dans son groupe d'après le dossier et l'usage.
- [ ] Reconstruire et mesurer le gain disque et mémoire vidéo.

### TSA-4 — Nettoyage des packs

- [ ] Script `Tools/style/non_references.py` : liste ce qu'aucune carte, Blueprint ou Data Table du jeu n'utilise (sans ouvrir les fichiers du pack pour en chercher la source).
- [ ] Envoyer la liste et le gain prévu au créateur en une ligne ; après son « oui », **déplacer** (pas supprimer) vers `D:\Hot Point\HotPoint_Assets\`.
- [ ] Recharger les cartes : zéro référence cassée (journal de l'éditeur filtré sur les erreurs).

### TSA-5 — Géométrie

- [ ] Nanite activé sur le décor statique (bâtiments, rochers, gros objets) ; désactivé sur ce qui bouge, se casse ou est transparent.
- [ ] LOD automatiques à 3 niveaux sur personnages, voitures, armes, végétation animée ; respect des triangles du `STYLE.md` §10 (réduction dans Blender si dépassement).
- [ ] HLOD de World Partition construit pour la ville neuve.

### TSA-6 — Conversion par lots

Une sous-session par dossier propriétaire (`TASKS/_ENCHAINEMENT.md` §4), dans cet ordre : décor de la ville neuve → intérieurs et bâtiments → voitures (carrosseries) → personnages (joueurs, police, civils) → armes → interface.

- [ ] Chaque lot : `convertir_materiaux.py`, `classer_textures.py`, réduction géométrique, puis `verifier_budgets.py` (TSA-7) à zéro erreur.
- [ ] Objets à refaire (packs trop réalistes, civils) : liste envoyée au créateur avec 3 assets notés sur 20 par besoin ; ceux qu'il ne peut pas fournir sont régénérés avec la consigne du `STYLE.md` §8, puis ramenés aux budgets dans Blender.
- [ ] Captures avant / après de chaque lot dans la fiche.

### TSA-7 — Vérificateur de budgets

- [ ] `Tools/style/verifier_budgets.py [dossier]` : liste chaque asset hors budget (triangles, taille de texture, nombre de matériaux, matériau qui n'est pas une instance de `M_HP_Stylise`). Sortie vide = conforme.
- [ ] Essai : un maillage de 100 000 triangles et une texture 4096 ajoutés volontairement en mémoire doivent sortir en erreur.
- [ ] Ajouté au contrôle avant fusion d'un lot visuel, et au validateur des bâtiments (TBE3).

### TSA-8 — Mesure finale

- [ ] Relancer `mesurer.py` et les 3 scènes de TSA-0 ; tableau avant / après dans `Docs/Style/Mesure-depart.md`.
- [ ] Cibles du `STYLE.md` §10 atteintes, sinon dire lesquelles manquent et le lot à reprendre.
- [ ] Corriger les budgets du `STYLE.md` §10 d'après les vraies mesures.

## Critères de fin

- [ ] Version de style choisie par le créateur et écrite dans `STYLE.md`.
- [ ] `verifier_budgets.py Content/` : zéro erreur (ou dépassements justifiés dans cette fiche).
- [ ] Cibles du `STYLE.md` §10 mesurées et atteintes.
- [ ] Aucune référence cassée ; jeu lancé en poursuite à 14 joueurs sans erreur.
- [ ] Note du créateur ≥ 18/20 sur la scène de test.

## Risques

- **Packs réalistes** (police, banque, commissariat, ville) : le matériau maître ne suffit pas toujours ; certains objets devront être refaits (TRELLIS.2 ou Blender). Le rapport de TSA-2 les liste.
- **Personnages** : un policier réaliste à côté d'un civil cartoon casse le style ; les packs de personnages passent en premier dans l'essai de TSA-2.
- **Travail déjà fait** (intérieurs, carrosseries, civil n°1) : à reconvertir ; ne pas lancer de nouvelle série avant TSA-2.

## Rapport de l'agent (10 lignes maximum)

- Fait : TSA-0 (contenu, rendu) ; TSA-1 : 3 versions A/B/C sur la carte, 20 photos, images/s.
- Preuve : `Saved/Claude/S15/style/planche.html`, `versions_20261112_205837.txt`, `Saved/Claude/S15/registre.json`.
- Reste : choix du créateur, puis TSA-2 à TSA-8 ; scènes « poursuite à 14 » et « banque » à mesurer.
- Risques :
- Budget consommé :
