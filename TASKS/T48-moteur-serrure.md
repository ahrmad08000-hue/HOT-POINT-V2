# T48 — Le moteur de serrure

| Champ | Valeur |
| --- | --- |
| Statut | construit (24/12) ; jamais joué à la main |
| Agent | Claude |
| Modèle | Opus 5.6 |
| Réseau | le serveur choisit la façon, compte le temps, ouvre ; le client lit la table pour l'invite |
| Dépend de | T47 |

Skills utilisés : ue-networking-replication.
- **ue-networking-replication** : « un état qui dure est une propriété répliquée, jamais un appel » : porte déverrouillée, occupant et durée sont répliqués ; un joueur qui arrive voit la porte ouverte.

## (a) Ce qui existe
- `Source/HotPoint/Acces/HotPointSerrures` lit `Data/Acces/`. Aucune serrure ni durée dans le code.
- **E** : la façon calme la plus rapide. **Maj + E** : la façon forte, avec l'outil porté s'il y en a un. Pas de nouvelle touche.
- Branché sur les points à voler (coffres, réserves, vitrines) et sur `AHotPointPorte` (réglage `Serrure`).
- Une façon forte s'entend et marque la serrure dès le début ; une façon calme laisse sa trace à la fin.
- Une porte ouverte une fois le reste pour tous. Un policier ne crochète pas : il enfonce.
- Colonne `moteur` de `Methodes.csv` : `E` = ce moteur ; `T49`, `T50`… = la tâche qui l'ouvrira. Une façon pas encore construite n'est pas proposée.

## (b) Décisions
| Décision | Raison |
|---|---|
| Durées d'avant gardées (coffres 6 / 2 s, bijouterie 10 / 3 s, banque 12 / 3 s) | aucune tâche n'ajoute un mur |
| Porte blindée (réserves de l'armurerie et de la pharmacie, scellés) : crocheter 18 s, mains nues 20 s, pied-de-biche 15 s | à 6 s sans bruit, aucun outil ne servait |
| Vitrine : crocheter 10 s partout | la ventouse (6 s) doit servir |
| Crocheter ne demande aucun objet | les crochets simples sont toujours sur le voleur |
| Coffre de la bijouterie : petit coffre, pas minuterie | la minuterie sans code l'aurait fermé jusqu'à T50 |

## (c) Preuves
- `HotPoint.T48.Regles` et `HotPoint.T48.Reseau` (serveur dédié, 2 clients, 100 ms, 1 %) : deux voleurs en même temps, un seul passe ; « porte ouverte » annoncée par un client : refusée ; 6,1 s pour 6 s ; pied-de-biche 15,1 s pour 15 s ; une seule trace.
- Voisins verts : T02c, T06a (18), T26b, T27, T29, T30, T31, T37, T65, S13 (9), TR1.Pieges, TS, TS16, TSA.
- Vraie ville, par le salon (`Tools/joueur/controle_serrures.py`, images `Saved/Claude/TJ1/t48c`) : 50 invites lues, bonnes durées (12/3, 8/2, 10/2, 18/20, 6/2, 10/3 s ; « Braquer (20 s) » pour les caisses). Images 2 et 3 regardées.
- Après la revue du 24/12 (`REVUE-2412-code.md`) : tout repassé, vert.

## (d) Pas fait, pas vérifié
- Aucune porte de la vraie ville n'a encore de serrure posée : le réglage existe, les portes à fermer se choisissent avec les intérieurs (T51, T53).
- La porte de la salle des coffres de la banque et le tiroir du directeur gardent leur propre mécanisme (code, temporisation) jusqu'à T50.
- « Plus de butin 25 % » au pied-de-biche : écrit dans les données, pas codé.
- Jamais joué à la main.
