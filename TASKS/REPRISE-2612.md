# Reprise du 26/12 — tout construire, dans l'ordre

> Donnée par Ahrmad. Si Ahrmad t'envoie le message qui mène ici, il valide `Docs/GDD-COMPLET/17` à `21` : écris-le dans leur en-tête. Les chiffres restent des hypothèses, dans `Data/`.

## Comment

- Les règles du dépôt restent les mêmes (`CLAUDE.md`, `TASKS/CONSIGNE.md`, `AGENTS.md`).
- Une tâche à la fois, une fiche par tâche, une ligne dans `TASKS/_JOURNAL.md` à chaque tâche finie (c'est là qu'on reprend après une coupure).
- Si une note, un asset ou un choix d'Ahrmad manque : note-le dans « Attendu du créateur » et passe à la suite.

## Ordre

| N° | Quoi | Lire | Fini si |
|---|---|---|---|
| 1 | **T101** : nouveaux prix (données seules) | `19` §10, `20` | Prix en jeu = `20` ; essais verts |
| 2 | **Graphismes, là où tu t'es arrêté** : les « Suite » du journal du 26/12 (formes du boulevard, objets de valeur en 3D, herbe) | fiches `TG1`, `TG2`, `TG3` | Comme dans les fiches |
| 3 | **Usages des objets** : T38, T39, T40, T41, T42, T45, T55, T56 (sauf ceux déjà faits) | `GDD-COMPLET-VAGUES.md`, `03`, `10` | Chaque objet sorti fait quelque chose |
| 4 | **T109** : tirage des objets par le serveur ; **T110** : nom, rareté et description visibles en jeu | `21`, `15` | Voir plus bas |
| 5 | **T108** (molettes) puis **T102 à T107** : règles d'économie | `19` | **Fait le 27/12** (`T102-economie.md`), sauf T106 (occasion) |
| 6 | **T94 à T100** : lieux de police | `17`, `18` | Voir `18` |
| 7 | Le reste du GDD : couche 2 puis couche 3 | `16`, `GDD-COMPLET-VAGUES.md` | Comme dans les fiches |

Les mentions « après la porte 1 » de `18` et `19` ne bloquent plus (même décision que le 25/12 pour la couche 2). La porte 1 reste à noter par Ahrmad.

## T109 — ce qu'il faut savoir

- Script : `python -I -B Tools/economie/rarete.py Data/Catalogue,Data,Tools/economie Saved/rarete` (créer `Saved/rarete` avant). Il sort `Rarete.csv`, `Tirage.csv`, `catalogue.md`.
- **Un objet qui ne fait encore rien en jeu ne sort pas** (comme la boutique de T14). Aujourd'hui : 30 objets en jeu. Quand des objets s'ajoutent : relancer le script.
- Un objet de boutique trouvé ne se revend pas.
- **À recalculer** : les durées de `19` §1 ne comptent pas les nouveaux budgets de butin de `21` §5 (supérette, musée, villa, entrepôt…). Avec le receleur à 50 %, refaire le calcul et régler les budgets si les voitures vont trop vite ou trop lentement.
- Le serveur tire ; le client ne choisit jamais.

## Risques connus

- Gains par partie jamais mesurés : les mesurer, puis régler les molettes de T108.
- Étape 2 de l'économie peut-être trop dure (361 parties pour les 9 voitures du voleur).
