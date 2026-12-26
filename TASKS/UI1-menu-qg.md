# UI1 — Menu, QG et marché au niveau des grands jeux (26/12)

> Demande du créateur : retravailler l'existant (économie, menu, interface de lancement, QG) : images et sons avec ElevenLabs, recherches web, la meilleure interface possible.

Skills utilisés : ue-ui-umg-slate, ue-audio-system, game-ui-ux.
- **ue-ui-umg-slate** — ordre d'affichage explicite, écran retiré et pas caché, saisie donnée par le code qui pose l'écran : gardé tel quel (`HotPointEcranLobby.cpp`).
- **ue-audio-system** — bruit seul : `PlaySound2D` ; boucle : composant gardé, fondu à l'entrée et à la sortie (`UHotPointBandeSon::AirDuQG`).
- **game-ui-ux** — jamais la couleur seule : flèche et cadenas à côté du vert, du rouge et du gris ; texte d'au moins 18 px ; tout reste jouable à la manette.

## (a) Constat avant (note : 9/20 face à un AAA)

1. Armes du marché grises, sans matière ; mitraillette, mitrailleuse et fusil d'assaut avaient **la même image**.
2. Images de fond à facettes, enfantines, loin du style mûr validé le 15/11 ; un **vrai logo de voiture** sur l'écran titre.
3. Rien ne bougeait : changement de page sec, aucun retour à l'achat, 5 bruits pour tout.
4. Le marché montrait le solde, pas ce qu'il reste après l'achat, ni ce que l'arme change.

## (b) Ce que disent les recherches

- Battlefield 6 (bêta) : menus à tuiles défilantes rejetés ; Overwatch, Marathon : contenu enterré, écran confus. **Règle : une liste verticale, tout à un clic, aucune page déplacée.**
- Payday 3 : menu jugé sans vie face au 2 ; acheter depuis l'équipement renvoie ailleurs sans retour. **Règle : le QG est un lieu vivant.**
- Garage des jeux de voiture : la voiture seule, dans un studio, qu'on regarde tourner. **Règle : montrer le vrai modèle.**
- Sons : une hiérarchie (le survol se devine, l'achat se remarque), des bruits pris dans la vraie vie. Durée des mouvements (0,2 s) : mon choix, aucune source trouvée.

Sources : [GamesRadar, Battlefield 6](https://www.gamesradar.com/games/battlefield/after-battlefield-6-beta-players-spent-a-week-roasting-the-netflix-style-menus-dev-says-were-not-going-to-rebuild-our-menu-from-scratch-in-time-for-launch-but-we-are-looking-to-improve), [PC Gamer, Battlefield 6](https://www.pcgamer.com/games/fps/battlefield-6s-netflix-ui-has-already-been-rejected-and-redesigned-by-players-and-im-on-board), [PC Gamer, Marathon](https://www.pcgamer.com/games/fps/an-absolute-eyesore-marathons-biggest-issue-seems-to-be-its-poor-ui-design-thats-confusing-players-i-have-no-idea-where-im-at-what-im-looking-at), [Payday 3, avis des joueurs](https://payday3.featureupvote.com/suggestions/468869/feedback-a-few-uiux-issues), [Wildcat Chronicle, Payday 3](https://wildcatchronicle.org/14576/reviews/payday-3-is-fun-with-friends-but-needs-some-work/), [UX Collective, Forza 7](https://uxdesign.cc/forza-motorsport-7-is-running-on-fumes-a-ux-review-4a4e87f63778), [Audiokinetic, sons d'interface](https://www.audiokinetic.com/en/blog/approaching-ui-audio-ui-design-perspective-1).

## (c) Ce qui change

| Où | Quoi |
| --- | --- |
| Partout | 12 images neuves (crépuscule mûr, sans marque) ; page qui arrive en 0,22 s ; bande d'or qui glisse d'un onglet à l'autre ; survol adouci ; panneaux en verre fumé avec équerre d'or ; poussières dans la lumière |
| Marché | **la vraie arme en 3D**, qu'on tourne à la souris ; fiche comparée à l'arme portée (flèches) ; « Il te restera » ou « Il te manque » ; cadenas et niveau |
| Garage | **la vraie voiture en 3D** avec sa peinture, sur le plateau tournant |
| Argent | les sommes défilent, l'écart s'affiche en vert ou en rouge ; les gains du bilan se comptent |
| Objets | 17 icônes en couleurs, une par objet |
| Sons | 9 bruits neufs : page, billets, arme, sac, refus, départ, compte à rebours, clés, air du QG. L'achat sonne **à la réponse du serveur**, jamais avant |
| Titre | image neuve, ce que fait chaque choix, choix qui avance |

Aucun prix ni aucune règle d'économie n'a changé. La musique du salon (notée 20/20) est gardée.

## (d) Décisions

| Décision | Abus possible | Vécu du perdant | Identité |
| --- | --- | --- | --- |
| Montrer ce qui manque (« Il te manque 120 $ ») et comment le gagner | aucun, tout est décidé par le serveur | il sait quoi faire ensuite | braquer, blanchir, sortir vivant |
| L'arme montrée est le modèle du jeu, pas un dessin | — | pas de surprise après l'achat | on achète ce qu'on tiendra |
| Un article fermé reste visible, assombri, avec son niveau | — | un but clair | progression |

## (e) Fichiers

`UI/HotPointEcranLobby.*`, `UI/HotPointPresentoir.*` (neuf), `UI/HotPointLanceur.cpp`, `Ambiance/HotPointBandeSon.*`, `Tools/lobby/decouper_planches.py`, `Data/Images`, `Data/Lobby/Objets`, `Content/HotPoint/Audio`. Anciennes images : `HorsProjet/quarantaine_2612_images`. ElevenLabs : environ 2 400 crédits (8 % du mois), projet « Menu et QG ».

## (f) État au 26/12, 16 h 20

- **Vu dans le vrai jeu** (sans fenêtre, 1920 × 1080, joueur d'essai) : titre, 9 pages du voleur, 3 du policier, achat, compte à rebours, entrée en ville (`Saved/Claude/TJ1/ui1/`).
- **Essais** : 19 verts sur 19 (TL1, TL3, T11, T13, T14, T15, T22, TU1, Audio, TJ8 de Codex) ; ceux du lobby rejoués après la dernière correction.
- **Défauts trouvés et corrigés** : plantage de la physique en changeant de voiture exposée (le présentoir n'y entre plus : `SetActorEnableCollision(false)` avant de monter les morceaux ; 27 changements sans erreur) ; personnage blanc ou gris au début (on attend que ses matières soient prêtes : « Il s'habille… ») ; vitres bleu clair (laquées noir au studio) ; cases du sac par-dessus la poche sûre.
- **Coupure du PC à 15 h 35** : deux jeux avec image lancés ensemble. Règle dans `CONSIGNE.md`.

### Pas vérifié

- Les sons **à l'oreille** (mesurés seulement : crête à -3 dB, attaque, équilibre) et leur volume face à la musique.
- La souris et la manette à la main : tourner l'objet, survol.
- Les images par seconde du menu (le créateur jouait : mesure impossible) ; l'écran 3440 × 1440.
- Le lobby à plusieurs joueurs avec les nouveaux écrans.
- L'attente « Il s'habille… » : 10 s mesurées avec le PC bridé ; à revoir PC libre.

### Outils

- Photos des pages : `.\Tools\joueur\controle.ps1 -Script controle_ui1 -Dossier ui1 -Lanceur <copie de Jouer.bat sans -StableNullID> -LigneEnPlus "-Titre"`.
- Refaire les icônes d'armes et de voitures : la même avec `"-Titre -UI1Icones"`, puis `python -I -B Tools/lobby/petites_icones.py`.
