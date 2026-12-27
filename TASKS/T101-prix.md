# T101 — Nouveaux prix (26/12)

> Ordre : `TASKS/REPRISE-2612.md`, ligne 1. Règles : `Docs/GDD-COMPLET/19` §10 et `20`, validés par le créateur le 26/12.

Skills utilisés : `balance-check` (chaque valeur comparée à sa cible écrite) ; `ue-data-assets-tables` (la table livrée `DT_Nourriture` refaite d'après son CSV).

## Fait

- **179 écarts entre le document `20` et le jeu, 0 maintenant.** `Tools/economie/appliquer_prix.py` lit le document et compare ; `--ecrire` applique. Seule la colonne du prix change, `valeur` (plafond emporté) est intacte.
- Blanchir : 30 % perdus sans installation, 25 / 20 / 15 % avec (niveaux 1 à 3), jamais moins de 15 %. Changer de mobile : 1 500 $. Manger : 5 / 10 / 20 $.
- `Tools/equilibrage_reporter.py` ne touche plus aux prix : il aurait remis les anciens.

## Preuves

- 19 essais verts : T12, T13, T14, T15, T22, T36, TL1, TL3, S13.Tables (`Saved/Claude/T101/essais`, `essais2`).
- `T36.Reseau` était rouge une fois : l'essai laissait 1 s au niveau pour arriver, alors que l'état du joueur part peu souvent. Il attend maintenant 5 s au plus ; le jeu n'a pas changé.

## Pas vérifié, à savoir

- Prix lus à l'écran du salon par un joueur : pas regardés. Gains réels par partie : toujours pas mesurés.
- **La compétence « Blanchisseur » ne sert plus à rien avec l'installation de niveau 3** : les 15 % sont le plancher. Avant le niveau 3, elle compte toujours. **Réglé par T102** : installation 26 / 23 / 20 %, plancher 15 %.
