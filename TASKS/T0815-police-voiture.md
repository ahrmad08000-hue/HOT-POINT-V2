# 08.15 : la police IA en voiture

| Champ | Valeur |
| --- | --- |
| Statut | **construite et essayée par la machine le 25/12 ; attend la note du créateur** (sous 14/20 : `HotPoint.Police.Voitures 0`, la police reste à pied) |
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
| **Saisie** : recherché au volant sous 5 km/h, voiture de police conduite (joueur ou IA) à moins de 6 m, ou policier debout à 2 m | 5 s ; au-dessus de 5 km/h la barre redescend, zéro après 4 m à cette allure ; il sort du côté libre, 2 s sans être plaqué ; la voiture reste fermée 60 s puis disparaît | `DegatsVoitures.csv` `saisie_*` |

## (c) Trois questions

- **Abus** : une ruelle de moins de 5 m sème la voiture (voulu : elle n'y entre pas). Tourner autour d'un pâté : l'IA coupe par le plus court chemin. Se laisser saisir pour descendre sans dégâts : on perd la voiture. Voler la voiture de l'agent descendu : permis, c'est un acte grave déjà prévu.
- **Vécu du perdant** : il entend la sirène avant de voir la voiture, il voit la barre « On te coince » monter pendant 5 s, et il peut repartir.
- **Identité** : une police qui conduit comme un humain. Elle freine avant les virages, se trompe, perd la piste.

## (d) Méthode

1. **Chemin** : plus court chemin en temps sur les voies de la circulation, conduite à droite. Les voitures garées mordent sur la voie de droite des rues et avenues : elle est prise seulement pour tourner à droite, et on y roule 1,60 m à gauche de son milieu. Demi-tour au départ d'un chemin (refait chaque seconde), au pas, en trois temps s'il manque de la place, jamais par-dessus un terre-plein.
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

## (f) État (25/12, matin)

**Fichiers** :
- `Police/Voiture/HotPointRoutesPolice.*` : chemins par les voies. `Circulation/HotPointCirculationReseau.*` : `HorsChaussee`, l'écart d'un raccord au bord de la route.
- `Police/HotPointPolicierIAVoiture.cpp`, `Police/Voiture/HotPointVolantPolice.h` : l'agent au volant, l'évitement, la descente, la reprise de sa voiture.
- `Police/Voiture/HotPointPoliceVoitures.*` : départ par la route hors de vue, voitures laissées. Appelé par `UHotPointPolice::AvancerVoitures`. Variable `HotPoint.Police.Voitures` (0 jamais, 1 sauf pendant les essais des autres, 2 toujours).
- `Vehicles/Saisie/HotPointSaisie.*` : la saisie (serveur) ; `AHotPointVoiture::Saisie` (un octet répliqué) ; `saisie_*` dans `DegatsVoitures.csv` ; écran : `UHotPointInterfaceJeu::LireSaisie`, astuce `AST_31`.
- `Police/Tests/HotPointT0815Test.cpp` ; essai dans la vraie ville : `HotPoint.Police.EssaiVoiture`, `Tools/joueur/controle_police_voiture.py`.

**Défauts anciens réparés en passant** :
- la barre « se faire oublier » restait figée quand un voleur vu en voiture en descendait (« vu » est rangé par joueur) ;
- un policier IA pouvait prendre le volant à un joueur ; un agent retiré au volant laissait un corps ;
- une voiture de police volée percutait avec le bonus de la police ; une voiture louée et volée par un rival se payait quand même à la saisie ;
- la sommation d'un conducteur ne lui était pas dite.

**Pas fait, à part** :
- passagers (places non codées) : seul le conducteur recherché compte ;
- `VOL_VOITURE_POLICE` et `PERCUTER_POLICIER` (chaleur) n'ont toujours pas de déclencheur ;
- les voitures civiles de la voie de droite traversent les voitures garées (`HotPointCirculationSousSysteme.cpp:598`), défaut ancien ;
- `DT_Police` (jeu livré) à refaire depuis `Police.csv` au prochain passage dans l'éditeur.

**Preuves** :

| Essai | Résultat |
|---|---|
| `T0815.Routes` | 400 chemins sur 400, sans saut ni retour en arrière, 0,06 à 0,13 ms chacun |
| `T0815.Regle` | coup de gaz, poussée à 3 km/h, vue coupée, descente à moitié : comme écrit |
| `T0815.Poursuite` (10 tirages) | voleur à 80 km/h rattrapé en 14 à 69 s, saisi 6 à 8 s après l'arrêt ; l'agent descend, puis reprend sa voiture. Un tirage manqué avant correction (demi-tour lancé à 100 km/h) |
| `T0815.Obstacles` | 3 voitures, 75 s, 240 garées, 31 barrages, 26 agents dans la rue : personne de renversé, 0 à 2 petits chocs (26 km/h au plus) |
| `T0815.ServeurDedie` (100 ms, 1 %) | barre chez le voleur jusqu'à 99 %, éjection, voiture fermée au tricheur, sirène éteinte à la descente |
| Vraie ville, sans fenêtre | 13 poursuites (paliers 3 et 4, 70 à 95 km/h) : arrivée à 117-269 m hors de vue, saisie dans 12 sur 13 (la 13e : zone jamais remise à jour par l'essai) |
| Images du vrai lanceur | regardées : gyrophares, « ON TE COINCE : REPARS ! », « VOITURE SAISIE : COURS ! » |
| Coût du serveur | 0,02 ms par voiture en ville d'essai, 0,09 ms dans la vraie ville |
| Voisins | T02h, T02p, T04, T07a, T07b, T07s, T08a, T08c, T14, T31, T36, T37, T60, T86, T91, TM2, TM4, L02, L03, TR1, Revue verts |

- `T08a.SoinsReseau` compte des à-coups réseau en temps réel : rouge deux fois avec trois Unreal ensemble, vert trois fois sur trois lancé seul.
- Future ville (plan D, `-T0815Data=`) : 399 chemins sur 400. Un raccord fait demi-tour sur place vers (39 ; 196) : défaut du plan, signalé à la session de la ville.

**Pas vérifié** : la sensation (note du créateur), 14 joueurs réels, le son de la sirène à l'oreille.

**La copie de travail** (retirée le 27/12 ; captures et journaux dans `HorsProjet\quarantaine_2712`) `D:\Hot Point\HorsProjet\AtelierPolice` : vrai `git worktree` ; ses packs sont des **liens** vers le vrai projet. Ne jamais l'effacer d'un bloc (`rmdir` de chaque lien d'abord), ne jamais y enregistrer un asset de pack. Compiler : `Saved/Claude/T0815/compiler.ps1 -Actions 4` ; essais : `essai.ps1` à côté (hors Git). Enregistrer : `git add` et `git commit` dans la copie (`Tools/enregistrer.py` refuse cette branche).
