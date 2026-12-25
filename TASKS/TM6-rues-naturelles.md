# TM6 : rues naturelles (24/12)

**État (25/12, après-midi) : LA VILLE D EST DANS LE JEU.** Elle remplace l'ancienne dans le vrai projet (demande du créateur, 25/12). Reste sa note.

## Construction et bascule (25/12, session principale)

**Critique, et ce qui a été corrigé** (`Tools/ville_neuve/`)
- 5 immeubles débordaient sur la chaussée (jusqu'à 5 m²) : réduits ou ôtés (`batiments.hors_chaussee`, `coins_hors_chaussee`). Reste un coin d'auvent de 4 cm, à 3 m de haut.
- Station, 2e station, Super Burger et concession étaient posés sur l'herbe : sol goudronné et accès libre jusqu'à la rue (`_acces`, `esplanade`, `sur_acces`).
- Enseignes sur le bandeau blanc, rien devant les portes des magasins, conteneurs jamais dans un lieu, ampoule dans les planques.
- **Blocs invisibles** : ré-importer une forme dans le même asset lui ajoute une enveloppe solide (un marquage au sol bouchait tout un quartier). `habiller()` la retire.
- `navigation.py` lit les ponts et les lieux du plan ouvert, plus de positions en dur.
- Circulation : un virage de plus de 125° n'est plus permis (150° avant) : au pont Est de l'île, la voiture finissait en reculant.

**Mesuré dans le vrai jeu**
- 34 portes de magasins sur 34 à pied ; police : 23 employés sur 23, 58 objectifs sur 58.
- 105 915 mesures de la chaussée : 0 trou ; 0 rue hors des chemins de la police (448 points) ; 400 trajets de voiture de police sur 400 sans défaut.
- Essais automatiques : voir le journal du 25/12. Photos regardées : 18 vues, 17 intérieurs, 8 lieux, la carte (touche M).

**Refaire la ville** (7 min) : copie `HorsProjet/AtelierVille`, `Saved/Claude/maquette.sh` (Blender), puis `Saved/Claude/villed_tout.sh` du vrai projet, éditeur ouvert avec `-noshaderworker -ModelContextProtocolPort=18770`.

**Pas fait, pas vérifié**
- Conduite à la main. (Fait depuis : 63 images par seconde ; partie de 46 min par une machine, sans panne ; poursuite de police.)
- `test_rares` rouge (pas de voiture rare devant la concession), déjà rouge avant.
- `T0815.Obstacles` varie d'un passage à l'autre (0, 2 et 4 petits chocs pour 3 permis), sur une autre carte.
- Quai Ouest et boulevard de la Gare : 3 endroits où l'asphalte touche une autre route sans trottoir.

## Avant la bascule (état au 25/12, 01 h 50)


## Demande du créateur

« La Maps est pas naturelle certain rue sont parfaitement carrée […] crée une carte avec des rue nauturellement déformé avec des route et rue différente et style différent ». Images ElevenLabs demandées pour s'aider.

## Le défaut, mesuré (plan d'aujourd'hui)

80 % de la longueur des rues est droite, 52 % des carrefours sont en croix, la même « rue » de 26 m fait presque tout.

## Méthode

1. Les grandes voies sont dessinées à la main (`Routes.csv`) : avenues courbes, quais, ponts, boucle du port. Elles découpent la ville en grands pâtés.
2. Chaque grand pâté est coupé en deux par une rue courbe qui va d'une voie à une autre, à peu près d'équerre, et on recommence jusqu'à la bonne taille. Donc aucune impasse, surtout des carrefours en T, des pâtés tous différents. Les premières coupes sont larges, les dernières étroites. Graine fixe : même plan à chaque fois.
3. Chaque quartier a son réglage (taille des pâtés, déformation, centre, allongement, part de croix, types de rues, placettes).
4. Tout passe par le contrôle existant : rayons de virage, largeurs, eau, ponts, lieux, chevauchements.

Outils : `Tools/ville_neuve/rues_naturelles.py` (traceur), `plan.py` (formes COURBE et NATURELLE, motif NATUREL ; le plan d'aujourd'hui donne le même résultat qu'avant). Nouveau type **PETITE_RUE** : 15 m, une voie par sens. Les brouillons sont hors Git : `Saved/Claude/TM6/plans/` (`variantes.py`, `dessin.py`, `planche.png`).

## Sources

- Villes de jeu (hiérarchie, places de 30 à 35 m, pas de longue avenue droite sur l'horizon, quartiers, repères) : https://www.gamedeveloper.com/design/urban-design-and-the-creation-of-videogame-cities
- Mafia 3 (petites rues qui se jettent dans les grandes, grandes voies jamais en impasse, repères aux carrefours) : https://80.lv/articles/hidden-design-decisions-behind-believable-open-world-cities
- Ordre des rues dans de vraies villes (vieilles villes européennes bien moins ordonnées et plus sinueuses) : https://link.springer.com/article/10.1007/s41109-019-0189-1 (résumé et texte lus, tableau détaillé non lu)
- Tracé de rues par programme (Chen et al., SIGGRAPH 2008) : https://web.engr.oregonstate.edu/~zhange/images/street_sig08.pdf

Skills utilisés : `unreal-pcg-python` (graine fixe, génération dans l'éditeur seulement ; `rues_naturelles.py`), `ue-world-level-streaming` (une seule carte continue ; reconstruction à venir).

## Les quatre plans (contrôle : 0 erreur, 0 impasse chacun)

| Plan | Note | Rues droites | Croix | Carrefours | Longueur | Pour le jeu |
|---|---|---|---|---|---|---|
| D. La mosaïque | **18** | 24 % | 22 % | 163 | 24,5 km | chaque quartier se reconnaît ; vitesse sur les avenues, cachettes dans les ruelles |
| A. Le vieux port | 16 | 21 % | 20 % | 209 | 26,9 km | le plus naturel, bon pour fuir ; on s'y perd, on roule moins vite |
| C. Les grandes courbes | 15 | 23 % | 18 % | 141 | 22,8 km | belles poursuites ; moins de cachettes à pied |
| B. Les grands boulevards | 13 | 32 % | 22 % | 162 | 24,4 km | facile de s'orienter ; encore trop droit |

« Droite » = rayon de plus de 1 500 m. Les notes sont un avis, pas une mesure.

**Conseil : D.**
- Abus : dans A, un voleur malin tourne sans fin dans les ruelles et la police ne le revoit jamais. D garde des avenues entre les quartiers, où la police peut reprendre la main.
- Vécu du perdant : dans A, on perd parce qu'on est égaré ; dans D, on sait dans quel quartier on est.
- Identité : une ville portuaire avec une histoire, différente à chaque quartier.

## Choix du créateur et passation (25/12)

**Il a choisi « D, la mosaïque ».** Puis, le 25/12 : « ok transmet ce que tu a fait alors dans l'autre session que'elle critique procede au amélioration si elle trouve puis le rempalce par la ville D ». La suite (critique, améliorations, remplacement) revient donc à la session principale. La session « rues naturelles » s'arrête là et ne touche plus à la ville.

**État : la ville D existe en données et en maquette, dans une copie. Rien n'est encore construit dans Unreal, et la ville du jeu n'a pas changé.**

### Reprise après l'arrêt du PC (25/12, 01:48)

- **Où on en est** : étape 1 de « Ordre conseillé » (plus bas), pas commencée. Aucun Unreal de cette tâche n'était ouvert, rien n'est à moitié écrit.
- **Fichiers** : tout est sur le disque, dans la copie. `Tools`, `Data` et `Source` y sont enregistrés dans son petit dépôt local (`bea72ad`). La maquette exportée est dans `Saved/Claude/TM3/blender` de la copie (sur ce PC seulement ; se refait en 90 s : `tout_construire.ps1 -SansUnreal`). **La copie n'est pas sur GitHub : ne pas l'effacer.**
- **Prochaine étape exacte** : la session principale lit cette partie, critique le plan et les changements (`git diff 31ff1d2 HEAD` dans la copie), y reporte ses versions de `navigation.py`, `devantures.py`, des CSV Commerces, de `DefaultEngine.ini` et de `Source/`, puis lance la première construction Unreal dans la copie (`TM3_ETAPES=nouveau_plan`).
- Message de passation envoyé à la session principale à 01:35, lecture non confirmée. S'il s'est perdu avec l'arrêt, cette partie le remplace.
- `Content/HotPoint`, `Content/Commerces` et `Content/Commissariat` de la copie sont des liens : un script qui y écrit modifie le vrai jeu (à vérifier pour `importer_etals` et `commissariat_unreal`).

### Où c'est

- Copie de travail : `D:\Hot Point\HorsProjet\AtelierVille\HotPoint`.
- **Danger** : la plupart des dossiers de `Content`, et `Plugins`, y sont des liens vers le vrai projet. Y écrire modifie le vrai projet. Pour effacer la copie : `rmdir` sur chaque lien d'abord, jamais d'effacement récursif (`LISEZMOI-ATELIER.txt`). Vraies copies : `Content/VilleNeuve`, `Content/Fab_VilleNeuve`, `Content/__ExternalActors__/VilleNeuve`, `Config`, `Source`, `Tools`, `Data`, `Binaries`.
- Petit dépôt Git local dans la copie (Tools, Data, Source). Tout ce qui a changé : `git diff 31ff1d2 HEAD` (ignorer les `.pyc`). La base est le vrai projet tel qu'il était le 25/12, avant les dernières retouches de la session principale.

### Fait et contrôlé dans la copie (25/12, 01:35, après la dernière correction)

- `plan.py` : 0 erreur, 0 remarque. Maquette et export verts : 116 FBX, 34 709 objets posés, 1 028 bâtiments. Distributeurs verts.
- Verts : test_rues_naturelles 4, test_formes 21, test_plan 16, test_rues 15, test_packs 8 (dont 1 sauté), test_decalques 5, test_outils 9, test_vitrines 6 ; Blender : test_blender 7, test_bruit 5, test_decor 4.
- Rouge : `test_rares` (concession sans voiture rare). Déjà rouge dans la ville actuelle.
- Images regardées : vues Blender (d'avant la correction des lieux et des squares) et carte du jeu redessinée (`Saved/Claude/TJ1/carte/carte_ville_nord.png`).

### Décisions prises

- Nouveau type `PETITE_RUE` (15 m, zone 30), entre la rue et la ruelle.
- Banques, bijouterie, pharmacie, parking, bar, boulangerie, commissariat, musée : jamais sur une ruelle.
- 5 squares sans immeuble. Quand deux quartiers se superposent, le premier de `Quartiers.csv` gagne (`blender/sol.py`).
- **Petits magasins** : `MAGASINS_DU_KIT` (`blender/batiments.py`) ne fabrique plus l'immeuble peint sans porte ; il reste l'enseigne, et le bâtiment ouvert vient de `devantures.appliquer()`. Jamais vu dans Unreal : à comparer avec la réparation des portes de la session principale, et ne garder qu'une méthode.
- Le commissariat, ses départs, les médecins, la voirie et les vitrines suivent le plan au lieu de positions fixes.

### Écrit mais jamais exécuté

- `construire.py`, mode `TM3_ETAPES=nouveau_plan` : remplace les formes dans les mêmes assets et refait objets, kits, reliefs, façades, départs, en gardant ciel, lumière et matières réglés depuis.
- `couches.py` : pose les finitions (rives, marina, pignons, forêt, devantures, commissariat).
- `vues_rues.py` et les nouvelles vues de `photos_jeu.py` (seules les positions ont été calculées).
- Changements de `appliquer_voirie.py`, `controler_voirie.py`, `poser_vitrines.py`, `commissariat_unreal.py`.

### À critiquer en premier

1. `nouveau_plan` ne refait ni l'étape `eau`, ni `bords`, ni `lumiere` : vérifier que les acteurs `VN_EauFlux_*` et `VN_Bord_*` vont encore avec le plan D.
2. `navigation.py` : `PONTS` est écrit en dur pour l'ancienne ville (à calculer avec `Plan().analyser().ponts`), et le chemin de `Batiments_VilleNeuve.csv` vise le vrai projet, donc l'ancienne ville si on le lance depuis la copie.
3. `navigation.py` et `devantures.py` : la copie a les anciennes versions ; prendre celles de la session principale.
4. `Data/Rampes.csv` : positions fixes, à regarder. Idem `choisir_commerces.py` (PERSPECTIVES) et la position (60 ; -450) de `batiments.py`.
5. `medecins.py` : un des 8 médecins est hors de tout quartier.
6. Le mobilier de la ville D n'a pas encore la passe de voirie : `Mobilier_VilleNeuve.csv` changera encore.

### Ordre conseillé

1. Récupérer dans la copie les versions finales de la session principale : `navigation.py`, `devantures.py`, `Commerces_Kit.csv`, `Commerces_Mobilier.csv`, `DefaultEngine.ini`, `Source/`.
2. File Unreal, puis dans la copie : `TM3_ETAPES=nouveau_plan`, `lancer_unreal.py construire`, puis `lancer_unreal.py verifier`.
3. Voirie : `releve_voirie`, `voirie.py --initialiser` (le dossier `Saved/Claude/TM6` de la copie est déjà vidé pour cela ; l'ancien est dans `TM6_ancien`), `appliquer_voirie`, report de `mobilier.csv` dans `Data/VilleNeuve/Mobilier_VilleNeuve.csv`, `releve_voirie`, `controler_voirie.py`.
4. Vitrines (`importer_etals`, `poser_vitrines`, `ambiance_vitrines.py --ecrire`).
5. Calculs `rives.py`, `marina.py`, `pignons.py`, `foret.py`, puis `lancer_unreal.py couches`.
6. `points_apparition.py`, `medecins.py`, `rues_essai.py` ; `navigation.py` ; image de la carte (`faire_interface_jeu.py`).
   **Attention** : `faire_interface_jeu.py` écrit dans `/Game/HotPoint/Interface`, qui est un lien : à lancer seulement après la bascule, dans le vrai projet.
7. Vérifier : photos (`photos_jeu.py`), images par seconde, circulation, piétons, police, lieux atteignables à pied, essais.
8. Bascule en une fois dans le vrai projet, verrous LFS pris : Tools et Data modifiés, `Data/CirculationRoutes.csv`, `Content/VilleNeuve`, `Content/__ExternalActors__/VilleNeuve`. L'ancienne ville reste jouable jusque-là.

### Pas fait

- Tout ce qui demande Unreal : aspect dans le jeu, conduite, circulation, piétons, police, images par seconde, essais du jeu.
- Images ElevenLabs : aucune, le connecteur n'est pas relié. Aucun crédit dépensé.
