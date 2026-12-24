# TM6 : rues naturelles (24/12)

**État : quatre plans prêts, on attend le choix du créateur. La ville du jeu n'a pas changé.**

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

## Pas fait, pas vérifié

- Images ElevenLabs : aucune. Le connecteur n'est plus relié à Claude ; le créateur doit le rebrancher. Aucun crédit dépensé.
- Rien n'est construit dans Unreal : ni conduite, ni circulation, ni images par seconde.
- `test_plan.py` : un essai rouge, déjà rouge avant (`test_une_zone_de_jeu_de_2_km2_est_acceptee`, règle périmée). À réparer.
- `test_formes.py` : un essai rouge, déjà rouge avant (`test_une_boucle_donne_un_anneau_de_la_bonne_aire`, même chiffre avec la version enregistrée). À comprendre avant de reconstruire : il touche la surface des boucles.
- Pas encore d'essai automatique pour `rues_naturelles.py`.

## Suite après son choix

1. Copier le plan choisi dans `Data/VilleNeuve/` (Routes, Quartiers, TypesRoutes, RuesTracees, Places, lieux).
2. Ajouter PETITE_RUE partout où les types sont listés : `Data/CirculationRoutes.csv`, `blender/mobilier.py`, `batiments.py`, `ouvrages.py`, `sol.py`, `vegetation.py`, `voitures.py`, `choisir_commerces.py`, `decalques.py`, `medecins.py`, `rues.py`.
3. Garder les noms `CORNICHE`, `AV_ARC`, `PLACE_ARC` (centre −310:700 écrit dans le code), `QUAI_OUEST`, `QUAI_EST`, `VIEILLE_VILLE_004`.
4. `tout_construire.ps1` (file Unreal, verrous LFS), puis `navigation.py`, `foret.py`, l'image de la carte (`Tools/joueur/faire_interface_jeu.py`).
5. Contrôles, photos au sol et d'en haut, images par seconde, circulation, piétons, police, lieux atteignables. L'ancienne ville reste jouable jusque-là.
