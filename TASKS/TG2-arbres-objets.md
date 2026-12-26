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

## Reste, dans l'ordre

1. **Butin** : les 15 objets de `planche_butin.png` (lingots, mallette, collier, montre, couronne, tableau, vase…) : d'abord voir où chacun se montre en jeu.
2. Pylône radio et château d'eau (formes trop simples), feux et panneaux, bornes, conteneurs, transats et parasols de plage.
3. Herbe : la pelouse est un aplat ; touffes, fleurs des champs, sentiers sur les places.
4. Pas vérifié : un choc de voiture dans chaque nouvel objet joué à la main ; portes (34 sur 34).

**Pièges** : un fichier d'Unreal suivi par Git repasse en lecture seule après l'enregistrement (`git lfs lock` avant de le changer, sinon l'éditeur dit « importé » sans rien écrire) ; importer un modèle avec la ville ouverte bloque l'éditeur plusieurs minutes (carte vide) ; deux faces opposées sur les mêmes sommets sont supprimées par Blender.
