# TG2 — Arbres et objets : de 4/20 à ses images (26/12)

> **Créateur, 26/12** : « les arbres sont actuellement du 4/20 […] objet, monument, artefact, sont de très mauvaise qualité du 4/20. Faut bosser pièce par pièce […] Tu peux t'aider de ElevenLabs ou utiliser mon ordinateur dans Blender. Tu fais comme bon te semble. »

| Champ | Valeur |
| --- | --- |
| Branche | `agent/claude/TG2-arbres-objets` (contient aussi T13 et T15), copie `HorsProjet\AtelierPolice` |
| Partage | ici : arbres, plantes, objets, mobilier ; session TG1 : cathédrale, immeubles, rues, lumière |
| ElevenLabs | 5 images, 623 crédits affichés (moitié prix en ce moment) ; aucun dépassement |

Skills lus : aucun nouveau (règles d'Unreal vérifiées dans les en-têtes 5.9 : `ENaniteShapePreservation`, `MaterialTemplate.ush` l. 4343 pour la normale des feuilles à deux faces).

## Méthode

1. **Une planche modèle** par famille, dessinée par ElevenLabs d'après ses 8 images : `Docs/Style/nature_2612/planche_arbres.jpg`, `Docs/Style/objets_2612/planche_rue.png`, `planche_butin.png`.
2. **Modelé par programme dans Blender** : `Tools/nature/arbres.py`, `Tools/nature/mobilier.py`. Aucune carte plate : de vraies feuilles, des branches qui portent les touffes, écorces peintes.
3. **Import et pose** dans l'éditeur ouvert : `importer.py`, `importer_mobilier.py`, `poser.py`, `poser_mobilier.py`. Les anciens modèles sont remplacés **aux mêmes places**.

## Fait

- **17 arbres et buissons** (3 platanes, 2 chênes, 2 tilleuls, 2 pins, 2 sapins, cyprès, olivier, 2 petits palmiers, 2 buissons) à la place d'environ 37 000 anciens. Les gros palmiers de la corniche, déjà beaux, sont gardés. Une nuance par arbre, vent léger à moins de 40 m.
- **15 meubles de rue** d'une même famille (fonte bleu-vert, bois, pierre, laiton) : environ 4 900 remplacés (lampadaires, bancs, corbeilles, potelets, garde-corps, terrasses, abribus, jardinières, range-vélos).
- **6 places habillées** (`VN_Places_Decor`) : 4 fontaines, 4 kiosques, 10 colonnes d'affiches, 6 boîtes aux lettres, massifs fleuris ; jamais sur une rue, un rendez-vous du fourgon ou un point de départ.
- **Reliés au jeu** : casse (`Cassables.csv`), lumière de nuit des lampadaires (`HotPointCiel::RepererLanternes`), chemins de la police recalculés (938 points sur les chemins, 943 avant).
- **Moins de couleur** (consigne du créateur du même jour) : 30 % de gris dans les verts (`M_NAT_Feuilles`, paramètre `Sobriete`).

## Vitesse (seul, 3440 x 1440, finesse 100 %)

| Lieu | Anciens | Nouveaux |
|---|---|---|
| Colline | 60 | **74** |
| Parvis | 63 | **78** |
| Gare | 55 | **70** |
| Place du centre | 76 | **85** |

Plus rapide parce que les anciennes feuilles étaient des images découpées, que la carte graphique doit trier ; les nouvelles sont de vrais volumes. **Piège** : `sg.ResolutionQuality` valait 0 dans la copie (image calculée en plus petit) : la première mesure, « deux fois plus rapide », était fausse ; refaite.

## Essais

Verts : TM3, TM4, T0815, T79, T37, T13, T15, T12, TL3, S13, TG1F, T03, T06a.Pose, T06a.Reperes. `TM4.Reseau` rouge PC chargé, vert seul. `TSA` (5) rouges dans la copie seulement : ses sons n'y sont pas ; à rejouer dans le vrai jeu.

## Tour de la ville, rue par rue (26/12)

> **Créateur** : « parcours rue par rue, trottoir par trottoir, que tout soit logique et cohérent niveau décor ».

- **Deux contrôles** : `Tools/nature/controler_decor.py` (chaque objet : sol, route, murs, portes, chevauchements, sens) et `Tools/nature/parcours.py` (les 115 rues à pied, des deux trottoirs : 456 photos, toutes regardées).
- **20 431 objets contrôlés, 972 douteux ; après correction, 60 environ, tous normaux** (jardinières de fenêtre, rue modèle).
- **Corrigé** (`corriger_decor.py`, environ 1 600 objets) : 395 garde-corps d'une ancienne rampe qui montaient dans le ciel à l'est ; 154 arbres au-dessus du fleuve ou dans le vide ; 270 arbres reposés au sol ; 90 garde-corps en travers d'un trottoir ou d'une rue ; 6 abribus à l'envers ; 348 buissons plantés dans des dalles (98 bacs fleuris à la place) ; 46 scooters rangés au bord ; 179 cartons et sacs poussés sur le côté.
- **Ajouté** : 1 284 fosses sous les arbres plantés dans un trottoir, 67 points de tri à la place des bacs « TRASH », 440 touffes de fleurs au grand rond-point à la place de cubes.
- **Transmis à TG1** (rues et immeubles) : bordures isolées dans 12 carrefours, boutiques sans trottoir (ROUTE_COLLINE), devantures qui couvrent le trottoir des ruelles, parapets de ponts gris unis.
- Essais verts après correction : TM3, T0815, T37, TM4, T79, T06a, TG1F (39). Chemins de la police recalculés (938 points, comme avant).
- **Après une reconstruction de la ville** : `poser.py`, `poser_mobilier.py`, `controler_decor.py`, `corriger_decor.py`, puis les chemins.

### Installé dans le vrai jeu (26/12, 13 h 15, `d1585d050`)

- Trottoirs, ponts et bordures refaits par TG1 ; 2 852 objets recalés sur le nouveau sol ; deux esplanades vides de la vieille ville aménagées (`amenager_vides.py` : tilleuls, bancs, terrasses, bacs).
- Vrai jeu : portes 34 sur 34, objectifs de la police 67 sur 67, employés 28 sur 29 (le garde du haut de la cathédrale, déjà coupé avant). Voleur en ville : vie 106, sac 8 places, 5 pansements, crochetage 20 s -> 17 s. Policier : gilet 116, 4 pansements.
- **Vitesse** (seul, 3440 x 1440, 100 %) : colline 75, parvis 78, gare 72, place 87, boulevard 76.
- **Deuxième tour complet : 456 photos regardées**, plus rien d'illogique vu au sol. Notes honnêtes face aux jeux AAA : ruelles 13, quais et boulevards 10, faubourg du port 8 (grandes surfaces vides et nues).
- Vu, pour TG1 : ruelles VIEILLE_VILLE_104 et 107 presque noires en plein jour.

## Reste, dans l'ordre

1. **Butin** : les 15 objets de `planche_butin.png` (lingots, mallette, collier, montre, couronne, tableau, vase…) : d'abord voir où chacun se montre en jeu.
2. Pylône radio et château d'eau (formes trop simples), feux et panneaux, bornes, conteneurs, transats et parasols de plage.
3. Herbe : la pelouse est un aplat ; touffes, fleurs des champs, sentiers sur les places.
4. Pas vérifié : un choc de voiture dans chaque nouvel objet joué à la main ; portes (34 sur 34).

**Pièges** : un fichier d'Unreal suivi par Git repasse en lecture seule après l'enregistrement (`git lfs lock` avant de le changer, sinon l'éditeur dit « importé » sans rien écrire) ; importer un modèle avec la ville ouverte bloque l'éditeur plusieurs minutes (carte vide) ; deux faces opposées sur les mêmes sommets sont supprimées par Blender.
