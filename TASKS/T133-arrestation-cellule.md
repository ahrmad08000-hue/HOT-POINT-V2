# T133 · Arrestation : la cellule (GDD maître §5, ordre §16 n° 3)

**02/01/2027 · Claude · lot 1 fait, à essayer par le créateur.** Demande du créateur : « continue les GDD sans gêner Codex » (règles du 02/01). Codex garde les graphismes (DA12) : rien de ses fichiers n'est touché.

Skills utilisés : `ue-networking`, `ue-networking-replication`, `bob`.

## Pourquoi maintenant

L'ordre du §16 : tir (T132, à noter), conduite (faite par Codex le 02/01), puis arrestation. Et le code contredit la règle du jour : aujourd'hui, un voleur non libéré « succombe », perd sa seule vie et quitte la ville. Depuis le 02/01, **seule la mort** le renvoie au QG (`GAME_DESIGN.md` §8 et §9 bis).

## Lot 1 (ce soir)

1. Plaquage et menottes : inchangés.
2. Menotté sur place : **30 s** (au lieu de 90), un voleur peut toujours le libérer.
3. Pas libéré : **envoi direct en cellule** au commissariat. L'arrestation compte **à l'entrée** (saisie, prime, points), une fois. Aucune vie perdue.
4. En cellule, **180 s** : aucun dégât reçu ni donné, pas d'arme, il marche dans la cellule. Deux sorties :
   - **peine finie** : il réapparaît à une planque, équipement de départ, marqué **FICHÉ** ;
   - **un complice force la porte** (E maintenu 8 s) : tous les détenus sortent, sur place, avec l'équipement de départ ; la police est prévenue.
5. Cellule : une cage à barreaux de 2,70 m modélisée avec **bob** (3 versions montrées, le créateur a choisi la **A**, la cage à barreaux), posée par le serveur au repère `CELLULE` du commissariat ; aucune carte modifiée.

## Construit

- `Source/HotPoint/Prison/HotPointCellule` : la cage (parois, façade, porte sur gonds), 6 boîtes de collision, la peine, la grille forcée, la reconnexion, la remise à zéro à la nouvelle manche.
- `HotPointArrestation` : état « en cellule » (marche libre, ni arme ni action, intouchable) ; `ServeurConfirmerArrestation` remplace l'élimination. Sans cellule sur la carte (essais anciens), l'ancien « succombe » reste.
- Réglages : `Data/Arrestation.csv` (30 s, 180 s, 8 s), `Data/Menottes.csv` (30 s ; se rendre après 10 s).
- Modèles : `Tools/bob/modeles/cellule_paroi|facade|porte.pipe` → `Content/Police/Cellule/`.

## Lot 2 · Évasion au crochet (02/01, fait)

Skills utilisés : ceux du lot 1 (`ue-networking`, `ue-networking-replication`, déjà lus) : le client n'envoie que l'heure de son appui, le serveur juge ; l'état du crochetage n'est répliqué qu'au détenu (`COND_OwnerOnly`).

**Règles** (`Data/Mecaniques/Crochet.csv`) : 20 s d'attente ; E, le clic arrive 1,2 à 2,5 s plus tard, E de nouveau (fenêtres du Geste net : parfait 2 goupilles, bien 1, raté ou trop tôt −1) ; 5 goupilles. La ronde passe 8 s toutes les 24 s (annoncée 3 s avant) : un appui à ce moment fait tout retomber et reprend le crochet 15 s. Réussi : seul le crocheteur sort, la porte reste fermée, aucune alarme ; la police l'apprend à la ronde suivante (« cellule vide »). Pas fiché, protégé quelques secondes.

**Raisons** : la porte ouverte libérerait tout le monde sans bruit, et forcer la grille ne servirait plus ; le policier qui a arrêté est prévenu avec retard, sans position (il perd le détenu, il le sait) ; marteler E coûte des goupilles. Limite : un programme tricheur qui lit l'heure du clic le réussirait à coup sûr (comme au rechargement).

**Essais** : `HotPoint.T133.Cellule` (attente, heure truquée, parfait/bien/raté, ronde, sortie sans alarme, l'autre reste, annonce retardée) et `.CelluleReseau` (l'invité crochète depuis chez lui) verts ; écran regardé (`Saved/Claude/T133/evasion/ecran_*.png`). Avec T08a, T06s, L02 : 46 verts sur 47 ; `T08a.SoinsReseau` a eu une correction réseau de trop, vert relancé seul.

**Pas fait** : le gardien n'est pas visible et ses pas ne s'entendent pas (écrit à l'écran seulement). Aucun vrai joueur ne l'a essayé.

## Lots suivants

- Lot 3 : caution (grosse somme, GDD maître §5), pas encore codée.
- Convoi : suspendu (transfert automatique demandé le 02/01), à confirmer.
- « Balancer un complice » : **retiré** par le créateur le 02/01/2027. La caution, retirée puis **redemandée** le même jour, est de retour.

## Décisions et raisons

- **Durées 30 s / 180 s** : GDD maître §5, à régler dans `Data/Arrestation.csv` (`arrete_sur_place_s`, `cellule_s`).
- **La porte libère tout le monde** : un casse du commissariat doit être un vrai coup (*GTA Online*, *Payday 2*), pas un service rendu à un seul.
- **Équipement de départ à la sortie** : le butin et les armes saisis ne reviennent pas (règle déjà en place) ; un détenu libéré sans rien ne pourrait pas quitter le commissariat vivant.
- **Militaires (56:00 à 59:00)** : inchangé, aucune libération.

## Les trois questions

- *Abus* : arrêter le même voleur en boucle → chaque entrée en cellule compte une fois, 10 s sans plaquage à la sortie, et il n'a plus rien à saisir. Se cacher en cellule des rivaux → il y perd son sac.
- *Le perdant* : au pire 3 min 30 d'attente, sa poche sûre reste, un allié peut venir. Le policier est payé tout de suite, même si le voleur est délivré.
- *Identité* : le commissariat devient une cible ; c'est le « point chaud ».

## Essais

- `HotPoint.T133.Cellule` : cellule sans vie perdue, crédit une fois, cage étanche (16 directions), ni plaquage ni militaires, porte forcée par le seul complice, sortie à 180 s à une planque et fiché, reconnexion, nouvelle manche.
- `HotPoint.T133.CelluleReseau` : hôte détenu + invité complice, 50 ms par sens et 1 % de pertes : tout arrive chez l'invité, grille forcée en 8 s, demande de loin refusée.
- `HotPoint.L02.Menottes` et `HotPoint.T08a.*` mis aux nouveaux délais.
- Verts le 02/01 : les 2 essais de la cellule, les 26 `T08a`, `L02.Menottes`, `T08c.*`, `T07s.Postes`, `TR1.Deconnexion.*`.
- Trois essais `T08a` dépassés (pas par la cellule) remis à la règle actuelle : plaquage annoncé de T119 (hôte et invité ; le voleur s'arrête dans l'essai réseau) ; mesure de marche des blessés avant qu'il bute sur son sauveteur (accélération à pied ralentie par `05712e822`).
- Vu en jeu (`Saved/Claude/T133/`) : face, détenu vu de l'intérieur, porte ouverte. Classeur voisin reculé de 60 cm, porte à 90°.
- Jeu refabriqué (02/01, 19:25) puis chargé sans fenêtre : commissariat posé, cellule présente, aucune erreur.

## Pas fait / à savoir

- Pas essayé par un vrai joueur (les parties ne se lancent qu'à plusieurs).
- `HotPoint.TR1.Vies.*` (4 essais) en échec depuis le commit de Codex `a6363c954` (police à 1 vie, réanimation seulement après une arrestation) : à mettre à jour par lui.
- T119 juge le plaquage à la frappe sans position rejouée : un invité qui plaque un voleur en fuite le rate plus souvent que l'hôte. Choix de T119 gardé tel quel ; à rejuger aux essais à plusieurs.
