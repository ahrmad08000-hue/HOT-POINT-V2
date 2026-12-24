# T36 — Grades de police en jeu (GDD 02 §5, 01 §4.3, 05 §8)

Demandée par le créateur le 24/12 (« Grades de police »). Construite le même jour.
Skills utilisés : `ue-data-assets-tables` (règle appliquée : les réglages restent dans les tables, cherchés par nom ; ici `Data/Grades.csv`, `Rangs.csv`, `Carriere.csv`, aucun grade écrit dans le code), `ue-networking` (règle appliquée : le serveur décide, l'écran ne fait qu'expliquer ; le grade n'est envoyé qu'à son joueur).

## (a) Règles et décisions
| Règle | Chiffre | Où |
|---|---|---|
| Grade = celui du niveau de policier ; il garde tout ce que les grades du dessous ouvrent | 1 Gardien, 5 Brigadier, 10 Lieutenant, 15 Capitaine, 20 Commandant, 25 Commissaire, 30 Divisionnaire (tous les accès) | `Rangs.csv`, `Grades.csv` |
| **Observer** et **fouiller un menotté** demandent Brigadier | niveau 5 | `HotPointSens`, `HotPointATerrePack` |
| Un **rapport de bavure** (2 bavures en 20 min) retire un grade jusqu'à la fin de la partie, jamais sous Gardien | 1 (`grade_rapport_perdu`) | `HotPointCarriere` |
| **Armoire du commissariat** : munitions (Gardien), + soins (Brigadier), + gilet et plaques (Lieutenant), + outils (Capitaine) | colonne `ouvre_armoire` | `HotPointCommissariat`, `HotPointSalonDepart` |
| L'armoire rend seulement ce qui **manque** de l'équipement de départ ; soins, gilet et outils ont un délai | 120 s (`armoire_reprise_s`) | idem |
| Un voleur peut la forcer : 2 s, des munitions, alarme, recherché (règle d'avant, gardée) | 2 s | idem |
| Un objet vendu aux deux camps suit le niveau du voleur et le **grade** du policier (jumelles : 5 et Lieutenant) ; ni achat ni équipement sans le grade | `NiveauPour` | `HotPointBoutique` |

Trois questions :
- **Abus** : vider l'armoire pour l'équipe → seulement ce qui manque, et un délai. Acheter en voleur puis passer policier → refusé à l'équipement. Client modifié → le serveur revérifie.
- **Vécu du perdant** : le nouveau garde tout pour jouer (menottes, radio, munitions) ; il lit la raison exacte de chaque refus. Un grade perdu revient à la partie suivante ; ses achats ne sont jamais repris.
- **Identité** : bien se tenir compte, la bavure se paie tout de suite.

Défaut réparé en chemin : l'armoire du commissariat ne répondait pas du tout au joueur actuel (elle n'acceptait que l'ancien personnage).

## (b) Reste
- Points d'intuition, chien, salle des caméras, ordres, missions choisies, véhicule d'état-major : dans les tables, **sans effet en jeu** ; ils viennent avec leurs tâches (T29, T33, T38, T50, T61).
- Insignes dessinés et tenue par grade (GDD 05 §8) : à créer, 3 choix à proposer au créateur.
- Le grade se voit chez soi (lobby, marché, garage, armoire). Les autres joueurs voient seulement « Niv. N » dans l'équipe.
- Outils rendus à partir de Capitaine : sans effet aujourd'hui, aucun outil de police n'est encore en vente (non essayé).
- Rendre l'équipement **acheté** (deuxième gilet, soins en plus) : codé, essayé seulement avec le kit de base.
- Deux essais voisins rouges, sans lien avec T36 : `T08a.Tables` attend les anciennes vitesses de marche (3,5 et 6 m/s ; changées par 2ba80fc73) et `T08a.Soins` (un tir de l'ancien personnage n'a pas d'acte dans `ChaleurActes.csv`).

## (c) Preuves (24/12)
- `HotPoint.T36.Regles` et `HotPoint.T36.Reseau` verts (serveur dédié, 2 joueurs, 100 ms, 1 % de pertes ; triche comprise : un Gardien qui demande d'observer, une armoire vidée deux fois de suite). Journal : `Saved/Claude/T36e/g1/tests.log`.
- Voisins verts : T12, T14, T22, T27.Reseau, T31, T08c (6), L02 (10), T86, TL1, TL3, TU1, T08a (sauf les deux rouges du (b)).
- T31 et T27 donnent maintenant à leur policier d'essai le grade nécessaire (Lieutenant, Brigadier).
- Images regardées (`Saved/Claude/TJ1/t36/`, script `controle_grades`) : lobby, garage, prochains articles, et l'armoire dans la vraie ville (« E — Se réarmer (Lieutenant) »).
