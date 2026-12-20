# T27 — L'ouïe et la vue (P9)

| Champ | Valeur |
| --- | --- |
| Statut | construit le 20/12, sauf (b) ; touches N et V jamais essayées à la main |
| Agent | Claude (Opus 5.5) |
| Réseau | le serveur décide qui entend ; il envoie le nom du son et un cap faux de 20° au plus, jamais une position |
| Branche | `agent/claude/T27-ouie-et-vue` |
| Dépend de | T12, T26b |
| Budget prévu | aucun |

Skill appliqué (ouvert en entier plus tôt dans la session) : ue-networking-replication — un événement pour un seul joueur passe par un RPC `Client` de son composant (`Sens/HotPointSens`). `ue-audio-system` et `ue-ai-navigation` : ouverts en partie seulement, donc non annoncés.

## (a) Ce qui existe

- `Data/SonsIndices.csv` (portées), `Data/Sens.csv` (réglages), 4 lignes `BRUIT_…` dans `Data/Signalements.csv`.
- Flèche blanche et nom du son autour du viseur, qui pâlit en 10 s ; 4 au plus.
- **N (maintenir)** : écoute attentive, portée ×1,5 ; courir, tirer ou monter en voiture la rompt.
- **V (maintenir 1,5 s)** : le policier observe un voleur à moins de 60 m, en vue → constat (arme, butin, voiture). Le dossier (T28) le gardera : `UHotPointOuie::OnConstat`.
- Vitre, porte forcée, pneus, choc : signalement seulement **si un policier l'a entendu**.

## (b) Reste

- La ville qui s'étouffe pendant l'écoute : `Ambiance/` porte le travail non enregistré de Codex, à faire ensuite.
- Pièges sonores (corbeaux, chiens, canettes) : il faut des assets, 3 choix à proposer au créateur.
- Explosion : aucun événement d'explosion dans le jeu aujourd'hui. Jumelles, lampe : avec leurs objets.

## (c) Preuves (20/12)

- `HotPoint.T27.Regles` et `HotPoint.T27.Reseau` (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes) verts : portées, direction à 20° près, celui qui fait le bruit ne reçoit rien, écoute, constat à 40 m, refus d'un voleur qui observe et d'un policier à 70 m.
- Voisins verts : T26b, T86, T11, TR1.Piste, L03, T65. Image regardée : trois flèches avec leur nom.
- Pas vérifié : les vrais déclencheurs en partie (tir, vitre, dérapage, choc, arrestation) : l'essai envoie les bruits lui-même ; les touches N et V à la main ; la sensation.
- Piège : sur la carte d'essai, au-delà de 180 m à l'est il n'y a plus de sol ; l'essai pose sa dalle.
