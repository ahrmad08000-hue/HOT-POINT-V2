# T28 — Le dossier du recherché

| Champ | Valeur |
| --- | --- |
| Statut | construit le 20/12, sauf (b) ; touche J jamais essayée à la main |
| Agent | Claude (Opus 5.5) |
| Réseau | le serveur rassemble ; les dossiers partent dans le carnet privé de chaque policier ; aucun voleur ne les reçoit |
| Branche | `agent/claude/T28-dossier` |
| Dépend de | T27, T04c |
| Budget prévu | aucun |

Skill appliqué : ue-networking-replication — donnée privée dans un acteur possédé par le joueur, réécrite seulement si elle a changé (`Crime/HotPointIndicesCarnet`).

## (a) Règles et décisions

- Preuve = constat (T27, une seule fois par voleur) ou trace relevée (une par scène). **2 preuves : « identifié »**, reconnu à 70 m au lieu de 50 (`Data/PisteReglages.csv`).
- **Un appel (alarme, témoin) n'est pas une preuve** : il donne la méthode (`Data/Dossiers.csv`), l'endroit et l'heure. Sinon un vol et un tir identifiaient tout le monde sans enquête.
- Le voleur apprend qu'il est identifié. Arrêté ou mort : son dossier est refermé. Pas recherché : la police ne voit pas son dossier.
- Partagé à **tous les policiers** et non aux 4 de l'équipe : les équipes de police n'existent pas encore dans la partie, et le carnet fait déjà ainsi.
- **J (maintenir)** : les 4 dossiers les plus utiles, à gauche de l'écran.

## (b) Reste

- Le grand tableau du commissariat et la planche ; la prime (aucune prime dans le jeu aujourd'hui).
- Mandat : T30. Journal d'accès, lampe UV : T48 et leurs objets. Changer de tenue pour vieillir le dossier : avec les tenues.

## (c) Preuves (20/12)

`HotPoint.T28.Reseau` vert (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes) ; 22 voisins verts (Piste, L03, T27, T86, indices, T11). Image du carnet regardée (dossiers inventés). Pas vérifié : une vraie enquête jouée à la main.
