# DA3 — Charte proposée : Fortnite × ROB RUN (28/12)

**Statut** : **validée le 28/12** (« oui » du créateur à « cette charte est-elle la bonne ? »). Aucun asset ni réglage encore modifié.
**Planche de références** : `Saved/Claude/DA3/planche_charte.jpg` (hors Git : elle montre des images d'autres jeux et le dépôt est public).

## La phrase

**ROB RUN dit QUOI montrer** (ville moderne, voitures, infrastructures, ambiance criminelle). **Fortnite dit COMMENT le fabriquer** (formes stylisées, matières, lumière, finitions, lisibilité).

## Sept règles communes (ce qui empêche qu'un élément détonne)

1. Un seul matériau maître, tout le reste en est une copie réglée. Couleur peinte, relief et brillance ; **aucune photo collée**.
2. Même arrondi visible des arêtes partout.
3. Même finesse de détail sur un immeuble, une voiture et une poubelle.
4. Les grandes formes sont modelées, le très petit détail est peint.
5. Une seule lumière domine ; ombres douces un peu bleutées, jamais noires.
6. Murs et sols en couleurs calmes (saturation 35 % au plus). Bleu police, orange détenu et doré butin : vifs et réservés au jeu.
7. **Scène témoin** : tout nouvel élément est photographié à côté d'un personnage, d'une voiture et d'un immeuble validés. S'il jure, il n'entre pas.

## Par famille (chiffres = mes propositions)

| Famille | À faire | À éviter |
|---|---|---|
| Bâtiments | Verre, béton, brique sombre, métal ; aucun pareil à son voisin ; bords, fenêtres, corniches épaissis de 15 % ; rez-de-chaussée où l'on voit dedans | Boîtes identiques, façades plates, photo de mur |
| Personnages | Corps crédible, tête +5 %, mains +10 % ; visage expressif ; coutures, sangles, poches ; camp lisible de loin | Poupées, visages photo, silhouettes pareilles |
| Voitures | Proportions vraies ; peinture brillante, reflets ; jantes, phares, calandre ; marques inventées | Jouets arrondis, vraies marques |
| Routes | Asphalte peint avec réparations ; marquages francs ; bordures épaisses ; feux, panneaux, plaques ; reflets la nuit | Gris uni, marquages flous |
| Végétation | Grosses masses de feuilles en volume ; troncs un peu épais ; herbe et buissons en touffes ; palmiers côté mer | Boules vertes, feuilles photo |
| Objets | Même arrondi et même matière que les immeubles ; un peu plus gros ; ce qui se vole brille | Objet repris tel quel d'un pack réaliste |

**Couleurs** : béton `#9A9C9B`, pierre claire `#B9B7B1`, anthracite `#55595E`, brique `#7E4334`, verre `#6F93A8`, asphalte `#3A3C40`, sable `#D9BE8C`, feuillage `#5E8C3A` ; police `#2456C4`, détenu `#F26A1B`, butin `#E3AE2B`.

## Faisabilité (Unreal 5.9 ; la demande dit 5.8, le projet est passé à 5.9 les 11-12/12)

Matériau maître et instances, Nanite pour le décor fixe, pièces répétées en instances, Lumen avec un soleil. Des textures peintes pèsent moins que des photos. La [décision du 29 décembre](DA4-plan-graphique.md) reporte la campagne de mesure et d’optimisation des FPS à 80–90 % de construction globale du jeu. La cible de 60 images/s en 3440 × 1440 sera revue à ce stade. Le visuel ne change rien aux décisions du serveur.

## Ce que ça change

- **Remplace** la direction « semi-réaliste façon GTA » du 27/12 (`DA1`). La palette B choisie le 28/12 reste compatible.
- **City Sample Buildings écarté** (conseillé dans `DA2`) : photoréaliste, contraire à cette charte. Gratuit, rien à télécharger, rien dépensé.
- **`DA2` reste** : six secteurs, les Halles d'abord, volumes variés.
- **Façades : à décider** — kit à nous ou pack stylisé de sa bibliothèque Fab (liste attendue) ; 3 choix notés avant toute création (règle du projet).
- Assets actuels (dont les packs réalistes) : **pas encore confrontés à la charte**. Tri après son oui, sans rien modifier avant.
- Vieille ville : mêmes règles, façades plus anciennes (mon choix).

## Voitures ajoutées via Fab le 28/12 (premier travail)

De ses ajouts, **seules les voitures l'intéressent** : « il faut juste retravailler leur taille et leurs couleurs ». **Ajoutées le 28/12 à 18 h 35** par le lanceur Epic (le créateur a demandé à Claude de prendre la main) : `Content/CitySampleVehicles` (7,5 Go, hors Git). Aussi `City Street Props` (Dekogon) dans `Content/Deko_MatrixDemo` (5,8 Go, déjà hors Git). City Sample Buildings non ajouté. Les copies de téléchargement posées à la racine du projet sont rangées dans `D:\Hot Point\HorsProjet\fab_cache_2812\` (13 Go, mêmes fichiers).

L'atelier `HorsProjet/AtelierVille` (2e « HotPoint » du lanceur) est **masqué** : `HotPoint.uproject` renommé en `HotPoint.uproject.masque`. Rien d'effacé : 8 fichiers y sont uniques, et ses liens pointent vers les vrais dossiers du jeu (jamais d'effacement récursif).

- Taille : à caler sur les nôtres (`Data/CarrosseriesLegeres.csv`) : citadine 3,4 à 4,0 m ; berline 4,2 à 4,9 m de long, environ 2 m de large, 1,45 m de haut ; puis le même agrandissement que la rue (`Data/VoituresDeRue.csv`, 1,08). La voiture du joueur (conduite 20/20) ne change pas.
- Couleurs : civiles en gris, blanc, noir, bordeaux, vert bouteille, bleu nuit ; police noire et blanche ; jamais l'orange des détenus, le doré du butin ni le bleu police sur une civile.
- On travaille sur des copies, l'original reste intact ; leur dossier ne va pas sur GitHub (dépôt public).

### Vérification du 28/12 (Unreal 5.9 sans image)

1 405 fichiers ; 177 modèles et Blueprints ouverts, **aucun échec**, 47 Blueprints chargés ; les erreurs du journal ne citent pas ce dossier. Non vérifié : le rendu à l'image et la conduite.

Tailles mesurées (cm, longueur × largeur × hauteur, maillages `*_LOD` ou `*_No_Wheel`) et échelle proposée avant le 1,08 de la rue (à juger à l'image) :

| Modèle | Mesure | Échelle |
|---|---|---|
| vehCar 06 | 437 × 188 × 138 | 1,00 |
| vehCar 07 | 441 × 206 × 127 | 1,00 |
| vehCar 05 | 452 × 202 × 170 | 1,00 |
| vehCar 02 | 479 × 211 × 175 | 0,95 |
| vehVan 01 | 479 × 222 × 185 | 0,95 |
| vehCar 03 | 540 × 219 × 154 | 0,90 |
| vehCar 12 | 540 × 219 × 193 | 0,90 |
| vehCar 13 | 552 × 219 × 184 | 0,90 |
| vehTruck 04 | 555 × 240 × 184 | 0,92 |
| vehVan 09 | 639 × 255 × 254 | 0,90 |
| poids lourds et bus (08, 10, 11, remorque) | 639 à 1133 de long | à voir |

Prochaine étape : planche photo des voitures avec les couleurs proposées (Unreal avec image), avant de les mettre dans la ville.

## Images d'essai

4 images demandées à ChatGPT (consigne : `D:\Hot Point\HorsProjet\codex_da3\consigne.md`). Limite d'usage atteinte à 18 h 20 : lancement automatique prévu à **20 h 31**. À regarder avant envoi.

## Sources

Fortnite ne publie pas de charte officielle trouvée : les règles viennent de l'observation des images.
- https://store.steampowered.com/app/4262460/
- https://gdcvault.com/play/1024936/Developing-the-Art-of-Fortnite (description seule)
- https://forums.unrealengine.com/t/ask-epic-art-production-january-25-2024-10-am-et/1626687
