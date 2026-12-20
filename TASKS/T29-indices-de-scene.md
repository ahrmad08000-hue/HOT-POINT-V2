# T29 — Les indices de scène

| Champ | Valeur |
| --- | --- |
| Statut | construit le 20/12, sauf (b) ; jamais joué à la main |
| Agent | Claude (Opus 5.5) |
| Réseau | le serveur pose, relève, efface ; le nom du voleur ne part jamais avec la trace |
| Branche | `agent/claude/T29-indices-de-scene` |
| Dépend de | T27, T28, T04c |
| Budget prévu | aucun |

Skill appliqué : ue-networking-replication — état répliqué seulement, l'auteur reste sur le serveur (`Crime/HotPointTraces`). `ue-actor-component-architecture` : ouvert en partie seulement, donc non annoncé.

## (a) Règles et décisions

- Six traces (`Data/Indices_Traces.csv`) : pneus, vitre, serrure forcée, serrure crochetée, affaires tombées (vol sur un passant), carte de signature.
- Policier : E relève (1 à 4 s). Une **méthode** (vitre, serrure, signature) est une preuve au dossier ; pneus et affaires tombées donnent seulement la **direction de fuite**, jamais un nom.
- Voleur : E efface en 1 s. Pas de chaleur en plus : rester sur place est déjà le prix, et les douilles font déjà ainsi.
- Dans un ruban de police, une trace dure deux fois plus longtemps.
- Corrigé au passage : les flèches à la craie des douilles pointaient à 90° à gauche de la vraie direction.

## (b) Reste

- Vrais dessins de pneus, d'éclats, de serrure et de carte : assets à choisir par le créateur (3 choix). En attendant, des plaquettes numérotées.
- Empreintes de pas (sol mou, pluie) : la pluie est dans les fichiers de Codex non enregistrés. Fumée de pneus : déjà un effet de la voiture, rien à relever.
- Barrières posées à la main par un policier : le ruban se pose déjà seul sur une scène grave.

## (c) Preuves (20/12)

`HotPoint.T29.Reseau` vert (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes) ; 18 voisins verts (T23, T26, T26b, T27, T28, indices, L03). Images regardées. Pas vérifié : un dérapage et une signature réels ; un périmètre qui double la durée.
