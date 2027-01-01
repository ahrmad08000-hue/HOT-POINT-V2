# DA9 : combien de temps durent le jour et la nuit

**Appliqué le 01/01/2027** (« Oui, applique »), façon A.
Skills utilisés : superpowers:brainstorming (les choix présentés avant de construire), ue-lighting (soleil et obscurité calculés depuis l'heure du jeu).

## Demande

31/12, après la lumière dorée : « oui 59 minute la nuit et elle dure 13 min ? faire un plan, voir ce que les plus grands disent ».
Lecture retenue : 13 min de nuit par partie (approuvée).

## Avant (lu dans le code et les données)

- Journée de 2 h (décision du créateur, 06/11), 1 h de jeu = 5 min, départ à 18 h 30. La carte est rechargée à chaque partie : toujours le même départ.
- Nuit à 20 h 43 (`HotPointCiel`, soleil sous −2°), soit à la **minute 11**. Sur 40 minutes : **29 de nuit** ; avec le bonus : 34 sur 45.
- Une partie dure 40 min (+5). Avec 59 min de jour, personne ne verrait la nuit : badge, tenue et métiers de nuit ne serviraient à rien.

## Ce que font les grands

| Jeu | Temps | Ce qu'on en tire | Fiabilité |
|---|---|---|---|
| GTA V Online | journée de 48 min, nuit ≈ 16 min | nuit = un tiers | sites de joueurs |
| GTA 6 | journée ≈ 2 h 24 | horloge 3 fois plus lente qu'avant | images fuitées, non confirmé |
| Rust | un peu plus de 60 min de jour, ≈ 10 de nuit (jour rallongé en 03/2026) | nuit courte | presse (PCGamesN) |
| Rust | petite lueur autour du joueur (2024) : on ne voyait rien, et des joueurs poussaient la luminosité | jamais de noir total | page de Facepunch, lue |
| H1Z1 | beaucoup quittaient à la tombée de la nuit | une longue nuit fait fuir | résumé de recherche, page non ouverte |
| ARC Raiders, Tarkov (les plus proches : extraction) | la nuit est une partie qu'on choisit | elle n'est pas imposée | guides non officiels |

Sources : [GTA V](https://sportskeeda.com/gta/how-long-day-gta-online-a-deep-dive-los-santos-day-night-cycle), [GTA 6](https://beebom.com/gta-6-day-and-night-cycle/), [Rust, durées](https://www.pcgamesn.com/rust/shipshape-update), [Rust, lueur](https://rust.facepunch.com/news/lighting-the-way), [H1Z1](https://gamesbeat.com/beware-the-dark-h1z1-players-switch-off-when-night-falls-on-the-zombie-apocalypse/), [ARC Raiders](https://allthings.how/arc-raiders-night-raids-rules-timers-maps-and-rewards/), [Tarkov](https://www.turtlebeach.com/blog/escape-from-tarkov-day-versus-night-raids-explained).

## Trois façons

**A (conseillée) : ralentir l'horloge.** 1 h de jeu = 12 min (journée de 4 h 48), départ inchangé à 18 h 30. La nuit dure les 13 minutes demandées.

| Minute de partie | Heure du jeu | Lumière |
|---|---|---|
| 0 à 19 | 18 h 30 à 20 h 05 | fin d'après-midi dorée |
| 19 à 27 | 20 h 05 à 20 h 43 | le soir tombe |
| 27 à 40 (45 avec le bonus) | 20 h 43 à 21 h 50 (22 h 15) | nuit |

**B : garder 2 h et partir à 15 h 20.** Nuit à la minute 27 aussi, mais soleil haut et blanc au début : la lumière dorée ne durerait qu'environ 8 minutes. Écartée.

**C : la nuit au choix avant la partie** (Tarkov, ARC Raiders). Coupe les joueurs en deux files ; déjà prévu plus tard comme partie spéciale (GDD complet, Q20). Écartée pour l'instant.

## Trois questions (façon A)

- **Abus** : attendre la nuit pour agir. Le prix : 13 minutes seulement, la sirène à 35:00, les commerces de jour fermés. Pousser la luminosité de l'écran : la nuit reste bleutée et lisible, rien à gagner.
- **Perdant** : le policier voit moins bien la nuit : lampadaires et fenêtres allumés, jamais de noir total.
- **Identité** : un coup qui commence en fin d'après-midi et se termine dans la nuit.

## Travaux

1. Journée à 288 min : `HotPoint.Ciel.MinutesParJour=288` (`Config/DefaultEngine.ini`), décidée par le serveur et répliquée ; la carte n'a pas été touchée (`construire.py` mis d'accord).
2. Météo : ses durées sont en heures de jeu (`Data/VilleNeuve/Meteo.csv`) ; les multiplier par 5/12 pour garder le rythme actuel, sinon le temps ne change presque plus.
3. Badge de nuit et passants de nuit : `nuit_debut_h` de 22 h à 21 h (`Data/PNJ/Foule.csv`), sinon ils n'arrivent qu'au bonus.
4. Commerces : rien à changer. Ceux qui ferment à 19 h ferment à la minute 6, à 20 h à la minute 18 ; ceux ouverts jusqu'à minuit ou 1 h restent ouverts toute la partie.
5. `GAME_DESIGN.md`, « L'heure tourne » : remplacer la règle du 06/11.
6. Essais : `TM3.Ciel`, essai réseau, images aux minutes 0, 19, 27 et 40.

## Fait et vérifié (01/01)

- Essai neuf `HotPoint.TM3.Ciel.Partie` : échouait (nuit à la minute 11,1), passe maintenant.
- `HotPoint.TSA.Reseau` : l'invité reçoit la journée de 288 min (il avait 48 avant).
- Table des passants mise à jour (`Atelier.CreerTablesPnj -TablePnj=DT_PnjFoule`), égale au CSV.
- Verts : `TM3.Ciel` (9), `TG4.Image`, `DA7` (5), `TM3.Vitres.Reseau`, `TM2` (15).
- Rouge : `TSA.Reseau`, « hôte : pluie » (son de la pluie), déjà rouge avant le changement. Pas cherché.
- Les gérants « armés la nuit » le sont à 20 h (règle écrite), donc à la minute 18, avant la nuit noire.

## Pas vérifié

La lisibilité de la nuit en jouant, une partie entière, les images par seconde.
