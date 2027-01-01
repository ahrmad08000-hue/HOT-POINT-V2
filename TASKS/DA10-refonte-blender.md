# DA10 · Refonte visuelle dans Blender (demande du créateur, 01/01/2027)

## Note du jeu le 01/01 : 13 sur 40

Preuves : `Saved/Claude/seances/audit_0101/` (26 photos en jeu). La version de Codex montre la même image (il a changé du code, des
textes et des tableaux, aucun dessin) : même note, 0 point d'écart.

| Critère (sur 5) | Note | Ce qui empêche |
|---|---|---|
| Carte (touche M) | 1 | fond bleu nuit plat, bâtiments presque invisibles, routes en tubes gris qui se chevauchent aux ponts |
| Routes et trottoirs | 1,5 | gris uni, bordures fines, ni caniveau ni réparation, raccords en rectangles aux carrefours (Halles) |
| Herbe et végétation | 1,5 | pelouses en aplat vert sans un brin ; arbres corrects |
| Bâtiments et vitrines | 3 | façades bonnes (le meilleur) ; vitrines = images à plat ; entrepôts, piliers, château d'eau = boîtes |
| Personnages | 1,5 | un seul passant vu, sombre et réaliste ; joueur réaliste, hors du style choisi |
| Animation et comportement | 1 | 8 à 10 passants près des Halles, 1 seul marche (journal). Fluidité non jugeable sur photos |
| Vie de la ville | 1 | aucun passant ni voiture sur les 8 vues de quartier |
| Lumière, ciel, nuit | 2,5 | ciel et vitrines de nuit réussis ; chaussée noire la nuit, aucun reflet |

Effets (tirs, fumée, pluie) : pas photographiés, pas notés.

## Ordre des travaux (le plus visible et le moins risqué d'abord)

| N° | Travail | Où se fait-il |
|---|---|---|
| 1 | Carte M | Blender : rendu de la ville en 3D vue de dessus |
| 2 | Routes et trottoirs : bordures, caniveaux, bouches, réparations, raccords des carrefours | Blender (pièces) + programme de voirie |
| 3 | Herbe en touffes, buissons en massifs | Blender (3 modèles), posés en masse dans Unreal |
| 4 | Passants : plus de marcheurs, plusieurs silhouettes, réactions | code Unreal (comportement) ; modèles de ses packs retouchés dans Blender |
| 5 | Objets « boîtes » : entrepôts, piliers, château d'eau, antenne | Blender |
| 6 | Vitrines en volume | Blender |
| 7 | Effets | Unreal (Niagara) ; Blender seulement pour leurs images |

**Avis franc sur « tout dans Blender »** : formes et matières oui. Le comportement est du code, les effets vivent dans Unreal, et
une animation faite à la main par moi serait moins bonne que celles de ses packs (captées sur de vraies personnes) : on les garde et on
les adapte.

## 1 · Carte M

**Skills utilisés** : `ue-assets` (texture d'interface en sRGB, compression soignée), `ue-mcp` (fiche enregistrée avant l'éditeur,
asset sauvé aussitôt, verrou LFS avant).

**Méthode** : `Tools/ville_neuve/carte_3d_blender.py` construit la ville dans Blender depuis `Data/VilleNeuve` (mêmes données que le
jeu), caméra à plat strictement verticale sur le même cadre que `Data/Interface/CarteVille.csv` (les repères restent justes), ombres
du soleil pour le relief. Trois palettes rendues, la meilleure installée. La mini-carte ronde suit (même image).

**Source** : l'image de carte choisie par le créateur (`Saved/Claude/Style/references_createur_1311/cible_7_…`, en bas à droite) et la
charte DA3 (murs et sols calmes, bleu police et or butin réservés).

**Fait le 01/01** : palettes jugées sur 20 (jour 16, sobre 13, nuit 11) ; « jour » installée en 4096 par l'éditeur (MCP). Noms de
quartier passés en blanc cerné (`HotPointPageCarte.inl`). Regardé en jeu : grande carte et mini-carte (`Saved/Claude/DA10/avant_apres_carte.jpg`).
Essais `HotPoint.T86` et `HotPoint.T89` : 6 sur 6 verts. **Pas vérifié** : zooms ×2 à ×6 de la grande carte ; **note du créateur attendue**.
Défauts restants : cathédrale petite et terne, Halles grisâtres, mer unie.
