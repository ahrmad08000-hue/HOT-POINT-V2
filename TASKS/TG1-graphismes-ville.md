# TG1 — Graphismes de la ville : de 6/20 à ses images

> **Créateur, 25/12** : « il faut encore bosser tous les immeubles et maisons, les rues, les éclairages, car actuellement c'est 6/20 comme graphismes, on est très loin » ; et : « je ne peux pas donner un avis si le jeu n'est pas complet ».

## Décisions (25/12)

1. **Sa note de la partie de 45 min ne bloque plus rien.** Elle se donne quand le jeu est complet (après la couche 3). Raison : il ne peut pas juger un jeu dont l'essentiel manque. Risque accepté : un défaut de plaisir se verra plus tard ; parade : les essais automatiques et la partie jouée par une machine restent obligatoires à chaque palier.
2. **Les graphismes passent d'abord**, puis la couche 2 (`GDD-COMPLET-VAGUES.md`).
3. **On lui demande un avis seulement sur ce qui est fini et visible** : d'abord une rue modèle, à côté de son image cible.
4. **La cible** : ses 8 images (`Saved/Claude/Style/references_createur_1311/`), qui tranchent en cas de doute (`STYLE.md` §1). La pierre claire devient donc la couleur dominante ; les façades vives (choix A) restent en accents.

## Constat (18 photos de la ville D, `Saved/Claude/villed1.jpg` et `villed2.jpg`, face aux cibles 1, 3 et 4)

| # | Ce qui cloche | Mesure ou preuve | Dans ses images |
|---|---|---|---|
| 1 | Immeubles tous pareils | 853 bâtiments sur 1 028 (83 %) ont le même style, `CENTRE_ILOT_FERME` ; longues barres au même toit | hauteurs, toits, portes et murs qui changent à chaque maison |
| 2 | Routes géantes et vides | avenue de 3 voies de 4 m par sens (24 m), boulevard 32 m ; le bitume remplit la moitié basse des photos | rue étroite, pavés, arbres et voitures des deux côtés |
| 3 | Rien au bord des rues | 289 voitures garées pour toute la ville ; trottoirs nus | marches, murets, pots, fleurs, bornes, scooters, feuilles au sol |
| 4 | Lumière dure et froide | ombres bleu-gris, une ruelle presque noire (photo 6), lampes sans effet le jour | soleil doré, ombres violettes claires, sol qui reflète |
| 5 | Murs et sols plats | enduit uni, pelouse vert fluo en aplat | blocs de pierre dessinés, lierre, usure |
| 6 | Maisons d'un autre style | maison blanche réaliste au bord de la route (`TJ1/sortieD/ecran_8.png`) | maisons de pierre, volets bleus |
| 7 | Fond répétitif | montagnes couvertes du même arbre | colline habitée avec un grand monument |

## Étapes

- [x] **A. Rue modèle** (faite le 25/12 ; **note du créateur : 17/20** ; améliorée le soir même, détail plus bas) : une rue du centre d'environ 100 m, refaite entièrement (façades, sol, bords, plantes, lumière), au plus près de `cible_3`. Un seul essai, photos en jeu au même endroit avant et après. **Il la note.**
- [ ] **B. Lumière de toute la ville** : ombres débouchées, or et violet, sols qui reflètent ; jour, soir, nuit, pluie. **Nuit et pluie faites le 26/12** (détail en bas) ; restent le midi et le matin, à comparer à ses images.
- [ ] **C. Immeubles** : au moins 6 familles de façades, toits et rez-de-chaussée variés ; aucune barre du même modèle au-delà de 3 immeubles.
- [ ] **D. Rues** : avenues resserrées ou habillées (arbres, stationnement, terre-plein), pavés au centre, bords de rue remplis.
- [ ] **E. Maisons** : villas et village refaits dans le même style.
- [ ] **F. Fond** : colline et monument visibles de loin ; pelouses et montagnes.
- [ ] **G. Intérieurs, voitures, personnages** : même comparaison avec ses images.

## Règles à tenir

- Ses assets d'abord ; pour un modèle qui manque, 3 choix notés sur 20 avant de créer.
- Images par seconde : jamais sous 60 au même endroit. Le 26/12, 3440 × 1440, jour et nuit : colline 63, nef 63, rue 76.
- Après tout changement de rue ou de mur : portes (34 sur 34), chemins de la police, trous dans les routes, essais réseau si la conduite est touchée.
- Le modèle de conduite reste gelé (20/20).
- Tracé des rues modifié (étape D) : relancer `python -I -B Tools/sortie/aires.py` (24 lieux de rendez-vous du fourgon ; `--controle` dit si c'est nécessaire).

## A. Rue modèle (25/12) : `VIEILLE_VILLE_004`, 171 m en pente

Skills utilisés : `ue-lighting` (« Fix the scene, not the cvars » : formes et matières d'abord, lumière en dernier, par le fichier de réglages) ; `ue-assets` (Nanite avec `Preserve Area` pour les feuilles ; aucune collision ajoutée au sol).

- **ElevenLabs** : demandé par le créateur, **pas utilisé** : le connecteur n'est pas relié à cette session (« Needs authentication »). La pierre peinte vient d'une texture ChatGPT du 19/12 ; à refaire avec ElevenLabs une fois reconnecté (`PIERRE` dans `pierre_matiere.py`).
- **Sol** (`Tools/ville_neuve/modele_releve.py`, `Tools/facades/rue_modele.py`) : 12 646 pavés, 283 bordures, 1 941 dalles, 1 838 feuilles mortes, herbes ; vraie géométrie, 2 cm au-dessus du sol de la ville, sans collision (conduite et pas inchangés).
- **Pièces du kit** (`kit_rue.py`, donc partout où elles servent en ville) : lierre, hortensias, pots, bacs en vraies feuilles ; lampadaire et borne moulurés ; creux sombres autour des fenêtres bouchés.
- **Pierre peinte** sur toutes les façades du kit (`Tools/graphismes/pierre_matiere.py`).
- **Pose** (`Tools/ville_neuve/rue_modele_pose.py`, acteur `VN_RueModele`) : 63 lierres, 8 arbres, 17 pots et bacs, 2 scooters.
- **Lumière de toute la ville** (`Config/DefaultEngine.ini`) : soleil plus doré, ombres plus claires et violettes, plus de rebond.
- **Mesures** : dans la rue en 3440 × 1440, 68 images par seconde avec, 71 sans l'acteur (pire 1 % : 53 et 51). Portes 34 sur 34, police 23 sur 23 et 58 sur 58. Essais verts : TM3.Ciel, TM3.Casse, T0815.Routes, TM4.Ville, TM4.Voies, T06a.Pose, T06a.Reperes, TSA.
- **Rouge réparé** : `HotPoint.TSA.Calcul`. L'essai supposait que rien ne touche le premier côté du parc ; faux depuis la ville D. Il cherche maintenant un côté isolé ; vert. Le jeu n'avait pas de défaut.
- **Preuves** : `Saved/Claude/TG1/comparaison.jpg`, `avant/`, `apres/`. Photos à 18 h et 18 h 30 seulement : nuit et pluie non regardées avec la nouvelle lumière.
- **Écarts restants avec cible_3** : pas de colline ni de monument au bout ; soleil moins rasant ; pas de muret à grille ; grands pignons unis ; coin de trottoir mal fini au carrefour du milieu (vue 76) ; voitures et passants absents des photos.
- **Piège** : réimporter une pièce existante perd ses couleurs de sommets si le réglage enregistré dans la pièce est « Ignore » ; `importer_pieces.py` le remet à « Replace ».
- **Refaire** : éditeur ouvert, `modele_releve.py`, `modele_murs.py`, puis Blender (`rue_modele.py`), `importer_pieces.py`, `rue_modele_pose.py`.

### Amélioration après la note de 17/20 (25/12, soir)

- **Demande** : « c'est désormais connecté, voir si tu peux améliorer ou prendre de meilleurs designs ». ElevenLabs est bien relié au compte (« Elevenlabs MCP »), mais pas encore visible dans cette session : à allumer par le créateur (menu « + », Connecteurs).
- **Muret et grille** de cible_3 le long du jardin (113 à 137 m), lierre et arbustes ; solide.
- **Pans de mur nus** des coins d'îlots : vraies façades de pierre (`modele_pignons.py`, puis `facades()` dans `rue_modele_pose.py`). Une devanture n'est jamais recouverte (tranche de mur qui ne descend pas au sol : écartée).
- **Carrefour du milieu** : plus de dalles qui se chevauchent ; le trottoir de la ville reste dans l'évasement.
- **Pluie** : pavés, dalles et bordures foncent et brillent (`Humidite`, `pierre_matiere.py`).
- **Chemins de la police recalculés et enregistrés** (muret solide) : toutes les rues autour sont reliées (contrôle tous les 10 m) ; portes 34 sur 34, police 23 sur 23 et 58 sur 58.
- **Essais** : 24 verts sur 24 (TM3.Ciel, TM3.Casse, T0815.Routes, TM4.Ville, T06a.Pose, T06a.Reperes, TSA).
- **Vitesse** : 67 images par seconde dans la rue (pire 1 % : 47), 68 (53) avant ces ajouts ; 3440 × 1440. **Vu en passant** : la nuit, les pelouses sont trop vertes et trop claires (étape B).
- **Monument de la colline** : ce sont deux boîtes blanches. À refaire : 3 dessins par ElevenLabs, le créateur choisit, puis construction.
- **Preuve** : `Saved/Claude/TG1/comparaison2.jpg`.

## F1. Monument de la colline : trois dessins (25/12, nuit) ; **choisi : A**, suite dans `TG1F-cathedrale.md`

- **ElevenLabs marche** : cette conversation ne reçoit pas ses outils, mais la commande `claude -p` (même compte) les a. Toujours nommer les outils exacts `mcp__claude_ai_Elevenlabs_MCP__…` : l'autre connecteur, « claude.ai ElevenLabs », ne fait pas d'images.
- **Dépensé** : 285 crédits pour 3 images (`gpt-image-2.5-sunburst`, 16:9, 1280 × 720, qualité haute, moitié prix en ce moment). Compteur : 4 432 sur 30 040, dépassement 0.
- **Dessins** : `Saved/Claude/TG1/monument/choix_A.jpg`, `choix_B.jpg`, `choix_C.jpg` (regardés, aucun texte ni logo, aucune tour moderne).

| | Dessin | Pour | Contre | Note |
| --- | --- | --- | --- | --- |
| A | Cathédrale à deux clochers | la plus proche de ses images cibles | rappelle une cathédrale réelle très connue : façade à changer ; un seul volume, peu de jeu autour | 16 |
| **B** | **Abbaye fortifiée, un clocher à toit vert** | silhouette unique, reconnue de loin ; remparts, porte et pont font un lieu de braquage plus tard | la plus longue à construire ; un clocher au lieu de deux | **18** |
| C | Sanctuaire à grand dôme | belle esplanade ouverte | silhouette plus courante ; peu de cachettes | 14 |

- **Avis** : B. Abus possible : tenir le pont à deux ; il faudra au moins trois accès (pont, escalier des terrasses, brèche dans le rempart). Le perdant doit pouvoir fuir par les terrasses.
- **Ensuite** : construction dans Blender avec le kit de pierre, au sommet (175, -575), sans changer la route de la colline.

## B. La nuit (26/12), d'après cible_6 (rue de nuit, monument illuminé)

Skill utilisé : `ue-lighting` (déjà lu ; règle appliquée : corriger la scène avant les réglages : matière de l'herbe et projecteurs d'abord, couleur de l'image ensuite).

- **Avant** : pelouses vert fluo sous la lune, ciel bleu vif, cathédrale éteinte.
- **Ciel** bleu nuit, **lune et ombres** violettes, couleurs calmées dans le sombre seulement : lampes, fenêtres et enseignes gardent leurs couleurs. Réglages `HotPoint.Lumiere.NuitViolet`, `NuitCouleurs`, `NuitClarte` (`HotPointCiel.cpp`, valeurs dans `Config/DefaultEngine.ini`).
- **Herbe** (`Tools/graphismes/sols_textures.py`) : un quart de vert en moins le jour, sombre et bleutée la nuit. Vaut pour toutes les pelouses de la ville.
- **Cathédrale illuminée** : 12 projecteurs (`Tools/cathedrale/projecteurs.py`), allumés au crépuscule par le ciel (étiquette `HP_Nuit`, à reprendre pour l'Arc, la gare, le musée).
- **Vitesse** : les projecteurs et la nuit coûtent 0,3 ms.
- **Preuve** : `Docs/Style/nuit_2612/nuit_et_pluie.jpg`.
- **Encore à faire** : quelques arbres clairs ressortent la nuit ; pelouse du jour encore vive (étape F) ; projecteurs des autres monuments ; peu de lampadaires visibles sur les boulevards.

## Juger face aux AAA (26/12, demande du créateur)

> « Le château est vraiment beaucoup trop coloré, pas assez naturel. Les nuages font trop foncé durant la nuit. Juge honnêtement chaque image et compare-la à des jeux AAA. Si ce n'est pas le cas, dis-moi quelles règles t'empêchent. »

**Images de comparaison** (pages officielles Steam, regardées le 26/12) : *Assassin's Creed Unity* (ville, cathédrale), *Hogwarts Legacy* (château stylisé, intérieur, paysage). 20 = leur niveau.

| Vue | Matin du 26/12 | Après | Ce qui manque |
| --- | --- | --- | --- |
| Cathédrale, soir (B0) | 8 | 12,5 | montagnes en blocs, arbres grossiers (remplacés par TG2) |
| Cathédrale, nuit (A1) | 9 | 12 | porches trop éclairés, sol lisse |
| Nef (A2) | 8 | 8,5 | lumière plate, or et tapis sans matière, bancs en boîtes |
| Boulevard (70) | 6 | 7 | façades plates, fenêtres peintes, route vide |

**Fin de la journée du 26/12** (avec les arbres de TG2, la roche des montagnes et la nouvelle lumière intérieure) : cathédrale le soir **14,5**, la nuit **13,5**, croisée **14**, crypte **12**, nef **11,5**, boulevard **8**. Aucune n'est encore au niveau AAA (18 et plus). Vitesse : colline 78, nef 69, rue 85 images/s.

**Suite, dans l'ordre** : 1. boulevard et immeubles (8 : le plus faible, et 83 % des façades du même style) ; 2. routes et pelouses (bords, herbe en volume) ; 3. ombres fines du moteur à réessayer sous 5.9 ; 4. intérieur : bancs et chapiteaux sculptés, fente dans la voûte du bras de transept (ligne bleue, vue A3).

**Ce que ces jeux ont et que nous n'avions pas** : l'air qui pâlit le lointain ; une pierre grise, salie ; des nuages sans contour ; une seule lumière forte ; peu de couleurs vives.

**Fait aussi** : montagnes (`Tools/graphismes/montagne_matiere.py` : ravines et roche dans la matière, aucune géométrie en plus) ; intérieur (lampes trois fois plus douces, soleil par les fenêtres hautes, étiquette `HP_Jour`, verre qui laisse passer le jour, or patiné, tapis usé) ; pelouse calmée.

**Fait** : patine de la pierre (`PATINE` dans `Tools/cathedrale/importer.py`), vitraux sombres du dehors le jour, projecteurs deux fois plus doux, brume de distance (`HotPoint.Lumiere.Air`), nuages gris à bords fondus et clairs la nuit, violet et saturation baissés, filtre « dessin animé » éteint (`HotPoint.Rendu.Toon=0`, touche F8 pour comparer). Vitesse inchangée : 64, 63 et 77 images/s.

### Ce qui empêche le niveau AAA

1. **Des règles à nous, dépassées depuis aujourd'hui** (`STYLE.md`) : « couleurs vives », « pas de texture photo », « feuillage en masses, pas de feuilles une à une », filtre dessin animé. Elles tirent vers le jouet. Remplacées par « moins de couleur, plus de naturel ».
2. **La façon de construire** : murs, montagnes et meubles sont écrits par programme (boîtes, plans, courbes). Un studio AAA sculpte et numérise de vraies pierres. Sans modèles sculptés, la forme de près reste pauvre.
3. **La quantité** : 83 % des immeubles ont le même style ; un studio a des centaines d'artistes pendant des années. Ici il faut choisir : peu de lieux, mais finis.
4. **La technique** : ombres fines du moteur éteintes (elles faisaient planter la carte graphique en octobre, à réessayer sous 5.9) ; 60 images/s en 3440 × 1440 obligatoires.
5. **Mon jugement** : je me comparais à la veille, pas aux vrais jeux. Règle depuis : une note et une image AAA à côté de chaque photo.

## D. Rues : les défauts du tour à pied (26/12, relevés par TG2 sur 456 photos)

- **Bordures dressées en pleine rue (4,9 km)** : l'arrondi des coins était tracé tout droit alors que les rues sont courbes ; il restait des lamelles de trottoir de quelques millimètres. Corrigé dans `blender/sol.py` (`arrondis`, `absorber_lamelles`), recompté : 0.
- **Boutiques sur l'herbe** : un trottoir les entoure et rejoint la rue (`parvis`). Reste une petite pelouse en coin, FAUBOURG_GARE_109.
- **Coins de ruelles** : pavés jusqu'au bout (avant : éclats d'asphalte).
- **Sortie du commissariat** : sept plaques bancales ôtées ; le trottoir s'abaisse (`bateaux`).
- **Parapets des ponts** : pierre claire à la place du gris foncé.
- **Cathédrale** : fente de la voûte bouchée (`raccord`).
- **Contrôles** : portes 34 sur 34, objectifs de la police 67 sur 67, TM4.Ville, TM4.Voies, T0815.Routes, TM3.Casse.Ville, T06a.Pose verts. Vitesse et serveur dédié : pas remesurés.
- **Décidé, sans changement** : les ruelles (4,5 m de pavés) n'ont pas de trottoir utile, les boutiques vont jusqu'au bord, comme dans une vraie vieille ville. **À vérifier** : aucun passant ne doit y marcher à travers une devanture.
- **Poser le sol seul** : `blender/sol.py` (10 s), puis importer `SM_VN_Sol_*` et `SM_VN_Tablier_*` avec `importer_fbx` et `habiller` de `construire.py`. **Piège** : à la réimportation, un morceau peut prendre la matière du voisin ; vérifier les cases (`get_lod_material_slot`).
- **Preuve** : `Docs/Style/rues_2612/avant_apres.jpg`.

## E. Lumière des ruelles, murs, route (26/12, après-midi)

- **Ruelles noires en plein jour : corrigé.** Cause prouvée : après un saut (réapparition, téléportation), la carte du volume qui sert à la lumière rebondie (Global Distance Field) reste périmée et bouche la rue. `FHotPointVolumeLumiere` (`HotPointCiel`) la refait à 100 m du dernier passage, puis 1,5 s après. Même trajet : clarté 31 puis 122 avec, 31 puis 29 sans. En roulant à 90 km/h, aucun noir avec ni sans. Le réglage permanent d'Epic coûtait 14 images/s. Reste : environ 1,5 s sombre juste après le saut. Preuve : `Docs/Style/rues_2612/ruelle_noire_cause.jpg`.
- **Ombres virtuelles : non.** 0 plantage en 4 lancements, même vitesse, mais aucun gain visible et 512 Mo de mémoire vidéo en plus.
- **Murs vieillis** : `Tools/graphismes/usure_facades.py` (relief de l'enduit, taches et coulures selon la place dans la ville, moulures patinées). Se voit de près, presque pas de loin. Vitesse pas remesurée. Preuve : `murs_avant_apres.jpg`.
- **Route : ÉCRIT, PAS POSÉ, jamais vu en jeu.** `blender/sol.py` (`route_uv` : distance à l'axe, demi-largeur) et `sols_textures.py` (roulement, huile, fissures, caniveau, plus de bleu violet). Les FBX sont exportés (`Saved/Claude/TM3/blender/sol`, les anciens dans `Saved/Claude/TG1/sol_avant`).
  **Reprendre** : réserver `SM_VN_Sol_*`, `SM_VN_Tablier_*`, `M_HP_Sol`, `MI_HP_Sol_*` ; éditeur 18770 ; `Saved/Claude/TG1/sol_pose.py`, puis `cases1.py` ; `sols_textures.py` avec `SANS_IMPORT = 1` ; photos 70, 76, B4 ; vérifier que la hauteur du sol n'a pas bougé, puis la vitesse, TM4.Ville, T0815.Routes.
- **En attente du créateur** : calmer ou non les couleurs vives des immeubles.

## F. Après Codex : contrôles et faubourg du port (26/12, 15 h à 16 h)

- **Travail de Codex (TJ8, d810ddb6d) contrôlé, pas modifié** (consigne du créateur) : 178 essais verts (tir, arrestation, voiture, casse, réseau), puis T06a, S13, T26b, T36, T48, T49, T08c, TM2, TS, T79, TG1F, TM4 (TM4.Reseau vert seul, rouge quand trois Unreal tournent). Portes 34 sur 34, objectifs 67 sur 67. Vitesse : pas mesurée après lui.
- **À décider par le créateur** : les fissures de ma matière de route font de larges traînées floues aux carrefours (photo 76). Codex l'a posée : je n'y touche pas sans son accord.
- **Couleurs des immeubles du centre : réglé**, on garde celles de Codex.
- **Faubourg du port** (89 barres grises, 8/20) : `Tools/ville_neuve/faubourg.py` et `poser_faubourg.py`, un acteur à part `VN_Fac_Faubourg` : maisons accolées à volets, portes, corniches, hortensias, allées. Aucune pièce nouvelle ; nuancier de Codex. Six photos regardées : très net progrès.
  **Reposé et contrôlé (16 h)** : teintes tirées de 28 % vers la pierre, 1 immeuble moderne sur 10, chemins de la police recalculés. Portes 34 sur 34, objectifs 67 sur 67, employés 28 sur 29 ; 24 essais verts (TM4, T0815, T37, TM3.Casse, T06a.Pose, TJ8). Preuve : `Docs/Style/faubourg_2612/avant_apres.jpg`. Note honnête face aux AAA : 8 avant, 11 maintenant ; il manque de la vie au sol (clôtures, linge, vélos, herbe en relief), les pelouses restent nues.
  **Pas mesuré : la vitesse** (21 936 pièces de plus ; le créateur jouait, une mesure aurait été fausse).
- **Coupure du PC à 15 h 35** : voir `CONSIGNE.md`, « Unreal : une charge à la fois ».
