# Maquette du salon (15/11)

## Version 2 : le style validé par le créateur (15/11, 16 h) — À REGARDER EN PREMIER

**Vue d'ensemble** (téléphone) : `images_v2/00_ensemble.png`. Douze écrans en 1280 × 720 dans `images_v2/` : `01_accueil` (l'image validée par le créateur), `02_equipement`, `03_reserve`, `04A_boutique`, `04B_receleur`, `05_garage`, `06_competences`, `07_personnage`, `08_fin_voleur`, `09_fin_police`, `10A_commissariat`, `10B_competences_police`.

- Style : l'exemple du créateur, rendu « légèrement animé » façon ROB RUN (crépuscule, sol mouillé, panneaux noirs translucides, accent jaune d'or). Bloc de style : `style_reference/PROMPT_STYLE.md` ; commandes exactes des 11 écrans : `style_reference/COMMANDES.md` ; descriptions : `TASKS/TL2-salon-maquette.md` §8.
- Fabrication : service d'images de l'abonnement du créateur (gpt-image-2, une image par écran), avec son accord (« tu peux les générer via eleven labs »). **11 générations, aucune reprise, 2 035 crédits** (compteur : 5 024 avant, 7 059 après ; aucun dépassement).
- Défauts connus, gardés sans reprise : onglet « CARRIÈRl » sur `06_competences` ; les « plaques » de récompense dessinées comme des plaques militaires sur `07_personnage` (ce sont des plaques de voiture) et deux bandes sur la manche du survêtement ; nom « Loïc_P » mal dessiné sur `10A_commissariat` ; voiture du garage sans logo mais à la silhouette proche d'une citadine réelle (à remplacer par la capture du jeu).
- Ces images sont des **maquettes** générées, pas des pièces du jeu : à la construction, on refait chaque écran dans Unreal avec les vraies pièces (§7 de la fiche).

## Version 1 (dessin à la main, refusée pour son style le 15/11 ; contenus gardés)

Demande du créateur (15/11) : un menu complet « digne d'un triple A », aussi complet qu'*ARC Raiders* mais dans notre thème, en photo avant toute construction, avec la police, les compétences et les récompenses de fin de partie. Règles proposées et décisions : `TASKS/TL2-salon-maquette.md`.

**Vue d'ensemble** (téléphone) : `images/00_ensemble.png`. Ordre de construction conseillé et détail : `TASKS/TL2-salon-maquette.md` §6.

Chiffres d'expérience (formule de TL2 §4 : 800 + 250 × (niveau − 1) pour passer au suivant) : voleur niveau 9 à **2 140 / 2 800 XP** avant la partie, niveau 10 à **2 094 / 3 050 XP** après (+2 754) ; policier niveau 7 à **1 878 / 2 300 XP**.

| Image | Écran | Pour construire |
| --- | --- | --- |
| `01A_accueil.png` | Accueil A, le héros au centre (**conseillé**) | **prêt à construire sur TL1** (salon, lancer, équipe) ; nouveau : contrats du jour, résumé de la dernière partie, prime et rang |
| `01B_accueil.png` | Accueil B, le menu en colonne | prêt sur TL1 si choisi (mêmes données que A) |
| `01C_accueil.png` | Accueil C, la planque vivante | **demande du nouveau** : un décor 3D de planque avec des objets cliquables |
| `02_equipement.png` | Équipement emporté et ce qu'on risque | **prêt sur TL1** (E3 choix, plafond `Salon.csv`) ; nouveau : poche sûre à l'écran, tableau « ce que tu risques » (calcul) |
| `03_reserve.png` | Réserve | **prêt sur TL1** (E2) ; nouveau : 100 places + 10 par 5 niveaux, tri, filtres, revente d'arme à 20 % |
| `04A_boutique.png` | Boutique (propre) et marché noir (sale) | **prêt sur TL1** (E1 achat vérifié par le serveur, `Boutique.csv`) : habillage seulement |
| `04B_receleur.png` | Receleur, cote du jour, blanchiment | **demande du code nouveau** : cote du jour, filières, flammes des objets, minuteries côté serveur (puis Nakama) |
| `05_garage.png` | Garage | **prêt sur TL1** (E2, E6 remise en état) ; nouveau : peinture, plaque de récompense |
| `06_competences.png` | Compétences du voleur | **demande du code nouveau** : `Data/Competences.csv` (données dans `competences.js`), effets branchés dans chaque système |
| `07_personnage.png` | Tenues, récompenses visibles, profil | **demande du code nouveau** : tenues (TP1), seuils du profil, récompenses |
| `08_fin_voleur.png` | Fin de partie du voleur | **demande du code nouveau** : bilan T10b (compteur des camps, XP détaillée, chaleur relevée toutes les 30 s) ; retour par `UHotPointSalon::ServeurRendre` (TL1, prêt) |
| `09_fin_police.png` | Fin de partie du policier | **demande du code nouveau** : bilan T10b, solde, points de service, budget commun |
| `10A_commissariat.png` | Accueil de la police | en partie sur TL1 (gilet et voiture de service) ; **nouveau** : grades, armoire par grade, budget du jour commun, tableau des recherchés |
| `10B_competences_police.png` | Compétences du policier | **demande du code nouveau** (comme l'écran 6, même fichier de données) |

## Comment c'est fait

- Un `.html` par écran (1920 × 1080). Briques communes : `commun.css` (couleurs et mesures du dessin officiel `Docs/Style/interface_officielle_1411`), `commun.js` (pictogrammes, personnages, voiture et décor dessinés en SVG, barres du haut et du bas), `arbre.css` et `competences.js` (les deux arbres de compétences, une seule source de données).
- Photographier toutes les planches : `bash photographier.sh` (Chrome sans fenêtre) ; une seule : `bash photographier.sh 02_equipement`. Refaire `00_ensemble` en dernier.
- Aucune image extérieure, aucun téléchargement : personnages et voiture sont des dessins de maquette, pas les modèles du jeu. Police : Bahnschrift (Windows), proche de Barlow.
- Seule couleur ajoutée au dessin officiel : l'argent sale `#D9A441`.

## Écran large (3440 × 1440 du créateur) : comment chaque écran s'étire

Règle commune : tout est dessiné pour 1920 × 1080 et **grandit avec la hauteur** (1440 / 1080 = × 1,33 : textes et blocs plus grands, jamais déformés). En 3440 × 1440, il reste donc **660 points de largeur en plus** (2 580 au lieu de 1 920). Rien ne s'étire en largeur : les blocs **restent collés aux bords** (consigne « exploite les bordures ») et c'est **le milieu qui s'ouvre**. Sur un écran plus étroit que 16:9, on cale sur la largeur et le milieu se resserre.

| Écran | Collé au bord gauche | Collé au bord droit | Au centre, prend la place gagnée |
| --- | --- | --- | --- |
| Barres du haut et du bas (tous) | logo, bascule voleur/policier ; équipe | niveau, argent, réglages ; JOUER | onglets ; touches d'aide |
| 1A accueil, 10A commissariat | contrats, dernière partie (recherchés, grades) | prime, « je pars avec » (armoire, budget) ; JOUER | décor rendu plus large ; personnage et équipe restent au centre |
| 1B accueil | menu en colonne et JOUER | équipe et prime | personnage centré dans l'espace libre |
| 1C accueil | tableau, établi, coffre | prime ; JOUER | la planque est plus large : penderie, receleur et garage s'écartent, étiquettes attachées à leur objet |
| 2 équipement | armes, protection, objets, munitions | arme 2 de la réserve et comparaison | personnage et sac (colonne 2) s'élargissent ; risque (colonne 3) garde sa largeur |
| 3 réserve | filtres | fiche de l'objet | la grille passe de 6 à 8 cartes par rangée |
| 4A boutique, 4B receleur | premier marchand ; cote du jour | fiche d'achat ; blanchiment | les listes du milieu s'élargissent |
| 5 garage | liste des voitures | fiche « sur la route » | la scène et la voiture, centrée |
| 6 et 10B compétences | — | fiche du nœud | les 3 branches gardent leur largeur et s'écartent |
| 7 personnage | catégories | tenues, récompenses, profil | le podium du personnage |
| 8 et 9 fins de partie | butin ou arrestations | prime ou service ; REJOUER | les deux colonnes du milieu s'écartent ; les cartes de l'équipe s'élargissent |

Taille du texte : rien sous 14 points en 1080 (18 pour le texte courant), donc rien sous 19 pixels sur l'écran du créateur.
