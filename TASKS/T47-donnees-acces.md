# T47 — Données d'accès : serrures, clés, codes

| Champ | Valeur |
| --- | --- |
| Statut | terminée (24/12) |
| Agent | Claude |
| Modèle | Opus 5.6 |
| Réseau | aucun : données seulement ; le moteur (serveur) est T48 |
| Dépend de | T14 |

Toutes les serrures du GDD (`09`) existent en données. **Rien ne change encore en jeu** : c'est T48 qui les fera marcher.

Skills utilisés : ue-data-assets-tables, balance-check.
- **ue-data-assets-tables** : une valeur, un seul endroit ; les chiffres répétés sont comparés par le contrôle.
- **balance-check** : chercher la façon battue en tout par une autre. C'est ce qui a trouvé les deux défauts ci-dessous.

## (a) Ce qui existe
- `Data/Acces/` : `Voies` (7), `Methodes` (35), `TypesSerrure` (15), `Serrures` (47), `Cles` (12), `Porteurs` (14), `Cachettes` (16), `Codes`, `Journal`, `Trousseau`, `Mandats`.
- `Data/Dispositifs.csv` : colonnes `voies` et `serrure`. `Data/Signalements.csv` : `COUPURE_COURANT`, `DEMANDE_MANDAT`.
- `METHODE=12` dans une serrure fixe la durée ; sinon `durete` multiplie les méthodes dont `durete_compte` vaut 1.

## (b) Trous du GDD corrigés
| Trou | Décision | Raison |
|---|---|---|
| Forcer à mains nues (2 s, gratuit) bat la hache et la charge de porte | type **porte blindée** : 20 s à mains nues, 9 s à la hache, 3 s à la charge | forcer reste toujours possible, mais l'outil sert |
| Thermite et perceuse inutiles sur le coffre d'un café (forcé en 2 s) | type **petit coffre**, sans elles | elles gardent les gros coffres |
| « Attendre l'heure » en 90 s sans rien savoir battrait le code | 300 s ; le code garde l'attente du jeu (3 + 90 s) ; deux clés l'évitent | savoir et jouer à deux doivent payer |
| Menacer ouvrait seul le coffre à deux clés | un porteur ne donne que sa clé | c'est la serrure d'équipe |
| Grille, deux clés, voiture, menottes : moins de 4 façons écrites | crocheter la grille ; perceuse ; vitre ; pince et crochets | règle « au moins 4 » |
| Badge et manifeste à sortir du sac | laissés dans `SacObjets.csv` jusqu'à T49 | sinon ils n'auraient plus de place en jeu |
| Trace « journal effacé » | dans `Journal.csv`, pas une trace au sol | elle se lit à l'ordinateur |

## (c) Preuves
- `python -I -B Tools/acces/verifier_acces.py` : 0 erreur ; 10 données fausses exprès, 10 refusées. `--tableau` montre chaque serrure.
- Chaque serrure : 4 façons ou plus, 3 voies ou plus, une silencieuse, une sans achat ; toute clé et tout code demandés existent chez quelqu'un ou dans une cachette.
- Voisins verts : T04, T04b, T04c, T14, T27, T28, T30, TR1.Pieges, TR1.Piste.

## (d) Reste
- Le jeu ne lit pas encore `Data/Acces/` : T48 (moteur), T49 (clés), T50 (codes), T51 (cachettes).
- Immeuble, musée, yacht, port, fourgon : serrures prêtes, lieux pas encore ouverts.
- Équilibre jugé sur le papier seulement : à rejouer quand T48 marchera.
