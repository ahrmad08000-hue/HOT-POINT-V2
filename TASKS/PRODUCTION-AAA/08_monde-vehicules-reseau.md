# 08 — Monde, véhicules et réseau

> Session Production, agent du lot 08, 15/11/2026 vers 18 h 30 ; **corrigée le 15/11 au soir** d'après la relecture adverse et alignée sur `_SOCLE-COMMUN.md` section L (L7, L8, L9, L10, L12, L17, L23, L24, L25, L28, L32, L35, L36, L37), qui prime sur tout ; **puis sur la section M** (règle du créateur du 15/11, 19 h 49 : ce qu'on perd et comment on se rééquipe), qui prime sur L ; ici elle ne touche que l'explosion (B8), le plantage (B10), la réserve (B12) et la reconnexion (B13) ; **puis sur la section N** (règle du créateur du 15/11, 21 h 30 : la police fait la loi, mais ne vole pas), qui **prime sur tout** ; ici N4 et N5 (voiture garée refusée au policier, voiture saisie jamais conduite : B6, B8) ; **puis, après 23 h 20, sur la section P** (aucune voix enregistrée, annonces en flash info) : ici les annonces des événements (B4) et les sons de (h) ; le chat vocal entre joueurs (B16) n'est pas concerné. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md` et `_SOCLE-COMMUN.md` en entier, `00_VISION.md`, `GAME_DESIGN.md` (GD) §1-3, §6, §10-12, §16-18, `ARCHITECTURE.md` en entier, `STYLE.md` §1 et §10, `BILAN-1411` §2, `_INDEX`, `CONSIGNE`, `PROCEDURE` §3 et §6, fiches T02, T02h, T02p, TC1, TM2, TM3, TM3e, TM3i, TM4, TP2, TSA, T07s, JEU-serveurs ; CSV et code cités en (d). Tout ici est une **proposition** au QG.
>
> **Alignée le 16/11 sur la section Q** du socle (réponses du créateur) : serveurs payés par le créateur, coût montré avant toute location (Q5) ; lien Epic-GitHub, Docker et voix d'équipe **après le 21/11** (Q6) ; Steamworks **avant le premier essai public** (Q7) ; jeu payant à prix modéré, rien contre de l'argent réel qui donne un avantage (Q4). Le créateur ouvre lui-même les comptes et paie (garde-fous, `AGENTS.md` §7).

Mots techniques utilisés (expliqués une fois) : **serveur dédié** = un ordinateur qui fait tourner la partie sans joueur dessus et qui décide de tout ; **réplication** = le serveur envoie l'état du jeu à chaque joueur ; **mise en relation** (« matchmaking ») = le service qui range les joueurs dans des parties ; **Nakama** = notre serveur de comptes et de profils (gratuit, hébergé par nous) ; **mises à jour/s** = combien de fois par seconde le serveur calcule la partie ; **ko/s** = quantité de données envoyées par seconde à un joueur ; **pire 1 %** = la vitesse d'image dans le 1 % des moments les plus lents (c'est ce qu'on ressent comme saccade) ; **coque** = le bâtiment vide (murs, portes, vitres) dans lequel on pose les pièges et le butin d'un lieu.

## (a) Ce que le créateur a demandé

| Date, source | Ses mots |
| --- | --- |
| 15/11, 16 h 41 (`IDEES-CREATEUR-1511` §6) | « Si notre serveur 1 est full, d'autres joueurs pourront lancer une partie sur le serveur 2. Ce sera un jeu grand public, il y aura probablement des milliers de parties simultanément. » |
| idem | « dans une partie les joueurs et les policiers doivent connaître leur nombre de joueurs » |
| 15/11, 16 h 46 (idem §7) | policiers éliminés « remplacés par des IA (mais un message doit être diffusé […]) pour avoir toujours cette tension de point chaud » |
| 15/11 (idem §5, point 10) | bâtiments « au style de ROB RUN, mais chaque bâtiment exploitable » ; « le jeu doit ressembler à ses images » |
| 13/11 (GD §2) | « la map est beaucoup trop grande, il faudrait enlever 0,5 km² » ; « on cherche à reproduire les photos » |
| 13/11 (mémoire du chef, `_INDEX`) | conduite **20/20**, réglages gelés ; civils en pause : « pas assez de civils » |
| 19/10 (GD §6, `CLAUDE.md`) | règle primordiale : une voiture trop abîmée devient **inutilisable** (« moteur cassé »), le serveur décide |
| 03/11 (GD §6, TM3e) | « comme Forza Horizon cinq lorsqu'on fonce sur les arbres […] cela nous ralentit, mais on n'est pas stoppé » |
| 05/11 (GD §6) | « mettre l'heur un temps au maps et le faire changé via la météo » |
| 07/11 (GD §12, `AGENTS.md` §7) | aucun anti-triche au niveau noyau (pilote installé dans Windows) |
| 15/11, 21 h 30 (transmis par le chef, socle N) | « un policier fait la loi, donc pour lui aucune infraction n'est comme un délit. Par contre, lui, il n'a pas le droit de voler, il faut être logique. » |

## (b) Les règles proposées

### B1. La carte
| Règle | Chiffre | Raison, jeu de référence |
| --- | --- | --- |
| Taille | 1,5 km² (1,35 à 1,65), mesurée 1,61 km² (BILAN 14/11) | décision du créateur 13/11 ; une partie à 14 se croise souvent (*Hunt: Showdown* : carte serrée, rencontres) |
| Ressemblance | les 8 images `cible_1` à `cible_8` tranchent tout doute ; 10 repères visibles (basilique, arc, ponts, halle, gare, grues…) | décision du créateur 13/11 |
| Bords | mur invisible au bord du sol nu ; aucun lieu, aucun point d'apparition à moins de 60 m du bord | GD §2 ; *Warzone* (zone hors carte nette) |
| Ruelles et rampes | ruelles de 4 à 6 m où une voiture de police large passe mal ; 4 rampes (`Rampes.csv`) ; aucune impasse | GD §2, §17 ; *ROB RUN* (ruelles de fuite) |
| Bâtiments | chaque bâtiment s'ouvre au moins au rez-de-chaussée ; intérieur réel dessiné à moins de 40 m du joueur, faux intérieur derrière les vitres plus loin | créateur 11/11 et 15/11 ; *GTA V* (intérieurs dessinés seulement près de l'entrée) ; lieux à braquer : lot 04 |
| Commissariat | **3 sorties** sur 3 rues différentes ; salle de réapparition **à l'intérieur**, hors de vue de la rue (règle de réapparition : lot 01, L32) | contre le commissariat campé |
| Coques des lieux | la supérette et la bijouterie reçoivent leur coque (packs du créateur, 3 choix d'assets demandés avant, règle du 12/11) ; pièges et butin : lot 04 (L37) | sans coque, le lot 04 ne peut rien essayer |
| Style | dessin animé stylisé de *Fortnite* et *ROB RUN* ; un seul matériau maître ; budgets de `STYLE.md` §10 | STYLE §1 |

### B2. L'heure et la météo
| Règle | Chiffre | Raison, jeu de référence |
| --- | --- | --- |
| Vitesse | 1 h de jeu = 5 min réelles (GD) ; une partie de 45 min couvre 9 h de jeu | décision du créateur 06/11 |
| Heure de départ | tirée par le serveur entre **14 h 00 et 16 h 00** | la lumière dorée (18 h 30) tombe entre **12:30 et 22:30** de partie, et **la nuit arrive avec l'armée** (30:00 = **20 h 00 à 22 h 00**) : la tension monte avec le noir ; *Hunt: Showdown* (heures variées), images du créateur (jour doré, nuit à néons) |
| Météo | tirage de `Meteo.csv` ; **pas d'orage ni de brouillard avant 10:00** ; brouillard 1 fois au plus, 8 min au plus | le premier contact doit être lisible ; *GTA Online* |
| Effet sur le jeu | **aucun** sur la conduite (gelée à 20/20) ; la vue des IA la nuit : lot 03 | ne pas toucher une sensation notée 20/20 |

### B3. Les objets qui cassent (gardé tel quel)
Petits objets de rue cassent sous une voiture, la voiture ralentit sans s'arrêter, l'objet revient après 180 s si personne n'est à moins de 100 m ; vitres cassables par balles, coups et chocs ; à pied tout est solide (GD §6, `Cassables.csv`). Ajout : une voiture qui casse un objet ne perd **aucun** point de vie (GD : « presque aucun »).

### B4. Événements du monde (calendrier du serveur, sans gêner l'horloge du socle)
| Minute | Événement | Annonce (clé de `Annonces.csv`, lot 07) | Règle chez son propriétaire |
| --- | --- | --- | --- |
| 06:00 | Fourgon blindé, 1er passage, trajet fixe | `FOURGON` : « Un fourgon blindé traverse la ville » | le coup : lot 04 ; **deux passages, chacun braquable une fois** (L28) |
| 14:00 | Largage d'une caisse (fumée visible de loin, objet rare) | `LARGAGE` : « Une caisse est tombée près de [quartier] » | contenu : lot 05 B7 (1 radar ou 1 brouilleur, au hasard) |
| ~18:00 | Yacht amarré 12 min (GD §6) | corne de brume | lot 04 |
| 24:00 | Coupure de courant 2 min dans un quartier tiré au hasard : lampadaires, caméras et détecteurs éteints ; alarme silencieuse et coffres minutés restent (sur batterie) | `COUPURE` : « Panne de courant à [quartier] » | effet sur les pièges : lot 04 (b) (2 min, sans « Panne suspecte », alarme silencieuse active) |
| 34:00 | Fourgon blindé, 2e passage | `FOURGON` | lot 04 (L28) |

Aucun événement ne tombe sur 10:00, 20:00, 30:00 (départs d'extraction et phases). Les textes d'annonce vivent dans la seule table `Data/Interface/Annonces.csv` (lot 07, L23) ; chacun s'affiche en **flash info** à l'écran avec un court signal musical, sans voix (socle P1, P2) ; ce lot ne donne que la clé et la minute. Raison : un événement toutes les 6 à 10 min relance la partie sans la noyer (*Warzone* : caisses, *GTA Online* : fourgons, *Payday 2* : coupure).

### B5. Civils et circulation
| Règle | Chiffre | Raison |
| --- | --- | --- |
| Civils | **en pause** (créateur 13/11) ; à la reprise : règles de GD §6 inchangées, 6 par joueur, 60 au plus | décision du créateur ; plafond mesuré par TM2/ARCHITECTURE §8 |
| Circulation | voitures légères IA, non volables, sans points de vie ; 12 par joueur, 96 au plus (`CirculationReglages.csv`, mesuré : 296 o/s par joueur) ; à refaire sur le tracé neuf | GD §6 ; *GTA Online* (circulation plus légère qu'en solo) |
| Pendant une poursuite | une voiture de circulation se range devant une sirène à moins de 70 m et ne reste jamais arrêtée plus de 2 s devant une voiture de joueur | GD : « ne jamais bloquer durablement une poursuite » |
| Choc contre une voiture de circulation | la voiture du joueur prend **la moitié** des dégâts d'un mur à la même vitesse | elles sont légères et poussées ; T02h |

### B6. Les véhicules : catalogue et accès
| Famille | Nombre (CSV) | Qui la conduit | Comment on y monte |
| --- | --- | --- | --- |
| Jouables des voleurs | 10 (`VoituresJouables.csv`) | voleur qui l'a choisie au salon | posée garée à côté de lui au départ ; **son équipe** y monte sans forcer (E 0,5 s) ; tout autre voleur la **force** (E 2 s, alarme) ; un policier ne la prend jamais (N4) |
| Jouables de la police | 10 (idem) | policiers | au commissariat, une voiture neuve par policier toutes les 30 s ; un policier monte sans forcer dans **toute voiture de police libre**, y compris une voiture de police volée puis laissée par un voleur |
| Rares | 10 tirées parmi 30 carrosseries (`CarrosseriesRares.csv`) | objectif de vol des **voleurs** | forcée (E 2 s, alarme) ; traceur (lot 04) ; refusée au policier (N4) |
| Garées ordinaires | 676 emplacements (`VoituresGarees_VilleNeuve.csv`) | le **voleur** qui la vole ; jamais un policier (N4) | forcée (E 2 s) : alarme 20 s audible à 60 m, la police reçoit **modèle et couleur** (piste, lot 03) |
| Circulation | 13 modèles (`CirculationVoitures.csv`) | IA seulement | jamais |

- **Policier (socle N4, créateur 15/11, 21 h 30 : « il n'a pas le droit de voler »)** : il conduit **seulement les voitures de police** (sa voiture de service au commissariat, toute voiture de police libre, et une voiture de police volée par un voleur qu'il reprend) ; **il ne prend jamais une voiture garée, rare, de départ d'un voleur ni une voiture libre qui n'est pas de la police** : la touche E ne lui propose rien et le serveur refuse la demande. La « réquisition » (E 2 s sans alarme, comme *GTA V*) est **retirée**. Raison : sans cette règle, un policier « emprunte » une sportive garée pour rattraper n'importe qui et la ville se vide de voitures pour les voleurs ; repère : *GTA Online* (le policier ne commet aucun vol). Sirène seulement en voiture de police (GD).
- **Voiture de police volée par un voleur** : acte de violence (GD §5) ; elle envoie sa position aux policiers **toutes les 10 s pendant 60 s** (traceur réel), puis plus rien ; la sirène reste refusée au voleur.
- **Passagers** (nouveau) : 3 places passager, réservées aux **coéquipiers** du conducteur (E sur la portière) ; un groupe formé en jeu ne compte qu'après 30 s (L37) ; un passager ne tire pas (GD : pas de tir en voiture) ; descendre comme le conducteur (saut au-dessus de 20 km/h, −10 santé). Raison : les équipes de 4 apparaissent ensemble ; la fuite à quatre est la scène de *GTA Online* et *Payday 2*.
- **Personne ne sort de force un autre joueur** d'une voiture, sauf la saisie par la police (B8) : sinon des joueurs se volent leurs voitures sans fin (GD §16).

### B7. Moteur cassé (règle primordiale, fiche T02h)
| Règle | Chiffre |
| --- | --- |
| Points de vie | **1 000 pour les 20 voitures jouables, les rares et les garées** (GD : « mêmes points de vie ») |
| Résistance | voiture de police : **×0,6** des dégâts de choc (elle « s'abîme moins », GD) ; voleur : ×1,0 |
| Dégâts d'un choc (vitesse de rapprochement, en % de 1 000) | sous 15 km/h : 0 ; 40 km/h : 3 % ; 70 km/h : 12 % ; 110 km/h : 45 % ; 150 km/h : 170 % (panne pour toutes, police comprise : 102 %) ; un seul compte par paire de voitures toutes les 0,25 s |
| Percuter (outil de police) | voiture de police contre un **recherché** : dégâts du recherché ×1,5 → **2 à 6 chocs** (6 à 70 km/h : 18 % par choc ; 2 à 110 km/h : 67,5 %) ; contre un **non-recherché** : 0 pour lui (GD §8) |
| Balles | `degats_vehicule_pct` d'`Armes.csv` par balle (chiffres : lot 02) ; jamais sur la voiture d'un non-recherché par un policier |
| États visibles et audibles | 100-61 % intacte ; 60-31 % fumée blanche, vitre fêlée ; 30-11 % fumée noire, moteur qui tousse, phare cassé ; 10-1 % turbo coupé, voyant rouge au compteur ; 0 % **moteur cassé** |
| À 0 | la voiture roule sur sa lancée, plus de gaz ni de turbo, personne ne la relance ni n'y monte ; on en descend avec E |
| Conduite avant la panne | **inchangée** (puissance, tenue, direction) : la conduite est gelée à 20/20 ; seul le turbo se coupe sous 10 % |
| Épave | reste 3 min (obstacle), puis disparaît ; une voiture garée revient à sa place si personne n'est à moins de 100 m ; une voiture du salon détruite : lot 05 (garage) |
| Réparer | police : au commissariat, 30 s, à neuf ; voleur : objet « trousse de mécanicien » (+30 %, E 8 s, hors poursuite, jamais à 0 %) : objet et prix au lot 05 |

Raisons : *GTA V* (fumée blanche puis noire puis feu), *Need for Speed Most Wanted* (percuter pour arrêter), *Burnout* (choc lisible). T02h disait « 3 à 6 chocs » ; avec ces chiffres c'est 2 à 6 : un choc frontal à 110 km/h doit coûter cher, on garde 45 %.

**Contrat des dégâts visibles (chef, 30/11, avec TC1)** : sur `AHotPointVoiture`, `UPROPERTY(ReplicatedUsing=OnRep_DegatsVisibles) FHotPointDegatsVisibles DegatsVisibles`, 6 octets : `uint8 Avant, Arriere, Gauche, Droite` (0 intact … 255 détruit, pour les pièces et la carrosserie), `uint8 Vie` (vie / 1 000 × 255, pour les paliers de B7 : fumée blanche, noire, vitre, phare, voyant), `uint8 Etat` (0 roule, 1 moteur cassé, 2 en feu, 3 épave brûlée). Écrite par le serveur seul (lot 08, Développement) ; l'image, la fumée et le feu sont à TC1 (`TASKS/TC1-voitures.md`), qui la lit sans rien décider. Raison : un seul petit état répliqué, que le son des voitures lira aussi.

### 08.5 à 08.8 — points de vie, états, moteur cassé, balles : méthode (03/12, session Développement), écrite avant le code

**Sources** : B7 ci-dessus (chiffres du QG) ; *GTA V* (paliers visibles : fumée blanche, noire, puis panne ; la voiture roule sur sa lancée), *Need for Speed Most Wanted* (percuter pour arrêter, la police s'abîme moins), *Burnout* (choc frontal cher), *The Crew* et *Forza Horizon* (la conduite ne change pas avec les dégâts : on la garde gelée). **Ce qui existe** (lu) : `AHotPointVoiture::OnChoc` (serveur : vitesse de rapprochement au point, une fois par paire toutes les 0,25 s ; personne ne l'écoute), `DefinirMoteurCasse` (répliqué : plus de gaz ni de turbo, volant et freins gardés), `IHotPointCibleBalle` (le tir du serveur envoie déjà `degats_vehicule_pct` d'`Armes.csv` à tout acteur qui l'implémente ; la voiture ne l'implémente pas).

**Une mise en œuvre** : un composant serveur `Vehicles/Degats/HotPointDegatsVoiture` (dossier prévu par `ARCHITECTURE.md` §3), posé par le serveur sur chaque `AHotPointVoiture`, et la structure répliquée du contrat sur la voiture.
1. **08.5 vie et chocs** : vie 1 000 pour toutes (B7 ; `Vehicules.csv` garde son `vie_max` pour l'ancien code, il n'est pas lu ici : GD dit « mêmes points de vie »). Le composant écoute `OnChoc` : dégâts = courbe de B7 par morceaux droits entre (15 ; 0 %), (40 ; 3 %), (70 ; 12 %), (110 ; 45 %), (150 ; 170 %) ; × 0,6 pour une voiture de police ; × 0,5 contre une voiture de circulation ; **percuter** : l'autre est une voiture de police conduite et mon conducteur est recherché → × 1,5 ; mon conducteur n'est pas recherché → 0. Règle pure `FHotPointRegleDegatsVoiture` (essayée seule). Chiffres : `Data/DegatsVoitures.csv` (nouvelle table, lue à part : la table livrée `DT_Vehicules` est bloquée par le budget LFS).
2. **08.6 états** : `FHotPointDegatsVisibles DegatsVisibles` (6 octets, contrat du chef avec TC1) écrite par le serveur seul : la zone touchée (avant, arrière, gauche, droite, d'après la normale du choc dans le repère de la voiture) monte de dégâts × 255 / 400 (pleine à 40 % de la vie sur une même zone) ; `Vie` = vie / 1 000 × 255 ; `Etat` 0 roule, 1 moteur cassé (2 et 3 : feu, 08.9). L'image (fumée, vitre, phare, voyant) est à TC1. **Turbo coupé sous 10 %** : l'entrée du turbo est ignorée (chez le serveur et le conducteur), rien d'autre ne change dans la conduite.
3. **08.7 moteur cassé** : à 0, `DefinirMoteurCasse(true)` (roule sur sa lancée) ; personne n'y monte (E refusé, invite « Moteur cassé ») ; on en descend avec E. **Épave** 180 s : une voiture garée revient ensuite à sa place, réparée, quand personne n'est à moins de 100 m ; les autres disparaissent.
4. **08.8 balles** : la voiture implémente `IHotPointCibleBalle` : `degats_vehicule_pct` × 10 points ; **jamais** sur la voiture d'un non-recherché quand le tireur est policier (GD §8) ; pas de × 0,6 (il ne vaut que pour les chocs).
5. **La conduite avant la panne ne change pas** : aucun réglage de `ConduitePoursuite.csv` ni de la conduite n'est touché ; seuls le turbo sous 10 % et la panne à 0 (déjà dans le code) agissent.

**Essais** : `HotPoint.T02h.Degats` (règle pure : 40/70/110/150 km/h → 3/12/45/170 %, police × 0,6, percuter 6 chocs à 70 et 2 à 110, non-recherché 0, circulation × 0,5 ; monde : une voiture reçoit des chocs → vie, zones, paliers, turbo coupé à 10 %, moteur cassé à 0, montée refusée, balles, épave). **Réseau** (dédié + 2 clients, 100 ms, 1 %) : un client conduit, le serveur lance la voiture contre un obstacle à des vitesses connues (vrai choc physique), l'autre client tire dessus ; les deux clients lisent la même `DegatsVisibles` ; panne : le gaz ne fait plus avancer ; tricheur : il demande à monter dans une épave (refusé). Non-régression : essais réseau des voitures, `L02.*`, chargeur, rafales, dispersion.

**Trois questions** : *abus* — le voleur fonce dans la police pour la casser : police × 0,6, il casse avant elle ; le policier qui percute un innocent ne lui fait rien ; le client ne dit jamais ses dégâts. *Le perdant* — il voit venir la panne (4 paliers), sa voiture roule encore sur sa lancée, il descend et fuit à pied. *Identité* — la poursuite en voiture finit à pied, face à une arrestation.

**Résultat (03/12, 20 h 45) — 08.5, 08.6, 08.7 et 08.8 FAITES (J1).** Code : `Vehicles/Degats/HotPointDegatsVoiture.*` (vie, règles pures, chocs, balles, épave, sonde), `Vehicles/Degats/HotPointDegatsVisibles.h` (le contrat, 6 octets), `Vehicles/Voiture/HotPointVoiture.*` (`DegatsVisibles` répliquée, `IHotPointCibleBalle`, turbo coupé au pas, panne chez le joueur qui prédit, montée refusée, turbo vide au tableau), `Player/HotPointJoueurPack.*` (montée refusée dans une épave, déroulé 9, commande `HotPoint.Voiture.TricheMonter`), `Data/DegatsVoitures.csv`, essai `Tests/HotPointT02hDegatsTest.cpp`, déroulé `degats` (`Tools/joueur/controle_dedie_degats.py`, `bilan_degats.py`).
- **Écarts à la méthode, décidés à la mise en œuvre** : (1) une retombée sur le sol (normale presque verticale) n'est pas un choc (mesuré dans les essais : une voiture posée perdait 4 points en touchant le sol) ; (2) le tableau de bord montrait « TURBO 100 % » sur une épave (vu à l'image) : turbo vide quand il est coupé ; (3) l'invite « Moteur cassé » ne s'affiche que pour l'ancien personnage (le joueur du pack ne voit simplement pas d'invite).
- `HotPoint.T02h.Degats` vert (courbe 0/3/12/45/170 %, 55 km/h = 7,5 %, panne à 150 pour tous, police 72 à 70 km/h, circulation 60, percuter : 6 chocs à 70 et 2 à 110 pour un recherché, 0 pour un non-recherché ; balles 5, policier sur non-recherché 0 ; monde : 880, 430, côté avant à 255, turbo coupé à 9 %, panne à 0 avec état 1, montée refusée, épave garée revenue réparée à 181 s ; police 928). `T02p.Choc` vert.
- **Réseau** (dédié + 2 clients, **les deux** à 100 ms et 1 % ; `Saved/Claude/TJ1/dedie_degats`) : **VERT** — chocs 30/120/450 points, **7 balles** du policier à 5 points sur la voiture du recherché, panne à 0 ; avant la panne le gaz la fait avancer (16,8 km/h), en panne gaz tenu 3 s : jamais plus vite ; tricheur (montée dans l'épave) **refusé** par le serveur (« moteur casse ») ; les deux clients lisent la même vie et le même état que le serveur. Un vrai choc physique (31 km/h contre un mur, 19 points) a aussi été compté pendant un passage.
- Non-régression : `L02.*` (7), `T02p.Reseau`, `T02q.Reseau`, `T02t.Reseau` verts ; tricheur, chargeur (144/0, 20/20), rafales (0 refus sur 150), dispersion (0 hors du cône), voiture : verts. Conduite et réglages non touchés.
- **Rouges hors de ce changement** (aucune panne ni choc compté pendant ces essais ; leurs messages parlent d'autre chose) : `T02z.Reseau` **instable** (écart à l'arrêt 22, 30, 33, 48 cm selon le passage, limite 30 ; vert dans la grande série) ; `T02z.Plat.*` (0-100 en 3,2 s, l'essai attend encore 4,35 s d'avant le réglage du 29/11) ; `T02s.Noms` (noms des fichiers de carrosseries de TC1) ; `T02s.Presentation.*` (voitures 3D présentes depuis l'import de TC1) ; `T02c.MonterDescendre` et `PanneauAPied`.
- **Non fait / non vérifié** : l'image des dégâts (fumée, vitre, phare, voyant : TC1 lit `DegatsVisibles`) ; **chez le conducteur, la voiture prédite peut diverger** après un petit choc contre un mur (vue couchée contre le mur chez lui, sur ses roues chez le serveur et l'autre joueur ; vue aussi une fois avant tout dégât) : à confier à qui tient la conduite ; réparation (commissariat, trousse : lot 05) ; feu et explosion (08.9) ; voiture garée réparée seulement si personne à 100 m (réglé, pas vu en réseau).

### B8. Feu, explosion et saisie
- **Feu** : une voiture déjà à 0 % qui reçoit encore 25 % de dégâts prend feu ; flammes et son 10 s, puis **explosion**. Personne ne peut monter dans une voiture en feu. Mort directe dans la voiture ou à moins de 3 m, 50 dégâts de 3 à 8 m. Une mort par explosion est une **mort du décor : ni prime ni malus** (socle B et C, L8). Exception de L8 (règle du lot 02) : un voleur **recherché** qui meurt ainsi alors qu'une force capable de menotter est à moins de 15 m ou l'a vu dans les 20 dernières secondes est **compté comme arrêté** (vie, **tout ce qu'il porte saisi** par la police, 100 % au compteur, M1-M3, prime, +500 $). Référence *GTA V* (la voiture brûle avant d'exploser).
- **Voiture saisie** (GD §10 précisée, L7, ce lot en est propriétaire) : conducteur **recherché**, voiture à moins de 5 km/h, au moins une voiture de police conduite (joueur ou IA) à moins de 6 m pendant **5 s** (barre visible chez les deux) ; repartir au-dessus de 5 km/h remet le compte à zéro. Saisie : moteur coupé par la police, occupants **sortis du côté libre** ; la voiture **reste sur place, fermée** : personne ne la conduit, **police comprise** (N5 : une saisie n'est pas un emprunt), puis elle disparaît comme une épave (fourrière après 60 s). Les occupants sont à pied, plaquables 2 s après (le temps de toucher le sol) : **on ne menotte jamais dans une voiture**, les menottes restent réservées au joueur à terre ou plaqué (socle B). Référence *NFS Most Wanted* (barre « coincé »).

### B9. Poursuites
- Policiers IA en voiture (ce lot en est propriétaire, L36 ; règles de nombre et de paliers : lot 03) : **mêmes voitures, même physique** que les joueurs (DriftVehicleKit, sur le serveur) ; jamais plus vite que la vitesse maximale de leur voiture, aucun rattrapage magique ; ils n'entrent pas dans les ruelles de moins de 5 m (un voleur s'y échappe). Une voiture = une place (GD §3).
- Construits en **trois marches**, chacune essayée et notée : (1) suivre une route et s'arrêter ; (2) poursuivre sans rattrapage magique ; (3) plusieurs voitures, coincer, sirène. **Si la marche 2 est notée moins de 14/20, la version 1 garde la police IA à pied** (GD §3 : « une IA qui conduit en poursuite est trop difficile à faire »).
- Herse et barrage : lot 03. Sirène et klaxon : GD §6, inchangés.

### B10. Serveurs et partie
| Règle | Chiffre | Raison |
| --- | --- | --- |
| Une partie | **un processus de serveur dédié** (14 joueurs + forces IA), carte remise à neuf, relancé après chaque partie | GD §12, ARCHITECTURE §7 ; *Fortnite*, *Warzone* |
| Calcul | **30 mises à jour/s** stables (socle K) | socle |
| Région | Europe seulement au lancement | ping bas ; coût payé par le créateur, montré avant toute location (16/11, Q5) |
| Plantage du serveur | partie annulée : **personne ne perd** son équipement : tout ce qui est **sorti de la réserve** pendant cette partie y revient, même ce qui a été perdu à une mort ou une arrestation de cette partie (M1) et repris à l'écran de retour (M4) ; ce qui a été trouvé en partie n'est jamais gagné ; le butin **déjà extrait** est gardé (écrit au moment de l'extraction, B12) ; pas de bonus de victoire | *ARC Raiders*, *Tarkov* (règles de remboursement) ; un joueur ne paie pas une panne qui n'est pas la sienne |
| Arrivée en cours | jusqu'à 15:00 (GD) | socle A |

### B11. Mise en relation (des milliers de parties)
| Règle | Chiffre |
| --- | --- |
| File | camp choisi ou « n'importe lequel », seul ou en groupe de 4 au plus (GD §12) ; camp police fermé avant le niveau 12 du voleur (chiffre lu dans la table du lot 06) |
| Ordre de remplissage | 1) une partie **en cours avant 15:00** qui a la place pour tout le groupe dans ce camp ; 2) une partie en attente de départ ; 3) **une partie neuve** sur un serveur libre : c'est le « serveur 2 » du créateur |
| Départ | 8 joueurs, ou 60 s avec au moins 4 (GD) ; ces chiffres vivent seulement dans `MiseEnRelation.csv` (L24) |
| Places de police | **7 toujours tenues dès 0:00** (L12, règle du lot 03) ; avec moins de 5 voleurs, les places au-delà de « voleurs + 2 » sont des novices ; un policier joueur qui arrive prend la place d'une IA. Le « voleurs + 2 » de GD §12 est retiré |
| Après 90 s en file | le jeu propose l'autre camp |
| Ping | file seulement vers les serveurs à moins de 100 ms ; au-delà de 150 ms, avertissement à l'écran |
| Nombre de joueurs | le serveur envoie à tous « Voleurs n/7 · Police n/7 » : voleurs encore en jeu (≥ 1 vie, pas partis avec le convoi) ; forces de l'ordre **debout** sur les 7 places (L17 ; écran : lot 07) |

Raison : remplir avant d'ouvrir évite des parties à moitié vides (*Warzone*, *Apex* : remplissage en cours de partie) ; le créateur veut « un serveur 2 » quand le 1 est plein.

### B12. Comptes et profils
- **Nakama** (GD §12, ARCHITECTURE §4) : comptes, amis, groupes, profil, file d'attente. Connexion par le **compte Steam** du joueur : aucun mot de passe chez nous. Un seul système de comptes (on n'ajoute pas les comptes Epic de `JEU-serveurs.md`). La connexion Steam demande un **compte Steamworks et le droit d'entrée payant de Steam** : **accord du créateur le 16/11 (Q7), avant le premier essai public** ; c'est lui qui ouvre le compte et paie (`AGENTS.md` §7). Jusque-là, comptes de test (L35).
- Le profil vit **seulement** sur Nakama ; le client le lit, jamais il ne l'écrit. Le serveur de partie reçoit l'équipement validé par un ticket à usage unique (ARCHITECTURE §7). **À chaque retour en jeu** (M4), le serveur demande à Nakama de sortir de la réserve le nouveau choix, vérifié sous le plafond de valeur ; la **perte** (M1) est écrite à la mort ou à l'arrestation confirmée ; jamais d'achat pendant la partie (M5).
- **Avant Nakama** (L35) : argent, XP et réserve ne sont ouverts à **aucun joueur extérieur** ; aucun essai public tant que la chose n° 26 n'est pas faite.
- **Écriture à chaque extraction** (nouveau) : chaque extraction réussie est écrite tout de suite sur Nakama (butin, XP), le reste en fin de partie. Raison : un plantage ne fait jamais perdre un butin déjà sorti.

### B13. Reconnexion (règle de jeu : lot 01, L10 et L11)
- La règle est celle du lot 01 (`Partie.csv`) : personnage **30 s sur place sans contrôle** (plaquable, peut être mis à terre ; une voiture s'arrête sur sa lancée), puis il disparaît et **son sac tombe au sol** ; **place gardée 120 s** ; s'il revient, il réapparaît par la règle normale (point tiré au hasard ou commissariat), sans vie perdue ; plaqué, à terre ou menotté : arrestation confirmée (il perd tout ce qu'il porte, M1). Inactif : lot 01 (L11).
- Ce lot ne fait que la **partie réseau** : repérer la coupure, garder le ticket du joueur pour que la file le renvoie **dans la même partie** tant que la place est gardée, afficher « Reconnexion… » / « Reprendre la partie ».

Raisons : *Hunt: Showdown* (le corps reste), *Valorant* (on revient dans la partie). Le sac au sol et le retour au hasard empêchent de fuir en coupant le câble.

### B14. Défense contre la triche et bornes du tir
- **Le serveur décide de tout** (socle J). Aucun anti-triche au niveau noyau (créateur). Un anti-triche gratuit, sans pilote noyau, pourra s'ajouter après choix présenté au créateur (GD §12).
- **Tir** : bornes dans `Data/Tir.csv`, **seule source** (lot 02, L9) : `oeil_tolerance_cm` = 300 jusqu'à la mesure, puis distance caméra-tête mesurée + 100 cm ; rembobinage, tolérance de cadence (table + 5 %) et dispersion aussi dans `Tir.csv` ; la cadence elle-même est dans `Armes.csv` (lot 02) : pistolet **3,33 tirs/s** (M10), donc refus au-delà de 3,5 tirs/s.
- **Voiture** : le client n'envoie que ses touches ; le serveur calcule la voiture (T02p) ; une position envoyée par le client n'est jamais crue.
- **Touche E** : le serveur revérifie la distance (2 m + 0,5 m de marge), l'objet, le camp et la durée tenue ; au plus 10 demandes par seconde par joueur, le reste ignoré.
- **Journal** : chaque refus est noté (joueur, minute, raison) ; « Signaler » au menu ; 20 refus en 1 min = nom envoyé au journal des parties pour relecture.

### B15. Performances et budgets
| Mesure | Seuil | Où |
| --- | --- | --- |
| Images/s du joueur | **≥ 60 au pire 1 %** à 14 joueurs, ville pleine (socle K) ; visé : 90 de moyenne (TP2) | PC du créateur (Ryzen 5 9600X, RTX 4080, 3440 × 1440, fiche TP2) |
| Serveur | 30 mises à jour/s ; 15 ms de calcul en moyenne, 25 ms au pire ; 6 Go de mémoire au plus | partie de 10 min, 14 joueurs simulés + 7 IA + 96 voitures + 60 civils |
| Réseau par joueur | **< 64 ko/s** (socle) : joueurs et leurs voitures 28 ; forces IA 12 ; circulation 2 ; civils 6 ; portes, casse, vitres 4 ; heure, météo, compteurs 1 ; voix à part (service extérieur) ; marge 11 | mesure par système |
| Assets | budgets de `STYLE.md` §10 (voiture jouable 40 000 triangles, civil 12 000…) | `Tools/style/verifier_budgets.py` |
| Démarrage | aucune saccade sous 30 images/s dans les 60 premières secondes | TP2 (« saccades du départ ») |

### B16. Voix, identifiant et amis (pièces sans fiche, L37)
- **Chat vocal V1** (GD §11) : radio d'équipe, voix de proximité entendue par tous (la police entend les voleurs proches), muet, signalement ; service existant EOS Voice ou Vivox : **compte du service : accord du créateur le 16/11, après le 21/11** (Q6 ; il l'ouvre lui-même). Le spectateur ne parle que sur la radio de son équipe, jamais en voix de proximité.
- **Identifiant et amis** (GD §12) : `Nom#4821`, ajout d'un ami accepté par l'autre, invitation, groupe de 4, bloquer, signaler ; sur Nakama, donc après la chose n° 26. Un groupe formé en jeu ne compte qu'après 30 s ; profil montré avec F2 : lot 07.

## (c) Les trois questions
| Règle | (1) Abus | (2) Vécu du perdant | (3) Identité |
| --- | --- | --- | --- |
| B7 moteur cassé | le voleur fonce dans la police pour la casser : police ×0,6, il casse avant elle | sa voiture le prévient par 4 états ; il saute et fuit à pied | oui : la poursuite finit à pied, face à une arrestation |
| B7 percuter | la police percute des non-recherchés : 0 dégât pour eux | aucun innocent puni | oui : l'outil sert à arrêter |
| B8 explosion | la police fait exploser un recherché pour « tuer sans malus » : il est alors compté comme **arrêté** (L8), sans gain de plus qu'une arrestation ; il faut 0 % puis 25 %, 10 s de flammes | 10 s pour sortir : une mort qu'on voit venir ; il perd ce qu'il porte comme à une arrestation (M1), pas plus | oui : on ne contourne pas « tuer coûte, arrêter paie » |
| B8 saisie | le voleur reste coincé exprès pour ne pas être plaqué : il est sorti de force | il a 2 s et le côté libre pour courir | oui : c'est la scène « arrêter contre s'échapper » |
| B6 voiture de départ | un rival vole ta voiture : 2 s, alarme, chaleur, et ta position de départ est à 300 m des autres équipes | tu peux en forcer une autre (676 places) | oui : tout se vole, tout laisse une trace |
| B6 passagers | 4 voleurs dans une voiture blindée : pas de tir en voiture, saisie = 4 joueurs à pied ; groupe d'occasion : 30 s d'attente | toute l'équipe repart ensemble | oui : fuite en équipe |
| B6 police volée | voler toutes les voitures de police : une neuve toutes les 30 s au commissariat | le policier n'est jamais sans voiture | oui |
| B6 policier sans voiture volée (N4) et B8 voiture saisie fermée (N5) | sans la règle, un policier « emprunte » une sportive garée pour rattraper n'importe qui, ou repart dans la voiture saisie, et la ville se vide de voitures pour les voleurs ; avec elle, rien à abuser | un policier à pied loin de sa voiture court ou appelle un collègue ; sa voiture de service l'attend à chaque retour au commissariat ; le voleur saisi sait que sa voiture ne servira pas contre lui | oui : « il faut être logique », la différence police / voleur se voit |
| B1 commissariat | camper la sortie : 3 sorties, réapparition à l'intérieur | le policier repart sans être abattu au seuil | oui |
| B2 heure | aucun : même heure pour tous | — | oui : la nuit tombe avec l'armée |
| B4 événements | camper le largage : il est annoncé à tous, police comprise ; la coupure n'éteint ni l'alarme silencieuse ni les coffres | chacun peut y aller | oui : un point chaud de plus |
| B9 police IA en voiture | semer l'IA par une ruelle étroite : voulu, elle n'y entre pas | une IA qui suit les règles de la physique, jamais magique | oui |
| B11 remplissage | rejoindre en cours pour finir sans risque : seulement avant 15:00, avec 4 vies comme les autres | aucune partie à moitié vide | oui |
| B13 reconnexion | se déconnecter en poursuite : 30 s sur place, plaquable, sac au sol, retour à un point au hasard | une coupure honnête garde la place 120 s, sans vie perdue | oui : on ne fuit pas par le câble |
| B10 plantage | faire planter le serveur pour sauver un sac : le butin non extrait n'est jamais gagné, seul l'équipement sorti de la réserve est rendu (M1) | personne ne perd par la faute du serveur | oui : seul l'extrait compte |

## (d) Ce qui existe déjà
| Élément | Nom exact | État |
| --- | --- | --- |
| Voiture du jeu | `AHotPointVoiture` (`Vehicles/Voiture/HotPointVoiture.h`), conduite DriftVehicleKit (`HotPointVoitureDVK.*`, `Plugins/DriftVehicleKit/`) | prouvé : conduite notée 20/20, captures (BILAN) |
| Choc vu par le serveur | `OnChoc` (`FHotPointSurChoc`, un par autre acteur toutes les 0,25 s), `MulticastChoc` pour les étincelles | lu dans le code ; **personne ne retire de points de vie** |
| Moteur cassé | `DefinirMoteurCasse` / `EstMoteurCasse`, `bMoteurCasse` répliqué ; appelé seulement par `UHotPointForces::ServeurArreterEtat` (militaires) et des essais | lu dans le code |
| Points de vie | `Data/Vehicules.csv` : `Name,vie_max`, 10 lignes d'**anciens types** (POLICE 1000 … POLICE_RHINO 2500, BANDIT_CITADINE 800) ; `HotPointLigneVehicule.h` | lu ; ne correspond pas aux 20 voitures `car_…` |
| Dossier des dégâts | `Vehicles/Degats/` prévu par ARCHITECTURE §3 et T02h | **absent** (vérifié : liste des dossiers) |
| Vol de voiture garée | `bGaree`, `Interagir`, `DebutMaintien`, `OnVolee` (`HotPointVoiture.h`) | code lu ; dans `Jouer.bat` jamais capturé, 2 essais T02c rouges (BILAN 14/11) |
| Vol de voiture et camp (N4) | `AHotPointVoiture::DonnerInfoInteraction` et `Interagir` (`HotPointVoiture.cpp` l.1240-1287) : une voiture garée propose « E (maintenir) — Voler la voiture », une voiture libre « E — Monter », **à tout personnage, sans regarder le camp** ; `Interagir` fait monter puis diffuse `OnVolee` et `DiffuserVoitureVolee` ; `AHotPointVoiture::EstPolice()` existe (`HotPointVoiture.h` l.307-308) | code lu : **un policier peut aujourd'hui voler une voiture garée** (avec l'ancien personnage) ; avec le joueur du pack : **non vérifié** ; voitures de police du commissariat marquées « garées » ou non : non vérifié ; à corriger : chose n° 35 |
| Voiture saisie | `UHotPointEvenements::DiffuserVoitureSaisie`, `OnVoitureSaisie` (Core) ; `HotPointSalon` l'écoute | **personne ne la diffuse** hors essais (recherche dans le code) |
| Événements Core voiture | « monté », « descendu », « voiture volée », « saisie » | « voiture touchée » et « hors service » de l'ARCHITECTURE **absents** |
| Pilote IA | `Vehicles/Poursuite/HotPointPiloteIA.*` | outil d'essai de T02p, absent du jeu livré ; police IA en voiture (lot B de S10) non faite |
| Voitures | `VoituresJouables.csv` (20 : 10 bandit, 10 police), `CarrosseriesPolice.csv` (12), `CarrosseriesRares.csv` (31), `VoituresGarees_VilleNeuve.csv` (676) | lu ; TC1 « vert » (20 voitures importées, 36-38 000 triangles) |
| Essais voiture en réseau | `HotPoint.T02p.Reseau`, `T02q.Reseau`, `T02t.Reseau`, `T02z.Reseau` | noms lus ; vert ou rouge aujourd'hui : non vérifié |
| Carte | `L_VilleNeuve`, `Data/VilleNeuve/` (Quartiers, Routes, Rampes 4 lignes, Reperes 72, Lieux 38, Meteo 5 météos) | 1,61 km² prouvé (BILAN) ; relevé (109 erreurs) et casse rouges au 14/11, état du jour non vérifié ; sorties et intérieur du commissariat : non vérifié |
| Heure et météo | `HotPointCiel.*` : `HeureReference` (18,5), `MeteoAvant/Apres` répliqués | lu ; essai sur 2 PC jamais fait |
| Casse | `CasseMonde.*`, `CasseVitres.*`, `Cassables.csv` (63 types) ; essais `HotPoint.TM3.Casse.*`, `TM3.Vitres.Reseau` | faite côté code (TM3e) ; essai du créateur attendu |
| Circulation | `Source/HotPoint/Circulation/`, `CirculationReglages.csv` (12 par joueur, 96 au plus) ; `HotPoint.TM4.Charge` 296 o/s par joueur | vert au tour 31 (TM4) ; à refaire sur le tracé neuf (BILAN) |
| Civils | `PNJ/HotPointCivil.*`, `HotPointFoule.*`, `Data/PNJ/Civils.csv` (17), `Foule.csv` (`par_joueur` 8, `plafond` 60) | en pause ; 8 par joueur contre 6 dans GD §6 |
| Serveur dédié | essais `HotPoint.TS16.ServeurDedie`, `TS16.Charge14`, `TM4.ServeurDedie` ; TJ1 : serveur dédié + 2 clients (15/11, 17 h 50) | prouvé par les fiches ; **pas de cible `Server`** (seulement `HotPoint.Target.cs` et `HotPointEditor.Target.cs`) |
| Réseau | aucun réglage de fréquence ni de bande passante dans `Config/` (recherche) | non réglé |
| Nakama, mise en relation, voix, amis | trois commentaires « plus tard Nakama » (`HotPointSalon.cpp`, `HotPointProfilPersonnage.h`, `HotPointPersonnagesSousSysteme.h`) ; aucun dossier `Net/` | **rien d'écrit** ; voix : non vérifié |
| 2 PC | `Tools/reseau/` (version jouable de T02, `Jouer_a_2_simule.bat`) | **aucun essai sur 2 PC** (BILAN) |
| Performances | TP2 : 98 images/s, pire 1 % 88-91 (13/11, vue de départ, sans 14 joueurs) | mesure partielle ; 37 à 132 images/s selon la méthode (BILAN §7) |

## (e) Ce qui manque
1. Tout le système de dégâts des voitures (T02h jamais commencée) et ses événements Core « voiture touchée », « hors service ».
2. `Vehicules.csv` rangé par voiture (`car_…`) au lieu des anciens types.
3. Feu, explosion, épave, retour des voitures garées.
4. Saisie réelle (rien ne la déclenche), passagers, droits d'équipe sur la voiture de départ, traceur de la voiture de police volée ; refus du vol de voiture à la police et voiture saisie fermée à tous (N4, N5).
5. Police IA en voiture sur DriftVehicleKit, en trois marches (L36).
6. Points d'apparition et de réapparition posés sur la carte ; 3 sorties et salle intérieure du commissariat ; coques de la supérette et de la bijouterie.
7. Calendrier des événements du monde (fourgon qui roule compris) ; heure de départ tirée ; règles de météo.
8. Circulation sur le tracé neuf ; civils (à la reprise).
9. Cible `Server`, moteur compilé depuis le code source (seul moyen de fabriquer un serveur dédié autonome), puis Linux.
10. Nakama, mise en relation, ticket, retour dans la même partie, écriture à l'extraction ; identifiant, amis, groupe ; chat vocal.
11. Banc à 14 joueurs + 7 IA mesuré ensemble ; client tricheur simulé ; budget réseau par système ; essai sur 2 PC.
12. Harmonisation de documents (hors GD) : `STYLE.md` §10 (« 75 au pire 1 % ») et `TM3i` (« 90 et 75 ») contre le socle (60) ; `ARCHITECTURE.md` §7 (résultats seulement en fin de partie) ; `JEU-serveurs.md` (comptes Epic, 15 joueurs) ; `Foule.csv` (8 par joueur) ; `PoliceForces.csv` (SWAT `max` 6, `max_assaut` 12 : lot 03).

## (f) Données (propositions, Data/ non touché)
Règle L24 : un chiffre, une table. Vies, réapparition, remplacement, déconnexion, inactif : `Partie.csv` (lot 01). Tir : `Tir.csv` (lot 02). Grades et niveaux : lot 06. Annonces : `Annonces.csv` (lot 07). Ce lot possède les tables ci-dessous et `MiseEnRelation.csv`.

**1. `Data/Vehicules.csv` (table existante, refaite)** : une ligne par voiture, colonnes ajoutées.
| Name | vie_max | facteur_chocs | facteur_percute | places | famille |
| --- | --- | --- | --- | --- | --- |
| car_039 | 1000 | 0.6 | 1.0 | 4 | police |
| car_002 | 1000 | 1.0 | 1.5 | 4 | bandit |
| RARE / GAREE | 1000 | 1.0 | 1.5 | 2 / 4 | rare / garee |

(20 lignes `car_…` en tout, plus RARE et GAREE ; `facteur_percute` = multiplicateur quand une voiture de police percute ce recherché.)

**2. `Data/DegatsVehicules.csv` (nouvelle)** : `Name,valeur,unite,note`
| Name | valeur | unite |
| --- | --- | --- |
| choc_seuil_kmh | 15 | km/h |
| choc_40_pct / choc_70_pct / choc_110_pct / choc_150_pct | 3 / 12 / 45 / 170 | % de vie_max |
| intervalle_choc_s / facteur_circulation | 0.25 / 0.5 | s / × |
| etat_abimee / etat_bord / etat_turbo_coupe | 60 / 30 / 10 | % |
| feu_apres_pct / feu_duree_s | 25 / 10 | % / s |
| explosion_mort_m / explosion_blesse_m / explosion_degats | 3 / 8 / 50 | m / m / PV |
| epave_s / retour_personne_m | 180 / 100 | s / m |
| reparation_commissariat_s / trousse_gain_pct / trousse_duree_s | 30 / 30 / 8 | s / % / s |
| saisie_vitesse_kmh / saisie_distance_m / saisie_duree_s / fourriere_s / sortie_protegee_s | 5 / 6 / 5 / 60 / 2 | |
| vol_force_s / vol_equipe_s / alarme_s / alarme_portee_m | 2 / 0.5 / 20 / 60 | |
| traceur_police_intervalle_s / traceur_police_duree_s / police_voiture_neuve_s | 10 / 60 / 30 | s |
| ia_ruelle_min_m | 5 | m |

**3. `Data/VilleNeuve/PointsApparition.csv` (nouvelle)** : `Name,type,x_m,y_m,z_m,lacet_deg,quartier,place_voiture` ; types `VOLEUR_DEPART` (au moins 14), `VOLEUR_REAPPARITION` (au moins 40), `POLICE_COMMISSARIAT` (7, **à l'intérieur**, hors de vue de la rue), `SORTIE_COMMISSARIAT` (3), `POLICE_VOITURE` (7). Ce fichier ne donne que les **positions** (tous à ≥ 60 m du bord) ; les distances de tirage (300 m entre équipes, 150 m des forces, 200 m du lieu de mort) vivent dans `Partie.csv` (lot 01).

**4. `Data/VilleNeuve/EvenementsMonde.csv` (nouvelle)** : `Name,minute,duree_s,quartier,cle_annonce`
| Name | minute | duree_s | quartier | cle_annonce |
| --- | --- | --- | --- | --- |
| FOURGON_1 / FOURGON_2 | 6 / 34 | 300 | trajet fixe | FOURGON |
| LARGAGE | 14 | 240 | HASARD | LARGAGE |
| COUPURE | 24 | 120 | HASARD | COUPURE |

**5. `Data/VilleNeuve/Meteo.csv` (colonnes ajoutées)** : `interdit_avant_min` (ORAGE 10, BROUILLARD 10), `max_par_partie` (BROUILLARD 1), `duree_max_min` (BROUILLARD 8). **`Data/VilleNeuve/Monde.csv` (nouvelle)** : `heure_depart_min 14`, `heure_depart_max 16`, `minutes_par_heure 5`.

**6. `Data/Reseau.csv` (nouvelle)** : `Name,valeur,unite,note`
| Name | valeur | unite |
| --- | --- | --- |
| mises_a_jour_par_s | 30 | /s |
| budget_client_ko_s | 64 | ko/s |
| budget_joueurs / ia / circulation / civils / monde / etat | 28 / 12 / 2 / 6 / 4 / 1 | ko/s |
| interaction_marge_m / demandes_max_par_s / refus_alerte_par_min | 0.5 / 10 / 20 | |
| ping_file_max_ms / ping_alerte_ms | 100 / 150 | ms |

(Retirés après relecture : `corps_apres_coupure_s`, `place_gardee_s`, `police_vers_ia_s` vont dans `Partie.csv` du lot 01 ; `tir_ecart_max_m`, `tir_rembobinage_max_s` sont déjà dans `Tir.csv` du lot 02.)

**7. `Data/MiseEnRelation.csv` (nouvelle, seule source du départ et de la file)** : `depart_joueurs 8`, `depart_min_joueurs 4`, `attente_depart_s 60`, `arrivee_jusqu_a_min 15`, `groupe_max 4`, `places_camp 7` (capacité de la file ; règle des places : lot 03), `autre_camp_apres_s 90`, `region EU`. Retirés : `police_en_plus_des_voleurs` (L12) et `niveau_police` (lu dans la table du lot 06).

## (g) Le serveur décide
| Qui envoie | Quoi | Le serveur décide |
| --- | --- | --- |
| Client conducteur | touches (gaz, frein, volant, drift, turbo, klaxon, sirène) | position, vitesse, chocs, dégâts, états, panne, feu, explosion |
| Client à pied | « je maintiens E sur cette voiture » | droit de monter selon le **camp** (policier : voitures de police seulement, N4), vol, alarme, passager, saisie, sortie ; une voiture saisie reste fermée à tous (N5) |
| Serveur seul | heure de départ, météo, événements, casse, apparitions, circulation, civils, police IA | tout |
| Serveur de partie ↔ Nakama | ticket, équipement validé ; résultats à chaque extraction et en fin de partie | profil |
| Client ↔ Nakama | entrer en file, groupe, amis, lire son profil | place dans une partie, groupe valide |

**Le client n'a jamais le droit de décider** : points de vie d'une voiture, panne, explosion, qui peut monter, vol réussi, saisie, sirène, position d'une voiture, heure, météo, casse, place dans une partie, reconnexion, son propre profil (socle J).

## (h) Écrans et sons touchés
- **Écrans** (dessin : lot 07) : voyant de la voiture au compteur (vert, orange, rouge clignotant) ; barre « Saisie » chez le voleur et le policier ; « E — Monter » / « E — Forcer (2 s) » / « E — Passager » ; file d'attente (camp, groupe, temps, ping) ; « Reconnexion… » et « Reprendre la partie » ; « Serveur perdu : rien n'est perdu » ; amis et invitations ; icône de voix du chat vocal entre joueurs (qui parle, muet ; non concerné par P1). Annonces des événements en flash info et compteur des camps : lot 07 (L23, L17, P2).
- **Sons** : alarme de voiture forcée (60 m), toux du moteur, dernier pet et silence à la panne (GD), feu et explosion, portière forcée, sirène et klaxon inchangés ; annonces : court signal musical du flash info (fait par le chef, P4), **aucune voix** (P1).

## (i) Essais automatiques à écrire
| Essai | Ce qu'il vérifie | Preuve à l'écran (`Tools\Jouer.bat`) |
| --- | --- | --- |
| `HotPoint.T02h.Degats.Chocs` | mur à 40, 70, 110, 150 km/h : 3, 12, 45 %, panne ; police ×0,6 ; percuté recherché 6 chocs à 70, 2 à 110 ; non-recherché 0 | 4 captures : intacte, abîmée, au bord, en panne |
| `HotPoint.T02h.Degats.Reseau` | même vie et même état chez 2 joueurs, 100 ms, 1 % de pertes | 2 fenêtres, même fumée |
| `HotPoint.T02h.Degats.Feu` | 0 % + 25 % : feu 10 s, explosion, mort à 3 m ; ni prime ni malus ; recherché avec une force à 15 m : compté arrêté (L8), tout ce qu'il porte saisi (M2) | capture du feu puis de l'épave |
| `HotPoint.Vehicules.Vol` | voiture garée forcée en 2 s, alarme, signalement ; équipe 0,5 s | capture « E — Forcer » puis voleur au volant |
| `HotPoint.Vehicules.PoliceSansVol` | un policier devant une voiture garée, une rare, la voiture de départ d'un voleur, une voiture libre de voleur et une voiture saisie : aucune invite E ; devant une voiture de police libre ou reprise à un voleur : « E — Monter », sans alarme ni `OnVolee` ; client policier tricheur qui envoie la demande de vol : refusé et noté ; un voleur vole toujours la voiture garée (N4, N5) | capture de l'invite E vide chez le policier, puis du policier au volant d'une voiture de police |
| `HotPoint.Vehicules.Passagers` | 3 coéquipiers montent, un rival refusé, groupe de moins de 30 s refusé, pas de tir | capture de 4 joueurs dans une voiture |
| `HotPoint.Vehicules.Saisie` | 5 s sous 5 km/h près de la police : sortie côté libre, plaquable après 2 s, jamais menotté en voiture | capture de la barre « Saisie » |
| `HotPoint.Police.VoitureIA.Route` / `.Poursuite` / `.Coincer` | marche 1 : suit la route et s'arrête ; marche 2 : vitesse jamais au-dessus du maximum de sa voiture, ruelle de 4 m refusée ; marche 3 : 3 voitures, saisie, sirène | capture de chaque marche |
| `HotPoint.Monde.Apparition` | tous les points à ≥ 60 m du bord ; 3 sorties du commissariat ouvertes ; 100 tirages avec les distances de `Partie.csv` | carte des points (capture) |
| `HotPoint.Monde.Heure` | départ entre 14 h et 16 h, nuit à 30:00, pas d'orage avant 10:00 | 2 captures (doré, nuit) |
| `HotPoint.Monde.Evenements` | 5 événements aux minutes du CSV, clé d'annonce trouvée dans `Annonces.csv`, 2 fourgons | capture d'un flash info |
| `HotPoint.Reseau.Partie14` | serveur dédié + 14 clients simulés + 7 IA, 10 min : 30 mises à jour/s, < 64 ko/s chacun, temps serveur | tableau des mesures + capture d'un client |
| `HotPoint.Reseau.Tricheur` | client qui envoie une position de voiture, des dégâts, un E à 10 m, 50 demandes/s : tout refusé et noté | journal des refus |
| `HotPoint.Net.Retour` | coupure 60 s : la file renvoie le joueur dans la même partie ; après 120 s : place perdue (règle du lot 01) | capture « Reprendre la partie » |
| `HotPoint.Net.Remplissage` | Nakama local : 30 joueurs en file → 2 parties pleines puis une 3e | journal + capture de la file |
| `HotPoint.Net.Extraction` | extraction écrite sur Nakama, serveur tué ensuite : butin gardé ; un voleur mort une fois puis rééquipé à l'écran de retour, serveur tué : sa réserve revient comme au départ (B10) | profil relu |
| `HotPoint.Net.Amis` | ajout accepté, invitation, groupe de 4 en file ensemble | capture de la liste d'amis |
| `HotPoint.Voix.Reseau` | radio d'équipe entendue de l'équipe seule ; proximité entendue à courte distance par tous ; spectateur sur la radio seulement ; muet | journal du service de voix |
| `HotPoint.Perf.Partie14` | `CsvProfile` 10 min, poursuite à 14 : ≥ 60 au pire 1 % | relevé + capture |
| Non-régression | `T02p.Reseau`, `T02t.Reseau`, `TM3.Reseau`, `TM3.Vitres.Reseau`, `TM4.*`, `TS16.ServeurDedie` | verts à chaque chose finie voiture ou réseau |

## (j) Découpage en choses finies
Heures : une session Claude Code avec Unreal, essais et capture compris ; un Blueprint binaire du pack, le réseau et l'IA comptent large.

| n° | Chose finie | Heures | Dépend de | Question au créateur (note sur 20) |
| --- | --- | --- | --- | --- |
| 0 | Tables du lot écrites (Vehicules refait, DegatsVehicules, PointsApparition, EvenementsMonde, Meteo, Monde, Reseau, MiseEnRelation), sans Unreal | 2 | — | aucune (relue par le chef) |
| 1 | Carte : relevé (109 erreurs) et casse remis au vert | 8 | — | « La ville ressemble-t-elle à tes images ? » |
| 2 | Points d'apparition posés + 3 sorties et salle intérieure du commissariat (tirage : lot 01 n° 4) + 6 points d'extraction (`Lieux_VilleNeuve.csv`, règle : lot 01) | 5 | 0, 1 | « Tu réapparais loin du danger ? » |
| 3 | Heure de départ 14-16 h, nuit finale | 3 | 0 | « La lumière qui baisse avec la partie te plaît ? » |
| 4 | Météo encadrée | 3 | 3 | « La météo gêne-t-elle le début ? » |
| 5 | Points de vie et chocs (`Vehicules.csv` refait) | 10 | 0 | « Les chocs coûtent-ils juste ? » |
| 6 | États visibles et audibles | 10 | 5 | « Tu vois venir la panne ? » |
| 7 | Moteur cassé, épave, retour | 5 | 6 | « La panne est claire et juste ? » |
| 8 | Balles contre voitures (tir du pack) | 5 | 5, lot 02 n° 3 | « Tirer sur une voiture, ça compte bien ? » |
| 9 | Feu et explosion (mort du décor, cas L8 avec lot 02) | 6 | 7, lot 02 n° 14 | « L'explosion se voit venir ? » |
| 10 | Monter et voler une voiture garée dans `Jouer.bat` (joueur du pack) | 10 | TJ1 | « Voler une voiture, c'est fluide ? » |
| 11 | Voiture de départ à côté du joueur, droits d'équipe | 5 | 10, lot 05 n° 4 | « Ta voiture t'attend bien ? » |
| 12 | Passagers coéquipiers | 16 | 10 | « Fuir à quatre, ça marche ? » |
| 13 | Voiture de police : commissariat, sirène, volée avec traceur | 8 | 10 | « Le policier a toujours sa voiture ? » |
| 14 | Voiture saisie | 6 | 7, lot 02 n° 11 | « Coincer un voleur, c'est juste pour les deux ? » |
| 15a | Police IA en voiture : suivre une route et s'arrêter | 12 | 13 ; règles : lot 03 n° 10 (0 h) | « L'IA conduit-elle proprement ? » |
| 15b | Police IA en voiture : poursuivre sans rattrapage magique | 20 | 15a | « La poursuite fait peur sans tricher ? » (moins de 14 : police IA à pied en V1) |
| 15c | Police IA en voiture : plusieurs voitures, coincer, sirène | 14 | 15b, 14 | « Être coincé par l'IA est-il juste ? » |
| 16 | Circulation refaite sur le tracé neuf | 14 | 1 | « La ville vit sans gêner tes poursuites ? » |
| 17 | Intérieurs dessinés près du joueur, faux intérieurs loin | 16 | 1, lot 04 n° 14 | « Entrer partout, sans saccade ? » |
| 18 | Événements du monde (fourgon qui roule, largage, coupure) | 10 | 15a, lot 01 n° 1 ; annonces : lot 07 n° 7 | « Les événements relancent la partie ? » |
| 19 | Banc 14 joueurs + 7 IA, serveur dédié depuis l'éditeur, mesures | 12 | — | (mesure, pas de note) |
| 20 | Budget réseau par système (distance, sommeil des objets immobiles, fréquences) | 14 | 19 | (mesure) |
| 21 | Client tricheur simulé : voiture, touche E, refus notés | 10 | 19, lot 02 n° 2 bis | (mesure) |
| 22 | Reconnexion : faite par lot 01 n° 14, 0 h (retour dans la même partie : n° 27) | 0 | — | — |
| 23 | Essai privé sur 2 PC (créateur et Ibrahim) | 6 | 19, 10 | « À deux PC, ça répond comme en solo ? » |
| 24 | Performances : ≥ 60 au pire 1 % à 14 | 16 | 19, 16, 17 | « Aucune saccade en poursuite ? » |
| 25 | Moteur compilé depuis le code source + cible `Server` Windows | 24 | après le 21/11 (accord du créateur du 16/11, Q6 : il lie son compte Epic à GitHub) | (technique) |
| 26 | Nakama local : comptes Steam, profil (avant tout essai public, L35) | 24 | Docker après le 21/11 (Q6), Steamworks avant le premier essai public (Q7) : accords du créateur du 16/11 | « Ton profil est-il retrouvé ? » |
| 27 | Mise en relation, ticket, remplissage, retour dans la même partie | 24 | 25, 26 | « Tu trouves une partie vite ? » |
| 28 | Résultats écrits à chaque extraction + sorties et pertes de réserve notées (M1, M4), rendues si la partie est annulée | 8 | 27, lot 01 n° 7 ; lot 05 (réserve, M4) | (mesure) |
| 29 | Serveur Linux | 16 | 25 | (technique) |
| 30 | Serveurs à la demande chez un hébergeur | 16 | 29 ; serveurs payés par le créateur, coût montré avant toute location (16/11, Q5) | « Une partie s'ouvre quand la 1re est pleine ? » |
| 31 | Civils (reprise) | 30 | 16, décision du créateur | « Assez de civils, et vivants ? » |
| 32 | Coques de la supérette et de la bijouterie (3 choix d'assets demandés au créateur) | 10 | — (avant lot 04 n° 5) | « Les deux boutiques ont-elles l'air vraies ? » |
| 33 | Chat vocal V1 (radio, proximité, muet, signalement ; EOS Voice ou Vivox) | 16 | 19 ; compte du service après le 21/11 (accord du créateur du 16/11, Q6) | « Tu entends ton équipe et les voix proches ? » |
| 34 | Identifiant, amis, invitations, groupe de 4 (Nakama) | 12 | 26 | « Jouer avec un ami est-il simple ? » |
| 36 | **Signalement et sanctions** (`94` §4) : signaler un joueur (triche, propos, jeu déloyal) depuis le profil F2, l'écran de fin ou le spectateur ; relevé enregistré par le serveur (partie, heure, preuves : position et tirs des 30 dernières secondes) ; exclusions temporaires puis définitives par compte, sans anti-triche au niveau noyau ; modération du vocal : muet par joueur, signalement, coupure automatique du micro d'un joueur signalé plusieurs fois | 12 | 26, 33, 34 | « Signaler quelqu'un est-il simple et rassurant ? » |
| 37 | **Relevé automatique des parties et des plantages** (`94` §4) : le serveur écrit à chaque fin de partie un relevé (durée, vies perdues, morts, arrestations, lieux braqués, extractions, compteur, abandons, images par seconde moyennes) dans un fichier puis dans Nakama ; les plantages du jeu et du serveur sont gardés avec leur rapport (envoi vers un service : non vérifié, accord du créateur si un compte est nécessaire) ; c'est la base des réglages d'équilibre (`05.15`, critère 9 de la vision) | 12 | 19 ; 26 pour l'envoi | « — » (chose technique, preuve : le relevé de 10 parties de test) |
| 35 | Refuser le vol de voiture à la police (N4, N5) : `DonnerInfoInteraction` et `Interagir` regardent le camp (`AHotPointEtatJoueur::GetEquipe`) et `EstPolice()` ; policier : voitures de police seulement, sans `OnVolee` ; voiture saisie fermée à tous ; essai `HotPoint.Vehicules.PoliceSansVol` en solo et en réseau (serveur dédié + 2 clients + client tricheur) | 2 | — (ancien personnage ; refait avec le joueur du pack dans le n° 10) | « En policier, ne prendre que des voitures de police, est-ce logique et jamais gênant ? » |

Total : **452 h** (428 avant les angles morts du chef : + 12 h pour le n° 36 et + 12 h pour le n° 37 ; 426 avant la section N : + 2 h pour le n° 35 ; 424 avant la section M : n° 28 passe de 6 à 8 h). Ordre conseillé : 0, 35, 5-7, 1, 32, 10-11, 19, 37 (relevé local, dès les premiers essais à plusieurs), 21, 3-4, 2, 8, 9, 13-14, 23, 12, 20, 15a-15c, 16, 17, 18, 24, 25-28 (26 avant tout essai public), 33, 34, 36, 29-30, 31.

## (k) Risques
1. **Aucun essai sur 2 PC ni à 14 joueurs réels** à ce jour (BILAN) : tout le jeu repose sur un réseau jamais vu en vrai. Parade : choses 19 et 23 tôt.
2. **Serveur dédié autonome** : il faut le moteur compilé depuis le code source (long, lourd, lien de compte Epic avec GitHub : accord du créateur le 16/11 pour après le 21/11, Q6) ; le socle est gelé jusqu'au 21/11. Parade : bancs en serveur dédié lancé depuis l'éditeur d'ici là.
3. **Conduite gelée** : brancher les dégâts touche `HotPointVoiture.*` ; une erreur peut changer la sensation notée 20/20. Parade : aucun changement de conduite avant la panne, essais T02p verts avant et après.
4. **Joueur du pack RPG_Engine** : 29 Blueprints répliqués sur 872 (ARCHITECTURE §5), fichiers binaires à verrouiller ; monter en voiture et passagers en dépendent.
5. **Charge cumulée** jamais mesurée : 14 joueurs + 7 forces IA + 96 voitures + 60 civils + casse ; chaque système a été mesuré seul.
6. **Coût des serveurs** inconnu tant que la chose 19 n'a pas mesuré le processeur d'une partie. Le créateur les paie (16/11, Q5), plafond non fixé : le coût lui est montré avant toute location.
7. **Comptes et argent** (garde-fous du créateur) : réponses du 16/11 (socle Q) : Docker, lien Epic-GitHub et compte du service de voix **après le 21/11** ; compte Steamworks **avant le premier essai public** ; serveurs payés par lui, coût montré avant toute location. Ce qui reste un risque : le temps d'ouverture de ces comptes (non vérifié) ; c'est le créateur qui les ouvre et paie.
8. **Passagers** : aucune ligne de code ni règle n'existe ; c'est la plus grosse nouveauté de ce lot.
9. **Police IA en voiture** (L36) : GD §3 la juge « trop difficile à faire » ; 46 h en trois marches. Si la marche 2 est notée moins de 14/20, la version 1 garde la police IA à pied et les heures 15c ne sont pas dépensées.
10. **Profil avant Nakama** (L35) : le salon et l'apparence sont aujourd'hui gardés sur la machine ; un joueur qui héberge pourrait changer son argent et son XP. Aucun joueur extérieur avant la chose n° 26 ; l'essai n° 23 reste privé.
11. (Risque retiré : le largage est écrit au lot 05 B7 et la coupure au lot 04 (b).)
12. **Remboursement au plantage** (B10, M1) : chaque sortie de réserve doit être notée pendant la partie (chose n° 28) ; faire planter le serveur exprès rendrait ce qu'on a perdu. Parade : le client ne peut rien provoquer sur le serveur (socle J) ; un serveur qui plante souvent est relevé et retiré.

**Objection au socle** (socle K : 30 mises à jour/s ; non tranchée par L) : à 200 km/h une voiture fait 1,85 m entre deux calculs ; deux voitures de joueurs qui se percutent peuvent ne pas voir le même choc. Je garde 30 dans la règle ; je propose de mesurer les chocs entre 2 joueurs à 30 au banc 19 et, s'ils divergent, de passer **la seule physique des voitures** à 60 calculs/s (repère : *Rocket League* calcule à 120).

## (l) Contradictions avec GAME_DESIGN.md
1. **§1, « Carte neuve à chaque partie »** — actuel : « heure de jeu tirée au hasard » ; §6 dit « la partie commence à l'heure dorée ». Remplacer par : « heure de départ tirée par le serveur entre 14 h et 16 h (1 h de jeu = 5 min), pour que l'heure dorée tombe en milieu de partie et la nuit à l'arrivée de l'armée (section 6, « L'heure et la météo »). »
2. **§3, « Police IA en voiture »** — actuel : « Une voiture de police qui coince le recherché à l'arrêt quelques secondes l'arrête (menotté sur place, section 9). » Remplacer par : « Une voiture de police qui coince le recherché à moins de 5 km/h pendant 5 s, à moins de 6 m, **saisit sa voiture** (section 10) : il sort à pied du côté libre et peut être plaqué 2 s après ; on ne menotte jamais quelqu'un dans une voiture. »
3. **§6, « Véhicules », règle primordiale** — actuel : « Toutes les voitures ont les mêmes points de vie (`vie_max`) ; la voiture de police s'abîme aussi, mais moins » (alors que `Vehicules.csv` donne 800 à 2 500). Remplacer par : « Toutes les voitures jouables, rares et garées ont **1 000** points de vie (`vie_max`) ; la voiture de police prend 40 % de dégâts de choc en moins. Percutée par la police, la voiture d'un recherché prend 50 % de plus (2 à 6 chocs entre 70 et 110 km/h). Avant la panne, la conduite ne change pas (seul le turbo se coupe sous 10 %). Une voiture en panne qui reçoit encore 25 % de dégâts brûle 10 s puis explose (mort à moins de 3 m) ; c'est une mort du décor, sans prime ni malus, sauf la règle du recherché compté arrêté (section 8) ; chiffres : `Data/DegatsVehicules.csv`. »
4. **§6, « Véhicules », épave** — actuel : « puis la voiture revient intacte à son point de départ ». Remplacer par : « puis elle disparaît ; une voiture garée revient à sa place si personne n'est à moins de 100 m ; une voiture du salon suit la règle du garage (section 7). »
5. **§10, « Voiture saisie »** — actuel : « à l'arrêt (moins de 5 km/h) avec au moins un véhicule de police à moins de 6 m pendant 5 s. Le bandit n'est pas arrêté : il sort et s'enfuit à pied. » Remplacer par : « Conducteur recherché, à moins de 5 km/h, une voiture de police conduite à moins de 6 m pendant 5 s (barre visible pour les deux ; repartir remet à zéro) : moteur coupé, occupants sortis du côté libre, plaquables 2 s après ; la voiture reste sur place, fermée : personne ne la conduit, police comprise, puis elle part en fourrière après 60 s (règle du créateur du 15/11, 21 h 30 : la police ne vole pas). »
6. **§10, dernier point** — actuel : « Une victoire se compte par cavale ». Remplacer par : « La victoire se compte au compteur des camps (dollars extraits contre dollars saisis + 500 $ par arrestation) ; détail lot 01. »
7. **§12, « Version 1 »** — actuel : « les places de police sans joueur sont tenues par des policiers IA à pied […] la police totale est de voleurs + 2 (7 au plus), complétée par des IA ». Remplacer par : « les **7 places** de police sont tenues dès 0:00 ; celles sans joueur le sont par des policiers IA, à pied ou en voiture (section 3) ; avec moins de 5 voleurs, les places au-delà de voleurs + 2 sont des novices ; un policier éliminé est remplacé par un novice ; SWAT après 20:00, militaires après 30:00 (socle). » Même retrait de « voleurs + 2 » dans §14 « Hypothèses à tester » (ligne « 7 contre 7 avec matchmaking »).
8. **§12, ajout après « Après chaque partie, le serveur redémarre à neuf »** — texte à coller : « La mise en relation remplit d'abord une partie en cours (avant 15:00) qui a la place pour tout le groupe, puis une partie en attente, puis ouvre une partie neuve sur un autre serveur. Coupure : le personnage reste 30 s sur place, puis disparaît et son sac tombe ; la place est gardée 120 s ; au retour, réapparition par la règle normale, sans vie perdue ; à terre, plaqué ou menotté, la coupure vaut arrestation (lot 01) : il perd tout ce qu'il porte, sauf la poche sûre. Chaque extraction est écrite tout de suite sur Nakama ; un serveur qui plante annule la partie sans faire perdre l'équipement : ce qui est sorti de la réserve pendant cette partie y revient, même ce qui a été perdu à une mort ou une arrestation. Aucun joueur extérieur avant que le profil soit sur Nakama. »
9. **§16, « Policiers IA en voiture »** — actuel : « Piste la plus simple : des voitures de police sur rails ». Remplacer par : « **Proposé** (section 3) : police IA en voiture sur la même voiture et la même physique que les joueurs, calculée par le serveur, sans rattrapage magique, construite en trois marches ; si la poursuite est notée moins de 14/20 par le créateur, la version 1 garde la police IA à pied. »
10. **§16, « Dégâts qui changent la conduite »** — actuel : « toute évolution de ce comportement doit être spécifiée ». Remplacer par : « **Décidé** : la conduite ne change pas avant la panne (conduite gelée à 20/20) ; seul le turbo se coupe sous 10 % de vie. »
11. **§16, « Réparer la voiture d'un bandit »** — remplacer la proposition par : « Trousse de mécanicien (+30 %, E 8 s, hors poursuite, jamais sur une voiture en panne) ; prix et niveau : lot 05. »
12. **§11, « Chat vocal »** — ajout : « Le spectateur ne parle que sur la radio de son équipe, jamais en voix de proximité. Le compte du service de voix est ouvert par le créateur après le 21/11 (son accord du 16/11). »
13. **§3, « Monter », tableau « Ce qu'on peut faire avec E » (ligne « Voler une voiture garée ») et puce « Accès aux véhicules »** (N4, ce lot propriétaire) — actuel : « dans **n'importe quelle voiture libre** » et « Voler une voiture garée (E maintenu 2 s) ». Texte exact dans `92_POUR-LE-QG.md` (§3) : le voleur monte dans n'importe quelle voiture libre ; le policier seulement dans une voiture de police (celle de service, toute voiture de police libre, une voiture de police reprise à un voleur), jamais dans une voiture garée ni saisie ; « Voler une voiture garée » devient « (voleur) ».

## (m) 08.10 et 08.35 — méthode (04/12, session Développement), écrite avant le code

**Règles** : un voleur vole une voiture **garée** en tenant **E** `duree_vol_voiture_s` (Joueur.csv) ; une voiture libre (déjà quittée) : un appui. **Le policier ne prend que des voitures de police** (N4 : ni garée, ni civile libre ; il peut reprendre une voiture de police volée). **Sources** : *GTA V* (vol tenu, plus long qu'entrer dans sa voiture), *Payday 2* / *Hunt* (geste tenu compté par le serveur). La règle du camp vient de N4 (socle commun), déjà jugée par ses trois questions.

**Ce qui existe** (lu, `Player/HotPointJoueurPack.cpp` l. 2295-2420 et 2563-2715) : `UHotPointConduitePack` — le joueur du pack monte et vole déjà (invite « E (maintenir) — Voler la voiture », barre, `DiffuserVoitureVolee`) ; **mais le maintien n'est compté que chez le joueur** : un tricheur qui envoie `ServeurMonter` vole sans tenir ; **et aucun camp n'est lu** : un policier vole une voiture garée.

**Une mise en œuvre** :
1. Règle pure `UHotPointConduitePack::VerifierCamp(Camp, bVoitureDePolice)` : policier → voitures de police seulement ; lue par `PeutMonter` (invite chez le joueur et décision du serveur).
2. Le serveur compte le vol : à l'appui de E sur une voiture garée, le joueur envoie `ServeurDebutVol(V)` (fiable, dans l'ordre) ; `ServeurMonter` sur une voiture garée n'est accepté que si le même `V` a commencé depuis au moins `duree_vol_voiture_s` − 0,2 s (les deux demandes font le même trajet : seul l'écart de cadence compte). `Monter` (appelé par le serveur lui-même, essais) n'est pas changé.
3. Essais : `HotPoint.L02.VolVoiture` (règle pure du camp ; règle du temps) ; réseau dédié + 2 clients 100 ms / 1 %, déroulé `vol` : le policier n'a pas d'invite et son tricheur est refusé ; le voleur tricheur (sans tenir) refusé ; le voleur tient E → volée ; non-régression `T02*` et `T02c.MonterDescendre`.

**Trois questions** : *abus* — voler sans tenir : refusé ; policier qui prend une sportive : refusé. *Le perdant* (le voleur rattrapé) : le policier n'a pas une voiture plus rapide que la sienne en en prenant une garée. *Identité* — le vol de voiture reste le geste du voleur.

### Résultat 08.10 et 08.35 (04/12, 20 h 20, session Développement)

- Le serveur vérifie d'abord le camp, la portée et l'état, puis, pour une voiture garée, que le maintien de E a commencé sur **cette** voiture et a duré `duree_vol_voiture_s` (2 s) moins 0,2 s de marge réseau.
- Essais : `HotPoint.L02.VolVoiture` (règles pures) vert ; réseau `vol` (serveur dédié + 2 clients, 100 ms, 1 %) **VERT** : le policier n'a aucune invite sur la voiture civile, ne la prend pas en tenant E, son tricheur est refusé (« un policier ne prend que des voitures de police ») ; le tricheur voleur sans maintien est refusé ; le voleur voit « E (maintenir) — Voler la voiture », la barre se remplit, il est au volant après 2,37 s (2 s + réseau), la voiture n'est plus garée, la chaleur monte.
- Photos `Saved/Claude/TJ1/dedie_vol/ecran_1..4` regardées.
- **Non vérifié / à voir** : (1) sur les photos, la voiture garée (nouvel import des voitures « fidèles ») a des morceaux de tôle qui flottent au-dessus du toit : c'est le travail de l'atelier voitures-3d, signalé au chef ; (2) la photo au volant montre la voiture penchée à 62 km/h, alors que la sonde n'accélère pas : la cause est peut-être le policier posé à 1,2 m, dans la portière, au moment où la voiture se réveille. Pas encore mesuré.
- Non-régression : `T02c` (dont `T02c.Vol`, `MonterDescendre`) vert, `T06s` vert ; `T08a.ArrestationReseau` (ancien personnage) est rouge une fois sur deux **depuis le 30/11** (déjà vu avant ce travail) : essai fragile, à reprendre à part.

### Correction du 06/12 : la voiture qui part en vrille chez le voleur juste après le vol

- **Mesure** (réseau `vol` avec l'assiette, la vitesse et la hauteur de la voiture, chez le serveur et chez le conducteur, toutes les 0,5 s) : sur le serveur, la voiture reste posée (0°, 0 km/h, z 54). Chez le conducteur, 0,3 s après le passage au volant : z 1 056 cm, puis des sauts de plusieurs kilomètres et des tonneaux, sans jamais revenir.
- **Cause** : le serveur coupe la collision du corps du joueur du pack quand il monte, mais `bActorEnableCollision` n'est pas répliqué (`Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h:663`, `UPROPERTY()` sans `Replicated`). Chez le conducteur, le corps attaché au milieu de la voiture restait solide et la projetait. Le serveur, lui, n'envoie rien tant que sa voiture ne bouge pas (`HotPointVoiture.cpp`, « il n'envoie plus rien tant qu'elle ne bouge pas »), donc aucun recalage ne venait la ramener.
- **Une correction**, la même que l'ancien personnage (`AHotPointPersonnage::OnRep_VoitureActuelle`) : `UHotPointConduitePack::Voiture` passe en `ReplicatedUsing = OnRep_Voiture`, qui coupe ou rend la collision du corps sur chaque machine. `Voiture` arrive dans le même paquet que l'attache du corps, donc il n'y a aucun trou. Aucun chiffre de conduite n'est touché.
- **Après** : réseau `vol` VERT avec un contrôle de plus (au volant sans gaz, chez le conducteur : angle 0,0°, hauteur 0 cm, 0 km/h au pire sur 24 relevés, au lieu de 177°, 14 km et 11 480 km/h) ; photo `dedie_vol/ecran_4` regardée (voiture posée à plat, chaleur 10). Non-régression : réseau `voiture` (monter, rouler, freiner, descendre, remonter, sauter à 56 km/h) correct.

## (n) 08.19 banc 14 joueurs + 7 IA et 08.21 client tricheur des voitures — méthode (06/12, session Développement), écrite avant le code

**Ce qu'on veut savoir** (B10, B15) : à 14 joueurs, avec 7 policiers IA, la ville et ses voitures, est-ce que le serveur tient ses 30 mises à jour/s (15 ms de calcul en moyenne, 25 au pire, 6 Go au plus), est-ce que chaque joueur reste sous 64 ko/s, est-ce qu'aucun tir honnête n'est perdu, et de combien la voiture d'un conducteur s'écarte de celle du serveur.

**Méthode** (une seule mise en œuvre, celle des essais réseau déjà verts : serveur dédié lancé depuis l'éditeur, clients `-game` pilotés par une sonde Python, tout sur le PC du créateur) :
1. `Tools/joueur/banc_14.ps1` lance le serveur dédié (déroulé 14 « banc ») puis les clients un par un, toutes les 15 s, **tant qu'il reste 3 Go de mémoire libre** : le nombre de clients réels tenus par ce PC est lui-même une mesure (31 Go, 12 fils). Le client 1 a une vraie fenêtre de 1600 × 900 (images/s d'un joueur) ; les autres ont une fenêtre de 480 × 270 (même jeu, même réseau, moins de dessin). Chaque client a 100 ms de retard et 1 % de pertes, à l'aller et au retour. `net.RPC.Debug` est coupé partout (le journal fausserait la mesure).
2. **Serveur, déroulé 14** : dès 2 joueurs, les camps alternent (pairs : policiers ; impairs : voleurs recherchés). À t+20, **7 policiers IA** sont posés par le central (`UHotPointPolice::PoserPolicier`) près des voleurs : ils les cherchent, les repèrent et les poursuivent comme en partie. Chaque seconde, une ligne `BANC` : joueurs, IA, voitures (et en mouvement) ; **calcul du serveur** = durée de l'image moins l'attente (`FApp::GetDeltaTime() - FApp::GetIdleTime()`, `Core/Public/Misc/App.h:587-597`), moyenne et pire de la seconde ; mémoire utilisée ; **par joueur** : octets envoyés et reçus par seconde, retard, paquets perdus (`UNetConnection::OutBytesPerSecond`, `InBytesPerSecond`, `AvgLag`, `InPacketsLost`, `Engine/Classes/Engine/NetConnection.h:543-585`). Les tirs restent écrits un par un (lignes `TIR MODELE` : acceptés, refus).
3. **Clients** (sonde `controle_dedie_banc.py`), par numéro : un sur trois **tire** (vise le joueur le plus proche, un coup toutes les 0,5 s, se déplace) ; un sur trois **conduit** (monte dans la voiture la plus proche, roule en zigzag) ; un sur trois **marche** au hasard. Chaque seconde : images/s (moyenne et plus longue image), et pour le conducteur l'écart de sa voiture à celle du serveur (`GetMesuresRecalage` : recalages reçus, appliqués, plus grand écart de place et d'angle).
4. **Bilan** `bilan_banc.py` : seuils de B15 (serveur 15/25 ms, 6 Go ; < 64 ko/s par joueur ; client 1 ≥ 60 images/s au pire 1 %) ; **tir honnête perdu** = refus du serveur sur un tireur honnête (doit être 0) ; écart de voiture.
5. **Limite dite d'avance** : tout tourne sur un seul PC. Le processeur et la carte graphique sont partagés par 15 programmes, donc les images/s et le calcul du serveur sont **pessimistes** (un vrai serveur et de vrais joueurs ont chacun leur machine). La bande passante et les tirs perdus, eux, ne dépendent pas de ce partage. S'il tient moins de 14 clients, le bilan le dit et donne la mesure par joueur, qui s'additionne.

**08.21, client tricheur des voitures** (B14 : « le client n'envoie que ses touches ; une position envoyée par le client n'est jamais crue ») : le dernier client du banc triche, pendant le banc, avec quatre commandes ajoutées pour l'essai :
- monter dans une voiture **à 30 m** (`HotPoint.Voiture.TricheMonter`, la plus lointaine) : refusé (portée) ;
- **touches hors bornes** (`HotPoint.Voiture.TricheEntrees` : gaz 5, volant 9) : le serveur les ramène à 1 (`ServeurEntrees`), le note dans le journal et compte le refus ; la voiture n'accélère pas plus qu'avec gaz 1 ;
- **téléporter sa voiture** de 50 m chez lui (`HotPoint.Voiture.TricheTeleporter`) : la voiture du serveur ne bouge pas ; chez le tricheur, le recalage la ramène ;
- **20 demandes de monter par seconde** pendant 3 s : chacune revérifiée, aucune ne passe.
Vert si chaque triche est refusée et notée, et si la voiture du serveur ne suit jamais la position du tricheur.

### Résultat 08.21 et 08.19 (06/12, 11 h 45, session Développement)

**08.21, client tricheur des voitures : VERT** (banc `banc_14`, 100 ms, 1 %, `bilan_banc.py`) :
- monter à plus de 30 m : 61 demandes (1 + 60 en 3 s), 61 refus « trop loin de la voiture » par le serveur ;
- touches hors bornes (gaz 5, volant 9) : 60 envois sur 60 reçus, ramenés dans les bornes et notés (`BornerEntrees`, compteur `GetNbEntreesHorsBornes`, une ligne par seconde au plus ; une valeur illisible vaut « relâchée ») ;
- voiture téléportée de 50 m chez lui : sur le serveur, elle n'a jamais dépassé 0,1 m/s (142 relevés) ; chez le tricheur, le recalage l'a ramenée à 0 m en moins de 0,5 s.
- **Piège trouvé** : une commande lancée par la sonde Python s'exécute avec `GAllowActorScriptExecutionInEditor` (`Engine/Private/Actor.cpp`, `AActor::GetFunctionCallspace`) : un appel au serveur fait directement y reste local. La triche part donc à l'image suivante (`EnvoyerEntrees`), comme `TricheMonter`.
- En passant : la voiture volée repart bien sur le serveur (réseau `vol` avec gaz : 0 → 88 km/h en 3 s).

**08.19, banc 14 joueurs + 7 IA : PAS FINI, deux blocages mesurés :**
1. **Ce PC ne tient que 3 joueurs + le serveur** : un client lancé depuis l'éditeur (`UnrealEditor.exe -game`) prend 5,7 à 7,9 Go, même sans aucun dessin (`-nullrhi` : 7,5 Go). 31 Go en tout, donc 14 clients demanderaient environ 100 Go. **Il faut un client du jeu empaqueté** (cuit, sans l'éditeur, nettement plus léger). C'est une étape à part (empaquetage Win64 avec le moteur installé), à décider par le chef.
2. **Le tireur du banc n'a tiré aucune balle** : 28 commandes de tir en 22 s, aucun tir chez lui ni sur le serveur. La sonde de dispersion tire avec la même commande, donc la cause est dans le banc (arme pas encore prise, joueur visé, ou client sans dessin dont l'animation ne tourne pas). Non cherché : arrêt à 85 % de la fenêtre.
- **Mesures à 3 joueurs + 7 IA + 26 voitures** (fenêtre de 169 s à pleine charge, tout sur ce PC) : serveur 30,1 mises à jour/s, calcul moyen 16,6 ms, pire image 173 ms (seuils 15 et 25, **rouge**, mais le processeur est partagé avec 3 clients de 6 à 8 Go chacun, donc mesure pessimiste) ; mémoire du serveur 4,6 Go (serveur de l'éditeur) ; **réseau vers chaque joueur 16,4 ko/s en moyenne, 46 ko/s au pire (seuil 64, vert)** ; depuis chaque joueur 3,6 ko/s ; client 1 (fenêtre 1600 × 900) 85 images/s en moyenne, 52 la pire seconde.
- La ville n'a que **26 voitures** (la fiche en prévoit 96) : à reprendre avec la circulation.
- Outils : `Tools/joueur/banc_14.ps1` (lance tant qu'il reste 3 Go libres ; `-AvecImages`), `controle_dedie_banc.py`, `bilan_banc.py`, déroulé serveur 14 (ligne `BANC` chaque seconde), sonde `EcartVoitureDe`, `controle.ps1 -SansImage` et rôles `clientN`.

### (o) 08.19 avec un jeu empaqueté — vérifications et méthode (06/12, session Développement), écrites avant le code

**Ce que notre moteur installé permet** (vérifié dans les fichiers du moteur, `C:\Program Files\Epic Games\UE_5.8\Engine`) :
- C'est un moteur **installé** (`Engine/Build/InstalledBuild.txt`). Il ne contient que les binaires `UnrealEditor` et `UnrealGame` (`Engine/Binaries/Win64`, `Engine/Intermediate/Build/Win64`) : **aucun `UnrealServer`**. Un serveur dédié empaqueté (cible `Server`) demande le moteur compilé depuis son code source : c'est la chose n° 25, après l'accord du créateur (lien Epic-GitHub).
- Le jeu empaqueté lancé avec `-server` **ne devient pas** un serveur dédié : `IsRunningDedicatedServer()` renvoie toujours faux pour un jeu (`Engine/Source/Runtime/Core/Public/Misc/CoreMisc.h:148-162` : « An editor build can be launched with -server » ; `IsGameOnly()` → faux).
- **Donc** : le serveur du banc reste le serveur dédié lancé depuis l'éditeur (comme tous nos essais réseau ; 1,4 à 4,6 Go mesurés) ; **les clients sont le jeu empaqueté** (Development, Win64).

**Deuxième obstacle** : nos joueurs d'essai sont des sondes Python, et Python n'existe que dans l'éditeur (`PythonScriptPlugin`, module éditeur). Dans le jeu empaqueté, le joueur d'essai passe en C++ : `UHotPointBancJoueur` (sous-système du monde, actif seulement avec `-TJ1Banc=N` sur la ligne de commande). Il refait exactement la sonde du banc : tireur, conducteur, marcheur, tricheur (client 2), arme redemandée tant qu'elle n'est pas en main, images/s et écart de voiture chaque seconde, fin au fichier `fin_banc`. Les commandes de triche passent à l'image suivante, comme avant.

**Le tireur qui ne tirait pas** : `HotPoint.JoueurPack.Arme 0` était envoyée à l'arrivée, avant que le serveur ait donné le kit ; une demande pour une arme qu'on n'a pas est annulée (`DemandeEnAttente >= Nombre`). La sonde la redemande (t+6, 10, 14) ; le joueur d'essai en C++ fait pareil.

**Mesures** (les mêmes que (n)) : mémoire d'un client empaqueté sans image (`-nullrhi`) → combien tiennent sur ce PC (31 Go, moins le serveur et 3 Go de marge) ; banc au maximum possible ; si moins de 14, extrapolation écrite : la bande passante est par joueur et se mesure directement ; le calcul du serveur se prolonge par une droite sur 1, 2, 3… joueurs mesurés (B15 : 15 ms à 14), en le disant.

**Ville à 96 voitures pour le banc** : le déroulé 14 complète, au départ, les voitures garées jusqu'à 96 (`Data/` et la circulation inchangées ; garées le long des voitures déjà posées). Chiffres de conduite non touchés.

### Résultat des petits bancs (06/12, 12 h 25, session Développement : serveur dédié + 3 clients de l'éditeur + 7 IA, 100 ms, 1 %)
- **Tireur réparé** : 150 tirs tirés, 150 jugés par le serveur, **0 tir perdu**, 0 refusé (banc `banc_tireur`, 3e passage).
- Le 2e passage avait 1 refus « visée trop loin de celle que voit le serveur » : le robot tournait de 110° vers une nouvelle cible et tirait **dans la même image**, geste impossible à la main. Le robot (sonde Python et C++) attend maintenant 0,3 s après un changement de cible. Le bilan compte aussi ces refus (écrits en clair par le modèle d'arme), et ne compte plus un tir tiré moins d'1 s avant la fermeture du client (il n'a pas le temps d'arriver).
- **Ville à 96 voitures : cause mesurée.** Le relevé de chaque voiture (place, sol dessous, dernière place vue) donne : 20 copies jetées à 450-750 m de leur place dès la pose, toujours du même écart pour un même modèle, puis tombées sous la ville (z -360 à -680). Cause : la copie par `Template` recopie aussi la place **absolue** de la carrosserie physique de la voiture d'origine (un corps qui simule garde une place absolue), qui s'ajoute à la nouvelle place. Ces voitures qui tombent et se cognent faisaient monter le réseau (49 ko/s par joueur au lieu de 19) et le calcul du serveur.
- **Correction unique** : chaque voiture ajoutée est **fabriquée neuve** et réglée comme sa voisine garée (même voiture, même peinture, garée), comme les voitures rares. Une place n'est prise que si le sol est au même niveau (40 cm près) et que la boîte de la voiture n'y touche rien. Mesure : **96 voitures sur 96 présentes 10 s après la pose, aucune n'a bougé de plus de 9 cm** (`banc_voitures`). Aucun chiffre de conduite touché.
- Le tricheur (08.21) n'a pas fini son parcours dans les deux derniers passages (tenue de 100 s trop courte avec une ville pleine) ; 08.21 reste vert sur le banc du matin. À revoir dans le banc empaqueté.

### Version empaquetée (06/12, 16 h 30, session Développement)
- **Fabriquée** : Development Win64, carte `L_VilleNeuve`, dans `Saved/Claude/TJ1/empaquete/jeu` (jeu 340 Mo + paquet 349 Mo). La cuisson (15 311 paquets, 36 min) a fini à 13 h 04, mais le programme de cuisson est resté **bloqué 3 h à sa fermeture** sans calculer (0 s de processeur) : arrêté à la main, puis mise en paquet seule (`-skipcook`, 1 min, réussie). Si cela revient : surveiller la ligne « LogCook: Display: Done! » et arrêter le programme après.
- **Mémoire d'un client empaqueté sans image** (`-nullrhi -nosound`, ville chargée, seul) : **2,0 Go** (privé 2 021 Mo sans voitures construites ; **2 161 Mo** une fois les tableaux de conduite embarqués et les voitures construites). Le serveur de l'éditeur avec 96 voitures : 7,9 Go. Ce PC : 31,6 Go. Calcul : 31,6 − 7,9 (serveur) − 3 (Windows) − 3 (marge) = 17,7 Go, soit **8 clients empaquetés au plus** (le client 1 de l'éditeur en prend ~5 ; on le garde pour la sonde Python) : à mesurer pour de vrai dans le banc, la mémoire d'un client grossit avec les autres joueurs. **14 ne tiennent pas sur ce PC** : banc au maximum, puis extrapolation.
- **Défaut trouvé par la version empaquetée** : les deux tableaux de la conduite V2 (`Plugins/DriftVehicleKit/DVK_CarPresets.csv`, `DVK_CarGeometry.csv`) n'étaient pas copiés dans le paquet : « ne se lit pas », **aucune voiture ne se construisait dans le jeu empaqueté**. Correction : `HotPoint.Build.cs` les déclare comme fichiers à embarquer (`RuntimeDependencies`, `StagedFileType.UFS`, modèle du moteur `Engine/Plugins/Compression/OodleNetwork/Source/OodleNetworkHandlerComponent.Build.cs:36`). Aucun chiffre de conduite touché.
- **1er banc empaqueté (16 h 45) : ROUGE, cause mesurée.** (1) Mémoire : serveur 7,8 Go, **client 1 de l'éditeur avec image 8,8 Go**, clients empaquetés 2,3 et 1,9 Go ; le script a arrêté les lancements à 1 Go libre avant le client 4. (2) Les 2 clients empaquetés se connectent (« Welcomed by server ») mais n'ont **jamais de personnage** : leur journal dit `BP_RPG_PlayerController` et `BP_RPG_Character` introuvables (« Unresolved Archetype GUID »). Le mode de jeu du pack est choisi par l'adresse du serveur (`?game=`), la carte ne le cite pas, donc la cuisson ne l'a pas pris. **Correction unique** : `Config/DefaultGame.ini` fait toujours cuire `/Game/RPG_Engine/World/Blueprints/Gamemode` (ses manettes et son personnage viennent par référence) et `/Game/RPG_Engine/HotPoint`. Puis recuisson.
- **2e banc empaqueté (17 h 23 ; serveur de l'éditeur + 5 clients empaquetés sans image, option `banc_14.ps1 -ToutEmpaquete` ; 96 voitures, 9 policiers IA, 100 ms, 1 %)** : les 5 clients arrivent et ont leur personnage. **Un client empaqueté connecté prend 2,9 Go** (2,2 Go seul) ; le serveur de l'éditeur 7,9 Go. Le script s'arrête à 2 Go libres avant le 6e client : **5 clients au plus sur ce PC.**
  - **08.21 tricheur des voitures : VERT dans le jeu empaqueté** (61/61 montées lointaines refusées, 60/60 touches hors bornes ramenées, voiture téléportée ignorée par le serveur, ramenée chez le tricheur).
  - Serveur à 5 joueurs : calcul moyen **22,9 ms** par image (seuil 15), pire 140 ms, 30,4 mises à jour/s (voulu 30). Réseau vers chaque joueur **56 ko/s** en moyenne, 88 au pire (seuil 64). Clients : 30 images/s (bridés à 30), un à-coup de 400 ms au chargement.
  - **Tireur 0 tir, conducteur jamais au volant.** Cause du tireur à moitié mesurée : les tables des armes (`/Game/Armes/Donnees`) n'étaient pas cuites (pas d'arme), mais il n'a même pas « envoyé » de tir, donc il n'a pas trouvé de cible. Relevé des 5 journaux : 141 fichiers chargés par leur chemin manquaient (armes, indices, menotté à genoux, carte, ciel, meubles de l'armurerie, pas et mains sur le béton). **Correction unique** : `DefaultGame.ini` les fait tous cuire. **Mesure ajoutée** (sans correction) : le tireur écrit toutes les 5 s combien de personnages il voit et sa cible, le conducteur la voiture libre la plus proche et sa place.
  - **Extrapolation à 14 joueurs** (ce PC ne tient pas 14 clients : 7,9 + 14 × 2,9 = 48 Go pour 31,6 Go) : le réseau monte avec le nombre de joueurs vus (chaque joueur reçoit les autres) : 19 ko/s à 3, 56 ko/s à 5 avec la ville pleine, soit environ 10 ko/s par joueur vu ; à 14 joueurs plus 7 IA réunis au même endroit, **environ 140 ko/s par joueur, au-dessus du seuil de 64** si tout le monde se voit. Dans une partie réelle, les joueurs sont répartis sur 1,5 km² et la portée de réplication en coupe une partie. Calcul du serveur : 16,8 ms à 3 joueurs, 22,9 ms à 5, soit environ 3 ms par joueur ; **à 14 : environ 50 ms, 3 fois le seuil de 15**, mais pour un serveur lancé depuis l'éditeur (plus lourd que le serveur final compilé à part, impossible avec ce moteur installé). **Conclusion : le budget du serveur et du réseau à 14 n'est pas tenu en l'état** ; les leviers sont la portée et la fréquence de réplication des voitures garées et des personnages lointains (à faire dans une fiche à part, après le banc complet).

## (p) Budget réseau à 14 joueurs (06/12, session Développement, décision du chef : avant les écrans 07.x)

**But** : extrapolation à 14 joueurs + 7 IA **sous 64 ko/s par joueur et sous 15 ms de calcul serveur**, sans perdre un tir honnête ni dégrader l'écart des voitures conduites ; sinon dire honnêtement ce qui manque. Aucun chiffre de conduite.

**Point de départ mesuré (2e banc empaqueté, 5 clients)** : 56 ko/s par joueur, 22,9 ms serveur. Ce que fait le code aujourd'hui (lu dans `HotPointVoiture.cpp:363-367`) : chaque voiture, **même garée et immobile**, est répliquée à chaque joueur **jusqu'à 1 000 m** (la ville fait ~1,2 km de côté : toutes les voitures pour tout le monde), à la fréquence par défaut d'un acteur (100 examens/s, `Actor.h:905`), sans jamais dormir ; 96 voitures × 5 joueurs. Les voitures de circulation, elles, sont déjà bornées (340 m, 10 Hz : `HotPointVoitureCirculation.cpp:37-39`), comme les civils et les indices.

**Ce que font les jeux de référence** : *GTA Online* ne fait exister chez un joueur que les véhicules proches de lui (« population » autour du joueur, réplication par proximité), et un véhicule garé n'émet rien tant que personne n'y touche ; *Hunt* borne la distance de réplication des joueurs à la portée utile des armes et baisse la fréquence des lointains ; *Fortnite* (moteur Unreal) endort les acteurs qui ne changent pas (dormance) et pousse le réseau par la grille de réplication. Méthode commune : **ne rien envoyer de ce qui ne bouge pas, rien de ce qui est trop loin pour compter, et moins souvent ce qui est loin.**

**Leviers, dans l'ordre (un par passage de banc, mesuré avant/après : ko/s par joueur, ms serveur, tirs perdus 0, écart des voitures conduites)** :
1. **Voitures garées en sommeil réseau** : une voiture sans conducteur dont le corps physique dort depuis 2 s passe en `DORM_DormantAll` (`Actor.h:3174`, `SetNetDormancy`) ; elle se réveille (`DORM_Awake`) dès que son corps se réveille (choc, tir, poussée) ou qu'on y monte. Décidé par le serveur ; une voiture réveillée envoie son dernier état. Abus possible : aucun (le client ne commande rien) ; perdant : rien de visible, la voiture est déjà immobile chez lui.
2. **Distance bornée** (`SetNetCullDistanceSquared`, `Actor.h:4648`) : voitures 1 000 m → valeur choisie d'après la portée utile (vue d'une poursuite, portée des armes), personnages et IA idem ; chiffres dans `Data/` et dans cette fiche après mesure.
3. **Moins souvent pour ce qui est loin** : fréquence de base des voitures et personnages bornée (`SetNetUpdateFrequency`, `Actor.h:4624`, minimum `SetMinNetUpdateFrequency`, `Actor.h:4636`) et fréquence adaptative du moteur (`net.UseAdaptiveNetUpdateFrequency`, `NetDriver.cpp:523`).
4. **Iris ou grille de réplication** : les deux existent dans ce moteur installé (module `Engine/Source/Runtime/Net/Iris`, extension `Engine/Plugins/Runtime/ReplicationGraph`). Ils changent tout le système de réplication (notre pilote réseau `UHotPointPiloteReseau` hérite de `UIpNetDriver`, les portes « - Server » du pack, les essais réseau) : **seulement si les leviers 1 à 3 ne suffisent pas**, avec une fiche à part.

**Mesures (06/12, banc empaqueté, serveur de l'éditeur + 5 clients empaquetés sans image, 96 voitures, 9 policiers IA, 100 ms, 1 %, 180 s à pleine charge)** :

| Passage | Réseau vers chaque joueur (moy. / pire) | Calcul serveur (moy. / pire) | Tirs perdus | 08.21 |
|---|---|---|---|---|
| Avant (`SommeilVoitures 0`) | 57,5 / 83,0 ko/s | 23,7 / 143 ms | 0 sur 150 | vert |
| Levier 1 (sommeil des voitures) | 53,7 / 87,7 ko/s | 23,0 / 139 ms | 2 refus sur 150 (1 passage) | vert |
| Levier 1, 2e passage (relevé par classe) | 55,9 / 86,1 ko/s | 22,3 ms | 0 sur 150 | vert |
| Levier 1 + 3 (fréquence par classe, `Data/BudgetReseau.csv`) | 53,4 / 86,0 ko/s | 21,8 / 138 ms | 0 sur 150 | vert |

- **Levier 1 fonctionne** (relevé du serveur à pleine charge : **94 voitures sur 96 endormies**), mais le gain est faible (~5 %) : le décor (objectifs, articles, caméras, employés, distributeurs, commerces, lieux : ~240 acteurs) **dormait déjà**. Gardé : il ne coûte rien et compte quand les joueurs sont répartis dans la ville.
- **Levier 3** (joueurs 30 envois/s, policiers IA 20, armes accrochées 5) : gain faible aussi (~4 %, ~2 % du calcul). Gardé, mêmes raisons.
- Les 2 refus du passage « levier 1 » : « REFUSÉ par le tir de la base » (le tir du pack), absents des 3 autres passages ; à surveiller, pas lié aux voitures (aucun tir sur une voiture dans ce banc).
- **Conclusion provisoire** : ce qui coûte n'est ni le décor ni la fréquence des personnages. Prochaine mesure : les messages (RPC) envoyés par le serveur, un par un avec leur taille (`net.RPC.Debug 1`, `NetDriver.cpp:3470`), car ni le sommeil ni la fréquence ne les touchent.
- **Conducteur du banc jamais au volant** (non vérifié, pas un défaut du jeu prouvé) : à 2 m d'une voiture libre, E tenu, le serveur ne reçoit aucune demande. Les bancs de l'éditeur (3 clients) n'avaient jamais eu de conducteur. Les écarts des voitures conduites ne sont donc **pas mesurés** dans ces bancs.

**Cause mesurée et correction (06/12, 18 h 45)** :
- Messages (RPC) mesurés un par un (`net.RPC.Debug 1`) : **~0,5 ko/s par joueur en tout** (surtout `MulticastChoc` des voitures) : pas la cause.
- **Octets réellement envoyés par classe** (nouveau canal d'acteur compteur `UHotPointCanalActeur`, seulement avec `banc_14.ps1 -MesureCanaux`, `UChannel::SendBunch` virtuelle, `Channel.h:159`) : **les voitures font 86 % du réseau** (37 ko/s par joueur), les joueurs 10 %, tout le reste ~4 %. Voiture par voiture : **chacune ~0,5 ko/s par joueur, même « endormie »**, sans aucune réouverture de canal. Cause : le corps physique d'une voiture garée tremble de quelques millimètres ; sa place répliquée change à chaque image du serveur, donc elle part à chaque image, et le moteur ne peut pas finir de l'endormir.
- **Correction unique (complète le levier 1)** : une voiture qui s'endort cesse aussi d'envoyer sa place (`SetReplicatingMovement(false)`) ; réveillée (mouvement, montée, changement), elle la renvoie aussitôt. Les copies des joueurs restent où elles sont, immobiles.

| Passage | Réseau vers chaque joueur (moy. / pire) | Calcul serveur (moy. / pire) | Tirs perdus | 08.21 |
|---|---|---|---|---|
| Avant | 57,5 / 83,0 ko/s | 23,7 / 143 ms | 0 / 150 | vert |
| **Levier 1 corrigé + levier 3** | **7,8 / 56,4 ko/s** | 20,2 / 138 ms | 1 / 150 (« chargeur vide », voir plus bas) | vert |

Relevé du serveur après correction : voitures 2,0 ko/s par joueur (les seules éveillées : celles qu'on conduit ou pousse, ~0,6 chacune), joueurs 4,2, circulation 0,6, civils 0,2, policiers IA 0,1.

**Extrapolation à 14 joueurs + 7 IA** (chacun reçoit les autres) : personnages ~0,85 ko/s par joueur vu × 13 = 11 ; IA ~0,1 ; voitures conduites ~0,6 × 14 = 8,4 ; circulation et civils ~1 ; messages ~1,5 ; **≈ 22 ko/s par joueur, sous le seuil de 64** même si tout le monde se voit. **Réseau : tenu.**

**Calcul du serveur : non tenu** (20 ms à 5 joueurs pour un seuil de 15). Le réseau n'en était qu'une petite part (−3,5 ms). Le reste, à mesurer : la physique des 96 voitures (un corps qui simule même garé, roues du pack) et les 14 personnages ; serveur lancé depuis l'éditeur (plus lourd que le serveur final). Prochain levier : relevé du temps du serveur par système (`stat` du moteur), puis sommeil physique des voitures garées.

**Défaut à part (pas lié au réseau)** : 1 tir sur 150 refusé « chargeur vide » (`REGISTRE ... raison 5`, chargeur 0, réserve 30) : le client a tiré alors que le serveur le voyait au bout de son chargeur (autour du rechargement). Vu 1 fois sur 6 bancs (2 fois dans un autre). À reprendre : accord client/serveur sur le chargeur au moment du rechargement.

### (p) Calcul du serveur à 14 (06/12, 19 h 30, session Développement, demande du chef)

**Méthode** : d'abord mesurer ce qui coûte, puis un levier à la fois, mesuré au banc à 5 clients empaquetés (mêmes réglages que plus haut). Le serveur du banc écrit, 150 s après la pose, le temps moyen de chaque système sur 300 images (`stat dumpave -num=300`, `StatsCommand.cpp:1955`) ; `Tools/joueur/calcul_serveur.py banc_a banc_b` en tire la répartition. Écart d'un banc à l'autre sans rien changer : environ ±10 %.

**Répartition mesurée avant les leviers** (5 joueurs, 7 policiers IA, 96 voitures ; ms par image du fil du jeu, sur 19,3) :

| Poste | ms | Cause |
|---|---|---|
| Squelettes des 5 joueurs (CharacterMesh0 + Body) | 5,1 | le serveur calculait chaque os à chaque image, sans rien dessiner |
| Physique Chaos | 4,9 | dont 2,7 ms de rayons de roues : 720 par image, les ~90 voitures garées jamais endormies |
| Avant physique (déplacements des IA et civils, portes de garage animées…) | 2,9 | réparti |
| Réception (ServerMove des joueurs) | 2,4 | ~0,45 ms par mouvement reçu, dont les chevauchements de la sphère de minicarte du pack |
| Envoi (réplication) | 1,3 | |
| Sous-systèmes | 0,9 | |

**Part du serveur lancé depuis l'éditeur** : aucune tâche de l'éditeur dans le relevé du fil du jeu (rien au-dessus de 0,02 ms). Ce qui reste invisible (code compilé avec les données de l'éditeur) ne se mesure pas sans un serveur compilé à part, impossible avec ce moteur installé : non mesuré, probablement faible pour le calcul (l'écart porte surtout sur la mémoire : 7,9 Go).

**Leviers** (un à la fois, chacun mesuré ; tous seulement sur le serveur ; interrupteurs pour l'avant/après) :

1. **Voitures garées endormies aussi pour la physique** (`HotPoint.Serveur.SommeilPhysique`) : une voiture endormie pour le réseau (calme 2 s, sans conducteur) endort son corps (`EObjectStateType::Sleeping`) et son pas de conduite s'arrête (plus de rayons de roues). Cause trouvée en route : le frein à main serré de toute voiture garée (`HotPointVoiture.cpp`, constructeur) comptait comme une touche et réveillait le corps à chaque pas (et les forces des ressorts réveillent un corps : `SingleParticlePhysicsProxy.h:245`) ; le frein à main seul ne réveille plus. Un choc, un tir, une poussée la réveillent (Chaos), une touche de conduite aussi. Abus : aucun (le joueur ne commande rien) ; perdant : rien de visible.
2. **Squelettes du serveur dédié seulement pendant un montage** (`HotPoint.Serveur.AnimSansImage`, `OnlyTickMontagesAndRefreshBonesWhenPlayingMontages`, `SkinnedMeshComponent.h:107`) : les tirs se jugent sur les capsules et la sphère de tête placée d'après la capsule (`Weapons/HotPointTete.cpp:66`), pas sur les os ; pendant un coup, un rechargement ou une arrestation (montages), les os et les avis d'animation restent justes. Serveur dédié seulement (l'hôte d'une partie en écoute dessine).
3. **Sphère de minicarte du pack éteinte sur le serveur dédié** (`HotPoint.Serveur.SansMinicarte`) : `MapActorsCollector` ne sert que l'écran de minicarte du joueur (interface « Get World Map Actors Collector »).

| Banc (5 joueurs sauf mention) | Calcul moyen | Physique | Squelettes | Réception | Tirs perdus | Réseau moyen / pire |
|---|---|---|---|---|---|---|
| Avant (réseau corrigé) | 19,7 ms | 4,9 | 5,1 | 2,4 | 0 / 150 | 9,0 / 51,8 ko/s |
| + levier 1 | 16,1 ms | 1,4 | 5,7 | 2,3 | 0 / 150 | 7,8 / 51,5 |
| + levier 2 | 10,1 ms | 1,6 | 0,2 | 1,7 | 0 / 150 | 6,8 / 56,7 |
| + levier 2, **3 joueurs** | 7,9 ms | 1,4 | — | 0,9 | 0 / 150 | — |
| + levier 3 | **9,5 ms** | 1,6 | — | 1,2 | 0 / 150 | 7,5 / 52,5 |

Les contrôles des voitures (monter trop loin, touches hors bornes, téléportation, tricheur ramené) restent verts à chaque banc.

**Extrapolation à 14** (droite sur 3 et 5 joueurs, même code) : environ 1,1 ms par joueur avant le levier 3, ~1 ms après ; **à 14 : environ 18 ms, pour un seuil de 15 : non tenu, mais 50 → 18 ms**. Ce qui grandit avec les joueurs : réception des mouvements (~0,25 ms par joueur), envoi (~0,2), déplacements et sous-systèmes. Attention : les clients du banc sont plafonnés à 30 images/s ; un vrai joueur à 60 images/s envoie jusqu'à 60 mouvements/s (réglage du moteur `ClientNetSendMoveDeltaTime` = 1/60) : la réception pourrait doubler.

**Ce qui manque, honnêtement** : 3 à 4 ms à 14 joueurs. Leviers possibles, non faits (chacun touche le ressenti du joueur à pied ou demande un essai à part) : fréquence d'envoi des mouvements des joueurs (`ClientNetSendMoveDeltaTime` 1/60 → 1/30, comme beaucoup de jeux de tir à 30 Hz côté serveur ; à faire juger par une note du créateur à pied) ; portes de garage animées sur le serveur (0,6 ms, 8 portes) ; un serveur compilé à part (moteur compilé depuis ses sources) pour savoir ce que coûte vraiment l'éditeur.

### (p) Conducteur du banc jamais au volant : cause et correction (06/12, 20 h 30)

**Mesure** (serveur + un client de l'éditeur avec le joueur d'essai conducteur, `-TJ1Banc=4` ; places écrites des deux côtés) :
1. Chez le joueur, la voiture libre est à 2 m, l'invite « Voler » se remplit, la demande part ; le serveur refuse « trop loin de la voiture » : **chez lui la voiture est à 16 m**. La voiture avait bougé sur le serveur avant l'arrivée du joueur, puis s'était endormie pour le réseau **sans sa place** (levier 1 du budget réseau, midi) : un joueur arrivé après la voyait à sa place de la carte. **Défaut du jeu, introduit par le levier 1**, pas seulement du banc (même chose pour une voiture revue après avoir été perdue de vue).
2. Dans le banc empaqueté, le conducteur visait la voiture du tricheur : chez un joueur, le contrôleur d'une voiture conduite par un autre joueur du pack n'existe pas (non répliqué) ; le serveur refusait « la voiture a déjà un conducteur ». **Le jeu avait le même trou** : l'invite « Voler la voiture » s'affichait sur une voiture déjà prise.

**Corrections** :
1. La place reste envoyée quand la voiture dort. Mesure suivante : chaque voiture endormie envoyait encore ~0,6 ko/s : en `PredictiveInterpolation`, le mouvement répliqué porte le numéro du pas de physique du serveur (`ActorReplication.cpp:448-458`), changé à chaque pas, donc jamais « inchangé » : **la vraie cause du « tremblement » du midi**. Endormie, la voiture passe en mode `Default` (état du corps endormi, fixe : le sommeil réseau s'achève) ; réveillée, elle reprend `PredictiveInterpolation` (réglage du serveur seul, `Actor.h:919`). Mesuré : 93 voitures endormies, 93 corps endormis, vitesse nulle.
2. `PeutMonter` (et le joueur d'essai) lisent aussi le conducteur par le composant de conduite répliqué (`JoueurAuVolant`).

| Banc 5 joueurs | Réseau moyen / pire | Voitures (part) | Calcul | Tirs perdus | Conducteur |
|---|---|---|---|---|---|
| Place coupée (midi) | 7,5 / 52,5 ko/s | — | 9,5 ms | 0 / 150 | jamais au volant |
| Place gardée, mode inchangé | 53,5 / 79,2 | 40,8 ko/s (46 %) | 11,1 ms | 0 / 150 | — |
| **Place gardée + mode Default endormie** | **7,7 / 54,4** | 2,4 ko/s (22 %) | **10,4 ms** | 0 / 150 | **au volant ; écart moyen 9,7 cm, au pire 64 cm** |

Vérifié : le conducteur monte (client de l'éditeur, t+11 s, et client empaqueté). **Non vérifié** : la correction 2 chez un client empaqueté (le paquet date d'avant ; à la prochaine mise en paquet) ; l'écart au pire de 64 cm et 62° est celui des virages du banc, à comparer au banc de l'éditeur (T02t).

## `08.1` carte remise au vert (06/12, 23 h 30, session Développement)

- `TM3.Casse.Ville` **VERT** : BLOC (`SM_VN_Mob_Bloc` effacé à la reconstruction 35e0672b4) et ARBRE_PEUPLIER (plus posé par la ville des 8 images) retirés de `Data/VilleNeuve/Cassables.csv`. Les 8 TM3.Casse sont verts.
- `T02p.Plat.30` **instable : cause à moitié trouvée, pas corrigée.** 1 vert, 1 rouge. Rouge : « civil percuté » avec un écart de côté de **128 cm** (au plus 60), lacet 5 °/s, 96 % de la vitesse gardée. Vert : écart 0, lacet 0, 99 % : **la voiture n'a pas touché le civil du tout**. C'est donc un vrai défaut du jeu : quand le contact a lieu, le civil pousse la voiture de côté. Ce n'est pas un défaut de l'essai.
- **Écarté en lisant** :
  - la capsule du civil ignore Vehicle et PhysicsBody (`HotPointCivil.cpp` l.54-55) ;
  - les profils Pawn et CharacterMesh ignorent Visibility (`BaseEngine.ini` l.3110-3112), donc les sondes des roues (`HotPointVoiture.cpp` l.252, canal Visibility) ne voient pas le civil ;
  - le civil ne porte aucun objet qui bloque ;
  - la foule ne donne aucune poussée.
- **Suite (mesure)** : dans l'étape « civil percuté », journaliser à chaque image Y et le cap de la voiture, la place et la vitesse du civil, et les coups (`OnComponentHit`) du corps de la voiture avec le nom du composant touché. Relancer jusqu'à un rouge, puis faire une seule correction.
- **07/12 — `T02p.Plat.30` : cause trouvée par la mesure, corrigée, VERT 3/3.**
  - **Mesure** : le journal des chocs du passage rouge montre « CHOC contre HotPointCivil_8 », un contact sur le dessus du capot qui pousse la voiture vers le bas, puis un rebond sur le sol à Y = −128 cm.
  - **Cause** : le civil tué passe en « poupée de chiffon » (`UHotPointBlessure::PasserEnPoupee`) avec le profil `Ragdoll`. Ce profil est un corps physique qui bloque les voitures (`BaseEngine.ini` l.3118). La poupée n'est qu'un affichage : le serveur dédié n'en crée pas. Elle poussait donc la voiture **chez le joueur seulement**, ce qui créait aussi un écart avec le serveur.
  - **Correction unique** : la poupée ignore le canal Vehicle (GAME_DESIGN §6 : un corps ne bloque jamais une voiture).
  - **Instabilité** : elle venait de ce que le civil n'est pas toujours touché.
  - **Résultat** (`Saved/Claude/J2_0712/plat30_1..3`) : 3 verts. Au 3e passage, le civil est vraiment tué : 99 % de la vitesse gardée, lacet 0, écart 0 cm, aucun choc avec le corps.
  - Non vérifié : à l'œil, la poupée peut traverser le capot au lieu de rouler dessus.


## (s) J2, `08.2` — points d'apparition et intérieur du commissariat : méthode (07/12, session Développement ; code pas commencé)

- **Ce qui existe** (lu le 07/12) : les règles tirent déjà le point (`UHotPointReapparitionPartie` : voleur au hasard à plus de 150 m des forces et 200 m du lieu de perte ; policier au commissariat après 10 s) parmi les acteurs étiquetés `HotPoint.Reapparition.Voleur` / `.Police` ou les `APlayerStart` `Voleur` / `Police`. **La Ville Neuve n'en a aucun** : le joueur revient au départ (vu le 07/12, essai des vies). Le commissariat : `BAT_0938` (`Batiments_VilleNeuve.csv`), centre (-139,4 ; 346,0), 30 × 20 m, 4 niveaux, porte (-149,45 ; 346,0) côté ouest ; cour ouverte de 30 × 12 m au nord (`COMMISSARIAT_1_COUR`, -143,4 ; 376,0). Intérieur : non vérifié (coque probable).
- **Méthode** (repères : *Hunt* et *Warzone*, points tirés loin du danger ; *Rainbow Six Siege* et *Payday 2*, plusieurs sorties contre le campement) :
  1. **Points en données, pas dans la carte** : `Data/VilleNeuve/PointsApparition.csv` (`Name,type,x_m,y_m,z_m,lacet_deg,quartier`), types `VOLEUR_DEPART` (≥ 14), `VOLEUR_REAPPARITION` (≥ 40), `POLICE_COMMISSARIAT` (7, à l'intérieur), `SORTIE_COMMISSARIAT` (3). Un service du monde, côté serveur seulement, pose au départ un acteur invisible étiqueté par point (sol trouvé par un tir de rayon vers le bas ; point refusé et écrit au journal s'il tombe dans un bâtiment ou à moins de 60 m du bord). Raison : aucun `.umap` à modifier (quota LFS ; le PC d'Ibrahim les reçoit par Git) ; les règles existantes les lisent sans changement.
  2. **Points voleurs** : tirés par un script Python depuis le plan des routes (`Graphe_VilleNeuve.json`) : sur les trottoirs, répartis par quartier, ≥ 25 m l'un de l'autre.
  3. **Commissariat** : salle de réapparition au rez-de-chaussée, hors de vue de la rue ; **3 sorties sur 3 rues différentes** : porte ouest (existante), la cour nord, une porte de service sur la 3e rue (à choisir d'après les rues qui bordent `BAT_0938`). Construite dans l'éditeur ouvert par le MCP (règle du créateur, 29/11) avec la méthode des intérieurs (`TASKS/TM3i`) ; la carte reste en local tant que le quota LFS est dépassé.
- **Essais prévus** : `HotPoint.Monde.Apparition` (tous les points au sol, hors bâtiment, ≥ 60 m du bord ; 100 tirages avec les distances de `Partie.csv` ; depuis chaque point police, un chemin vers chacune des 3 sorties ; aucun point police vu depuis le trottoir) ; réseau serveur dédié + 2 clients 100 ms / 1 % : un policier mis à terre réapparaît à l'intérieur après 10 s, un voleur à plus de 150 m, vus pareil par les deux clients ; capture de la carte des points.
- **Trois questions** : abus : camper le commissariat ne marche pas (3 sorties, salle hors de vue) ; un voleur ne peut pas choisir où revenir (tirage du serveur) ; perdant : il revient loin du danger ; identité : la police a sa maison, le voleur se fond dans la ville.
- **Fait en partie (07/12, 19 h 50)** : `Data/VilleNeuve/PointsApparition.csv` (226 voleurs, 24 départs, 8 police) écrit par `Tools/ville_neuve/points_apparition.py` ; `UHotPointPointsApparition` (`Source/HotPoint/Partie/HotPointPointsApparition.h/.cpp`) les pose sur le serveur ; commande `HotPoint.Monde.Apparition`. Sol comparé à celui de la chaussée voisine (la ville a du relief) : 48 voleurs refusés à raison (talus, objets) ; **183 points de réapparition et 19 départs posés**. Police : **provisoire dans la cour** (`PROVISOIRE_COUR`) ; nouvelle disposition en 2 rangs de 4 **pas encore relancée** (l'ancienne : 6 posés sur 8).
- **Reste de 08.2** : salle intérieure et 3 sorties (éditeur ouvert, MCP) ; essai `HotPoint.Monde.Apparition` automatique.

- **Reprise de l'intérieur (08/12)** : `find_actors` (SceneTools) sur la boîte x −15600…−12300, y 33400…38300 rend ~110 acteurs sans nom lisible (`Actor_UAID_…`) : pour trouver le commissariat, filtrer par bornes serrées (30×20 m autour de (−13940, 34600) uu) puis lire le maillage de chaque acteur ; vérifier s'il est creux avant de percer les 3 sorties. Rien modifié dans la carte.

## (t) J2, `08.2` — intérieur du commissariat et ses 3 sorties : plan écrit (09/12, session Développement, avant l'éditeur)

- **Correction de (s)** : le commissariat `BAT_0938` n'est bordé que par **deux** rues (`FAUBOURG_GARE_001` côté x ≈ −165 m, `FAUBOURG_GARE_000` côté x ≈ −103 m) : « 3 sorties sur 3 rues » est impossible. **Décision** : 3 sorties sur **3 faces différentes** (deux rues et la cour). Le campement reste vaincu : aucune position dehors ne voit deux sorties à la fois (les faces −x et +x sont dos à dos, 20 m de bâtiment entre elles ; la cour est fermée sur la face +y).
- **Repères (monde, mètres ; X = axe x d'Unreal)** : bâtiment x −149,4 … −129,4 (20 m), y 331 … 361 (30 m) ; rez-de-chaussée 3,0 m sous plafond (`Interieurs.csv`, ligne `COMMISSARIAT`).
- **Plan du rez-de-chaussée** (tailles de la méthode des intérieurs : passages 2 m, plafond 3,0 m) :
  1. **Accueil** (x −149,4 … −142) derrière la porte principale (−149,45 ; 346), comptoir en travers ;
  2. **mur intérieur** à x = −142, percé d'**une** porte de 2 m **décalée** (y 333 … 335) : aucune ligne droite de la rue à la salle (chicane) ;
  3. **salle de réapparition** x −142 … −133, y 337 … 353 (9 × 16 m) : les 8 points police en 2 rangs de 4 (x −139 et −136 ; y 340,5 / 344,5 / 348,5 / 352), tournés vers la sortie de service ;
  4. **couloir est** x −133 … −129,4 menant à la **porte de service** (face +x, centre y 338, 2 m), vers `FAUBOURG_GARE_000` ;
  5. **couloir nord** y 353 … 361 menant à la **porte de la cour** (face +y, centre x −137, 2 m), vers la cour et la rue par la cour.
- **Construction** (éditeur ouvert, MCP, règle du créateur du 29/11), dans cet ordre : (a) lire le maillage de `BAT_0938` (bornes serrées autour de (−13940 ; 34600) uu) : coque creuse ou pleine ; (b) si pleine ou sans sol : plancher et murs intérieurs en pièces du kit des intérieurs (`TASKS/TM3i`), sinon murs seuls ; (c) percer les 2 nouvelles portes : lignes ajoutées à `Data/Interieurs/Ouvertures.csv` (une seule source, comme les autres lieux) et application par l'outil de la carte ; (d) éclairage néon froid (style « béton et néon », `STYLE.md`) ; (e) sauvegarde de la carte, qui reste locale (quota LFS).
- **Points** : `Tools/ville_neuve/points_apparition.py` place les 8 `POLICE_COMMISSARIAT` dans la salle (quartier `COMMISSARIAT_SALLE`, fin de `PROVISOIRE_COUR`) et ajoute 3 lignes `SORTIE_COMMISSARIAT` ; CSV régénéré.
- **Essais** : `HotPoint.Monde.Apparition` (8 points police posés, au sol, dedans) ; ajout à l'essai : depuis chaque point police, un balayage de capsule libre jusqu'à chacune des 3 sorties en passant par les portes (chemin à angles droits) et **aucun** tir de rayon dégagé entre un point du trottoir face à chaque porte et un point police ; réseau serveur dédié + 2 clients (port 17777) : policier abattu revenu dans la salle après 10 s ; captures : la salle, chaque sortie vue de dehors.
- **Trois questions** : abus : un voleur qui attend à la porte principale ne voit pas la salle (chicane) et les policiers sortent par l'une des deux autres ; perdant (policier) : il revient à l'abri et choisit sa sortie ; identité : la police a sa maison, propre et lisible.
- **Constat dans l'éditeur (09/12, 23 h 30, MCP, rien modifié)** : la Ville Neuve n'a pas d'acteur par bâtiment : les bâtiments sont fondus dans de grands maillages par quartier (`VN_Batiments_11`, `VN_Batiments_12`, façades `VN_Fac_Kit`, ~60 m et plus chacun). Tirs de rayon : façades du commissariat touchées de dehors à x −14940 et −12940 uu, y 36100 uu, toit à 13,3 m, rue à 0,1 m ; **depuis l'intérieur, rien n'est touché** (collision pleine, pas de mur intérieur ni de plancher). **Aucun outil ne perce encore les façades de la Ville Neuve** (`Data/Interieurs/Ouvertures.csv` n'est lu que par les outils des intérieurs et des commerces). Conséquence : on ne peut pas creuser le commissariat par le MCP sans refaire le maillage du quartier, qui appartient à l'outil de la ville.
- **Choix proposés au chef** : (A, recommandé) l'outil de la ville sort `BAT_0938` du maillage du quartier en coque creuse, rez-de-chaussée ouvert, avec les 3 ouvertures de (t) (lignes à ajouter à `Ouvertures.csv`) ; puis cloisons, comptoir et lumières par le MCP ; (B, repli) un pavillon de police fermé construit par le MCP **dans la cour** (30 × 12 m, face +y), avec 3 portes et la chicane : rien à refaire dans la ville, mais la salle n'est pas « dans » le commissariat.

## (u) J2, `08.2` — commissariat creux (décision A du chef, 10/12) : méthode, écrite avant le code

- **Ce qu'est le bâtiment** (lu le 10/12) : Blender le fabrique (`Tools/ville_neuve/blender/batiments.py`, `batiment()` avec le profil `COMMISSARIAT` : rez-de-chaussée 3,3 m, étages 3,3 m, toit plat ; mât, enseigne `POLICE` et cour à côté) ; chaque mur est **une face simple tournée vers dehors** (`Batisseur.mur`) ; la porte n'est qu'une **texture** ; `exporter.py` sort une pièce par tuile de 550 m et par couche (`VN_Batiments_11`, `_12`…) ; `construire.py` les importe avec la collision « complexe = simple » (chaque triangle touche). D'où le constat de (t) : rien vu de l'intérieur (faces simples), pas de plancher, pas d'ouverture.
- **Méthode** (une seule mise en œuvre, dans l'outil de la ville, pour ce lieu seulement) :
  1. `batiment()` reçoit une liste d'**ouvertures du rez-de-chaussée** (face, centre le long de la face, largeur, hauteur) : sur la face percée, le mur du rez-de-chaussée est fait en trois morceaux (gauche, droite, linteau au-dessus de la porte), les étages ne changent pas. Pour le commissariat : face avant (rue `FAUBOURG_GARE_001`), centre 0, 2,0 m × 2,4 m ; face arrière (rue `FAUBOURG_GARE_000`), centre à −8 m, 2,0 × 2,4 ; face côté cour, centre à +3 m, 2,0 × 2,4. Mêmes ouvertures écrites dans `Data/Interieurs/Ouvertures.csv` (lieu `COMMISSARIAT_1`), seule source : le script les lit.
  2. **Ébrasements** : autour de chaque ouverture, une boîte creuse de 0,3 m d'épaisseur (`_boite`), pour qu'on ne voie jamais à travers un mur sans épaisseur.
  3. **Le dedans du rez-de-chaussée**, en boîtes à faces tournées vers l'intérieur (matière `VN_Interieur_Beton`, béton clair, et néons dessinés au plafond ; style « béton et néon », `STYLE.md`) : plancher à `z_sol`, plafond à `z_sol + 3,0`, doublage des 4 murs ; cloisons de (t) : mur de l'accueil à 7,4 m de la face avant percé d'**une** porte décalée de 2 m (chicane), couloir de 3,6 m le long de la face arrière, couloir de 8 m le long de la face côté cour, comptoir de l'accueil.
  4. **Ce qui ne bouge pas** : les étages restent des coques fermées (aucun accès) ; aucun autre bâtiment n'est touché (le hasard des lots est tiré par îlot, `random.Random(1000 + k)` : le reste du quartier reste identique, vérifié par comparaison des sommets des autres bâtiments avant / après).
  5. **Import** : régénérer la maquette et ses FBX (étapes 1 et 2 de `construire.py`), puis **réimporter seulement la pièce de bâtiments de la tuile du commissariat** dans l'éditeur ouvert, par le MCP (le maillage garde son nom : les acteurs posés ne changent pas) ; pas de reconstruction de toute la ville (elle effacerait ce qui a été posé depuis).
- **Collisions** : « complexe = simple » sur la pièce réimportée ; vérifié par balayages de capsule (rayon 42 cm, hauteur 180 cm) dans chaque porte et le long du chemin de chaque point police à chaque sortie.
- **Navigation des policiers IA** : la ville a-t-elle une zone de navigation ? À lire dans l'éditeur ; si oui, reconstruire la navigation sur la tuile et vérifier qu'un chemin existe de chaque point police à chaque sortie (`UNavigationSystemV1::FindPathToLocationSynchronously`, essai automatique) ; sinon, le noter : la police IA à pied vient en J3 (`08.15`) et s'en servira.
- **Contrôle** : essai `HotPoint.Monde.Apparition` étendu (8 points police posés dans la salle ; chemins libres vers les 3 sorties ; aucun rayon dégagé du trottoir vers un point police) ; captures regardées : chaque porte vue de la rue, la salle, la chicane vue de la porte d'entrée ; puis les points police passent de la cour à la salle (`points_apparition.py`) et l'essai réseau de 01.4 (policier abattu : revenu dans la salle 10 s après).
- **Trois questions** : abus : aucune position dehors ne couvre deux sorties (faces opposées, cour à part) ; la chicane empêche de tirer de la rue dans la salle ; perdant (policier) : à l'abri, trois sorties au choix ; identité : la police a une vraie maison dans la ville.
- **Où on en est (10/12, 23 h 45, arrêt demandé par le créateur)** : code écrit dans `Tools/ville_neuve/blender/batiments.py` (`OUVERTURES_COMMISSARIAT`, `dedans_commissariat`, murs du rez-de-chaussée en morceaux autour des portes). **Décision** : porte de la cour à x −144,4 (face 3, centre +5 m), car la cour couvre x −149,4 … −137,4 et la porte de (t) à x −137 tombait derrière son mur ; les 3 ouvertures restent dans l'outil de la ville (`Ouvertures.csv` est écrit par l'outil des intérieurs, jamais à la main). Maquette refaite (66 faces du dedans) et FBX exportés dans `Saved/Claude/TM3/blender/fbx` ; anciens FBX gardés dans `Saved/Claude/TM3/blender_avant_0822`. **Constat** : l'outil de la ville a changé depuis la carte (14/11) : les tuiles 02, 10 et 12 diffèrent ; dans la tuile 12, hors du commissariat, 296 sommets **ajoutés** (0 retiré). Donc **ne pas réimporter la tuile 12 entière**. Les 3 CSV de `Data/VilleNeuve` récrits par la maquette ont été remis comme dans Git. `Tools/facades/rue_carte.py` : points du plan à 2 ou 3 valeurs (la maquette plantait).
- **Skills utilisés (10/12, lus en entier)** :
  - `ue-mcp` : lecture d'abord (relevé : sol, plafond, portes, acteurs dans l'emprise, navigation) puis changements ; un appel MCP à la fois ; un fichier écrit par chaque étape (`Saved/Claude/TM3/commissariat/<étape>.json`), car le journal n'est pas rendu ; fichier LFS en lecture seule = sauvegarde muette (verrou repris avant) ; compilation éditeur fermé, jamais Live Coding.
  - `ue-ai-navigation` : sans `NavMeshBoundsVolume` aucune tuile ne se fait et tout `MoveTo` échoue en silence : le relevé dit si la ville en a ; si oui, chemin vérifié par `FindPathToLocationSynchronously` (valide et non partiel) ; l'IA vit sur le serveur seulement.
  - `ue-networking` : le serveur décide (points posés et contrôle par le serveur seulement, rien chez le client) ; essai sur serveur dédié + 2 clients avec retard et pertes (100 ms / 1 %), jamais en PIE seul.
- **Greffe faite (10/12, 11 h 25)** : `Tools/ville_neuve/blender/greffer_commissariat.py` : ancienne tuile 12 − 59 faces dans l'emprise + 117 faces du nouveau commissariat = 13 191 faces ; contrôle relu : hors emprise identique à l'ancienne (436 écarts d'arrondi au cm, tous appariés à moins de 2 cm), dans l'emprise identique au neuf : **vert**. Sortie `Saved/Claude/TM3/commissariat/VN_Batiments_12.fbx`. Code prêt, pas compilé : points police dans la salle (sol cherché depuis 2 m au-dessus, quartier `_SALLE`), commande `HotPoint.Monde.Commissariat` (capsules sur les chemins des 3 sorties, vues du trottoir), `points_apparition.py` (2 rangs de 4 au sud de la salle, hors des deux cônes de vue des portes) ; script de l'éditeur `Tools/ville_neuve/commissariat_unreal.py`.
- **Dans la carte (10/12, 12 h 30, éditeur ouvert)** : le MCP d'Unreal 5.8 n'exécute pas de Python libre et son import de maillage perd les couleurs des sommets → **relais** `Tools/ville_neuve/relais_python.py` (chargé au démarrage de MON éditeur par `-ExecCmds="py …"`, exécute `Saved/Claude/relais/commande.py`) ; captures par l'outil MCP `CaptureViewport`, PIE par `StartPIE`. Fait : 4 matières `MI_VN_Interieur_*` / `MI_VN_Comptoir_Police`, `SM_VN_Batiments_12` réimporté (mêmes réglages que les tuiles voisines : collision complexe = simple, sans Nanite), 8 néons (`RectLight`, 6 500 K, ombres, portée 5 m : à 7 m, halo sur le trottoir au pied du mur). Sol de la salle 0,14 m, plafond 3,14 m.
- **Défauts trouvés et corrigés** : (1) `dedans_commissariat` inversait profondeur et longueur pour le doublage : deux faux murs en travers de la salle (y 336,3 et 355,7) et deux murs à faces simples dans la rue, 5 m devant et derrière → corrigé (`demi` / `long_`), maquette, export, greffe refaits (131 faces, vert) ; (2) 4 barrières Vauban à 2,2 m de la porte avant → 2 seulement, une de chaque côté (passage de 4,9 m), dans `mobilier.py` et le CSV ; (3) l'armoire de la police (`Data/PoliceCommissariat_Points.csv`, repère du mur de la cour) bouchait la porte de la cour → décalée de 0,2 à −3,4 m, après les casiers. Collision : dans le monde de l'éditeur, les rayons ne voient pas encore la collision réimportée ; dans le PIE, si : les mesures se font en PIE.
- **Essai automatique** : `HotPoint.Monde.Commissariat` dans le PIE : **VERT** (8 points police posés dans la salle, 3 sorties libres pour une capsule de 42 × 90 cm depuis chacun, 9 yeux du trottoir ou de la cour : aucun ne voit un point police). Captures regardées : `Saved/Claude/TM3/commissariat/vues/` (porte avant, porte de service, porte de la cour avec l'accueil et le comptoir, salle).
- **Navigation des policiers IA** : la Ville Neuve n'a **aucun** `NavMeshBoundsVolume` (relevé) : pas de navigation du tout ; à poser en J3 avec la police IA à pied (`08.15`), le chemin des 3 sorties y sera vérifié par `FindPathToLocationSynchronously`.
- **Essai réseau : VERT** (10/12, serveur dédié + 2 clients, port 17777, 100 ms / 1 % de pertes, déroulé `reapparition_police`) : 2 joueurs sur 2 reçus ; le policier tué réapparaît à (−136,5 ; 342,5 ; z 1,14 m) « (commissariat) », dans la salle (x −142…−133, y 337…353), protégé 10 s. Journal : `Saved/Claude/TJ1/police_salle/journal_dedie.log`.
- **Pas vérifié / reste** : plafond sombre (néons tournés vers le bas, rien ne l'éclaire) ; aucun mobilier dans la salle ; l'acteur `VN_Batiments_12` et la carte restent en local (quota LFS).
- **Reprise (ancienne, faite)** : (1) dans Blender, tuile 12 ancienne moins les faces dans l'emprise du commissariat, plus les faces du nouveau commissariat (script de comparaison : `comparer.py`, à refaire dans `Tools/ville_neuve/`) ; (2) réimport de `VN_Batiments_12` par le MCP, matières `VN_Interieur_*` à créer ; (3) façades du kit (`VN_Fac_Kit`) posées sur le commissariat ? à vérifier, elles boucheraient les portes ; (4) lumières, collisions, navigation, captures, points police, essai réseau.

## (v) J2 — les 8 emplacements des médecins clandestins (GAME_DESIGN §9 bis, demande du chef, 10/12)

- **Fait** : `Tools/ville_neuve/medecins.py` écrit `Data/VilleNeuve/Medecins_VilleNeuve.csv` (8 lignes, colonnes de `Data/Partie/MedecinsEmplacements.csv` d'Équilibrage 2 + `route_x_m`, `route_y_m`, `batiment`, `secteur`). Le code de réanimation reste à Équilibrage 2.
- **Règles décidées** (repères : contacts et planques de *GTA Online*, planques de *Payday 2* au bout d'une rue où l'on se gare) : porte d'arrière-boutique (rez-de-chaussée BOUTIQUE) ou de garage (ENTREPOT du port), jamais un lieu du jeu ; à 6 m au plus du bord d'une voie où passe une voiture (ruelle d'au moins 3,5 m de chaussée comprise), 15 m pour un garage (cour devant) ; 250 m au moins du commissariat ; 60 m au moins d'un lieu à braquer ; 40 m du bord de la ville ; un par quartier puis le plus loin possible des autres.
- **Pourquoi 250 m et pas 400** : à 400 m, tout le nord (FAUBOURG_GARE, GARE, PORT_NORD) n'avait aucun médecin ; un voleur tué au port aurait traversé la ville. 250 m ≈ 20 s de voiture : la police qui réapparaît ne peut pas camper le médecin en sortant.
- **Trois questions** : abus — camper un médecin pour achever les réanimés : la réanimation donne la protection de réapparition (règle d'Équilibrage 2), et 3 médecins sur 8 tirés par partie ; le perdant — au pire 507 m de route jusqu'au médecin ouvert le plus proche si les 8 sont ouverts ; identité — on se fait soigner en douce dans une arrière-boutique, pas à l'hôpital.
- **Mesure** (points des rues au sol) : 331 candidats, 5 quartiers, écart mini entre médecins 332 m, commissariat à 320 m au moins. Tirage de 3 au hasard parmi 8 : pire trajet 1478 m. **Conseil à Équilibrage 2 : tirer un médecin par `secteur`** (NORD 3, OUEST 3, EST 2) : pire 1180 m, médiane 781 m.
- **Pas vérifié** : aucun regard dans la carte (la porte est celle du bâtiment, pas encore une vraie porte d'arrière-boutique) ; cour des garages du port supposée roulable.

## (w) J2, `08.2` — meubler et éclairer la salle du commissariat (ordre du chef, 10/12, 16 h 40) : méthode, écrite avant l'éditeur

- **Skills** : `ue-mcp` — vérifier soi-même la scène dans l'éditeur ouvert (captures et relevé par le MCP, port 18765), jamais une écriture sans regard ; `ue-lighting` — étape 0 lue dans `Config/DefaultEngine.ini` : Lumen logiciel (`r.DynamicGlobalIlluminationMethod=1`, `r.RayTracing=False`), ombres virtuelles coupées (`r.Shadow.Virtual.Enable=0`), Substrate ; donc « réparer la scène, pas les réglages » : le plafond sombre se règle par la lumière qui y arrive (lampes du pack visibles + éclairage qui monte), pas par des variables de Lumen ; `ue-networking` — le décor est posé par le serveur et répliqué (`AHotPointDecorCommissariat`, chemin du maillage en `DOREPLIFETIME`), donc identique sur tous les PC.
- **Pourquoi par les données et pas par des acteurs de la carte** : les acteurs posés dans la carte restent sur ce PC (quota de stockage GitHub dépassé) ; les lignes `DECOR` de `Data/PoliceCommissariat_Points.csv` passent par Git et sont posées par le serveur au départ de la partie (code existant, rien à compiler). Seules les lumières restent dans la carte (déjà posées, locales).
- **Repère** : les points sont dans le repère du mur de la cour (`COMMISSARIAT_1_COUR_MUR_BATIMENT`, −143,4 ; 361 ; lacet 90) : monde x = −143,4 − dy, monde y = 361 + dx, lacet monde = lacet + 90 ; sol de la salle : dz = 0,02.
- **Zones gardées vides** (chemins de l'essai `HotPoint.Monde.Commissariat`, capsule de 42 cm) : couloir derrière le comptoir x −144,6…−142 sur toute la longueur (chemin COUR à x −143,5) ; passage public x −148,3…−146,7 de y 337 à 347 et la porte avant y 344…348 ; chicane y 333…335 ; places de réapparition x −141…−134, y 338…347 ; couloir de service y 336,5…347 ; porte de la cour x −145,4…−143,4.
- **Mobilier, pris dans le pack de commissariat du créateur (`/Game/QAPoliceStation/Meshes/Props/`)**, sans drapeau, insigne, plaque nominative, photo ni affiche (aucune vraie marque ni texte lisible) :
  - accueil public (x −149,4…−145,4) : 3 chaises d'attente `SM_Chair` contre le mur avant au nord de la porte (y 350…353), fontaine `SM_WaterCooler` (y 357), poubelle `SM_TrashCanA` ;
  - sur le comptoir (dessus à 1,24 m) : 2 écrans `SM_PC`, téléphone `SM_Phone`, bannette `SM_PaperTrayA` ;
  - salle (x −142…−133) : au sud contre le mur, 3 classeurs `SM_FileCabinetA` ; au nord (y 349…360, hors des places) 2 bureaux `SM_Desk` + 2 fauteuils `SM_ChairOffice` + 2 écrans `SM_PC`, une table de réunion `SM_MeetingTable`, une horloge `SM_Clock` au mur ;
  - couloir de service (x −133…−129,4) : au nord 2 râteliers d'armes `SM_StorageShelvingWeapon` et des casiers `SM_LockerRooms` contre le mur est ; au sud une table `SM_Table` avec la machine à café `SM_CoffeeMaker` ;
  - plafond : 8 plafonniers `SM_CeilingLampA` aux places des 8 néons.
- **Couleurs « bleu police »** : murs intérieurs bleu-gris clair (`MI_VN_Interieur_Beton`, Couleur ≈ 0,55 ; 0,62 ; 0,72), comptoir bleu marine (`MI_VN_Comptoir_Police` ≈ 0,05 ; 0,12 ; 0,35), plafond plus clair (≈ 0,8) pour qu'il renvoie la lumière.
- **Éclairage** : néons gardés ; plafond éclairé par un rebond plus fort (plafond clair) et, s'il reste sombre, une lumière ponctuelle faible sans ombre sous chaque plafonnier. Mesure : luminance moyenne du plafond sur la capture fixe de la salle, avant et après (but : plafond lisible, ni noir ni brûlé).
- **Mise en œuvre unique** : (1) éditeur ouvert, lire les boîtes des maillages par le MCP ; (2) `Tools/ville_neuve/commissariat_mobilier.py` écrit les lignes `DECOR` depuis la liste ci-dessus et ces boîtes (meuble collé au mur par sa boîte, refus si une boîte touche une zone gardée) ; (3) couleurs et plafonniers ; (4) en jeu (PIE) : `HotPoint.Monde.Commissariat` vert, captures fixes regardées ; (5) essais `HotPoint.Forces` (armoire, décor) verts.
- **Fait (10/12, 17 h 30)** : 33 lignes `DECOR` écrites par `commissariat_mobilier.py` (boîtes lues dans l'éditeur : `Saved/Claude/TM3/commissariat/boites.json`) ; en jeu, « Commissariat posé : … 36 décors ». Écran du comptoir : `SM_PC1` (53 cm) au lieu de `SM_PC` (poste complet de 1,3 m, trop large). Couleurs : murs bleu-gris, comptoir bleu marine (le plafond était déjà clair à 0,79 : sa pénombre venait de la lumière).
- **Lumière, mesure** (luminance moyenne sur 255, même vue de l'accueil en jeu) : avant sol 228 / mur 173 / plafond 141 (sol brûlé, plafond terne) ; néons 1100 lm à 88° + appoint 350 lm : 84 / 114 / 94 (trop sombre) ; **retenu : néons 2000 lm à 88° + appoint 700 lm sans ombre à 1 m sous le plafond : 208 / 149 / 189**. Les 8 anciens néons (fichiers restés après leur remplacement) sont en quarantaine : `D:\Hot Point\HorsProjet\quarantaine_1012_neons\`.
- **Essais** : `HotPoint.Monde.Commissariat` en jeu VERT avec le mobilier (8 points police, 3 sorties, 9 yeux, 0 défaut ; un premier ROUGE venait de mon propre personnage posé sur le chemin pour la photo) ; `HotPoint.T08c` 6 sur 6 verts (`Saved/Claude/T08c_mobilier/tests.log`). Photos regardées : `Saved/Claude/TM3/commissariat/vues/hd_salle.png`, `hd_accueil.png`, `hd_service.png` (les petites captures de la fenêtre de l'éditeur ont une image de retard : utiliser `HighResShot`).
- **Pas vérifié / reste** : comptoir encore un simple bloc bleu ; bande sud de la salle (y 331…337) plus sombre ; lumières et couleurs dans la carte et les matières : locales (quota de stockage GitHub), le mobilier, lui, passe par Git ; aucun essai réseau refait (le décor est le même code répliqué qu'avant, `T08c.Reseau` et `T08c.ServeurDedie` verts).
- **Verdict du chef (10/12, après `hd_salle.png`) : visuel PAS fini.** Grande salle presque vide (2 bureaux au fond), murs gris nus, avant de la salle dans le noir. **Passe à faire après `03.21`** : salle remplie (vrai comptoir d'accueil, bancs, panneaux sans texte lisible, casiers, plantes), murs et sol aux couleurs de `STYLE.md` (bleu police, pas de gris uni), aucune zone noire au premier plan (néon ou appoint au-dessus de la bande sud y 331…337), places de réapparition et chemins toujours libres (outil `commissariat_mobilier.py` + essai `HotPoint.Monde.Commissariat`) ; « fait » seulement après une capture HD (`HighResShot`) regardée.
- **Note de reprise (10/12, 18 h 55, Développement)** : `03.21` fini (commit 55013aa6c). Prochaine tâche : la passe visuelle ci-dessus.
  1. Ajouter les meubles dans `MEUBLES` de `Tools/ville_neuve/commissariat_mobilier.py`, en prenant les bancs, panneaux, casiers et plantes dans les packs du créateur (catalogue `Saved/Claude/TM3/commissariat/boites.json`).
  2. Relancer l'outil : il doit être VERT.
  3. Prendre son tour de file, puis, par le MCP :
     - changer les couleurs de `MI_VN_Interieur_Beton` (bleu police clair) et du sol ;
     - ajouter un appoint au-dessus de la bande sud.
  4. Mesurer les valeurs, puis prendre et regarder la photo `HighResShot` de la salle.
  5. Lancer `HotPoint.Monde.Commissariat` et `HotPoint.T08c`.
  - Rien d'ouvert ; file libre ; `DT_PoliceCommissariat_Points` verrouillée à mon nom (`git lfs lock`), avec 47 lignes en local.
- **Passe visuelle faite (10/12 soir, Développement)** — skills : `ue-mcp` (éditeur piloté, PIE et capture par le MCP, Python par le relais) et `ue-lighting` (régler la scène, pas Lumen : néons répartis, appoint sans ombre).
  - **Lumière** : 15 néons, chacun avec son appoint. La salle a 5 rangées de 2 néons, tous les 5,5 m ; l'accueil en a 3.
  - **Couleurs** (`STYLE.md`, police #1F4FB8) : murs bleu police clair #A9BEE6, sol bleu nuit #34466E, plafond blanc, comptoir #1F4FB8.
  - **Mobilier** : 62 meubles (`commissariat_mobilier.py`), dont 2 bancs, 3 panneaux de liège, 5 plantes, un canapé, une télévision, des casiers, 2 classeurs, 4 chaises de réunion et 2 extincteurs.
  - **Contrôles** :
    - nouvelle zone gardée entre les places et la chicane : un pupitre y bouchait les chemins AVANT et COUR, et l'essai l'a vu ;
    - l'outil efface maintenant un meuble retiré de sa liste ;
    - `HotPoint.Monde.Commissariat` VERT (65 décors, 0 défaut), `T08c` 6/6 verts, `T07s.Tables` vert.
  - **Photos regardées** (`Saved/Claude/TM3/commissariat/vues/`) : `v5_salle`, `v4_salle_nord`, `v3_accueil` et `v4_service`. Plus aucune zone noire au premier plan.
  - **Reste** :
    - le milieu de la salle reste nu, car c'est la place des 10 réapparitions et leurs chemins ;
    - le comptoir est toujours un bloc bleu (pas de meuble de comptoir à la bonne taille dans les packs) ;
    - lumières, matières et `DT_PoliceCommissariat_Points` (verrouillée à mon nom) restent locales (quota LFS).
- **Reprise (verdict du chef, 10/12 soir, sur `v5_salle.png`)** : les couleurs sont meilleures et il n'y a plus de noir, mais le centre de la salle reste un grand vide stérile. On le reprendra avec les meubles de la session Objets 3D (comptoir central, casiers) :
  - les poser autour des 10 places de réapparition, sans y entrer : zones gardées de `commissariat_mobilier.py` ;
  - remplacer le bloc bleu du comptoir ;
  - vérifier `HotPoint.Monde.Commissariat` et prendre une photo HD regardée.
- **Préparé sans Unreal (10/12 au soir) : l'îlot central d'Objets 3D** (`Tools/ville_neuve/commissariat_mobilier.py`).
  - **Disposition** : bureau `SM_BureauPolice` (200 × 94 cm) à (−138,0 ; 345,2), entre deux casiers d'armes `SM_CasierArmes` (90 × 83 cm) à x −140,6 et −135,9, face aux 8 places des policiers.
  - **Pourquoi** : le policier qui apparaît voit les armes devant lui. La salle prend un sens, et le grand vide disparaît.
  - **Zone gardée resserrée** : les places sont en deux rangées (y 339 et 342,5). La zone garde 1 m de passage après la 2e rangée, et une bande mène vers le passage de service.
  - **À faire dans Unreal** :
    1. mesurer les deux boîtes (`boites.json`) ;
    2. vérifier la face avant de chaque meuble sur la photo et régler son lacet ;
    3. lancer l'outil (VERT ou ROUGE), puis régénérer la table (`Atelier.CreerTablesPolice`) ;
    4. passer `HotPoint.Monde.Commissariat` (chemins), puis une capture HD regardée.
  - Le comptoir (14/20) n'est pas posé : son arrière est faux, et il ne va que contre un mur.
- **ARRÊT du 10/12 au soir (créateur)** : il ne valide pas les meubles d'Objets 3D. L'îlot préparé ci-dessus est **retiré** de `commissariat_mobilier.py`, et la zone gardée des places revient à y 338,3…346,7. Rien n'a été posé dans Unreal. Le centre de la salle reste à reprendre, avec d'autres meubles à proposer au créateur.
- **Centre de la salle, sans l'îlot d'Objets 3D (Développement 4, 11/12)** : un coin de briefing en meubles du pack du créateur : table de réunion `SM_MeetingTable` et grand panneau `SM_InformationBoard_01` (sans texte), côté ouest devant les places (x −140,1 ; y 344,9 et 346,6). Zone gardée des places réduite à y 338,3…343,7. Un premier essai au milieu (x −138) a bouché le chemin SERVICE (`HotPoint.Monde.Commissariat` ROUGE, vu par l'essai) : décalé à l'ouest. Résultat : `HotPoint.Monde.Commissariat` VERT en jeu (8 points, 3 sorties, 0 défaut, 67 décors) ; T07s + T08c 14 verts ; table `DT_PoliceCommissariat_Points` régénérée (`Atelier.CreerTablesPolice`, locale : quota LFS). Photo regardée : `Saved/Claude/TM3/commissariat/vues/centre_1.png`. **Skills** : `ue-mcp` (éditeur piloté par le MCP, PIE et essai lus dans le journal, rien écrit sans regard), `ue-networking` (décor posé par le serveur, identique chez tous). **Pas vérifié** : le milieu reste ouvert (10 places de réapparition) ; le comptoir est toujours un bloc ; pas d'essai réseau refait pour ce décor (même code répliqué que `T08c.Reseau`) ; la photo est vue de derrière le personnage par la porte, pas une vue d'ensemble.

## (x) J2, `08.11` — voiture de départ du garage et voitures garées vivantes (Codex 15/12, vérifié et enregistré par Claude le 17/12)

- **Fait par Codex le 15/12 (18 h 52 - 19 h 15)**, arrêté par sa limite d'usage avant d'enregistrer ; repris tel quel, rien réécrit.
  - **Voiture de départ** (`HotPointSalon.cpp`, `UHotPointSalons::PreparerDepart`) : chaque voleur commence à pied face à la voiture de son garage, à 6 m (puis 8 ou 10 m), sur une place plane et libre ; à défaut, la Volute Vrille gratuite. Une seule par voleur et par partie (identité gardée à la reconnexion, rien de neuf à la réanimation).
  - **Clés** (`HotPointVoiture`, `ServeurDonnerCles`, `DoitForcer`, `DureeMontee`) : le propriétaire et son groupe ouvrent en 0,5 s sans alarme (`Data/Salon.csv`, `voiture_cles_s`) ; tout autre voleur force 2 s avec alarme ; les clés expirent à la première conduite. Clés répliquées au seul propriétaire (`COND_OwnerOnly`).
  - **Voitures garées vivantes** (`HotPointStationnement.h/.cpp`) : les 676 places restent du décor groupé ; le serveur remplace une place par une vraie voiture volable quand un joueur passe à moins de 8 m, et la rend au décor au-delà de 20 m si personne n'y a touché. Liste des places remplacées répliquée (arrivants compris).
  - **Six voitures de démonstration** de la carte : modèles de rue au lieu de la voiture de police par défaut.
  - Interface : repère « DÉPART • n m » au-dessus de sa voiture ; réglages de développement F6/F7/F12 cachés (`HotPoint.Interface.Diagnostics 1` pour les revoir).
  - `GAME_DESIGN.md` §2, §6 (véhicules), §16 mis d'accord (autorisation du créateur à Codex de corriger le GDD).
- **Méthode jugée (Claude, 17/12)** : bonne. C'est la façon de *GTA* (décor groupé, vraie voiture seulement près d'un joueur) ; elle tient le budget mesuré en (p) (voitures garées = 86 % du réseau avant). Le serveur décide de tout (durée tenue, distance, voiture visée).
- **Preuves (17/12)** : compilation verte ; `HotPoint.TC1+HotPoint.Carrosseries+HotPoint.L02.VolVoiture` 21/21 verts, dont `TC1.GarageVille` (serveur dédié + 2 clients, 100 ms / 1 % : départs à plus de 300 m, une clé par joueur, rival obligé de forcer, place de rue volable, pas de doublon) et `TC1.VoitureRue` (`Saved/Claude/Garage1712/essais/`). Vrai lanceur (`controle.ps1 -Script controle_garage`) : voiture à 6,02 m, invite « Déverrouiller et monter », appui trop bref refusé, au volant, descente ; captures regardées (`Saved/Claude/TJ1/garage/ecran_1-3.png`).
- **Restes vus** : la voiture de départ est posée sur la voie de circulation (pas sur le bord) ; le décor n'a que 12 des 13 modèles de rue (la Saccade entrera au prochain tirage des voitures garées) ; pas encore vu en jeu une place garée remplacée sous les yeux du joueur (raccord de couleur décor/voiture à regarder).
- **Skills utilisés** : `ue-networking` (contrôle « le serveur décide » : clés, durée tenue et voiture visée jugées par le serveur ; essai sous retard et pertes simulés, 100 ms / 1 %, avant de dire « fait »).
