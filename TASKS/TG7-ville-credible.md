# TG7 — Une ville crédible : arbres, façades, routes (27/12)

> **Créateur, 27/12** : « Je souhaite que la qualité du résultat final soit telle qu'elle impressionne même des professionnels qui en vivent. » Étudier de vraies références, comparer les images une par une, corriger le pire d'abord, vérifier le mouvement, faire critiquer par un regard neuf, puis refaire une passe.

Skills appliqués (déjà lus dans la session) : `ue-lighting` (corriger la scène avant les réglages : aucun réglage de lumière touché tant que les formes jouaient faux) ; `ue-performance` (mesurer avant et après, seul).

## Références étudiées

Boulevard Victor-Hugo à Nice (photos NIKAIA 2004), platane du parc des Contades, `cible_3` du créateur. Ce qu'elles ont et que nous n'avions pas : une **voûte de platanes** (fût nu de 4 à 5 m, feuillage percé de lumière), des **étages tous différents** (étage noble mouluré, attique plus bas, corniche à modillons), des **passages piétons**, une usure **fine**.

## Constat de départ (12 vues, `Saved/Claude/TG7/avant/`)

1. Couronnes d'arbres carrées et trouées, feuilles de 40 cm. 2. Fissures de route dessinées au feutre, bitume violet. 3. Enduit « moquette », fenêtres mauves, étages identiques. 4. Trottoirs vides, carrefours sans marquage. 5. Anciens murs plats et dalles brunes entre les façades. 6. Nuages gris à halo blanc. 7. La même enseigne ronde partout.

## Fait

- **Arbres** (`Tools/nature/feuillus.py`) : les branches poussent vers la lumière (colonisation de l'espace, Runions 2007), feuilles de 13 à 22 cm rangées sur des rameaux, ombre du dedans calculée. 14 modèles : 5 platanes, 2 tilleuls, 2 chênes, olivier, 2 pins parasols, 2 buissons. Mêmes noms : toute la ville change sans rien reposer (`importer_feuillus.py`).
- **702 platanes d'avenue** (`plan_alignements.py`, `poser_alignements.py`, acteur `VN_Alignements`) : fût de 4,6 m, voûte tournée vers la rue, jamais dans un carrefour ni devant une lampe ; choc d'une voiture par `Cassables.csv`, aucun obstacle ajouté pour les piétons.
- **Façades** : étage noble (fronton, garde-corps), attique, corniche à modillons, persiennes à lames, consoles (`kit.py`), échangés sur place dans toute la ville (`hierarchie_etages.py`, 26 000 murs). Violet des ombres et grain « moquette » ôtés (`facades_naturel.py`).
- **Anciens murs** : morceaux d'immeubles peints à plat, vus depuis les rues, couverts de vraies façades (`raccords.py`, `poser_raccords.py`, acteur `VN_Fac_Raccords`) ; 12 000 triangles de vieux balcons qui traversaient les façades retirés (`retirer_balcons.py`).
- **Sol** : bitume neutre à grain fin, faïençage de 2 mm au lieu des grandes fissures, joints d'enrobé, gomme aux carrefours, plaques d'égout à relief, rustines rectangulaires, peinture usée ; passages piétons des deux côtés de **chaque** carrefour (`ouvrages.py`) ; pavés en arceaux dans les ruelles (`Tools/style/paves_arcs.py`).
- **Ciel et lointain** : halo blanc des nuages ôté, dessous moins gris ; montagnes boisées.
- **Enseignes** : six métiers en fer forgé (`Tools/facades/enseignes.py`), jamais deux pareilles à moins de 60 m.
- **Mouvement** : `Tools/graphismes/filmer.py` filme le jeu image par image (30 images/s, pas fixe). Trouvé ainsi : les barreaux fins scintillaient à 60 m (épaissis, surface conservée par Nanite).

## Pièges

- Réimporter un modèle venu d'Interchange garde l'ancien **sans rien dire** : lui redonner son fichier source (`scripted_add_filename`), puis contrôler ses bornes.
- `relever_quartiers.py` donne des noms de matières **décalés** : ne se fier qu'à la géométrie.
- Aux angles des îlots, l'immeuble bâti dépasse de 5 à 8 m le rectangle de `Batiments_VilleNeuve.csv`.
- Une pièce absente vidait des milliers de murs à l'échange : le script s'arrête maintenant avant de toucher à la carte.
- Lancer l'éditeur depuis Git Bash : `MSYS2_ARG_CONV_EXCL="/Engine"`, sinon `/Engine/Maps/Entry` devient un chemin de Windows.

## Critique indépendante et deuxième passe (27/12, 21 h)

Un agent neuf a noté les dix vues de jour **10,5/20** en moyenne (boulevard et petite rue 12,5 ; vieille ville et ruelle 8), avec douze défauts localisés. Il n'a **pas** revu la deuxième passe : aucune nouvelle note.

| Défaut relevé | Suite |
|---|---|
| Angles d'immeubles en bandes nues | étages pleins, chaînes de pierre et corniches d'angle (`raccords.py`) |
| Pavés en escalier sur le bitume (rue modèle) | pavés taillés contre une rangée d'arrêt en granit (`rue_modele.py`) |
| L'Arc : cinq boîtes blanches | arc sculpté, 100 000 triangles (`Tools/facades/arc.py`, acteur `VN_Arc_Place`) |
| Enseignes vides, métiers mélangés sous un même store | 846 boutiques d'un seul métier, 24 noms en relief, enseigne assortie (`retoucher_ville.py`, `HotPointCiel.cpp`, `Nommer`) |
| Pignons aveugles | rez-de-chaussée de pierre, couleurs calmées de 15 % |
| Nuit : sol noir, vitres en aplat, ciel trop clair | vitrines et lanternes éclairent le trottoir (40 faisceaux au plus, sans ombre), dedans des vitres dessiné (`vitres_interieur.py`), ciel assombri |
| Pluie : soleil dur, pavés secs | soleil 0,05 sous la pluie, pavés mouillés |
| Lignes à travers les passages piétons, peinture en relief, grilles d'arbre qui dépassent | lignes arrêtées 60 cm avant, peinture à 6 mm sans ombre, grilles encastrées |
| Garde-corps qui scintillent au loin | force 13,9 avant, 5,5 au plus après, même film |

## Reste

- **Corrigé le 28/12, à voir en jeu (`DA1` §7) :** la chaussée ne recevait pas sa « distance à l'axe » : traces de roulement et caniveau écrits dans `sols_textures.py`, invisibles en jeu, car les sols de la carte n'ont pas ces coordonnées. À faire : les donner aux maillages `SM_VN_Sol_*` sans bouger la hauteur du sol, puis TM4.Ville et T0815.Routes.
- Tout le reste est renvoyé aux lots de `DA1` (28/12), car ces surfaces y changent de matière de toute façon : pelouse en touffes (`MI_HP_Herbe`), muret et mer de la corniche, toits à pignons nus, faubourg du port (`VN_Fac_Faubourg`, pas chargé avec la carte dans l'éditeur) → **lot 2** ; dessous rougeâtre des montagnes au bout de la corniche → **lot 3**.

## Contrôles du 27/12 au soir

- **Essais sans image : 27 verts sur 27** (TG1F.Donnees, TG4, TG5, TJ8, TM3.Casse, TM3.Ciel, T06a, T0815, TM4.Ville, TM4.Voies, TM4.Simulation).
- **Chemins de la police recalculés et enregistrés** : 926 points sur la grille de contrôle (934 et 943 lors de relevés précédents), mêmes morceaux à part qu'avant, aucun nouveau. 3 départs sur 3 sur les chemins, 2 reliés à `Depart_3`.
- **Vitesse finale, mesurée le 28/12 : 70 à 83 images/s** ; vraie partie 69 à 83 (`DA1` §7). Avant cela : La mesure `tg7fin2341` (32 à 37 images/s) est **nulle** : un autre jeu du créateur occupait la carte graphique (99 %). Dernière mesure valable, avant les lumières de vitrines, l'Arc et l'herbe dense : 69 à 83 images/s. À refaire en premier (lot 0 de `DA1`), aucun jeu ouvert : `python -I -B Saved/Claude/TG7/mesure_finale.py <nom>` (jour, pluie, nuit).
- **Faute à ne pas refaire** : trois Unreal avec image (deux éditeurs, une mesure) ont tourné entre 23 h 33 et 23 h 45 pendant que le créateur jouait. Avant tout Unreal avec image, regarder si **n'importe quel** jeu tourne, pas seulement Unreal : `nvidia-smi` (occupation de la carte et liste des programmes).
- **Pas vérifié** : partie réelle avec `Tools\Jouer.bat`, réseau, jeu empaqueté, autre carte graphique, orage, brouillard, aube, intérieurs, personnages ; pas de deuxième note par un agent neuf.

Images : `Docs/Style/ville_2712/avant_apres.jpg` et `nuit_et_pluie.jpg`.
