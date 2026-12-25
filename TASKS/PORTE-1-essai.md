# Porte 1 : la partie de 45 minutes à noter sur 20

La couche 1 du GDD est construite (19 tâches sur 19). La couche 2 attend la note du créateur (`TASKS/DEMARRAGE-GDD.md`).

**PAS PRÊTE (25/12) : les portes des magasins sont réparées (fiche `ENTREES-magasins.md`). Restent : photos finales, essais automatiques, ville D, et une partie de 45 min jouée par une machine.**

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
- Partie en temps réel (45 min) : pas faite, arrêtée au bout de quelques minutes pour chercher ce défaut ; à refaire après la réparation. Sortie avec l'argent : pas essayée.
- Une machine ne juge pas le plaisir ; elle se déplace par sauts d'un endroit à l'autre.
