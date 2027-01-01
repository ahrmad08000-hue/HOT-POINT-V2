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

Note du créateur (01/01, soir) : « les cartes sont bien mais pas parfaites ; avant de créer quelque chose, analyser les jeux célèbres et
prendre ses choix en fonction de ces jeux, puis fais les routes ». **Règle pour la suite de DA10 : observer les jeux d'abord, puis
trois versions notées, puis construire.**

## 2 · Routes et trottoirs (01-02/01)

**Skills utilisés** : `ue-assets` (décor : aucune collision, pas d'ombre, effacement au loin ; échelle et pivot en cm), `ue-mcp`
(asset sauvé aussitôt, verrou LFS avant de toucher `M_HP_Sol`).

**Ce que montrent les jeux** (images regardées le 01/01) :
- *GTA V* : bordures peintes en rouge aux angles, dalles à picots et grilles aux passages, ligne d'arrêt, flèches, réparations, goudron.
- *Fortnite* (Pleasant Park) : asphalte sombre et calme, peinture blanche franche et douce, grandes dalles claires, bordure épaisse.
- *Watch Dogs 2* : voies bus et vélo de couleur, texte peint, lignes jaunes.
- Technique : bordures instanciées le long du tracé, plaques tous les 35 à 65 m hors carrefours, grilles au pied du trottoir, usure des
  roues qui s'efface aux carrefours ([80.lv](https://80.lv/articles/making-a-street-scene-in-ue4-modularity-and-attention-to-details),
  [voirie de sedan-drive](https://github.com/gcojocaru/sedan-drive/pull/167), [Ultimate Road Tool](https://www.unrealtools.com/ultimate-road-tool/)).

**Trois versions d'une même rue** (`Saved/Claude/DA10/voirie/trois_versions.jpg`) : A « usée façon GTA » 11/20 (chargée, rustines en
carrelage), B « propre façon Fortnite » 12/20 (vide, gris uni, notre défaut), **C « ce que montre GTA, fabriqué comme Fortnite » 15/20,
retenue**.

**Construit** : quatre pièces dans Blender (`Tools/ville_neuve/blender/voirie_details.py`), positions calculées d'après les sols réels
du jeu (`calculer_voirie_details.py`), posées sur l'acteur `VN_Voirie_Details` (`poser_voirie_details.py`) : 2 813 morceaux de bordure
rouge, 1 728 bandes à picots, 225 lignes d'arrêt, 1 597 grilles, 338 plaques de plus (la ville avait déjà 435 plaques, 321 réparations,
128 flèches). `M_HP_Sol` : le carrefour prend la teinte moyenne d'une voie (il se lisait en grand rectangle clair). Décor seul : la
conduite n'a pas de nouvelle collision.

**Blender piloté par MCP** (demande du créateur) : le module intégré à Claude avait été retiré à 22 h 32 ; il a donné le dépôt
`github.com/ahujasid/mcp-for-blender` (2.7.1). Serveur ajouté à `.mcp.json` de ce PC (fichier non suivi par Git ; `blender-depot`, collecte de données coupée), envoi par
`Tools/mcp_blender.py`, module chargé dans la fenêtre par `Tools/mcp_blender_demarrer.py` (copie du module :
`D:\Hot Point\HorsProjet\mcp-for-blender`, rien d'installé dans ses préférences). Les quatre pièces ont été refabriquées par là.

**Officiel ou dépôt ?** Il a ensuite demandé de comparer avec `blender.org/lab/mcp-server`. Avis : **l'officiel** (fait par Blender,
Blender 5.1+, aucun service extérieur ni collecte trouvée, connecteur en un clic dans Claude). Celui du dépôt est fait par un particulier ;
il ajoute des services en ligne (dont certains payants ou à compte : interdits sans son « oui ») et un relevé d'usage, coupé ici. Les deux
prennent le port 9876 : un seul à la fois. Sources : [guide comparatif](https://www.curatedai.net/guides/blender-mcp-setup-official-vs-community.html)
(la page de blender.org bloque la lecture automatique : non lue directement). **Choix du créateur attendu.**

**Mesuré et regardé** : temps d'image avec / sans les pièces, même séance, un passage du centre, 1920 × 1080 : 7,22 · 6,99 · 6,99 ms contre
7,32 · 6,91 · 6,99 ms (aucune différence). Avant / après : `Saved/Claude/DA10/voirie/avant_apres_routes.jpg`. **Ma note : routes et
trottoirs 2,5 sur 5 (avant 1,5)** : les passages vivent ; entre deux passages la chaussée reste lisse et unie. **Pas vérifié** : la nuit,
la conduite sur place, les autres carrefours un à un. 14 bouts de passage sur 634 n'ont pas de bordure relevée.
Photos au sec (`seances/routes_sec2`) : passages bons ; **carrefour des Halles : le rectangle se voit encore** (clarté un peu
rapprochée seulement, 1,05 contre 1,08). Cause restante : le caniveau clair de la rue s'arrête net à son bord (géométrie, `sol.py`).
