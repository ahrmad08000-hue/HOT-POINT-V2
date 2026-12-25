# Porte 1 : la partie de 45 minutes à noter sur 20

La couche 1 du GDD est construite (19 tâches sur 19). **25/12 : la suite n'attend plus la note du créateur** ; il notera la partie quand le jeu sera complet (`TG1-graphismes-ville.md`, décision 1).

**PRÊTE (25/12, soir) : jouable, note plus tard.**

## Comment jouer

1. Double-clic sur `Tools\Jouer.bat`, camp Voleur, puis Prêt. Les 7 policiers sont joués par l'ordinateur.
2. Jouer la partie entière, jusqu'au bilan. Une deuxième partie côté Police si l'envie est là.

## Quoi essayer (dans l'ordre qui vient)

- Ouvrir la carte (M), choisir un magasin, y aller en voiture volée.
- Sortir son arme dans la rue, puis la ranger ; regarder ce que font les passants.
- Braquer un commerçant ; prendre la caisse, sa clé.
- Se faire voir, fuir, se faire oublier ; se laisser attraper une fois.
- Sortir avec l'argent par une sortie verte (10:00, 20:00, 30:00, puis tout le temps dès 35:00).

## Quoi noter sur 20

Le plaisir de la partie, la clarté (« je sais quoi faire »), la police, le braquage, la fuite, la tension de la fin. Et une phrase : le pire moment.

## Ce qu'une machine a vérifié avant

- 24/12 : partie entière accélérée 12 fois, du salon au bilan, 20 scènes (`controle_porte1.py`) : aucun plantage, environ 60 images par seconde en 1600 × 900, limitées à 60.
- **25/12, ville D, temps réel** (`porte1D`) : 46 minutes, 84 scènes, 0 erreur, 60 images par seconde (limitées à 60), mémoire stable (16 Go). Le voleur-machine a été éliminé avant 21:00 : l'arrivée du SWAT, de l'armée et la fin n'ont été vues qu'en spectateur.
- **Sortie avec l'argent** (`sortieD`, horloge accélérée) : 212 $ mis à l'abri à la sortie nord.
- **Poursuite de police** (`policeD`) : 74 s en ville à 85 km/h, voiture arrêtée et saisie.
- **Défaut trouvé et réparé** : un voleur menotté dans le cercle de sortie sauvait quand même son butin. À terre, plaqué ou menotté, il ne compte plus ; libéré par un allié, il compte de nouveau (`HotPointExtractionPartie.cpp`, essai `TR1.Extraction.Cercle`).
- Une machine ne juge pas le plaisir ; elle se déplace par sauts d'un endroit à l'autre.
