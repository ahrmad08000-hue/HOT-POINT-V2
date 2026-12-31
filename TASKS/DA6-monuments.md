# DA6 — Monuments et bâtiments au style Fortnite × ROB RUN (30/12)

Demande du créateur (30/12) : « améliorer les graphismes des monuments et bâtiments, Blender si besoin, style dessin animé comme ROB RUN et Fortnite ». Suit la charte [DA3](DA3-charte-fortnite-robrun.md) ; signature du quartier Gare selon [DA4](DA4-plan-graphique.md) : brique, métal, grande horloge.

Skills utilisés : `ue-assets` (§ Import : pivot et unités vérifiés sur les bornes ; pas d'UV de lumière ; collision « complexe = simple » comme les autres immeubles ; Nanite).

## Notes des monuments aujourd'hui (images `Saved/Claude/TM3/photos_jeu`, mon jugement)

| Monument | Note | Ce qui empêche | Rang |
|---|---|---|---|
| Gare centrale (45) | 3/20 | Barre de 120 m, une seule fenêtre répétée, ni porte ni horloge | 1 |
| Entrepôt du port (31) | 4/20 | Boîte grise, deux ouvertures, aucune charpente | 2 |
| Arc (83) | 11/20 | Petit et pâle de loin | 5 |
| Cathédrale (53) | 12/20 | Jugée de loin seulement | 6 |
| Immeubles courants (70, 40) | 12/20 | Façades plates, corniches fines, photos de mur | 4 |
| Banque (32) | 13/20 | Textures sales et réalistes, contraires à la charte | 3 |
| Marché couvert (46) | 13/20 | Intérieur sombre (porches repris par DA4) | 7 |

**Choix : la gare d'abord.** La plus laide, un repère de la ville, et personne ne la travaille (DA4 est aux Halles, DA5 au Fournil).

## Méthode

1. `Tools/ville_neuve/blender/gare.py` (Blender sans fenêtre, extensions à part) : modèle construit par programme dans l'emprise de `BAT_1027` (120 × 45 m, lacet 9°, façade à l'est). Arêtes arrondies partout, cadres et corniches épaissis, une matière par case. Trois propositions rendues côte à côte.
2. `Tools/ville_neuve/poser_gare.py` : ôte la boîte des tuiles `SM_VN_Batiments_*` (procédé de `poser_halles.py`, limité à l'emprise), pose le nouveau maillage, matières `MI_VN_Gare_*` copiées de `M_VN_Peinte` (couleur peinte, aucune photo).
3. Preuve : mêmes cadrages avant/après, porte et distributeurs accessibles, essais de la ville.

**Règles de jeu.** Rien ne change pour le serveur : même emprise, même collision pleine, pas d'intérieur praticable. Profondeur visible derrière les vitres seulement.

## Sources

- Epic, modélisation d'architecture pour Fortnite (modules, cadres et garnitures) : https://dev.epicgames.com/documentation/en-us/fortnite/architectural-modeling-guidelines-in-unreal-editor-for-fortnite
- 80.lv, maison stylisée (chanfreins qui détachent les formes) : https://80.lv/articles/crafting-stylized-european-cottage-with-substance-3d-ue5
- 80.lv, maison stylisée Blender + UE5 (chanfrein sur chaque pièce) : https://80.lv/articles/designing-a-cozy-stylized-house-in-blender-unreal-engine-5

## Journal

**30/12 — trois propositions** (maquettes Blender, `Saved/Claude/DA6/croquis/gare_trois_propositions.jpg`) : A « grande verrière » 17/20 (retenue), B « tour de l'horloge » 14/20, C « halle de fer » 12/20.

**30/12 — A posée dans la ville.** Boîte ôtée (110 triangles de `SM_VN_Batiments_12`, rien d'autre), `SM_VN_Gare` (204 000 triangles, Nanite) et `SM_VN_Gare_Verre` posés, un palmier et sa fosse ôtés devant l'entrée, parvis de pierre à la place de la bande d'herbe. Vues `G0` à `G4` et `45` de `photos_jeu.py`. Avant/après : `Saved/Claude/DA6/gare_avant_apres.jpg`.

**30/12 — défaut trouvé par une sonde (capsule du joueur poussée contre la gare) : on traversait des murs.** Cause : collision « complexe = simple » sur un maillage Nanite, donc sur sa version allégée automatique (`ENaniteFallbackTarget::Auto`, `EngineTypes.h`), qui perdait des faces. Correctif : coque `SM_VN_Gare_Collision` (64 000 triangles, sans chanfrein, vitres comprises, sans Nanite) posée dans `complex_collision_mesh`.

**31/12 — vérifié.** Sonde rejouée : 652 poussées (devant, derrière, côtés), aucune ne passe ; les vitres n'ont plus de collision propre (la coque les porte). 85 essais de la ville verts (`TM2.Ville`, `TM3.Casse.Ville`, `TM4.*Ville`, `TC1.*Ville`, `TSA.VilleNeuve`, `TR1`), `Saved/Claude/DA6/tests/`. Emplacement : le lieu `GARE_1` (47,9 ; 594,1 ; 9° ; 120 × 45 m), aucune voie ferrée dans la ville. Tuiles de la ville sans Nanite : pas le même défaut ailleurs.

**Murs mesurés dans le jeu (31/12), depuis le centre du lieu :** côtés à 59,4 m (emprise ±60), arrière à 22,8 (ornements dépassant de 0,3 m), façade de 20,9 (ailes en retrait, voulu) à 22,9 : la gare est bien à la place de l'ancien bâtiment.

**Note de la gare après (mon jugement) : 14/20** (avant 3/20). Ce qui empêche mieux : intérieurs derrière les vitres sommaires (marchandises en blocs de couleur, murs unis), brique très régulière, rez-de-chaussée sombre de loin, arrière plus simple que la façade. Pas vérifié : par le créateur en jeu, ni les images par seconde (mesures reportées, plan DA4).

**Aucune règle de jeu changée** : même emprise, pas d'intérieur praticable, distributeurs et point de réapparition au même endroit. Seul ajout visible hors bâtiment : parvis de pierre, un palmier et sa fosse ôtés devant l'entrée.


## Entrepôt du port (31/12)

Demande du créateur : « fait l'entrepot » (le hangar gris du pack, noté 4/20).

Skills utilisés : `ue-assets` (unités vérifiées sur les bornes ; collision = coque sans Nanite donnée en « collision complexe », défaut trouvé à la gare).

**Trois propositions** (jugées d'après la charte DA3, sans maquettes comparées) : A halle de brique à double voûte de zinc, **17/20, retenue** ; B toit en dents de scie, 15/20 (joli, moins lisible de la rue) ; C hangar de tôle à deux pentes, 11/20 (trop proche de la boîte d'avant).

**Construit et posé** : `Tools/ville_neuve/blender/entrepot.py` puis `Tools/ville_neuve/poser_entrepot.py` (relançable). `VN_Entrepot` (100 826 triangles, Nanite), `VN_Entrepot_Verre`, coque de collision (28 916 triangles), 4 lampes sans ombre. Hangar du pack ôté (murs, toit, porte, fenêtres) ; grillage de la cour gardé, un module de 4 m ôté derrière le rideau levé. `kits.py` : `ENTREPOT_COQUE_DA6` empêche une reconstruction de remettre l'ancien hangar ; après une reconstruction complète de la ville, relancer le script de pose puis recalculer les chemins.

**Règles de jeu** (abus, vécu du perdant, identité) :
- Quatre accès (grand portail, porte de façade, porte de côté, quai arrière) : impossible de tenir une seule porte ; celui qui est coincé a une autre sortie ; c'est le lieu d'un « grand coup » au port.
- Fenêtres à barreaux : on voit et on tire au travers, on ne passe pas ; le tireur posté derrière est touchable par le même trou.
- Mezzanine à 3,3 m avec deux escaliers : on ne la tient pas d'un seul point ; caisses à hauteur d'homme près de chaque entrée pour ne pas tomber sur le pas de la porte.
- Passage dans le grillage : on fuit par l'arrière sans repasser par la rue (et ce sera la halte du train si [DA8](DA8-train.md) est approuvé).

**Vérifié (31/12)**, journaux dans `Saved/Claude/DA6/` :
- Personnage poussé contre les quatre faces : on n'entre que par les portes (façade u [-2,8 ; -2,0] et [5,7 ; 7,2], arrière [-11,6 ; -10,8] et [3,2 ; 5,5], côté [0,6 ; 1,3]) ; rien côté fenêtres. Trajets portail → quai → hors du grillage et porte de façade → porte arrière libres. Escaliers : marches de 22 cm, tête jamais coincée.
- Chemins de la police recalculés et enregistrés : mezzanine désormais atteinte (26 m), quai → derrière le grillage 7 m ; depuis les départs, 1 605 m en deux étapes (un seul calcul s'arrête à sa limite de longueur). Couverture de la ville inchangée.
- 85 essais de la ville verts, 0 échec (`tests_entrepot/`). Images avant / après : `entrepot_avant_apres.jpg` et `TM3/photos_jeu/E0` à `E5`.

**Note après (mon jugement) : 15/20** (avant 4/20). Ce qui empêche mieux : caisses et cartons unis, sol trop propre, peu de marchandises différentes, portes fixes.

**Note du créateur (31/12) : 13,5/20**, sans remarque détaillée ; mon 15 était trop haut. Pistes pour monter : marchandises variées (sacs, bâches, filets, étiquettes), traces au sol, matériel de port sur le quai, portes qui ferment, silhouette plus marquée.

**Non vérifié** : pas joué à la main ; essai réseau non refait (aucun code ni règle touché, seulement le décor) ; vitesse d'image non mesurée.
