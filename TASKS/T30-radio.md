# T30 — La radio du policier

| Champ | Valeur |
| --- | --- |
| Statut | construit le 20/12, sauf (b) ; jamais joué à la main |
| Agent | Claude (Opus 5.5) |
| Réseau | le client demande, le serveur vérifie tout et envoie la marque aux seuls policiers |
| Branche | `agent/claude/T30-radio` |
| Dépend de | T27, T28 |
| Budget prévu | aucun |

Skills appliqués : ue-networking-replication — demande au serveur, réponse au seul propriétaire (`Sens/HotPointRadio`) ; ue-input-system — on envoie le résultat (l'appel choisi), jamais l'état de la touche.

## (a) Règles et décisions

- Touche **T tenue** : une roue de six appels, la souris choisit, relâcher envoie. Au centre : rien ne part. La vue ne tourne pas pendant ce temps.
- Vu, Je poursuis, Renfort, Barrage ici, Zone sûre, Civil en danger. Reprises et durées : `Data/AppelsRadio.csv`.
- **Vu** exige un recherché réellement reconnu : pas de faux appel. La marque est un endroit, elle ne suit jamais le voleur. Le central garde son délai (20 s au palier 1) avant d'élargir la recherche ; l'équipe, elle, voit la marque tout de suite.
- **Renfort** détourne l'agent IA libre le plus proche (600 m au plus) au lieu d'en créer un : sinon quatre policiers en feraient naître sans fin.
- **Zone sûre** resserre le cercle (x 0,65, jamais sous 20 m) si on est dedans. La réponse ne dit jamais si le voleur est là.
- Un voleur à moins de 20 m entend la radio : appeler trahit le policier.

## (b) Reste

- **Demande de mandat** (septième appel) : viendra avec les mandats et les accès (T47, T48), sans lesquels elle ne servirait à rien.
- Le crachotement de la radio : son à choisir par le créateur (3 choix).
- « Civil en danger » est une marque à la main.
- Manette : pas de touche.

## (c) Preuves (20/12)

`HotPoint.T30.Regles` et `HotPoint.T30.Reseau` verts (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes) ; 23 voisins verts (T05b, T11, T26b, T27, T28, T29, T86, TR1.Piste, L03). Image de la roue regardée. Pas vérifié : la touche et la souris à la main ; l'envoi d'un renfort avec de vrais agents IA ; les marques à l'écran du coéquipier (reçues, pas photographiées).

Réparé au passage : au départ d'une partie en réseau, le personnage cherchait le poids d'une arme pas encore arrivée (erreur dans le journal, essai T29 rouge une fois).
