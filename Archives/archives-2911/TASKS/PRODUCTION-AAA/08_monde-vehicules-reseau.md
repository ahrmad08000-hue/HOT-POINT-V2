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
| Rares | 31 carrosseries (`CarrosseriesRares.csv`) | objectif de vol des **voleurs** | forcée (E 2 s, alarme) ; traceur (lot 04) ; refusée au policier (N4) |
| Garées ordinaires | 676 emplacements (`VoituresGarees_VilleNeuve.csv`) | le **voleur** qui la vole ; jamais un policier (N4) | forcée (E 2 s) : alarme 20 s audible à 60 m, la police reçoit **modèle et couleur** (piste, lot 03) |
| Circulation | 12 modèles (`CirculationVoitures.csv`) | IA seulement | jamais |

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
