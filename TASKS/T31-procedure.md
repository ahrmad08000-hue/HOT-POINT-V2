# T31 — Sommation, bavure, fouille

| Champ | Valeur |
| --- | --- |
| Statut | construit le 20/12, sauf (b) ; jamais joué à la main |
| Agent | Claude (Opus 5.5) |
| Réseau | le serveur juge chaque balle déjà acceptée ; **aucun tir n'est refusé** |
| Branche | `agent/claude/T31-procedure` |
| Dépend de | T27 |
| Budget prévu | aucun |

Skills appliqués : ue-gameplay-framework — le mérite reste au serveur (carrière), le client ne reçoit que son message (`Police/HotPointProcedure`) ; ue-networking-replication — un message au seul propriétaire, la fouille à la seule police.

## (a) Règles et décisions

- **F** (policier à pied) : « POLICE ! NE BOUGEZ PLUS ! ». Vise un recherché à 15 m au plus, dans le regard, sans mur entre les deux. Sommé 3 s ; le cri s'entend à 40 m.
- La sommation vaut 30 s. Sommé, le recherché qui s'éloigne de 3 m **a fui** : le tir devient justifié. S'il obéit, tirer reste une bavure.
- Bavures (`Data/MeritePolice.csv`) : sans sommation ni arme = bavure ; non recherché ou menotté = grave ; civil = grave x 2. Deux en 20 min : un rapport, et le mérite perd encore 25 %. Une rafale sur la même personne compte une fois (10 s).
- Le mérite d'une sommation : une fois par minute et par voleur. Sinon un policier crierait F sans arrêt pour gagner des points.
- **Menottes** : 4 s sur un plaqué, 8 s sur un blessé à terre (`Data/Menottes.csv`).
- **Fouille** : E tenu 2 s sur un menotté : toute la police lit son argent, ses objets et la valeur de son butin. Le voleur n'en sait rien de plus.
- La série « parties sans bavure » avance à la fin de chaque partie de policier.

## (b) Reste

- Contrôle routier (une voiture de police arrêtée, sirène, sommation du conducteur) et lecteur de plaques.
- Négociation : il n'y a pas encore d'otage dans le jeu.
- Menottes d'un « rendu » (2 s) et d'un immobilisé (taser), et l'aide d'un coéquipier (−2 s) : avec ces objets.
- Fouiller prend aussi les objets illégaux visibles : la liste des objets illégaux n'existe pas encore.
- La perte de 50 points de service : le jeu ne retire pas encore de points de service ; le mérite paie à sa place.
- Le son du cri : à choisir par le créateur (3 choix).

## (c) Preuves (20/12)

`HotPoint.T31.Regles` et `HotPoint.T31.Reseau` verts (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes, 15 points) ; 37 voisins verts (L02, T08a menottes et arrestation, TJ1, T04, T05b, T11, T12, T27, T29, T30, T86). Pas vérifié : la touche F à la main ; un vrai tir en jeu qui déclenche la bavure (la fonction est appelée à l'endroit où le serveur accepte chaque balle) ; l'image du message.
