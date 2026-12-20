# T58 — GDD complet du 19/12 : dépôt des documents et fusion

| Champ | Valeur |
| --- | --- |
| Statut | validée pour les 10 points du 19/12 ; le reste attend le « validé » d'Ahrmad, document par document |
| Agent | Claude (projet claude.ai « Hot Point Ahrmad ») pour le dépôt ; Claude Code pour la fusion et la construction |
| Modèle | Opus 5.5 (par défaut) |
| Réseau | aucun pour le dépôt des documents ; essai réseau 100 ms / 1 % pour chaque tâche de code (voir `TASKS/GDD-COMPLET-VAGUES.md`) |
| Branche | `agent/claude/T58-gdd-complet` (documents) ; une branche `agent/<nom>/Txx-nom` par tâche de code |
| Dépend de | — |
| Budget prévu | 0 $ pour le dépôt ; aucune dépense sans le « oui » écrit d'Ahrmad (`AGENTS.md` §7) |

## Objectif

Qu'une session Claude Code puisse **tout construire** de ce que le GDD complet ajoute (objets, personnages, sens du policier, panneaux, compétences, accès et clés, usages des objets, détection, Signature, fabrication) en partant de `Docs/GDD-COMPLET/00-LISEZMOI.md` et de `TASKS/GDD-COMPLET-VAGUES.md` (tâches T12 à T78).

## Fichiers autorisés

- `Docs/GDD-COMPLET/` (17 documents, `00` à `16`)
- `TASKS/DEMARRAGE-GDD.md`
- `TASKS/T58-gdd-complet.md`, `TASKS/GDD-COMPLET-VAGUES.md`, `TASKS/_INDEX.md`, `TASKS/_JOURNAL.md` (une ligne)
- `README.md` et `CLAUDE.md` : un renvoi chacun, rien d'autre

## Fichiers interdits

- `GAME_DESIGN.md` (source des règles en vigueur) : on y fusionne **après le « validé » d'Ahrmad**, un document à la fois (tâche T58 de `07` §8)
- Tout `.uasset` / `.umap`, tout `Source/`, tout `Data/` : les tâches de code les touchent, pas ce dépôt de documents
- `main` : seulement sur un palier vert, sans force

## Interfaces utilisées ou fournies

- Fournies : les tables `Data/` à créer (liste dans `Docs/GDD-COMPLET/07` §3 et chaque document, section « Données à créer »)
- Utilisées : `Data/Signalements.csv`, `Chaleur.csv`, `ChaleurActes.csv`, `Dispositifs.csv`, `Boutique.csv` (déjà dans le dépôt)

## Critères de fin (tous obligatoires)

- [x] Les 17 documents sont dans le dépôt, renvois entre documents vérifiés par script (0 renvoi cassé)
- [x] Les 10 points validés le 19/12 sont marqués « validé » dans `00`, `06`, `07`, `08`, `09`, `10`
- [x] Tous les documents validés par délégation d'Ahrmad le 20/12, après autocritique (`16` §2)
- [ ] Fusion dans `GAME_DESIGN.md` au fil de la construction (`07` §8, T58)
- [ ] `08` R14 (ménage) et R15 (zone du point chaud) appliqués (T59, T63)

## Rapport de l'agent (10 lignes maximum)

- Fait : GDD complet en 17 documents (`00` à `16`), 80 tâches T12 à T91, 15 contradictions reconstruites (`08`), système « Signature » (`12`).
- Preuve : renvois vérifiés par script ; sources web citées dans `09` et `11` §9.
- Reste : relecture et « validé » d'Ahrmad ; 3 questions ouvertes (`13` §9) ; tout le code (rien n'est construit).
- Risques : tous les chiffres sont des hypothèses non mesurées (`balance-check` : NOT ASSESSED). Le dépôt est affiché **public** sur GitHub alors que le README dit « privé » : à vérifier par Ahrmad (`AGENTS.md` §7).
- Budget consommé : 0 $ hors abonnement.
