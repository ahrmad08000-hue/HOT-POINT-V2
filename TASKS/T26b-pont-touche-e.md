# T26b — Le pont de la touche E (le joueur à pied actuel vole vraiment la ville)

| Champ | Valeur |
| --- | --- |
| Statut | construit (20/12) |
| Agent | Claude (Opus 5.5) |
| Réseau | le joueur envoie « je commence sur ceci » et « je lâche » ; portée, état et temps : au serveur |
| Branche | `agent/claude/T26b-pont-touche-e` |
| Dépend de | T06a, S13, T23, T26 |
| Budget prévu | aucun |

Skills utilisés : ue-gameplay-framework, ue-networking-replication.
- **ue-gameplay-framework** — un comportement commun à deux corps de joueur va dans un composant, pas dans chaque corps : `Player/HotPointMains`.
- **ue-networking-replication** — « le client envoie une intention, le serveur relit tout » : `ServeurDebut` / `ServeurFin`.

## (a) Pourquoi

La ville avait 21 lieux, 17 commerces, une banque et 20 distributeurs que seul l'ANCIEN personnage savait utiliser. Le joueur à pied actuel (`AHotPointJoueurFPS`) ne pouvait rien voler à la main. Sans cela, la porte 1 (une vraie partie) n'avait pas de sens.

## (b) Ce qui existe

- `IHotPointInteractif` parle à « un joueur » (`APawn`), plus à `AHotPointPersonnage`. `Player/HotPointActeur` répond pour les deux corps (en voiture ? neutralisé ? arme en main ?). Un civil ou un employé n'y compte jamais comme un joueur.
- `Player/HotPointMains` (composant du joueur actuel) : regard, invite, barre, E courte ou tenue, Maj + E pour forcer.
- Mêmes chiffres qu'avant : portée et cône de la table du joueur, durées des lieux.
- **Signature** (T26) : sans cible, dans un lieu qu'il vient de voler, « E (maintenir) — Laisser ta marque ».
- Ordre de la touche E : allié ou corps à terre, gilet, puis ce qu'il regarde, puis la voiture.

## (c) Décisions

- **Menacer un employé demande de VISER (clic droit)** : ce joueur a presque toujours une arme en main ; sans cela, entrer dans une boulangerie aurait lancé un braquage tout seul.
- **« Le client » et « Le trophée » sont ouverts** (`Data/Plans.csv`, `pret` = 1).
- **Commande « Sac de billets · hypermarché » retirée** de `Data/Commandes.csv` : la ville n'a pas d'hypermarché, personne ne pouvait la livrer. Ligne à remettre le jour où il existe : `BILLETS_BUREAU,SAC_BILLETS,HYPERMARCHE,50,5,"Le coffre du bureau, un soir de recette",Sac de billets · hypermarché`.
- **L'armoire du commissariat** reste à l'ancien personnage : elle remplit son ancien inventaire ; celui du joueur actuel a ses propres armes.
- **`agent/codex/superette`** faisait ce pont pour les supérettes seulement ; non réunie ici. Ce pont couvre tous les lieux. Ses pièges (contact de porte, caméra) restent utiles et seront jugés à T47-T48.
- **Un texte sans action possible s'affiche** : un distributeur ne se force qu'avec Maj ; avant, rien ne le disait.
- **Le regard qui traverse l'objet suffit** : l'ancienne visée prenait le point le plus proche des yeux (le haut du distributeur) et ratait quand on regardait l'écran.

## (d) Essais

- `HotPoint.T26b.Reseau` (serveur dédié, 2 clients, 100 ms / 1 %) : vert. Invite au regard, forçage vu par le serveur, lâché trop tôt = rien, caisse vidée, butin dans le sac, temps du serveur ; un policier et un voleur à 15 m qui trichent sont refusés.
- Voisins : 74 verts au premier passage (T06a, T06s, S13, TM2, TS16, T08, T23, T26, L03…), 22 verts au dernier.
- **Rouge avant ce travail** : `HotPoint.TM3.Vitres.Reseau` (la boîte du lampadaire n'est pas posée chez l'invité). Même erreur dans `Saved/Claude/T10/tests` (19/12). Non corrigé ici.
- Images regardées (`Tools/joueur/controle_mains.py`, dossier `Saved/Claude/TJ1/t26b`) : coffres de la banque, distributeur forcé (alarme, REPÉRÉ), boîtier des caméras.
- **Non vérifié** : menacer un employé en visant, la signature par E, les portes et le téléphone d'un civil, joués à la main ; la sensation.
