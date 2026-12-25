# 08.15 : la police IA en voiture

| Champ | Valeur |
| --- | --- |
| Statut | **en construction, arrêtée le 25/12 vers 1 h 50 pour éteindre le PC : reprendre au (f)** |
| Agent | Claude, copie à part `D:\Hot Point\HorsProjet\AtelierPolice` |
| Branche | `agent/claude/T0815-police-voiture` |
| Règle | `GAME_DESIGN.md` §3 « Police IA en voiture », §10 « Voiture saisie » ; `PRODUCTION-AAA/08` B8, B9, 15a à 15c |
| Pourquoi maintenant | pas une tâche de la couche 2 ; sans elle, un voleur au volant n'a plus personne derrière lui, et la porte 1 fait noter « la fuite » et « la police » |

Skills utilisés :
- `ue-networking` : le serveur décide de tout ; ce qui dure est un état répliqué (saisie, sirène), jamais un message perdu.
- `ue-ai-navigation` : l'IA n'existe que sur le serveur ; la voiture suit les voies de la ville, le maillage à pied ne sert qu'à l'agent descendu.
- `ai-behavior-trees-utility-ai` : la vue écrit des faits, la décision les lit 4 fois par seconde ; un choix en cours garde un avantage, pour ne pas hésiter entre deux.

## (a) Ce qui existait

- Un pilote d'essai (`Vehicles/Poursuite/HotPointPiloteIA`, 01/11) : suivre, percuter, se poser contre la portière, reculer. Jamais branché au jeu, et lié à une ville effacée (grille figée).
- Les voies de la Ville Neuve : `FHotPointCirculationReseau`, lu dans `Data/VilleNeuve/Graphe_VilleNeuve.json`. Le plan des rues naturelles garde ce format : **rien n'est écrit en dur sur la ville**.
- La « voiture saisie » n'existait pas.
- **Défaut trouvé** : quand un voleur vu en voiture en descend, la police le garde « vu » (elle a retenu la voiture, pas lui) : sa barre « se faire oublier » reste figée.

## (b) Règles et chiffres

| Règle | Chiffre | Où |
|---|---|---|
| Voitures aux paliers 1 à 4 | 0 / 1 / 2 / 3 ; un renfort toutes les 20 s | `Police.csv` `voitures_*` |
| Une voiture = une place de police : son conducteur est un des policiers IA comptés | 7 en tout | `UHotPointPolice` |
| Elle arrive par la route, hors de vue | 120 à 260 m de la zone, à 90 m au moins de tout joueur | `voiture_apparition_*` |
| Même voiture, même physique que les joueurs ; aucun rattrapage magique, jamais de téléportation | 150 km/h au plus pour tous | `PiloteIA.csv` |
| Le palier rend le conducteur meilleur, pas la voiture | palier 2 : il suit et ne percute pas ; 3 : percute à +25 km/h ; 4 : +45 km/h | `PiloteIA.csv` `POLICE_PALIER_*` |
| Le conducteur voit une **voiture** de plus loin qu'un piéton | 90 m, 130° ; un piéton : 40 m, comme à pied | `voiture_vue_*` |
| Perdu de vue : il va où la voiture allait, puis fouille la zone à 45 km/h, sirène éteinte | 6 s | `voiture_*` |
| Le voleur à pied : il s'arrête, descend et le poursuit à pied ; il reprend sa voiture si le voleur repart | 20 m ; 40 m | `voiture_descente_m`, `voiture_remonter_m` |
| Coincée 8 s | hors de vue : retirée ; en vue : l'agent continue à pied | `voiture_bloquee_retrait_s` |
| **Saisie** : recherché au volant sous 5 km/h, voiture de police conduite (joueur ou IA) à moins de 6 m | 5 s ; repartir remet à zéro ; occupants sortis du côté libre ; la voiture reste fermée 60 s puis disparaît | `DegatsVoitures.csv` `saisie_*` |

## (c) Trois questions

- **Abus** : une ruelle de moins de 5 m sème la voiture (voulu : elle n'y entre pas). Tourner autour d'un pâté : l'IA coupe par le plus court chemin. Se laisser saisir pour descendre sans dégâts : on perd la voiture. Voler la voiture de l'agent descendu : permis, c'est un acte grave déjà prévu.
- **Vécu du perdant** : il entend la sirène avant de voir la voiture, il voit la barre « On te coince » monter pendant 5 s, et il peut repartir.
- **Identité** : une police qui conduit comme un humain. Elle freine avant les virages, se trompe, perd la piste.

## (d) Méthode

1. **Chemin** : plus court chemin en temps sur les voies de la circulation, conduite à droite. Les voitures garées mordent sur la voie de droite des rues et avenues : on roule sur la voie de gauche du même sens.
2. **Conduite** : le pilote existant (point visé devant la voiture, vitesse d'après la courbure). Les sources confirment la méthode ; il reçoit un fournisseur de chemin au lieu de l'ancienne grille.
3. **Obstacles** : 10 fois par seconde, sept décalages de trajectoire sont essayés avec une sphère balayée devant la voiture ; on garde le moins gêné, avec un avantage pour celui en cours ; si tout est bouché, on freine à temps.
4. **Conducteur** : un vrai policier IA, assis (`MonterDans`) : dégâts, vol, places et sirène suivent alors les règles déjà écrites pour les joueurs.
5. **Saisie** : un système à part, valable aussi pour un policier joueur.

Sources lues :
- Couches stratégie, tactique, commandes ; mêmes commandes que l'humain ; avantage au choix en cours ; niveau du conducteur donné par la part d'adhérence utilisée : *Game AI Pro*, ch. 38, https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter38_An_Architecture_Overview_for_AI_in_Racing_Games.pdf
- Suivi de chemin (point visé, vitesse d'après la courbure, sortie de blocage), essayé sur *Battlefield 2042* : https://arxiv.org/pdf/2307.03379
- Point visé : Coulter 1992, https://www.ri.cmu.edu/publications/implementation-of-the-pure-pursuit-path-tracking-algorithm/

## (e) Preuves attendues

`HotPoint.T0815.Routes` (chemins, sans monde), `.Poursuite`, `.Obstacles`, `.Descente`, `.Saisie`, `.ServeurDedie` (100 ms, 1 %), `.Ville` (vraie carte) ; voisins T02p, T02h, T07, T31, T37, T60, TM4 verts ; coût serveur mesuré ; captures du vrai lanceur regardées ; puis la note du créateur (moins de 14/20 : la police IA reste à pied, `HotPoint.Police.Voitures 0`).

## (f) REPRENDRE ICI (25/12)

**Écrit** (compilé sans erreur le 25/12 ; aucun essai fait) :
- `Source/HotPoint/Police/Voiture/HotPointRoutesPolice.*` : plus court chemin sur les voies de la ville, point au hasard.
- `HotPointPiloteIA`, `HotPointSuiviChemin` : plan des rues donné par l'appelant (`DefinirPlan`), aller à un point et s'y arrêter (`bAller`), vitesse plafonnée, trajectoire décalée, percuter avec mesure, volant juste à haute vitesse (`PrecisionVolant`, même loi que la conduite, qui ne change pas).
- `Data/PiloteIA.csv` : `POLICE_PALIER_2` à `4`, colonne `percuter_ecart_kmh`. `Data/Police.csv` et `FHotPointLignePolice` : colonnes `voitures_*` et `voiture_*`.

**Pas écrit, dans cet ordre** :
1. `Police/HotPointPolicierIAVoiture.cpp` : l'agent au volant (`AuVolant`, voir, choisir entre poursuivre, suivre la piste, aller à la zone, patrouiller, descendre, remonter), et l'évitement d'obstacles (sphère balayée, canal `ECC_Vehicle`).
2. `Police/Voiture/HotPointPoliceVoitures.*` : sous-système du serveur (apparition par la route hors de vue, relève d'un agent à pied trop loin, voitures abandonnées) ; variable `HotPoint.Police.Voitures` (0 jamais, 1 sauf pendant les essais des autres, 2 toujours) ; branchement dans `UHotPointPolice::Avancer`.
3. `Vehicles/Saisie/HotPointSaisie.*` : la saisie ; `saisie_*` dans `DegatsVoitures.csv` ; état répliqué sur la voiture ; barre à l'écran.
4. Essais du (e), puis relecture du code, captures, réunion à `agent/claude/TM3-ville-neuve`.

**Corrections décidées après la critique** (trois relecteurs ; rapports entiers dans `Saved/Claude/T0815/critique_1.md` à `critique_3.md`, cartes du code dans `rapport_*.md`, hors Git) :
- `MonterDans` peut éjecter un joueur du volant : refuser si `GetController()`, `HotPointActeur::Conducteur`, moteur cassé ou voiture saisie.
- `Retirer()` détruirait la voiture et laisserait un corps fantôme : faire descendre d'abord. Agent sans pion : à retirer dans `Nettoyer`.
- Au volant, `Avancer` ne fait que voir et conduire (sinon : la voiture plaque, se tourne sur place, secourt). `ArrEstAPied` doit exiger un `ACharacter`.
- « Vu » rangé par état de joueur, pas par pion. C'est le défaut de la barre d'oubli figée.
- `UnPossessed` doit remettre `bPiloteAuto` à faux, sinon la sirène reste allumée voiture vide. Refaire `SetFocus` à la fin d'`OnPossess`.
- Les civils ne s'écartent que devant les joueurs : leur donner aussi les voitures de police IA (`HotPointFoule.cpp:387` et `1345`).
- `AllerVoir` au volant : donner le lieu au pilote. Moteur cassé : freiner puis descendre sous 20 km/h.
- Chez les clients : phares d'après `Tableau.bMoteur` ; invite « Voler » refusée si `V->GetPlayerState()`.
- Sommation d'un conducteur : passer par `HotPointActeur::Conducteur`.
- **Saisie** : au-dessus de 5 km/h la barre redescend, zéro seulement à plus de 4 m ou sans police à 6 m (un coup de gaz suffisait à l'annuler). Le compte appartient à la voiture et survit 10 s sans conducteur. Conducteur du camp Police exigé. Ligne de vue et 3 m de hauteur au plus. Un policier debout à 2 m de la portière compte aussi. Une voiture de police volée est rendue, pas détruite.
- **Barre** : `Etat.Invite` et `InviteAvancee`, écrits après `HotPointInterfaceJeu.cpp:1517` ; « ON TE COINCE : REPARS ! », « TU LE COINCES », puis message `VOITURE_SAISIE` priorité 4.
- **Descente** : voleur à pied depuis 1,5 s et à plus de 5 m de sa voiture. **Débutant** (niveau 4 ou moins) : conducteur un palier plus doux, une voiture de moins, une au minimum.
- `GAME_DESIGN.md` §3 (« menotté sur place ») se corrige d'après §10 (« pas arrêté, il sort »).

**Géométrie des rues, calculée dans les deux villes** (`Saved/Claude/T0815/critique_3.md`, scripts à côté ; physique simplifiée, à confirmer dans Unreal). **À corriger d'abord dans `HotPointRoutesPolice`** :
- Le (d) 1 est faux tel quel : les virages à droite ne partent que de la voie de droite. Garder la voie de droite permise, seulement pénalisée, et rouler 1,60 m à gauche de son milieu en RUE et AVENUE (0,75 m en QUAI_HAUT) ; les voies 1 et 2 sont toutes libres.
- Pas de changement de voie sur une voie de moins de 30 m.
- Virages à droite : rayon médian 3,4 m pour 3,7 m possibles. `anticipation_s` 0,5 et `anticipation_min_m` 5 (déjà mis dans `PiloteIA.csv`) évitent le trottoir des petites rues de la nouvelle ville.
- Demi-tour en route, pas seulement au départ : sans lui, un voleur qui se retourne gagne 500 m. À moins de 35 km/h ; en trois temps dans les PETITE_RUE ; en BOULEVARD, aux ouvertures seulement.
- Écarter les raccords qui sortent de la chaussée (42 ; 4 passent dans un immeuble). La ville reste reliée si l'on peut changer de voie.
- Descendre aussi quand la voiture est au point du réseau le plus proche d'un voleur hors des rues (ruelles : 55 % sont à plus de 20 m d'une voie).
- Défaut ancien, à part : les voitures civiles de la voie de droite traversent les voitures garées (`HotPointCirculationSousSysteme.cpp:598`).

**La copie de travail** `D:\Hot Point\HorsProjet\AtelierPolice` : vrai `git worktree` ; ses packs sont des **liens** vers le vrai projet. Ne jamais l'effacer d'un bloc (`rmdir` de chaque lien d'abord), ne jamais y enregistrer un asset de pack. Compiler : `Saved/Claude/T0815/compiler.ps1 -Actions 4` (rangé hors Git). Enregistrer : `git add` et `git commit` dans la copie (`Tools/enregistrer.py` refuse cette branche).
