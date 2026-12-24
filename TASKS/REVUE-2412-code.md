# Revue du code du 24/12 (quatre sous-agents, puis vérification une par une)

| Champ | Valeur |
| --- | --- |
| Statut | corrigé et essayé (24/12) |
| Agent | Claude |
| Demande | « Lance des sous-agents pour voir si on peut améliorer le code ou l'optimiser » |

## (a) Cause commune
Beaucoup de règles cherchaient l'ancien personnage. Avec le joueur actuel (`AHotPointJoueurFPS`), elles ne faisaient rien. `Player/HotPointActeur` répond maintenant pour les deux : `Conducteur`, `EnJoue`, `ArmeAFeu`, `Voit`.

## (b) Corrigé : ce qui ne marchait pas avec le joueur actuel
- Les civils ne réagissaient pas à son arme : ils lèvent les mains quand il **vise** (l'arme en main ne suffit pas).
- Klaxon, sirène et portières refusés au volant.
- Pas de protection au retour en jeu : elle marche, et s'arrête à son premier tir.
- E relâché tout de suite : le serveur continuait le geste.
- Dos au mur, son propre corps bouchait l'écran : il est caché sous 75 cm de recul.
- Grade perdu après une bavure : une coupure de réseau l'effaçait.
- Traces posées en l'air, bruits d'une même action comptés plusieurs fois, plaquage mesuré sans tenir compte du retard réseau.

## (c) Corrigé : les triches
| Triche | Parade |
|---|---|
| Voler, relever, menotter, fouiller à travers un mur | le serveur vérifie la vue |
| Acheter ou changer d'équipement en pleine ville | refusé hors du salon |
| La même trousse comptée deux fois | une ligne par article |
| Changer de nom pour écrire dans le profil d'un autre | profil fixé à l'arrivée |
| Noyer le serveur de demandes (chacune écrit le disque) | 15 à 20 par seconde au plus |
| Alarme muette lisible sur la machine d'un voleur | jamais envoyée |
| Accélérer son horloge pour marcher plus vite | contrôle du moteur allumé (`DefaultGame.ini`) |

## (d) Allégé
- Tables : le disque est regardé une fois par seconde, plus à chaque lecture ; listes de civils, de gestes et de paliers refaites seulement si la table change.
- Gestes sur un corps : seuls les corps proches sont lus, une fois au lieu de cinq.
- Voitures de circulation : celle du joueur est cherchée une fois par image pour toutes.
- Propriétés du joueur du pack : cherchées une fois par classe.
- **Le gain en images par seconde n'a pas été mesuré.**

## (e) Effacé (accord du créateur : « ce qui est inutile, les effacer, sauf le travail de Codex »)
`Variant_Combat`, `Variant_Platforming`, `Variant_SideScrolling` : 76 fichiers, 6 240 lignes d'exemples livrés avec Unreal (tous signés Epic Games). 30 classes, aucune utilisée par le code, une carte ou un asset. Récupérables dans Git.

## (f) Preuves
- `HotPoint.Revue.JoueurActuel` (nouveau ; serveur dédié, 2 clients, 100 ms, 1 %) rejoue : civil en joue, sirène, protection, cloison, E lâché, article en double.
- Voisins repassés : T01, T02c, T05c, T06a, T08a, T08c, T11, T12, T14, T22, T26b, T27, T28, T29, T30, T31, T36, T37, T48, T65, S13, TL1, TL3, TM2, TM4, TR1.Pieges, TS, TS16, TSA.
- Image du coin étroit : `Saved/Claude/TJ1/t48c/ecran_3.png`.

### Rouges vus, expliqués
- `S13.Reseau` (vigile vu chez l'invité) : connu depuis le 18/12 (8 rouges sur 10, avec ou sans changement). **Réparé, voir (i).**
- `TS16.Solo` : l'essai comptait un pas de marche au demi-tour. Essai corrigé.
- `TS.ServeurDedie` : rouge une fois sur quatre (sons envoyés sans garantie, PC chargé), vert ensuite 3 fois. **Réparé, voir (i).**
- `T08a.DeplacementsReseau` : instable comme avant (1 rouge sur 8). Comparé avec et sans le contrôle de vitesse : 6 sur 6 des deux côtés. **Réparé, voir (i).**

## (g) Jugé, laissé
- **Faux** : « voler une voiture sans tenir E » ; le serveur le vérifie déjà.
- **Avant tout essai public** : le profil s'ouvre par le nom du joueur ; il faut de vrais comptes.
- **À décider avec la conduite** : une machine modifiée voit les voitures, donc les conducteurs, jusqu'à 1 000 m.
- Santé et gilet exacts des ennemis envoyés à tous ; `UHotPointArmure::DemanderPlaque` n'est appelé par rien (plaque de rechange, touche 4, à brancher ou retirer) ; `HotPointJoueurPack.cpp` trop gros (5 500 lignes).

## (h) Pas vérifié
Rien joué à la main. Contrôle de vitesse jamais essayé par Internet. Les parades de (c) ont maintenant leur tricheur, voir (i).

## (i) Réparé ensuite (24/12, « Répare ce qu'il faut avant »)
Skills : `systematic-debugging` (cause trouvée avant de toucher au code), `ue-networking-replication` (un objet créé pendant la partie n'est reconnu par l'autre machine que par un nom identique, déclaré au réseau).

| Quoi | Cause | Réparation |
|---|---|---|
| **Jeu** : debout sur un meuble de magasin ou de banque, la machine du joueur jetait les corrections du serveur | meubles créés pendant la partie, sans nom commun aux machines | un nom par ligne de table, déclaré au réseau (`HotPointDecor.cpp`). Jamais vu dans les journaux de la vraie ville |
| `S13.Reseau` | la banque d'essai n'est pas dans les tables : chez l'invité, ni sol ni murs, il tombait et ne voyait plus le vigile | l'invité reçoit le plan des lieux d'essai (`UHotPointLieux::PosesDEssai`, absent du jeu livré) |
| `T08a.DeplacementsReseau` | boîte d'essai mobile, posée à part sur chaque machine : même défaut que les meubles | boîte fixe |
| `TS.ServeurDedie` | 5 sons dans la même image, donc un seul paquet : 1 % de pertes les perdait tous | un son toutes les 0,15 s, comme un vrai joueur. Mêmes seuils |

**Le tricheur** (`HotPoint.Revue.Tricheur`, serveur dédié, 100 ms, 1 %, tout part de sa machine) :
- 40 achats d'un coup : 15 servis.
- En ville : ni achat ni changement de matériel. Au lobby, les mêmes demandes passent.
- Nom changé pour celui d'un autre : son profil reste le sien, celui de l'autre n'est ni lu ni écrit.
- Horloge trois fois trop rapide, 4 s de course : 15,6 m honnête, 46,8 m sans la parade, 12,6 à 12,9 m avec.
- Réglage ajouté : 0,5 % de dérive d'horloge permise (à 0, deux horloges honnêtes finissaient par déclencher la parade sur une longue partie).

Répété : `S13.Reseau` vert 6 fois sur 6 (il était rouge 8 fois sur 10) ; les deux instables 4 sur 4, trop peu pour le prouver par le nombre seul, mais la cause est ôtée. Voisins verts : S13, T06a, T08a, T23, T26b, T31, T48, T65, TL1, TS, TS16, TSA.

