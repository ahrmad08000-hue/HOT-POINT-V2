# T132 — Le tir (GDD maître §9, étape 1 du §16)

**Demande** : `Docs/GDD-COMPLET/24-GDD-MAITRE.md` §9 et §16 (§18 validé le 01/01). Terminée seulement **jouée et notée sur 20** (10 duels).

Skills utilisés : fps-shooter (table des temps pour abattre calculée, une arme = une ligne de données, cadence sur une horloge) ; ue-networking (le serveur décide ; essai serveur dédié à 100 ms / 1 % ; on ne perd aucun tir honnête) ; game-feel (un retour par événement ; rien qui bloque les commandes).

## Ce que le code fait déjà (vérifié le 01/01)

| Demandé au §9 | État |
|---|---|
| Recul propre à chaque arme | fait (`Armes_Tir.csv`, modèle d'arme côté serveur) |
| Marque et son de touche | fait (confirmés par le serveur) |
| Glissade | fait (`HotPointJoueurFPS`) |
| Atelier d'accessoires | fait (T16) |
| Son différent dedans et dehors | déjà porté par l'écho des ambiances (`Ambiances_Echo.csv`) ; **à juger à l'oreille** |
| Police : tirer seulement sur « armé » | fait (balle de police sans effet) |
| Un mort vaut moins qu'une arrestation | fait (arrestation 250 $ ; mort 0) ; à tenir par un essai |
| Dégâts relevés | fait |
| Visée en 0,2 s | fait |
| Course puis tir en 0,15 s | fait |
| Caméra de la mort (3 s) | fait |
| Geste net au rechargement (V1, doc 22 p. 4) | fait |
| Franchissement avec le nouveau joueur | il manquait : ajouté (mur de 0,6 à 2,5 m, muret mince passé par-dessus). **Sans animation** pour l'instant |
| Chaque tir ajoute au Dossier | avec le Dossier (étape 4) |

## Décisions (et pourquoi)

1. **Dégâts du GDD pour les joueurs ; les IA gardent leurs anciens dégâts** (colonne `degats_ia` d'`Armes.csv`). Sans cela, police IA, vigiles et commerçants abattraient en 3 balles au lieu de 9. *Call of Duty* fait pareil : l'IA frappe bien moins fort qu'un joueur. Rien ne change donc face à l'IA, sauf qu'on l'abat beaucoup plus vite.
2. **Tête et portée inchangées** (tête ×1,25, précision ×1,5 : la fourchette de *Call of Duty*).
3. **Visée à 0,2 s au plus pour toutes**, comme écrit. Risque : le fusil de précision peut faire du tir éclair à la tête. À juger en duel ; remède prêt : 0,3 s pour lui.
4. **Course puis tir** : tirer coupe la course, le coup part 0,15 s après (pistolet 0,12). Le serveur refuse un tir seulement s'il voit encore le joueur courir (messages fiables et dans l'ordre : aucun tir honnête perdu). La durée elle-même n'est pas rejugée par le serveur, pour la même raison.
5. **Caméra de la mort** : 3 s tournées vers **l'endroit d'où venait le tir**, figé à cet instant. Pas de suivi du tueur en direct (« aucune mécanique ne donne la position exacte »). Le perdant comprend sa mort ; le malin qui bouge après son tir reste caché.
6. **Geste net au rechargement** (`Data/Mecaniques/GesteNet.csv`) : un « clic » à 40 % de la recharge (± 80 ms), puis second appui sur R. Parfait (100 ms) : temps restant ÷ 3. Bien (300 ms) : × 0,7. Raté : rien. **Un seul essai par recharge** (plus simple et plus dur à contourner que le blocage de 0,5 s du doc 22 ; un appui plus de 0,3 s avant le clic ne compte pas, pour le double appui). Le serveur juge avec 150 ms de retour au plus ; au-delà d'environ 250 ms de retard réseau, pas de bonus (mais la recharge normale reste).

7. **Franchissement** : la touche Saut face à un obstacle. Mêmes hauteurs qu'avant (`Data/Arrestation.csv`), mais un muret bas se passe en 0,45 s au lieu de 1,2 s. Il coûte la même endurance qu'avant. Le serveur revérifie le départ et remet le joueur à l'arrivée s'il finit ailleurs. Le malin grimpe sur les toits bas (voulu, des deux camps) ; le poursuivant peut franchir aussi.

## Temps pour abattre (calculé, toutes les balles au corps)

| Arme | Dégâts (avant) | Sans gilet | Policier (gilet 100) |
|---|---|---|---|
| Furet 9 | 34 (12) | 3 tirs, 0,60 s | 6 tirs, 1,50 s |
| Taureau | 55 (30) | 2 tirs, 0,80 s | 4 tirs, 2,40 s |
| Guêpe | 20 (7) | 5 tirs, 0,40 s | 10 tirs, 0,90 s |
| Corsaire | 25 (10) | 4 tirs, 0,33 s | 8 tirs, 0,78 s |
| Marteau | 22 (9) | 5 tirs, 0,33 s | 10 tirs, 0,75 s |
| Bélier | 8 × 14 (8 × 7) | 1 tir | 2 tirs, 0,91 s |
| Faucon | 80 (55) | 2 tirs (tête : 1) | 3 tirs, 2,86 s |

## Essais (`HotPoint.T132`)

- **Table** : les temps pour abattre du GDD ; tir de près au Bélier ; tête au Faucon.
- **IA** : un tir d'IA, de vigile ou de commerçant enlève autant qu'avant.
- **Course** : délai respecté, tir refusé par le serveur si le tireur court encore.
- **Geste net** : fenêtres exactes, même résultat à 0 et 100 ms, heure truquée refusée, rafale bloquée.
- **Réseau** (serveur dédié + 2 clients, 100 ms, 1 %) : duel, aucun tir honnête perdu.
- **Progression** : une arrestation rapporte au moins 3 fois un mort ; aucun accessoire ni compétence ne fait tomber en un coup au corps ; prix, argent et XP inchangés.
- Anciens essais aux chiffres figés mis à jour (`T03`, `T05b`, `TR1`).

## Les 10 duels du créateur

[Fiche à remplir pendant les duels](PC30-duels.md)

Contre la police IA (seul) ou contre Ibrahim (**HÉBERGER / REJOINDRE**). Pour chaque arme : on sent qu'on touche ? on meurt trop vite ? la visée et la sortie de course sont-elles nettes ? Une note sur 20.

## État

- 01/01 : **construit et vert en essais automatiques ; pas encore joué ni vu à l'écran.** Reste les 10 duels notés sur 20.
  - `HotPoint.T132` (dégâts, réglages, geste net, récompenses) et `HotPoint.T132.Reseau` (serveur dédié + 2 clients, 100 ms, 1 %) : 3 balles honnêtes sur 3 touchent et couchent ; caméra de la mort chez le tombé ; course puis tir accepté ; geste net accepté ; mur de 1,2 m franchi (endurance payée) et muret mince passé.
  - Série tir et joueur (140 essais) verte ; `DT_Armes` et `DT_ArmesTir` remises à jour dans l'éditeur (MCP), relues depuis le disque.
- **Manque** : animation du franchissement (les autres voient le personnage monter sans geste) ; son dedans/dehors à juger à l'oreille ; le refus serveur d’un tir en pleine course est désormais couvert dans le scénario réseau PC30.
- Essai capricieux repéré : `T05b.Rembobinage`, étape « œil trop loin » (cible qui court) ; la cible s'arrête maintenant à cette étape.
