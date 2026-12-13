# Interface en jeu : le dessin officiel (QG, 14/11)

Copie du dessin officiel du QG (`GAME_DESIGN.md` §18), prise le 14/11 à 19 h : trois planches en HTML, à ouvrir dans un navigateur ou à lire comme texte.

| Fichier | Planche | Taille |
|---|---|---|
| `Main.dc.html` | 1. Écran de jeu, à pied | 1600 × 900 |
| `Etats.dc.html` | 2. États des barres (bouclier et vie, endurance, munitions) + couleurs | 1600 × 1000 |
| `Reglages.dc.html` | 3. Réglage du champ de vision | 1600 × 900 |

Les images envoyées par le créateur sont des références, pas des modèles à reproduire : c'est ce dessin qui fait foi.

## Consigne du créateur (14/11, 19 h) : « exploite les bordures des écrans au maximum »

Sur la planche 1, les blocs sont collés aux bords, sans marge. Positions relevées dans le fichier (écran de 1600 × 900, à mettre à l'échelle pour les autres tailles ; ancrages d'Unreal entre parenthèses) :

| Bloc | Place | Taille | Ancrage |
|---|---|---|---|
| Équipe (pastille numérotée, nom, petite barre de vie ou « Menotté 1:48 ») | x 0, y 0 | lignes de ~230 × 36, écart 6 | coin haut gauche |
| Boussole (N, 15, 30, NE, 60, **75** encadré, E, 105, 120, SE) | x 503, y 0 | 560 × 44 | haut, centré |
| Mini-carte ronde (bord blanc de 3, flèche du joueur, touche M), puis nom du quartier, puis chrono et argent, puis CHALEUR (4 segments) | bord droit, y 0 | colonne de 220 ; carte de 190 de diamètre | coin haut droit |
| Bouclier et vie | x 0, y 787 | 372 de large, deux lignes, fond transparent | coin bas gauche |
| Endurance | x 630, y 832 | 340 × ~40 | bas, centré |
| Munitions (« 26 \\| 120 ») au-dessus des cases d'armes (1, 2, G, H) | x 1232, y 728, jusqu'au bord droit et au bord bas | 368 × 172 | coin bas droit |
| Viseur (4 traits blancs de 8 × 2, contour sombre) | centre de l'écran | 24 × 24 | centre |

## Mesures et couleurs

- Polices : **Barlow** (texte, graisses 500 et 600) et **Barlow Condensed** (chiffres et titres, 600 et 700).
- Fond des panneaux : `#0B0F1A` à 72 % ; coins de 3 à 4 ; texte blanc ; texte secondaire `#C9D1E0`.
- Bouclier `#2F9BFF` ; vie `#3DDC5A` ; endurance et texte `#FFFFFF` ; alerte et sélection `#FFB020` ; danger `#FF6B6B` ; chaleur `#FF7A3D` ; creux des barres : blanc à 22 %.
- Barres de vie et de bouclier : 260 de long pour 100, 14 de haut, pictogramme à gauche (croix blanche, écu bleu), chiffre à droite (28, Barlow Condensed 700).
- Barre d'endurance : 8 de haut, pictogramme du coureur.
- Munitions : chargeur en 64, réserve en 34.

## Règles écrites sur la planche 2

- **Bouclier** : la barre bleue a la longueur du gilet porté (30, 50, 70 ou 100 : `Data/Armure.csv`). Le bouclier encaisse d'abord ; la partie perdue reste visible en creux. Sans gilet : pas de barre bleue, une seule ligne.
- **Vie basse** : à 25 ou moins, la barre et le chiffre passent au rouge clair (`#FF6B6B`).
- **Endurance** (`Data/Arrestation.csv`) : réserve de 50. Courir : −2 par seconde ; sauter : −2 ; écart : −1 ; grimper : −2. Sous le quart : orange. Vide : on ne peut plus que marcher, mention « Essoufflé » ; repos : +3 par seconde après 1 seconde ; la course revient à 4. La barre disparaît 2 secondes après être revenue pleine.
- **Munitions** : chargeur puis réserve. Au quart du chargeur ou moins : chiffre orange et rappel « R Recharger ». Pendant le rechargement : barre d'avancée. Vide : chiffre rouge clair, le rappel reste. **La touche R lance toujours le rechargement.**

## Planche 3 : champ de vision

- Réglage « Champ de vision » dans les réglages du jeu (onglet Image) : curseur de **70° à 110°**, **90° par défaut**, valeur affichée en grand (`#FFB020`), bouton « Réinitialiser à 90° ».
- Textes : « 70° : moins large, cibles plus grosses », « 110° : plus large, cibles plus petites », « S'applique à pied, à la première et à la troisième personne. En visée, le zoom de l'arme s'ajoute. »
