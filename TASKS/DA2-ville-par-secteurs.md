# DA2 — La ville refaite secteur par secteur (28/12)

> **À coller dans la prochaine session**
> Reprends DA2 dans `D:\Hot Point\HotPoint`. Lis `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, puis cette fiche. Ne construis rien avant le oui du créateur sur le plan et la version de croquis.

**Statut** : plan et croquis présentés le 28/12, **en attente du créateur**. Rien n'est changé dans le jeu.

> **28/12, 18 h 30** : la charte `DA3-charte-fortnite-robrun.md` écarte City Sample Buildings (photoréaliste). Décision 5 ci-dessous suspendue ; le reste tient.

## Sa demande (28/12)

- Palette **B** retenue (béton, verre bleuté, brique sombre), lot 1 de `DA1`.
- Immeubles « quasiment tous les mêmes », en lignes droites : chacun doit avoir sa taille et sa forme, comme dans la vraie vie ; la ville doit avoir du relief.
- Immeubles, arbres et végétation jugés « très médiocres » : manque de détails et de cohérence.
- Couper la carte en 6, travailler **un secteur jusqu'à la perfection**, puis le suivant ; la qualité avant la vitesse.
- Liberté de choisir un meilleur style ou de meilleures méthodes.

## Constat (mesuré dans `Data/VilleNeuve/Batiments_VilleNeuve.csv`)

1 028 immeubles ; **853 (83 %) sont du même modèle** (`CENTRE_ILOT_FERME`) ; 80 % des immeubles du centre font 11,5 à 19 m ; chaque immeuble est une boîte rectangulaire alignée sur la rue ; sol plat hors colline de la basilique et des villas.

## Décisions

1. **Six quartiers, pas six carrés** : les limites suivent les rues et les quartiers existants (`Quartiers.csv`), pour ne couper aucun immeuble et ne pas voir de raccord. Chaque quartier a son caractère. Plan : `Docs/Style/da1_secteurs/plan_secteurs.jpg`.

| N° | Secteur | Immeubles |
|---|---|---|
| 1 | Les Halles (essai de la méthode : petit et central) | 120 |
| 2 | Centre et plage | 356 |
| 3 | Gare | 245 |
| 4 | Vieille ville et colline | 197 |
| 5 | Faubourg du Port | 97 |
| 6 | Port, entrepôts, parc de l'Arc (bascule vers le désert) | 13 |

2. **Volumes** : croquis des Halles sur les vraies emprises, `Docs/Style/da1_secteurs/croquis_halles.jpg`. Version conseillée : **2** (3 à 8 étages, quelques tours de 8 à 15, retraits, angles coupés, toits occupés).
3. **« Relief »** compris comme hauteurs et formes. Des rues en pente referaient routes, chemins de la police et conduite : seulement s'il le demande.
4. **Rues inchangées** (conduite notée 20/20, police, trafic). Les lieux à braquer gardent leurs portes.
5. **Immeubles** : pièces **City Sample Buildings** d'Epic (gratuites sur Fab, plus de 2 000 modules modernes et classiques, licence réservée à Unreal) assemblées par notre programme sur des emprises variées. Écartés : notre kit actuel (c'est l'effet jugé médiocre), un pack payant (dépense). Sur le PC, `A_trier/packs_du_1411/Deko_MatrixDemo` n'en a que les accessoires (enseignes, stores), pas les murs. **À vérifier avant de s'engager** : taille du téléchargement, images par seconde, rendu avec la palette B.
6. **Arbres et végétation** : 3 choix notés à présenter (pas encore cherchés).

## Un secteur est fini quand

- deux voisins n'ont jamais la même forme, la même hauteur et la même façade (contrôle par programme) ;
- les photos de rue, à hauteur de joueur, obtiennent **15/20** d'un agent neuf **et** du créateur ;
- 60 images par seconde au moins (3440 × 1440), aucun autre jeu ouvert ;
- les portes des lieux s'ouvrent, la police atteint tout, essais automatiques verts, une vraie partie jouée.

## Étapes du secteur 1

- [ ] Créateur : oui au plan, version de croquis, ajout de City Sample Buildings à sa bibliothèque Fab.
- [ ] Essai à part (projet de test, le jeu n'est pas touché) : un pâté d'immeubles, mesure et photos.
- [ ] Générateur de volumes (emprises découpées, retraits, hauteurs, toits) pour les Halles.
- [ ] Pose dans la ville, devantures et enseignes, puis arbres et végétation, puis mobilier.
- [ ] Contrôles ci-dessus, note du créateur.

Codex travaille dans le même dossier (`TC4-sensations.md`) : ne committer que ses fichiers, un seul Unreal à la fois.

## Source

- https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5 (lu le 28/12 : gratuit ; taille et versions d'Unreal non affichées)
