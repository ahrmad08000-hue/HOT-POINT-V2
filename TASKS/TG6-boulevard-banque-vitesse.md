# TG6 — Boulevard, banque, vitesse (27/12)

> Ligne 2 de `REPRISE-2612.md`. **Fait ; attend la note du créateur.** Preuves : `Docs/Style/boulevard_2712/`.

Skills utilisés : aucun nouveau (`ue-performance`, déjà lu : mesurer, trouver le poste cher, un seul changement, remesurer).

## Chaussée des avenues (26 tronçons, 9 km)

- Défaut : 24 m d'asphalte nu de bord à bord. Maintenant, en peinture seulement (rien de solide : conduite, circulation et police inchangées) : bande centrale hachurée, deux voies, piste cyclable, places de stationnement autour des voitures déjà garées, lignes d'arrêt et flèches.
- `Tools/ville_neuve/blender/ouvrages.py` (`profil_avenue`), puis `Tools/ville_neuve/poser_marquages.py` (éditeur, MCP). Matière `MI_HP_Sol_PisteCyclable`.
- **Pièges** : le repère d'Unreal est à main gauche (gauche et droite inversées) ; Blender sans fenêtre toujours avec `BLENDER_USER_EXTENSIONS` vers un dossier vide, sinon il vide les modules des extensions du PC (arrivé le 27/12, réparé et vérifié).
- Reste : les grands carrefours sont encore nus ; les façades sont toujours plates (relief à sculpter).

## Banque

- Grande salle nue : salle des coffres fermée, marbre, bureau du directeur, tableaux, lustres, lingots, plus de billets vert fluo. Uniquement des pièces du pack ModularBank. `Tools/commerces/banque_decor.py`, lignes `BANQUE_D27_*`.
- **Erreur réparée le jour même** : la porte du bureau du directeur bouchait le chemin du tiroir du code, donc le braquage ; un écran et un vase plus anciens bouchaient le passage privé du hall. Après tout changement : `Tools/commerces/verifier_passages.py` (19 trajets, tous libres).
- **31/12, corrigé** : les lingots du fond (57 cm) disparaissaient derrière la table (1,04 m). Deux petites pyramides ajoutées aux bouts de la table, là où les liasses ne vont pas (`banque_decor.py`, lignes `BANQUE_D27_OR_TABLE_*`, sans collision). Photo `Saved/Claude/seances/coffres_3112/coffres_entree.png`. La table livrée `DT_BanqueMobilier` sera refaite avec les autres avant de construire un jeu à partager (en attendant, le jeu lancé par le lanceur lit le CSV).
- Pas vérifié : un braquage complet joué à la main dans la nouvelle disposition (essais S13 verts).
- **Objets de valeur en 3D** : bijoux et montres déjà faits, or et tableaux pris au pack. Restent buste, couronne, vase : à faire avec les lieux qui les montrent (musée, villa ; T21).

## Vitesse

- Colline sous la pluie : 54 → 72 images/s ; au soleil : 59 → 79 (3440 × 1440). Cause : les lampes d'intérieur des maisons du pack n'avaient aucune distance limite et recalculaient leurs ombres depuis toute la ville (5,2 ms). `LimiterPetitesLampes` dans `HotPointCiel.cpp`. **Piège** : ces lampes sont « Static », `SetMaxDrawDistance` ne fait rien sur elles.
- Boulevard avec les nouveaux marquages : 81 images/s au soleil.
- Mesure : `Tools/graphismes/mesurer_colline_pluie.py <nom> [ombres]`.

## Reprendre

Pylône radio et château d'eau (formes trop simples), grands carrefours, façades.

## Traînées de la route : corrigées (27/12, accord du créateur)

Cause : les fissures suivaient les lignes de niveau d'un bruit et s'étalaient là où il est presque plat. Remplacées par des craquelures de quelques millimètres, de largeur constante, sur quelques plaques (`sols_textures.py`, posé par `Tools/graphismes/poser_route.py`, instances intactes). Même boulevard : 87 images/s. Preuve : `trainees_avant_apres.jpg`.

## Attendu du créateur

Note sur 20 du boulevard et de la banque.
