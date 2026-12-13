# Fouille et cambriolage : ce que font les jeux appréciés (06/11)

> Étude de l'étape 1 du cycle complet (`TASKS/_CYCLE_COMPLET.md`) pour la session **fouille** (fiche `TASKS/T06a-lieux-fouille-butin.md`). Forme reprise de `TASKS/JEU-argent-sac-rangement.md` (ASR). Les sources sont numérotées entre crochets et listées au §7. Les sources de la communauté sur GTA V sont des repères .

> **Résumé pour le créateur**
> - **Nos durées tiennent** : crocheter un point en 6 s et forcer en 2 s, c'est dans la fourchette des objectifs disputés (3 à 10 s : Counter-Strike, Valorant, Rainbow Six, un coffre de Dead by Daylight en 8 s), mais plus court qu'une caisse des jeux de braquage (10 s dans Jailbreak, 25 s dans les serveurs GTA RP). Une supérette a 3 points : la vider en douce prend 18 s. Ton essai dira si c'est trop court.
> - **Relâcher, c'est tout perdre** : c'est la règle de Payday 2, Payday 3 et du désamorçage de Counter-Strike. Valorant garde la moitié, Dead by Daylight garde tout : ce sont des objectifs longs (7 à 90 s), pas des caisses de quelques secondes.
> - **Un seul joueur par point** dans les jeux de braquage. Aucun ne va plus vite à plusieurs sur un point de butin (seuls les objectifs longs le font : générateurs de Dead by Daylight, ×1,7 à deux). Sans arbitrage du serveur, on a des bugs (objets en double dans Payday 2, personne ne gagne ou « le dernier arrivé gagne » dans Jailbreak).
> - **Chaque point a son butin** : dans les serveurs GTA RP, la caisse et le coffre donnent le même argent et le coffre ajoute une chance d'objet de valeur ; on fait pareil (le coffre ajoute une chance d'arme). On garde les montants actuels par lieu et on les répartit.
> - **L'alarme** : on l'entend à 100 m (GTA Online) ; une vraie alarme sonne 3 minutes, avec une lampe pour trouver le lieu et un son différent de la police (arrêté municipal). Chaque bandit compte sa chaleur une fois par visite : vider un lieu en douce coûte 5, en force 15.
> - **La recharge** : 10 min par lieu, entre les jeux arcade (5 à 8 min dans Jailbreak) et les serveurs RP (30 min à 2 h). Les joueurs détestent les fermetures sans durée affichée (GTA Online) : on affiche le temps restant. Et le chrono ne s'arrête jamais quand quelqu'un attend devant (Rust a dû le corriger).
> - **Le mini-jeu de crochetage divise** les joueurs (Thief 2014, serveurs RP) : on garde la touche maintenue, avec une option « appui simple » pour ceux à qui maintenir une touche est pénible (conseil d'accessibilité, Sea of Thieves, Payday 2).
> - **La méthode Unreal** est vérifiée dans les en-têtes 5.8 : un seul objet « objectif » réutilisé partout, endormi tant qu'il ne change pas, deux petits ajouts à la touche E, et les autres systèmes prévenus par les événements communs (Core).
> - **Un trou trouvé à la relecture** : la police ne « voit » aujourd'hui que les bandits déjà recherchés ; un crocheteur ne serait jamais repéré. Question Q6.
> - **Braquer le gérant** (ta décision du 06/11 au soir) : dans GTA V, le caissier remplit le sac et cela rapporte 3 à 4 fois plus que de vider la caisse soi-même ; dans le réel, l'employé ne peut pas ouvrir le coffre (ouverture différée). Chez nous, le gérant braqué remet sa caisse, pas le coffre ; même butin qu'en forçant, sauf si tu choisis autrement (Q7).

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé** (ne change que sur décision du créateur, `TASKS/_CYCLE_COMPLET.md` l.11)

- **Deux façons de fouiller** (`GAME_DESIGN.md` §4) : forcer, Maj + E maintenu 2 s, alarme tout de suite et signalement à la police ; crocheter, E maintenu 6 s, pas d'alarme tant qu'aucun policier ne voit le bandit, moins de chaleur. Un point fouillé est vide ; le lieu refait son stock après 10 min. Durées dans `Lieux.csv`.
- **Une seule touche, E**, en regardant la chose à moins d'environ 2 m ; une action longue se fait en maintenant E, avec une barre (`GAME_DESIGN.md` §3 ; `Data/Joueur.csv` : 200 cm, cône de 40°).
- **Le signalement d'alarme** : 0 s, 30 m, une fois ; traité par le central selon le palier (20 s au palier 1, 2 s au palier 4) (`GAME_DESIGN.md` §5).
- **Le butin rend recherché** : porter un sac de butin, déclencher une alarme (`GAME_DESIGN.md` §8).
- **20 lieux** de 7 types (`GAME_DESIGN.md` §4) ; le prototype en a 3 (supérette, maison, armurerie) ; la ville neuve a 20 lieux à fouiller, plus 6 planques, 4 points d'extraction, le commissariat et la boutique (`Data/VilleNeuve/Lieux_VilleNeuve.csv`, avec leurs durées : armurerie 2 / 8 s, bijouterie 3 / 10 s, banque 3 / 12 s, banque internationale 4 / 15 s).
- **Montants par lieu** (`Data/Butin.csv` ; `TASKS/JEU-COMPLET.md` §3) : supérette 100-300, maison 50-150, armurerie 300-600 ; échelle des gains gardée par l'étude argent-sac (ASR l.79).
- **La police ne fouille pas** ; elle saisit (`GAME_DESIGN.md` §8).

**Reste à décider** (cette étude, puis la fiche)

- Ce qui se passe quand on relâche E ; qui voit la barre ; plusieurs joueurs sur un même point ; sac plein ; planques visibles ou non ; un crocheteur vu par la police (les 6 questions du §6).
- Combien de points par lieu, de quel type, avec quel contenu ; la durée et la portée du son d'alarme ; quand la recharge commence ; ce qu'on voit d'un lieu vidé.
- La méthode dans Unreal 5.8 (§5).

## 2. Ce que font les jeux appréciés

> « NV » = non vérifié (page non ouverte, ou dire d'un seul joueur). Reddit n'a pas pu être consulté par nos outils : les avis viennent de Steam, des forums cfx.re (serveurs GTA RP), de GitHub, de TV Tropes et de critiques.

### 2.1 Ouvrir ou fouiller : méthode et durées

| Jeu | Règle ou chiffre | Source |
| --- | --- | --- |
| Payday 2 | Crocheter un coffre : 45 s, et seulement avec la compétence Nimble ; perceuse (bruyante) : 180, 240 ou 300 s selon le coffre | [1] |
| Payday 2 | Nimble : crochetage 2 fois plus rapide ; bonus d'équipe : −75 % | [2], [3] |
| Payday 2 | Coffret de dépôt : 20 s sans bonus (NV : un seul joueur) | [51] |
| Payday 3 | Mini-jeu : une aiguille tourne, une zone fait avancer de 25 % ou de 50 % ; un coffre a 3 étapes | [4] |
| Payday 3 | Compétence Locksmith (2025) : une seule touche suffit pour crocheter | [5] |
| GTA Online | Menacer le caissier : plus la jauge d'intimidation est haute, plus il remplit le sac vite ; vider la caisse soi-même va plus vite mais rapporte moins | [6] |
| GTA Vice City | Plus on garde l'arme pointée, plus l'argent tombe : 4 liasses vers 2, 6, 10 et 14 s | [7] |
| Jailbreak (Roblox) | Caisse de la station-service : E maintenu environ 10 s | [8] |
| Mad City (Roblox) | Vitrine de bijouterie : 3 coups de poing | [9] |
| qb-storerobbery (serveurs GTA RP) | Caisse : mini-jeu de crochetage, puis barre de 25 s ; outil cassé en cas d'échec : 39 % (crochet normal), 19 % (amélioré) | [10] |
| qb-houserobbery | Une barre par meuble ; outil cassé à 30 % ou 15 % | [11] |
| esx_holdup | Braquage minuté de 200 à 350 s selon le magasin | [13] |
| Hitman 3 | Le crochet ouvre la porte tout de suite | [14] |
| Rust | Caisse verrouillée : 15 min de piratage | [15] |

### 2.2 Discret ou bruyant, et l'alarme

| Jeu | Règle ou chiffre | Source |
| --- | --- | --- |
| Payday 2 | Un tir sans silencieux alerte à environ 45 m ; une scie s'entend à 10 m ; une caméra qui a vu le joueur sonne l'alarme 7 s plus tard, sans retour possible ; les civils paniqués vont au bouton d'alarme ou téléphonent | [16] |
| Payday 3 | Crocheter est une action interdite, que les simples civils ignorent ; un employé témoin alerte un garde en environ 10 s, ou appelle en environ 20 s | [17] |
| GTA Online | Sortir une arme dans le magasin : 2 étoiles tout de suite | [6] |
| GTA Online (événement « braquage de magasin ») | **L'alarme du magasin s'entend à 100 m** | [18] |
| Jailbreak | La police est prévenue dès le début du vol | [8] |
| qb-houserobbery | 20 % de chances d'appeler la police, tirées au début du crochetage | [11] |
| qb-storerobbery | Alerte de la police avec le numéro de la caméra ; **un seul appel toutes les 5 min** | [19] |
| Peuren Burglary (FiveM) | L'alarme appelle la police 5 min 30 plus tard | [12] |
| Serveur RP CMG | Pointer l'arme sur le vendeur déclenche l'alarme ; au moins 5 policiers connectés pour braquer | [20] |
| Teardown | Toucher la cible lance un compte à rebours de 60 s | [21] |
| Thief Simulator | Un passant qui voit crocheter appelle la police : 2 étoiles tout de suite | [22] |
| **Le réel** (arrêté municipal de Fismes, article 4) | « 105 dB(A) pour **3 minutes** de fonctionnement » ; « un dispositif **lumineux** couplé à l'alarme doit permettre de localiser les locaux » ; « signaux **différents de ceux des services d'urgence** » | [48] |

### 2.3 Ce qui interrompt, et ce qu'on perd

| Jeu | Règle | Source |
| --- | --- | --- |
| Payday 2 | Interrompre **remet la barre à zéro** ; relâcher la touche annule (un mode bascule existe en option) | [2], [23] |
| Payday 3 | Aiguille sur une zone rouge : **toute la progression est perdue**, puis une courte pause | [4], [24] |
| esx_holdup | S'éloigner à plus de 20 m annule le braquage | [13] |
| qb-storerobbery | Le joueur ne peut pas bouger pendant la barre | [10] |

### 2.4 Points par lieu et ce qu'il y a dedans

| Jeu | Règle ou chiffre | Source |
| --- | --- | --- |
| Payday 2, supérette « 24/7 » | Un distributeur, 1 ou 2 caisses, un petit coffre, parfois un grand coffre : **2 à 4 points**, leur nombre change à chaque partie | [25] |
| GTA V / Online | Un sac de 1 000 à 3 000 $, plus une 2e caisse de moins de 500 $ | [6] |
| qb-storerobbery | Caisse et coffre : **le même argent**, 1 à 3 sacs de 250 à 450 chacun ; le coffre ajoute 10 % de chances de 3 à 7 montres (et environ 0,1 % un lingot). Code du serveur relu le 06/11 ; la documentation [19] laissait croire à un coffre plus riche | [30], [19] |
| qb-houserobbery | 10 meubles par maison, de 4 types (bureau, cuisine, coffre, salon) | [11] |
| Jailbreak, bijouterie | 500 par vitrine cassée | [26] |

### 2.5 Recharge du lieu

| Jeu | Règle ou chiffre | Source |
| --- | --- | --- |
| GTA V / Online | Fermé « un court moment », message « magasin fermé » ; aucune durée affichée ; d'après des joueurs, il faut s'éloigner ou changer de session | [6], [27] |
| GTA Online (événement aléatoire) | 20 min, pour tout le serveur | [18] |
| Jailbreak | **Chaque lieu a son propre délai**, il reste ouvert jusqu'au vol, 4 lieux ouverts au plus ; bijouterie : environ 5 min (serveur public), 8 min (privé) | [28], [26] |
| Mad City | On ne revole pas avant la réouverture | [29] |
| qb-storerobbery | 30 min par caisse ; 40 à 80 min par coffre | [30] |
| qb-jewelery | 60 min | [31] |
| esx_holdup | 30 min par magasin | [13] |
| 3m house robbery | 10 min (portée exacte NV) | [32] |
| Règlements de serveurs RP | 2 h par magasin, 25 min par maison et par groupe ; 30 min entre deux braquages par joueur | [33], [34] |

**Mesures de partie** : aucun jeu trouvé ne publie ses gains par minute ; les serveurs RP règlent leurs recharges à la main d'après leurs joueurs ([33], [34]). D'où l'élément E15 de la fiche : on mesure nous-mêmes.

### 2.6 Plusieurs joueurs sur un même point ou un même lieu

| Jeu | Règle | Source |
| --- | --- | --- |
| qb-houserobbery | **Un seul joueur par meuble**, marqué « occupé » | [36] |
| Jailbreak, station-service | À deux sur la caisse, **personne ne reçoit rien** (bug) | [8] |
| Payday 2 | Un objet ramassé en même temps par deux joueurs est **dupliqué** (bug) ; plusieurs joueurs peuvent répondre au même bipeur, le premier qui finit compte | [35], [16] |
| Jailbreak, banque | On peut rejoindre un vol déjà en cours | [28] |
| Mad City | Les gains de plusieurs vols ne s'additionnent pas | [29] |
| — | **Aucun jeu trouvé** où l'action va plus vite à plusieurs sur un même point de butin, ni où les autres joueurs voient la barre | recherche du 06/11 |

### 2.7 Lieu vide, fermé, « dedans »

| Jeu | Règle | Source |
| --- | --- | --- |
| Mad City | Icône sur la carte : en couleur = ouvert ; rouge et bleu avec une alarme = vol en cours ; grise = fermé | [29] |
| Jailbreak | Icônes qui clignotent pendant un vol ; le bouton pour voler n'apparaît plus quand c'est fermé ; les vitrines se réparent avec le temps | [28], [26] |
| GTA V / Online | Message « magasin fermé » | [6] |
| Thief Simulator | Une porte laissée ouverte trahit le passage | [22] |
| Payday 3 | Zones publique, privée, sécurisée, **affichées en haut de l'écran** | [17] |
| GTA Online | La règle change quand on sort une arme **à l'intérieur** du magasin | [6] |
| Jailbreak | Message « la police est entrée dans le bâtiment » ; véhicules interdits dans les lieux | [28] |
| esx_holdup ; qb-houserobbery | « Dedans » = un rayon de 20 m autour du magasin ; ou un intérieur à part, entrée à 1,5 m d'un point | [13], [36] |

### 2.8 Les actions maintenues dans les jeux d'affrontement

> Ici, un camp agit sur un objectif pendant que l'autre peut arriver : c'est notre situation (bandit qui fouille, police qui arrive).

**Durées**

| Jeu | Règle ou chiffre | Source |
| --- | --- | --- |
| Counter-Strike 2 | Poser la bombe : 3,2 s ; désamorcer : 10 s, ou 5 s avec le kit | [52] |
| Valorant | Poser : 4 s ; désamorcer : 7 s | [53] |
| Rainbow Six Siege | Poser ou désactiver : 0,5 s + 7 s (passé de 5 à 7 s) | [54], [55] |
| Dead by Daylight | Générateur : 90 s seul (passé de 80 à 90 s) ; **coffre : 8 s** | [58], [59], [60] |
| Fortnite (Créatif) | Coffre : 0,4 s | [65] |
| Apex Legends | Balise de réapparition : 5 s sans bouger (6 s ailleurs sur la même page) | [64] |
| Hunt: Showdown | Bannissement : un peu plus de 3 min ; extraction : 30 s dans la zone | [61], [62] |
| The Division (Dark Zone) | Extraction : 90 s d'attente, puis 30 s pour accrocher son sac | [63] |
| Rust | Caisse verrouillée : 15 min de piratage | [57] |
| Jailbreak, banque | Environ 5 min pendant lesquelles la banque peut être volée | [66] |
| Serveurs GTA RP (QBCore) | Coffre de petite banque : 18 à 30 s ; vitrine de bijouterie : 10 s | [67], [31] |
| Escape from Tarkov | Pas de durée fixe : les objets apparaissent un par un | [56] |

**Ce qui interrompt, et ce qu'on garde**

| Jeu | Règle | Source |
| --- | --- | --- |
| Counter-Strike 2 | Relâcher ou regarder ailleurs : **tout est perdu** ; tourner trop vite aussi. Être touché : sources contradictoires (NV) | [52], [69] |
| Valorant | Immobile pendant l'action ; **point de mi-parcours** : après 3,5 s, une annulation ne renvoie qu'à 3,5 s | [53] |
| Dead by Daylight | Le générateur **garde sa progression** quand on lâche ; il ne baisse (−0,25 par s) que si le tueur le frappe ; un raté coûte 10 % ; un coffre garde une progression partielle | [58], [59], [60] |
| Overwatch | Le point se vide environ 5 s après le départ des attaquants ; deux paliers gardés | [70] |
| Team Fortress 2 | Un point se vide en 90 s | [71] |
| Hunt: Showdown | Un ennemi dans la zone d'extraction relance le compte à rebours | [62] |
| Unity (documentation du moteur) | Conseil : remettre la barre à zéro si on lâche | [72] |

**Plusieurs joueurs sur le même objectif**

| Jeu | Règle | Source |
| --- | --- | --- |
| Dead by Daylight | Générateur : −15 % d'efficacité par réparateur en plus, soit environ ×1,7 à deux ; coffre : un autre joueur peut finir celui qu'on a commencé | [58], [60] |
| Team Fortress 2 | 2 joueurs = +50 %, puis chaque joueur en plus rapporte moins ; deux camps sur le point : rien ne bouge | [73] |
| Overwatch | Un défenseur présent gèle tout | [70] |
| Valorant | Un équipier peut reprendre un désamorçage à mi-parcours | [74] |
| Jailbreak | Deux voleurs à la caisse du magasin de beignets : le dernier qui a commencé touche l'argent (règle arbitraire, autre cas que [8]) ; le musée exige un 2e joueur pour une étape | [75], [76] |

**Ce que voit et entend l'adversaire**

| Jeu | Règle | Source |
| --- | --- | --- |
| Counter-Strike 2 | Le début de la pose s'entend partout ; la saisie du code reste secrète, ce qui permet de faire semblant | [52] |
| Valorant | Un son pour tous les joueurs à portée ; il devient plus aigu après la moitié | [53] |
| Dead by Daylight | Bruit d'un coffre : 20 m ; un raté fait un bruit fort | [60], [58] |
| Hunt: Showdown | Bannissement annoncé à tous, avec le pourcentage | [62] |
| Rust | Caisse verrouillée affichée sur la carte de tout le serveur | [57] |
| The Division ; Apex | Joueurs proches prévenus de l'extraction ; balise visible et audible | [63], [64] |
| Serveurs GTA RP (QBCore) | Police appelée dès le crochetage, avec un point sur sa carte | [10] |

**Recharges dans les mondes ouverts**

| Jeu | Règle | Source |
| --- | --- | --- |
| Escape from Tarkov | Butin tiré au début de chaque partie | [79] |
| Rust | Salles à énigmes : 30 min, mais le chrono **s'arrêtait quand un joueur était près** : des groupes restaient postés devant pour tout garder ; corrigé (lieu vide depuis 5 min) | [80] |
| DayZ | Objets non touchés retirés au bout de 15 min à 4 h ; réapparition quand le nombre passe sous un minimum | [81], [82] |
| Serveurs GTA RP (QBCore) | Caisse : 30 min, au moins 2 policiers en service ; petites banques 30 min, grandes 90 min | [83], [84] |
| GTA Online | Refaire un même braquage : 48 min ; Cayo Perico en solo : 144 min | [41] |
| Hunt: Showdown | Un bannissement par boss et par partie de 45 min | [85] |

**Articles de conception**

- « Playing With Tension » (Game Developer, 2015) : la tension fait le jeu ; un risque contre une récompense ajoute de l'enjeu [99].
- « Interruptible Actions » (fiche de motifs de jeu) : une action qu'on peut couper avant qu'elle change la partie laisse aux autres « a chance to affect this » [100].
- « Overwatch's Overtime » (Game Developer, 2016) : tant qu'une équipe tient l'objectif, le match reste disputé jusqu'au bout [98].
- **Accessibilité** : maintenir une touche demande plus d'effort que l'appuyer ; proposer un mode « appui simple » [101]. Sea of Thieves le fait : un appui lance le chrono, mais il faut rester à portée [102] ; Payday 2 aussi, en option [23].
- Interfaces d'application : 1 à 1,5 s de maintien pour une action réversible, 3 s pour une action définitive [103] (repère seulement : ce n'est pas un jeu).

### 2.9 Braquer le gérant (ajouté le 06/11 au soir, décision « comme un vrai criminel »)

| Jeu ou fait réel | Ce qui se passe | Source |
| --- | --- | --- |
| GTA V | Le caissier vide la caisse dans un sac et le lance au joueur ; braquage normal **400 à 950 $** ; caissier tué avant la fin : on tire dans la caisse soi-même, **120 à 240 $** ; 2e caisse 0 à 120 $ ; 1 étoile à la fin, 2 en sortant ; parfois le caissier sort un fusil après avoir payé | [104] |
| GTA Online | Jauge d'intimidation : plus elle est haute, plus le caissier remplit vite ; sac de **1 000 à 3 000 $** ; tirer dans la caisse va « nettement plus vite » mais rapporte moins (2e caisse < 500 $) ; arme sortie dans le magasin : 2 étoiles | [105] |
| Payday 2 (Diamond Store) | La carte du gérant désactive les alarmes : on la prend en l'attachant ou en le tuant | [107] |
| Réel (supérettes) | « Most convenience stores have a cash drop slot into a time-delay safe » : peu d'argent en caisse, coffre à ouverture différée que l'employé ne peut pas accélérer | [106] ; abc30 (Walgreens, « several minutes ») [108] |
| Réel (buraliste, Lyon 2013) | Pendant un braquage, le buraliste remet aussi une vingtaine de cartouches | `JEU-commerces.md` (session commerces) |

### 2.10 Règles du QG du 07/11 (discret ou bruyant, dispositifs, menace, pharmacie)

| Règle | Ce qu'elle dit | Repère cité par le QG | Source |
| --- | --- | --- | --- |
| Discret ou bruyant | Petit lieu crocheté : aucun signalement, chaleur +1 ou +2 ; gros lieu : alarme silencieuse, 20 s et zone ×2 si crocheté, tout de suite si forcé | Réel : alarme reliée au central ; *Payday 2* : alarme silencieuse de la banque | `GAME_DESIGN.md` §4, §5 (07/11) |
| Dispositifs de surveillance | Voisin, caméra, alarme silencieuse, garde, coffre à balise ; chacun source de signalement ; neutralisables ; retour après 15 min | *Payday 2* : caméras, gardes, lasers, serrure à retardement, brouilleur ; *Payday 3* : détecteur de mouvement | `GAME_DESIGN.md` §4 ; `Docs/Propositions/Dispositifs-de-surveillance.md` §6 |
| Menacer l'employé | 8 m, 6 s : pas d'alarme, clé ou code ; arme baissée : alarme 3 s plus tard ; c'est un braquage, donc une violence (créateur, 07/11 14 h 15 : « Vrai criminel gagne ») ; employé blessé ou tué : ni clé ni code | *ROB RUN* (idée remaniée) ; *Payday 2* (otages) | `GAME_DESIGN.md` §4 ; `Dispositifs-de-surveillance.md` §2 bis |
| Pharmacie | 3 lieux, 3 points (caisse 100-200, rayon, réserve), 9 h-20 h, stock 15 min, niveau 2 | — (décision du créateur) | `GAME_DESIGN.md` §4 ; `Docs/Propositions/Objets-du-jeu.md` §10 |
| Argent et sac | Billets, 6 emplacements, plus de poches, argent sans plafond mais « sale » | — | `GAME_DESIGN.md` §4 (07/11) |

## 3. Avis des joueurs

- **Payday 2** : le correspondant du bipeur est le personnage le plus détesté, des parties discrètes ratent faute de répondre à temps [35] ; « 1 second faster pager answering can make the difference » [38] ; les perceuses qui se bloquent exaspèrent [35]. → Une fenêtre trop serrée frustre : nos durées sont fixes et lisibles.
- **Payday 3** : pouvoir crocheter vite est l'une des rares qualités saluées [39] ; la discrétion à zones plaît [40].
- **GTA Online** : « cooldown simulator game » : les recharges vécues comme une corvée [41] ; une recharge de 2 h 30 sur un braquage a été mal reçue [42] ; des magasins fermés sans durée affichée laissent les joueurs perplexes [27]. → Recharge courte et **temps restant affiché**.
- **Jailbreak** : la rotation des lieux par groupes a déplu, puis a été retirée [28] ; attendre qu'un autre ait fini son vol frustre [37] ; les policiers qui attendent aux sorties sont mal vus [37]. → Tous nos lieux sont ouverts en même temps ; attendre devant une planque reste permis (`GAME_DESIGN.md` §5), c'est un choix de règle, pas un oubli.
- **Serveurs GTA RP** : un cambriolage réduit à un mini-jeu paraît « a little too simple » [43] ; des propriétaires veulent pouvoir changer de mini-jeu [44] ; **faille d'août 2026** : la récompense était validée par l'ordinateur du joueur, d'où des gains infinis [45]. → Le serveur tire et donne le butin ; essai « client tricheur ».
- **Thief (2014)** : le mini-jeu de crochetage, « repetitive » mais « never tedious » pour l'un [46], « the most disappointing part » pour l'autre [47]. → Avis partagés : on garde la touche maintenue (`GAME_DESIGN.md` §3 : une seule touche).
- **Counter-Strike 2** : un analyste veut un kit de désamorçage moins cher pour que les défenseurs tentent plus souvent de reprendre le terrain [86] ; la fin des faux désamorçages a déplu à une partie des joueurs [87]. → Pouvoir faire semblant est apprécié.
- **Valorant** : retarder le désamorçage rend la reprise « a nightmare for the defenders » [88] ; les joueurs lisent un signal visuel pour savoir s'ils ont encore le temps [89]. → Une barre lisible aide l'autre camp à décider.
- **Rainbow Six Siege** : avis partagés sur les 7 s : « it takes way to long » contre « Bomb is fine as it is » [90] ; avec 7 s, désactiver devient plus risqué [55].
- **Escape from Tarkov** : la fouille lente est jugée punitive (« how long do I sit there on this body and loot? ») [91] ; des sons de fouille plus forts gênent les joueurs seuls [78]. → Fouille courte ; petits sons entendus par le joueur seul.
- **Rust** : le chrono arrêté par la présence d'un joueur a poussé des groupes à camper les lieux [80]. → Notre recharge ne dépend jamais de la présence des joueurs.
- **DayZ** : désaccord sur le « loot cycling » (prendre et jeter un objet pour forcer la réapparition) [92], [93]. → Notre recharge compte depuis la première fouille du lieu : refouiller ne la relance pas.
- **Dead by Daylight** : réparations « a lot faster now, but I wouldn't say it's an unreasonable speed » [94].
- **Hunt: Showdown** : l'annonce du bannissement crée des embuscades voulues [95], [96] ; **The Division** : les 90 s d'extraction sont « an eventful minute and a half » [63]. → Une alarme qui dure crée le moment fort de la poursuite.
- **GTA Online** : « cooldown simulator » [41] ; « it took me 2 hours after playing last time » [97].

## 4. Ce qu'on retient pour POINT CHAUD (chiffre par chiffre)

> La fiche `TASKS/T06a-lieux-fouille-butin.md` cite ces lignes (R1 à R27). « Fixé » = déjà écrit dans `GAME_DESIGN.md` : ne change que sur décision du créateur. Tous ces chiffres sont des colonnes de `Data/` (`Lieux.csv`, `TypesLieux.csv`, `Fouille.csv`, `Butin.csv`).

| # | Chiffre ou règle | Valeur retenue | D'où elle vient | Sources |
| --- | --- | --- | --- | --- |
| R1 | Crocheter un point | **6 s** (E maintenu) ; **8 s** à l'armurerie | Fixé : 6 s (`GAME_DESIGN.md` §4, qui laisse les durées par lieu à `Lieux.csv`) ; 8 s à l'armurerie : fiche du QG du 20/10 et `Lieux_VilleNeuve.csv` (plus le lieu est risqué, plus c'est long ; bijouterie 10 s, banque 12 s). Dans la fourchette des objectifs disputés (3 à 10 s : Counter-Strike, Valorant, Rainbow Six ; coffre de Dead by Daylight 8 s) ; plus court qu'une caisse des jeux de braquage (10 s Jailbreak, 25 s serveurs RP) et qu'un coffre de Payday 2 (45 s), mais une supérette a 3 points : 18 s en douce pour tout le lieu. L'essai du créateur jugera | [52], [53], [54], [60], [8], [10], [1] |
| R2 | Forcer un point | **2 s** (Maj + E), alarme dès le début ; compte seulement si le joueur va au plus à la vitesse de marche (350 cm/s, `Joueur.csv`) au moment de la demande | Fixé (`GAME_DESIGN.md` §4). Partout, la façon bruyante prévient la police tout de suite (Jailbreak, GTA) ; la plus rapide coûte l'alarme (comme vider la caisse soi-même dans GTA). La vitesse de marche évite qu'un joueur qui arrive en courant (Maj tenue) force sans le vouloir | [8], [6] |
| R3 | Relâcher, s'éloigner, être mis à terre, plaqué, menotté | **La barre repart de zéro**, rien n'est gagné | Fiche du 20/10 ; règle de Payday 2, Payday 3, Counter-Strike et conseil de la documentation de Unity. Valorant (mi-parcours) et Dead by Daylight (tout gardé) le font pour des objectifs de 7 à 90 s ; question Q1 | [2], [4], [52], [72], [53], [58] |
| R4 | Points par lieu | Supérette 3, maison 3, armurerie 4 (ville neuve : bijouterie 4, entrepôt 5, banque 6, banque internationale 8) | `Lieux_VilleNeuve.csv` et fiche du 20/10 ; une supérette de Payday 2 a 2 à 4 points | [25] |
| R5 | Contenu par type de point | Caisse et coffre (**le même argent** ; le coffre ajoute une chance d'arme), réserve (moins d'argent, munitions, couteau), râtelier (armes) ; **la somme d'un lieu garde les fourchettes actuelles** (supérette 100-300, maison 50-150, armurerie 300-600 ; moyennes 200, 100, 450) ; seule exception : les coffres de la banque et des agences la nuit (+20 %, décision du créateur du 06/11, fiche TB1 B14) | qb-storerobbery tire la caisse et le coffre de la même façon (1 à 3 sacs de 250 à 450) et le coffre ajoute 10 % de montres : c'est notre règle (code relu le 06/11 ; une version précédente de cette étude disait « coffre = 2,5 fois la caisse », c'était faux). Une supérette de Payday 2 a 1 ou 2 caisses et un petit coffre. Chez nous : supérette caisse 40-120, coffre 40-120, réserve 20-60 ; armurerie caisse 120-240, coffre 120-240, réserve 60-120 ; maison coffre 30-90 et deux réserves 10-30. Montants par lieu : `JEU-COMPLET.md` §3 et ASR l.79 | [30], [25] |
| R6 | Alarme et chaleur dans une visite | Le lieu sonne **une fois par visite** (une visite dure jusqu'à la fin de la recharge) ; chaque bandit reçoit `CAMBRIOLAGE` (forcé ou vu) **ou** `CAMBRIOLAGE_DISCRET` **une fois par visite** ; la piste ne fait qu'un signalement par lieu tant que l'alarme sonne | qb-storerobbery : un seul appel toutes les 5 min ; Jailbreak : la police est prévenue une fois, au début ; `GAME_DESIGN.md` §8 : est recherché quiconque déclenche une alarme ; §5 : l'alarme d'un lieu est signalée « une fois » | [19], [8] |
| R7 | Son de l'alarme | Entendu à **100 m**, sonne **3 min**, avec une **lampe** rouge qui clignote, sonnerie en trille **différente du deux-tons de la police** ; les petits sons (crochetage, butin) ne sont entendus que par le joueur lui-même | 100 m : GTA Online ; 3 min, lampe, son différent : arrêté municipal de Fismes (le réel) ; petits sons : un bruit discret ne doit pas trahir (`GAME_DESIGN.md` §4) ; la session sons peut régler la portée (colonne de `Fouille.csv`) | [18], [48] |
| R8 | Recharge | **10 min par lieu** (banques : 15 et 20 min), pour tout le serveur, **à partir de la première alarme ou de la première fouille finie du lieu**, sans jamais s'arrêter ; le **temps restant est affiché** sur la plaque « VIDÉ » | Fixé (`GAME_DESIGN.md` §4 ; banques : `Lieux_VilleNeuve.csv`). Entre les jeux arcade (Jailbreak 5 à 8 min, délai par lieu) et les serveurs RP (30 min à 2 h) ; le temps affiché répond aux plaintes des joueurs de GTA Online ; un chrono qui s'arrête quand un joueur est près fait camper (Rust) | [26], [28], [13], [33], [83], [27], [41], [80] |
| R9 | Joueurs par point | **Un seul** ; deux bandits vident deux points différents en même temps | qb-houserobbery (« occupé ») ; bugs ou règles arbitraires de Jailbreak et de Payday 2 sans arbitrage ; aucun jeu de butin plus rapide à plusieurs (seuls les objectifs longs : Dead by Daylight × 1,7 à deux, Team Fortress 2 + 50 %) ; question Q3 | [36], [8], [75], [35], [58], [73] |
| R10 | Qui voit la barre | Tout joueur qui voit le fouilleur, à moins de **20 m** (Q2 = A, choix du créateur du 06/11) ; barre blanche (crocheter) ou jaune (forcer), jamais rouge (couleur de l'étiquette d'un recherché) | Aucun jeu de braquage trouvé ne montre la barre aux autres ; les jeux d'affrontement préviennent l'autre camp à portée (Counter-Strike, Valorant) ; le coffre de Dead by Daylight s'entend à **20 m**, et la zone d'un braquage d'esx_holdup fait **20 m** ; nos personnages n'ont pas encore de geste de fouille (T05a est « sans bras ni modèle ») : la barre le remplace | [52], [53], [60], [13] |
| R11 | Taille d'un point gris | **0,9 × 0,6 × 1,0 m**, la même pour tous les types (seule la forme change) ; 1,5 m entre deux points | 0,9 m : la partie accessible d'un comptoir de caisse fait 36 pouces (915 mm) de long au moins, et 1,0 m de haut = ce comptoir (915 mm au plus) plus la caisse (norme américaine d'accessibilité, 904.4.1, page relue le 06/11) ; 0,6 m : profondeur d'un plan de travail (norme européenne EN 1116, NV) ; 1,5 m : la portée d'action (2 m) moins la demi-profondeur d'un point, pour viser chaque point seul ; la session intérieurs garde aussi 1,5 m libres | [49] ; `Joueur.csv` |
| R12 | Taille des lieux, hauteur | Supérette 12 × 8 m, maison 10 × 8 m, armurerie 10 × 6 m ; hauteur par type = celle des bâtiments de la ville neuve (commerces 4,6 m, maison 6,0 m, entrepôt 11 m, banque 16 m, commissariat 13 m, planque 3,6 m) ; maison grise du quartier : 3,0 m (un seul niveau) | `Lieux_VilleNeuve.csv` ; `Tools/ville_neuve/blender/batiments.py` l.57-82 (`PROFILS`, `LIEUX`, session carte) | — |
| R13 | Distance d'action | 2 m, cône de 40° | Fixé (`GAME_DESIGN.md` §3, `Joueur.csv`) ; qb-houserobbery : 1,5 m | [36] |
| R14 | Contrôle des planques, du « dedans » et de la vue de la police (E6) | Toutes les **0,5 s** | Calcul : la mise à l'abri dure 10 s (`GAME_DESIGN.md` §10) et le repérage le plus court 1 s (`Police.csv`) ; 0,5 s = 5 % d'erreur sur 10 s ; 15 joueurs × 40 lieux = 600 tests de boîte par demi-seconde, négligeable | — |
| R15 | Lieux du quartier gris | 3 lieux (supérette, maison, armurerie), 2 planques (8 × 8 m), 1 extraction (10 × 10 m) | Fiche du QG du 20/10 (commit f0871b36, règles 1 et 5) ; `JEU-COMPLET.md` §5.5 ; tailles de `Lieux_VilleNeuve.csv` | — |
| R16 | Distance d'envoi | Objectifs : 150 m (valeur du moteur) ; lieux : toujours envoyés (murs, plaque et lampe visibles de loin) | `Actor.cpp` l.312 ; `Actor.h` l.333 (`bAlwaysRelevant`) | §5 |
| R17 | Crochetage vu | Alarme quand un policier (IA ou joueur) voit le crocheteur avec les règles de vue de la police : 40 m, 90°, 1 s de près (10 m), 3 s de loin, sans obstacle (Q6 = A, choix du créateur du 06/11) | Fixé (`GAME_DESIGN.md` §4 : « pas d'alarme tant qu'aucun policier ne voit le bandit ») ; « être vu » : `GAME_DESIGN.md` §5 et `Police.csv` ; ailleurs, le témoin met 7 à 20 s (Payday 2 et 3), mais chez nous c'est un policier | [16], [17], [22] |
| R18 | Sac plein, munitions au plafond | **Ce qui ne rentre pas reste dans le point** (« entamé »), qu'un autre bandit peut finir aux mêmes durées ; la police ne le saisit pas (il n'est porté par personne) ; il disparaît à la recharge | Cayo Perico (GTA Online) : sac plein, on ne ramasse plus rien et le reste demeure (ASR [8]) ; `GAME_DESIGN.md` §8 (la police saisit ce que porte le bandit) ; question Q4 | ASR [8] |
| R19 | Chances des armes et munitions | Celles de T03 (supérette : munitions 60 %, couteau 40 %, mitraillette 15 % ; maison : pistolet 50 %, deux réserves à 30 % et 20 % ; armurerie : lourdes 40 % sinon légères, couteau 40 %, mitraillette 30 %, mitrailleuse 10 %) | Hypothèses du QG du 20/10 (`Butin.csv`, T03), **sans source de jeu**, réglées par l'essai du créateur. Repère : qb-storerobbery donne 10 % de montres de luxe au coffre. Munitions « légères **ou** lourdes » : `GAME_DESIGN.md` §6 | [19] |
| R20 | Pied-de-biche (V1) | Forcer **25 % plus vite** pendant **10 min** | `TM3-fonctions-elements.md` l.191, validée par le créateur le 06/11 | — |
| R21 | Tirage vide | Le râtelier peut ne rien donner (42 %) : point « Vide », aucun crime, la fouille compte pour la recharge | Conséquence de R19 (0,6 × 0,7) ; « une ligne de pièces toujours » (T03) vaut pour les autres points | — |
| R23 | Braquage du gérant | Le gérant braqué remet **sa caisse** (la plus proche de lui ; au tabac, aussi le stock), **jamais le coffre** ; **même butin** qu'en forçant (Q7 = A, choix du créateur du 06/11) ; acte `BRAQUAGE_GERANT` (20, violence, piste : GTA V donne 2 étoiles au braquage d'une supérette) ; même voie pour le guichetier de la banque et des agences (accord de la banque) ; pas de `CAMBRIOLAGE_DISCRET` en plus | Caisse remise : GTA V et GTA Online [104], [105] ; pas de coffre : coffre à ouverture différée [106], [108] et choix des commerces ; même butin : l'échelle des gains d'argent-sac repose sur les sommes par lieu (R5). GTA V paie 3 à 4 fois plus en braquant : question Q7 | [104], [105], [106], [108] |
| R24 | Discret ou bruyant | Petit lieu crocheté : aucun signalement ; gros lieu (`alarme_silencieuse` = 1) : un crime `Alarme` / `CAMBRIOLAGE_DISCRET` par visite au premier crochetage, dont la piste tire `ALARME_SILENCIEUSE_CROCHETEE` (20 s, 60 m) | `GAME_DESIGN.md` §4, §5 (07/11) | §2.10 |
| R25 | Dispositifs | `Dispositifs.csv` ; coffret et boîtier coupés en 6 s (le geste du crochetage, R1) ; retour après 900 s ; détecteur : 1,8 m/s, 8 m, 90° | GD §3, §4 (07/11) ; proposition du QG (à valider, Q8) | §2.10 |
| R26 | Menacer l'employé | 8 m, 6 s ; c'est un braquage (violence, créateur 07/11) ; clé ou code : le point s'ouvre en 1 s pour ce bandit, jusqu'à la fin de la recharge ; menace puis caisse = un seul braquage (commerces) | GD §4 (07/11) ; 1 s = ramasser (GD §4, hypothèse) | §2.10 |
| R27 | Pharmacie | `CAISSE;RAYON;RESERVE`, caisse 100-200, soins, 900 s, 9 h-20 h | GD §4 ; `Objets-du-jeu.md` §10 | §2.10 |
| R22 | Chaleur du crochetage | `CAMBRIOLAGE_DISCRET` = **2** depuis le 07/11 (GD §4 : « +1 ou +2 » ; valeur de la piste) ; 5 le 06/11 | Session piste (`TASKS/JEU-piste.md` §6) : GTA V ne donne aucune étoile pour un délit que personne ne signale, mais jamais 0, sinon le porteur du sac perdrait son statut recherché | `JEU-piste.md` |

## 5. La méthode technique dans Unreal 5.8 (vérifiée dans les en-têtes)

> Chaque ligne a été relue le 06/11 sous `C:\Program Files\Epic Games\UE_5.8\Engine\` (« l. » = numéro de ligne ; chemins complets à partir de `Engine/`), puis contrôlée une seconde fois par un agent neuf (plus de 25 lignes, toutes justes). Le code du projet cité est celui de la branche du dossier (6e4146ff).

### 5.1 Ce qui existe déjà et qu'on garde

- **La touche E** (T02c) : `Source/HotPoint/Player/HotPointInteractif.h` l.33-42 (`DonnerInfoInteraction` : message et durée ; `Interagir` : serveur seulement). Le **serveur chronomètre** déjà l'action maintenue : `HotPointPersonnage.cpp` l.238-251 (il annule si la cible n'est plus disponible, hors de portée avec 80 cm de marge, si le joueur monte en voiture ou est à terre) et l.455-478 (`ServeurDebutInteraction`).
- **Les crimes et la chaleur** (T04) : `FHotPointCrime` (`Core/HotPointTypes.h` : `Type`, `Auteur`, `Victime` = « la personne touchée » l.50-52, `Lieu`, `ValeurButin`, `Acte`) ; `Heat/HotPointChaleur.cpp` l.200-209 (points de l'acte, plus 3 par 100 pièces) ; `Crime/HotPointCrimes.cpp` l.71-84 (tout crime rend l'auteur recherché, sauf un policier).
- **Les événements** (Core, à Ibrahim) : `OnVuParPolice`, `OnMisATerre`, `OnPlanque`, `OnButinPorte`, `OnCrime` (`Core/HotPointEvenements.h` l.19-36). **Deux ajouts sont demandés à Ibrahim par le créateur** : l'événement `OnFouille` et le champ `TypeLieu` de `FHotPointCrime` (aussi demandé par la session arrestation) ; sans eux, le repli passe par `OnCrime` (fiche, E14).
- **L'architecture** : chaque module ne dépend que de `Core` et `Data` et parle aux autres par des événements de Core (`ARCHITECTURE.md` §2, point 4, l.27 ; exception : l'interface d'interaction de `Player`, l.70). `Crime/Lieux/` et `Crime/Sac/` sont le même module (`Crime`).
- **Les tables** : `Source/HotPoint/Data/HotPointTableCsv.h` (le CSV lu directement dans l'éditeur, la Data Table livrée dans le jeu) ; `FHotPointLigneButin` (`Data/HotPointLignesJeu.h` l.96-123). Le dossier `Data/` est aussi copié dans le paquet (`Config/DefaultGame.ini` l.25-26) : un CSV d'une autre session (ville neuve, intérieurs) se lit sur le disque dans le jeu livré, comme `Cassables.csv`.
- **La police** : elle construit tout le maillage de navigation au départ, sur le serveur (`Police/HotPointPolice.cpp` l.63-102, `OnWorldBeginPlay`) ; elle ne vise que les recherchés (`Police/HotPointPolicierIA.cpp` l.239-248) et n'apparaît que s'il y en a (`Police/HotPointPolice.cpp` l.589-612) ; un policier IA a un état de joueur réglé sur « police » (`HotPointPolicierIA.cpp` l.59).
- **Les essais réseau** : `Tests/HotPointT05bTest.cpp` l.1490-1505 (hôte et invité dans un seul programme, 50 ms par sens, 1 % de pertes) ; `Personnages/Tests/HotPointTP1ReseauTest.cpp` l.688 (`HotPoint.TP1.ServeurDedie`).

### 5.2 Ce qu'on ajoute, et pourquoi cette méthode

| Besoin | Méthode retenue | En-têtes et code vérifiés | Écartée, et pourquoi |
| --- | --- | --- | --- |
| **Poser un lieu gris** | Un acteur `AHotPointLieu` créé par le serveur, une ligne de `Lieux.csv` par lieu, dans `UHotPointLieux::OnWorldComponentsUpdated` (avant le début du jeu) ; **toujours envoyé à tous** (une quarantaine d'acteurs endormis) pour que murs, plaque et lampe se voient de loin ; chaque client construit les murs lui-même à partir de la ligne (cubes du moteur, `/Engine/BasicShapes/Cube`), aucune géométrie n'est envoyée ; hauteur des murs = celle du lieu. Aucune carte modifiée | `Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h` l.333 (`bAlwaysRelevant`), l.759 (`SetReplicates`) ; `Engine/Source/Runtime/Engine/Public/Subsystems/WorldSubsystem.h` l.49 (`OnWorldComponentsUpdated`), l.42-43 (`OnWorldBeginPlay`) | Lieux placés à la main dans la carte : il faudrait verrouiller et modifier `L_Quartier_Proto` à chaque essai ; distance d'envoi de 150 m pour les lieux : murs et lampe d'alarme disparaîtraient au-delà |
| **Un objectif** (caisse, coffre, réserve ; en J2, distributeur et coffre du yacht) | Une seule classe `AHotPointObjectif`, dont le **type** vient du CSV ; elle met en œuvre `IHotPointInteractif`. Variables répliquées : `Etat` (plein, entamé, vide), `Occupant`, `DebutServeurS`, `DureeS`, `bForce` | `Actor.h` l.759 ; `Engine/Source/Runtime/Engine/Public/Net/UnrealNetwork.h` l.277 (`DOREPLIFETIME_CONDITION`) | Une classe par type : la même logique recopiée 5 fois |
| **Coût réseau** des ~100 objectifs | Après la pose : `SetNetDormancy(DORM_DormantAll)` ; avant chaque changement : `FlushNetDormancy()`. Un objectif endormi n'envoie rien. Distance d'envoi : celle du moteur, 150 m (`SetNetCullDistanceSquared`, 225 000 000 cm²) | `Actor.h` l.3174, l.3178, l.4648 (`SetNetCullDistanceSquared` ; l'accès direct, l.898-900, est déprécié depuis 5.5) ; `Engine/Source/Runtime/Engine/Private/Actor.cpp` l.312 (150 m par défaut) ; `Engine/Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.3603-3604 (`DORM_DormantAll`), l.3608 (`DORM_Initial`) | `DORM_Initial` : réservé aux acteurs placés dans la carte ; `bAlwaysRelevant` pour les objectifs : 100 acteurs envoyés aux 15 joueurs partout |
| **La barre vue des autres** | L'objectif réplique `Occupant`, `DebutServeurS` et `DureeS` ; chaque client calcule `(temps du serveur − DebutServeurS) / DureeS` et dessine la barre (blanche ou jaune) à moins de 20 m. Le serveur seul décide de la fin | `Engine/Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72 (`GetServerWorldTimeSeconds`) | Répliquer le pourcentage à chaque image : 60 envois par seconde pour rien |
| **Savoir qu'une fouille commence ou s'arrête** | Deux fonctions **ajoutées à `IHotPointInteractif` avec un corps vide par défaut** : `DebutMaintien(Acteur)` et `FinMaintien(Acteur, bTermine)`, appelées par le personnage sur le serveur à **chaque** changement de cible : nouvelle demande (l.455-478 ; l'ancienne cible, remplacée l.475, reçoit `FinMaintien` d'abord), `ServeurFinInteraction`, sa boucle (l.238-251), `MonterDans` (l.503), sa destruction (`EndPlay`). **Garde-fou** : l'objectif occupé vérifie toutes les 0,5 s que son occupant existe et le vise encore (`GetCibleMaintenue()`, lecture seule) | `Player/HotPointInteractif.h` l.33-42 ; `HotPointPersonnage.cpp` l.238-251, l.455-483, l.503 | Le plan (`JEU-COMPLET.md` l.646) disait « l'interface ne change pas » : sans ces appels, l'objectif ne sait ni qui le fouille ni quand ça commence. Autre voie étudiée : l'objectif interroge les personnages proches sans rien changer à l'interface ; il ne saurait le début du forçage qu'au prochain contrôle (alarme en retard), et il faudrait interroger tous les personnages pour 100 objectifs |
| **Maj + E** | `ServeurDebutInteraction(AActor* Cible, bool bForcer)` ; le forçage ne compte que si le joueur va au plus à la vitesse de marche ; `EstForcageDemande()` rend, pendant un maintien, la valeur gardée (serveur et hôte), sinon la touche Maj locale (affichage) | `HotPointPersonnage.h` l.104-108 ; `Engine/Source/Runtime/CoreUObject/Public/UObject/ObjectMacros.h` l.1060 (`WithValidation`, inutile ici : le serveur vérifie déjà portée, camp, état et vitesse) | Une deuxième touche (F pour forcer) : contraire à « une seule touche, E » (`GAME_DESIGN.md` §3) |
| **Le tirage** | `FRandomStream` du serveur (graine fixe dans les essais), lignes du lieu et du type d'objectif, groupes exclusifs | `Engine/Source/Runtime/Core/Public/Math/RandomStream.h` l.19, l.209 (`RandRange`) | Tirer chez le client : la faille des serveurs RP d'août 2026 [45] |
| **Le son de l'alarme** | Un son calculé (sonnerie en trille), comme le moteur des voitures : un `USynthComponent`, lancé chez chaque joueur quand la variable répliquée `AlarmeDepuisS` du lieu change ; portée réglée par l'atténuation (100 m, `Fouille.csv`) | `Engine/Source/Runtime/AudioMixer/Public/Components/SynthComponent.h` l.79 (`USynthComponent`), l.350 (`OnGenerateAudio`) ; `Source/HotPoint/Vehicles/Voiture/HotPointSonVoiture.h` l.37 ; `Engine/Source/Runtime/Engine/Classes/Engine/Attenuation.h` l.95 (`FalloffDistance`) | un deux-tons : il ressemble aux véhicules de police (l'arrêté [48] veut un son différent des secours) |
| **« Dedans »** | Une fonction pure du module `Data`, `HotPointLieuxGeometrie::EstDedans(Monde, Position)` : boîte orientée de chaque lieu de la carte (taille de `Lieux.csv`, hauteur du type dans `TypesLieux.csv`), ou les boîtes de `Data/Interieurs/Volumes_Interieurs.csv` quand le lieu en a. `Weapons/`, `Prison/` et `Heat/` peuvent l'appeler (ils dépendent de `Data`). Les planques se testent toutes les 0,5 s (minuterie), joueurs en voiture compris | `Engine/Source/Runtime/Engine/Classes/Components/BoxComponent.h` l.39, l.43 ; `Engine/Source/Runtime/Engine/Public/TimerManager.h` l.167 (`SetTimer`) | `AVolume::EncompassesPoint` (`Engine/Source/Runtime/Engine/Classes/GameFramework/Volume.h` l.52) : demande un volume dessiné dans l'éditeur ; événements de chevauchement (`Engine/Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` l.418, l.1468, l.1475) : un joueur assis dans une voiture n'a plus de collision (`HotPointPersonnage.cpp` l.508) ; une fonction dans `Crime/` : les autres modules ne pourraient pas l'appeler |
| **La police IA contourne les murs gris** | Les lieux sont posés avant que la police construise le maillage (`OnWorldComponentsUpdated` avant `OnWorldBeginPlay`) : leurs murs y entrent comme un décor ; le sol garde sa navigation | `WorldSubsystem.h` l.42-43, l.49 ; `Police/HotPointPolice.cpp` l.63-102 (`Nav->Build()`) | `UNavModifierComponent` (`Engine/Source/Runtime/NavigationSystem/Public/NavModifierComponent.h` l.49) : il marque **toutes** les parties de l'acteur qui ont une collision (`NavigationSystem/Private/NavModifierComponent.cpp` l.138-160), donc le sol aussi, et l'intérieur deviendrait inatteignable ; maillage dynamique (`NavigationSystem/Public/NavigationData.h` l.523-532) : plus cher et inutile |
| **La recharge du lieu** | Le serveur note l'heure de fin (`RechargeFinS`, temps du serveur) dès la première alarme ou la première fouille finie, et la réplique ; une minuterie remet les points pleins ; rien ne l'arrête | `GameStateBase.h` l.72 ; `TimerManager.h` l.167 | Une horloge par client : elle dériverait ; un chrono qui s'arrête quand un joueur est près : il fait camper (Rust [80]) |
| **Rattrapage** (joueur qui arrive ou revient de loin) | Rien à ajouter : quand un acteur devient pertinent pour une connexion, nouvelle ou non, le moteur ouvre son canal et envoie tout son état dans le premier envoi. L'essai par la distance couvre donc aussi l'arrivée en cours de partie | `Engine/Source/Runtime/Engine/Classes/Engine/EngineTypes.h` l.3851 (`bNetInitial`) ; `Actor.h` l.4648 ; `Actor.cpp` l.312 | Une liste globale comme la casse (`VilleNeuve/CasseMonde.h` l.12, l.30) : utile pour 37 000 objets sans acteur ; ici chaque objectif est déjà un acteur |
| **Vue de la police sur un crocheteur** (Q6 = A) | Tant que quelqu'un crochète, le lieu teste toutes les 0,5 s chaque pion de la police (`AHotPointEtatJoueur::De(pion)->GetEquipe()`) : distance, angle et temps de repérage de `Police.csv`, un rayon de visée sans obstacle. Aucun appel au module `Police` | `Core/HotPointEtatJoueur.h` l.23, l.25 ; `Police/HotPointPolicierIA.cpp` l.59 ; `Data/Police.csv` | Attendre `OnVuParPolice` : il ne part que pour un recherché (`HotPointPolicierIA.cpp` l.239-248) |
| **Prévenir les autres modules** (commerces, banque, piste, arrestation) | Par Core seulement : `OnCrime` (début d'un forçage, fin d'une fouille), et `OnFouille` demandé à Ibrahim ; les autres modules lisent les tables `DT_Lieux`, `DT_TypesLieux` et `DT_Butin` | `ARCHITECTURE.md` §2, point 4 (l.27) et l.70 ; `Core/HotPointTypes.h` | Des rappels C++ du sous-système : un autre module devrait inclure `Crime/` ; mettre l'objectif dans `Victime` : ce champ veut dire « la personne touchée » (l.50-52) |
| **Mesures** | `Saved/Mesures/fouilles.csv`, colonnes communes en tête (`partie` = `FApp::GetSessionId()`, `temps_s`, `joueur`) | `Engine/Source/Runtime/Core/Public/Misc/App.h` l.292 | — |
| **Essais réseau** | Comme T05b : `PIE_ListenServer`, 2 joueurs, émulation de 50 ms par sens et 1 % de pertes ; serveur dédié simulé comme TP1 : `PIE_Client` et `bLaunchSeparateServer` ; charge : 15 joueurs simulés | `Engine/Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100, l.380, l.506 ; `Engine/Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlayNetworkEmulationSettings.h` l.43 ; `Tests/HotPointT05bTest.cpp` l.1490-1505 | — |

### 5.3 Ce qu'on ne prend pas

- **Le système d'interaction de Lyra** et le Gameplay Ability System : ils remplaceraient la touche E de T02c et les armes de T05a/T05b, déjà codées et essayées (`JEU-COMPLET.md` §8).
- **Un mini-jeu de crochetage** : avis partagés (§3) ; `GAME_DESIGN.md` §3 veut une seule touche, maintenue.
- **Les Smart Objects** pour les objectifs : ils servent à faire agir des PNJ ; nos objectifs sont utilisés par des joueurs, sur le serveur, par la touche E.

## 6. Questions au créateur (une seule fois, 06/11)

> **Réponse du créateur (06/11, 22 h 46) : « A partout »** : Q1 à Q7 = A.
> **Réponse du créateur (07/11, 14 h 37) : « A partout »** : Q8 = A (dispositifs du QG au quartier gris), Q9 = A (l'armurerie est un gros lieu), Q10 = A (dès le prototype, essai à l'ARRÊT J2). Questions et choix : fiche T06a.

**Q1. Tu relâches E pendant un crochetage : que devient la barre ?**
- A : elle repart de zéro, rien n'est gagné.
- B : elle redescend lentement ; tu peux reprendre où tu en étais.
- C : la moitié est gardée.
- **Recommandation : A.** C'est la règle de Payday 2, Payday 3 et Counter-Strike [2], [4], [52]. Valorant (C) et Dead by Daylight (B) gardent la progression, mais pour des objectifs de 7 à 90 s [53], [58]. Un crochetage dure 6 s : tout perdre reste supportable, et ça garde la tension quand la police arrive.

**Q2. Qui voit la barre d'un joueur qui fouille ?**
- A : tout joueur qui le voit, à moins de 20 m (police comprise).
- B : seulement les bandits.
- C : lui seul.
- **Recommandation : A.** Nos personnages n'ont pas encore de geste pour crocheter ou forcer (T05a est « sans bras ni modèle ») : sans la barre, un policier qui voit un bandit penché sur une caisse ne verrait rien se passer. Les jeux d'affrontement montrent l'action à l'autre camp à portée (Counter-Strike, Valorant, Dead by Daylight) [52], [53], [60], et les joueurs s'en servent pour décider [89].

**Q3. Deux bandits sur le même point**
- A : un seul à la fois ; l'autre prend le point suivant.
- B : à deux, ça va plus vite.
- **Recommandation : A.** Aucun jeu de braquage trouvé ne va plus vite à plusieurs sur un point [36] ; seuls les objectifs longs le font (Dead by Daylight : ×1,7 à deux) [58]. Sans cette règle, Jailbreak et Payday 2 ont eu des bugs ou des règles arbitraires (personne ne gagne, le dernier arrivé gagne, le butin en double) [8], [75], [35]. À plusieurs, on vide plus vite le lieu en prenant chacun son point.

**Q4. Ton sac est plein pendant une fouille**
- A : ce qui ne rentre pas reste dans le point ; un autre bandit peut venir le prendre.
- B : ce qui ne rentre pas est perdu.
- C : impossible de commencer une fouille si le sac ne peut pas tout prendre.
- **Recommandation : A.** C'est ce que fait GTA Online (Cayo Perico) : le butin qu'on ne peut pas porter reste sur place (ASR [8]). Ça donne une raison de venir à deux. La session argent-sac est d'accord (06/11).

**Q5. Les planques et les points d'extraction se voient-ils pour la police ?**
- A : oui, comme pour les bandits.
- B : non, seulement pour les bandits.
- **Recommandation : A.** Ils sont fixes (6 planques et 4 extractions sur la ville neuve) : les policiers les connaîtraient vite. Les afficher à tous rend le jeu juste dès la première partie, et attendre devant une planque est déjà permis (`GAME_DESIGN.md` §5).

**Q6. Un policier voit un bandit qui crochète (pas encore recherché) : que se passe-t-il ?**
- A : l'alarme du lieu part, si le policier (IA ou joueur) le voit 1 à 3 s, avec les règles de vue de la police (40 m, 90°, sans obstacle).
- B : on demande à Ibrahim que la police IA repère aussi un bandit non recherché qui commet un délit.
- C : rien ; seul un bandit déjà recherché qui est vu fait partir l'alarme (la règle « pas d'alarme tant qu'aucun policier ne le voit » change).
- **Recommandation : A.** Aujourd'hui, la police IA ne vise que les recherchés (`Police/HotPointPolicierIA.cpp` l.239-248) : sans choix, un crocheteur ne serait jamais repéré (relecture du 06/11). A applique la règle que tu as déjà (`GAME_DESIGN.md` §4) avec les chiffres de vue de la police (`Police.csv`), sans toucher au code d'Ibrahim. Payday 3 fait pareil avec ses employés témoins [17].

**Q7. Braquer le gérant rapporte-t-il plus que forcer la caisse ?** (ajoutée le 06/11 au soir)
- A : le même butin. L'intérêt du braquage : braqué, le gérant ne sonne pas tout de suite ; le prix : c'est une violence (la police tire) et le gérant peut riposter.
- B : le double.
- C : comme dans GTA V, environ 3 fois plus (400-950 $ contre 120-240 $) [104].
- **Recommandation : A.** L'échelle des gains et le plafond du sac reposent sur les sommes par lieu (R5) ; le braquage change le risque, pas le butin. Un seul chiffre à changer (`braquage_bonus_pct`) si l'essai montre que personne ne braque.

**Décisions générales du plan qui bloquent la fouille** (posées par la session d'origine, `JEU-COMPLET.md` §7, pas reposées ici) : **1** (la carte du jeu : lieux habillés sur la ville neuve), **4** (le gérant pendant un vol : tranchée le 06/11 à 21 h 40, « comme un vrai criminel »), **5** (les lieux de J2 : bars, tabacs, distributeurs, banque, commissariat), **6** (les horaires : sens du « fermé »), **8** (les intérieurs). La décision 3 est faite (`main` à jour, 6e4146ff).

## 7. Sources

Pages ouvertes le 06/11/2026 (sauf mention « NV »).

- [1] Payday 2, coffres : https://payday.fandom.com/wiki/Safe_(Payday_2)
- [2] Payday 2, Nimble : https://payday.fandom.com/wiki/Nimble
- [3] Payday 2, portes : https://payday.fandom.com/wiki/Doors
- [4] Payday 3, serrures et coffres : https://payday.fandom.com/wiki/Locks_%26_Safes
- [5] Payday 3, nouvelles compétences (2025) : https://www.paydaythegame.com/news/payday3/2025/10/updated-skill-system-preview/
- [6] GTA V et GTA Online, braquages : https://gta.fandom.com/wiki/Robberies
- [7] GTA Vice City, braquages de magasins : https://gta.fandom.com/wiki/Store_Robberies
- [8] Jailbreak, station-service : https://jailbreak.fandom.com/wiki/Gas_Station
- [9] Mad City, bijouterie : https://mad-city.fandom.com/wiki/Eternal_Jewelers
- [10] qb-storerobbery, client : https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/client.lua
- [11] qb-houserobbery, réglages : https://raw.githubusercontent.com/qbcore-framework/qb-houserobbery/main/config.lua
- [12] Peuren Burglary : https://peuren.gitbook.io/peuren/peuren_burglary/configuration/basic-configuration
- [13] esx_holdup, réglages : https://raw.githubusercontent.com/esx-framework/esx_holdup/main/config.lua
- [14] Hitman 3, serrures : https://www.gamepressure.com/hitman-iii/lock-how-to-open-it/z0e227
- [15] Rust, caisse verrouillée : https://wiki.facepunch.com/rust/locked-crate
- [16] Payday 2, discrétion : https://payday.fandom.com/wiki/Stealth
- [17] Payday 3, discrétion sociale : https://payday.fandom.com/wiki/Social_Stealth
- [18] GTA Online, événement « braquage de magasin » : https://gta.fandom.com/wiki/Random_Event:_Shop_Robbery
- [19] qb-storerobbery, documentation : https://qbcore.org/docs/qbcore-resources/qb-storerobbery
- [20] Serveur CMG, braquage de magasin : https://wiki.cmgstudios.net/guides/heists-robberies/store-robbery
- [21] Teardown, sécurité : https://teardown.fandom.com/wiki/Security
- [22] Thief Simulator, police : https://thief-simulator.fandom.com/wiki/Police
- [23] Payday 2, mode bascule : https://overkill-archive.starbreeze.com/?p=14354
- [24] Payday 3, guide du crochetage : https://ggrecon.com/guides/payday-3-lockpicking-safe-cracking
- [25] Payday 2, Four Stores : https://payday.fandom.com/wiki/Four_Stores
- [26] Jailbreak, bijouterie : https://jailbreak.fandom.com/wiki/Jewelry_Store
- [27] GTA Online, discussion Steam sur les magasins fermés : https://steamcommunity.com/app/271590/discussions/0/1457328927848775015
- [28] Jailbreak, braquages : https://jailbreak.fandom.com/wiki/Robberies_%26_Heists
- [29] Mad City, braquages : https://mad-city.fandom.com/wiki/Heists
- [30] qb-storerobbery, serveur : https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/server.lua
- [31] qb-jewelery, réglages : https://raw.githubusercontent.com/qbcore-framework/qb-jewelery/main/config.lua
- [32] 3m house robbery : https://3m-studio.gitbook.io/3m-documentation/free-resources/3m-house-robbery/configuration.md
- [33] Règlement du serveur Oasis : https://sites.google.com/view/oasis-pd-sops/rules-of-engagement-robberies-heists-etc
- [34] Règlement du serveur Meridian : https://meridianroleplay.gitbook.io/userguide/state-laws/criminal-roleplay
- [35] Payday 2, avis (TV Tropes) : https://tvtropes.org/pmwiki/pmwiki.php/YMMV/Payday2
- [36] qb-houserobbery, client : https://raw.githubusercontent.com/qbcore-framework/qb-houserobbery/main/client.lua
- [37] Jailbreak, avis (TV Tropes) : https://tvtropes.org/pmwiki/pmwiki.php/YMMV/JailbreakRoblox
- [38] Payday 2, discussion Steam (bipeur) : https://steamcommunity.com/app/218620/discussions/8/3096760955440622668
- [39] Payday 3, critique : https://wildcatchronicle.org/14576/reviews/payday-3-is-fun-with-friends-but-needs-some-work/
- [40] Payday 3, discussion Steam : https://steamcommunity.com/app/1272080/discussions/0/3879344463509202760
- [41] GTA Online, « cooldown simulator » : https://www.gtabase.com/articles/grand-theft-auto-v/gta-online-has-become-a-cooldown-simulator-game-and-here-s-why
- [42] GTA Online, avis (TV Tropes) : https://tvtropes.org/pmwiki/pmwiki.php/YMMV/GrandTheftAutoOnline
- [43] qb-houserobbery, forum cfx.re : https://forum.cfx.re/t/release-free-qb-houserobbery-wip/4754098
- [44] qb-storerobbery, demande n° 57 : https://github.com/qbcore-fivem/qb-storerobbery/issues/57
- [45] qb-storerobbery, faille n° 72 (août 2026) : https://github.com/qbcore-fivem/qb-storerobbery/issues/72
- [46] Thief (2014), critique BGR : https://bgr.com/general/thief-review-playstation-4/
- [47] Thief, Game Informer : https://gameinformer.com/games/thief/b/pc/archive/2013/06/12/what-playing-thief-taught-me-about-stealing
- [48] Arrêté municipal de Fismes sur les alarmes audibles de la voie publique, article 4 (texte relu le 06/11) : https://www.fismes.fr/wp-content/uploads/sites/64/koba-documents/ARRETE-DIV-18-15-REGLEMENTNT-INSTALLATION-ET-UTILISATION-SYSTEMES-ALARME-SONORE-AUDIBLES-VOIE-PUBLIQUE.pdf
- [49] Norme américaine d'accessibilité 2010, chapitre 9 (904.4.1, comptoirs) : https://www.access-board.gov/ada/chapter/ch09/ (904.4.1 relu le 06/11 : « 36 inches (915 mm) high maximum above the finish floor »)
- [51] Payday 2, discussion Steam (coffrets de dépôt, NV : un seul joueur) : https://steamcommunity.com/app/218620/discussions/8/1474222595303428323
- [52] Counter-Strike, C4 : https://counterstrike.fandom.com/wiki/C4_Explosive
- [53] Valorant, Spike : https://valorant.fandom.com/wiki/Spike
- [54] Rainbow Six Siege, bombe : https://rainbowsix.fandom.com/wiki/Bomb_(Siege)
- [55] Rainbow Six Siege, Ember Rise (PC Gamer) : https://www.pcgamer.com/how-rainbow-six-siege-ember-rises-less-flashy-changes-will-shake-up-the-meta/
- [56] Escape from Tarkov, fouille : https://escapefromtarkov.fandom.com/wiki/Search
- [57] Rust, caisse verrouillée : https://wiki.rustclash.com/entity/locked-crate
- [58] Dead by Daylight, générateurs : https://deadbydaylight.wiki.gg/wiki/Generators
- [59] Dead by Daylight, mise à jour 6.1.0 : https://www.dexerto.com/dead-by-daylight/dead-daylight-update-6-1-0-patch-notes-1876663/
- [60] Dead by Daylight, coffres : https://deadbydaylight.wiki.gg/wiki/Chests
- [61] Hunt: Showdown, bannissement : https://huntshowdown.wiki.gg/wiki/Banishing
- [62] Hunt: Showdown, modes de jeu : https://huntshowdown.fandom.com/wiki/Game_Modes
- [63] The Division, Dark Zone (PC Gamer) : https://www.pcgamer.com/dark-zone-guide-the-division/
- [64] Apex Legends, balise : https://apexlegends.wiki.gg/wiki/Respawn_Beacon
- [65] Fortnite Créatif, coffres (forum Unreal) : https://forums.unrealengine.com/t/legendary-tier-6-chests-and-custom-chests-take-around-3-5-seconds-to-open-instead-of-the-usual-0-4-seconds/1902141
- [66] Jailbreak, banque : https://jailbreak.fandom.com/wiki/Rising_City_Bank
- [67] qb-bankrobbery, Fleeca : https://github.com/qbcore-framework/qb-bankrobbery/blob/main/client/fleeca.lua
- [69] Guide CS2 (NV pour les dégâts) : https://csdb.gg/guides/how-to-defuse-cs2/
- [70] Overwatch, capture de point : https://www.icy-veins.com/overwatch/overwatch-point-capture-assault-game-mode-guide
- [71] Team Fortress 2, temps des points : https://wiki.teamfortress.com/wiki/Control_Point_timing
- [72] Unity, actions maintenues : https://docs.unity3d.com/Packages/com.unity.inputsystem@0.9/manual/Interactions.html
- [73] Team Fortress 2, points de contrôle : https://wiki.teamfortress.com/wiki/Control_point_(objective)
- [74] Valorant, guide du Spike : https://beebom.com/valorant-spike-guide/
- [75] Jailbreak, magasin de beignets : https://jailbreak.fandom.com/wiki/Donut_Shop
- [76] Jailbreak, braquages : https://jailbreak.fandom.com/wiki/Robberies
- [78] Escape from Tarkov, sons (Mein-MMO) : https://mein-mmo.de/en/all-shooter-players-want-better-sound-but-in-escape-from-tarkov-it-is-now-too-good,1115647
- [79] Escape from Tarkov, butin : https://escapefromtarkov.fandom.com/wiki/Looting
- [80] Rust, « Pivot or Die » (PC Gamer) : https://www.pcgamer.com/games/survival-crafting/rusts-pivot-or-die-update-was-meant-to-shake-up-the-meta-but-its-a-nightmare-for-solo-survivors-that-leaves-me-no-choice-but-to-die/
- [81] DayZ, économie du butin : https://dayz.fandom.com/wiki/Central_Loot_Economy
- [82] DayZ, économie centrale : https://xgamingserver.com/docs/dayz/central-economy
- [83] qb-storerobbery, réglages : https://github.com/qbcore-framework/qb-storerobbery/blob/main/config.lua
- [84] qb-bankrobbery, serveur : https://github.com/qbcore-framework/qb-bankrobbery/blob/main/server/main.lua
- [85] Hunt: Showdown, chasse : https://huntshowdown.wiki.gg/wiki/Bounty_Hunt
- [86] CS2, prix du kit (Insider Gaming) : https://insider-gaming.com/counter-strike-2-analyst-spunj-suggests-lowering-the-cts-defuse-kit-price/
- [87] CS2, fin des faux désamorçages : https://www.gamepressure.com/newsroom/no-more-popular-bomb-trick-in-cs2-valve-has-just-nerfed-it/ze8796
- [88] Valorant, après la pose (Dignitas) : https://dignitas.gg/articles/analyzing-the-post-plant-meta-in-valorant
- [89] Valorant, signal visuel (Dexerto) : https://dexerto.com/valorant/easy-valorant-trick-always-lets-you-know-when-the-spike-is-about-to-blow-1371026
- [90] Rainbow Six Siege, discussion Steam : https://steamcommunity.com/app/359550/discussions/0/1698294337766173812/
- [91] Escape from Tarkov, fouille (Dexerto) : https://www.dexerto.com/escape-from-tarkov/summit1g-explains-how-escape-from-tarkov-looting-system-punishes-kills-1337715/
- [92] DayZ, discussion Steam : https://steamcommunity.com/app/221100/discussions/0/3823048293515824375/
- [93] DayZ, discussion Steam : https://steamcommunity.com/app/221100/discussions/0/2145343824290342119/
- [94] Dead by Daylight, discussion Steam : https://steamcommunity.com/app/381210/discussions/0/3810656323976956530/
- [95] Hunt: Showdown, discussion Steam : https://steamcommunity.com/app/594650/discussions/8/3819654644924214935/
- [96] Hunt: Showdown, Game Informer : https://www.gameinformer.com/gamescom-2018/2018/08/21/hunt-showdown-coming-to-xbox-game-preview
- [97] GTA Online, discussion Steam : https://steamcommunity.com/app/271590/discussions/0/3809534059882682448/
- [98] « Overwatch's Overtime » (Game Developer) : https://www.gamedeveloper.com/design/overwatch-s-overtime
- [99] « Playing With Tension » (Game Developer) : https://www.gamedeveloper.com/design/playing-with-tension
- [100] « Interruptible Actions » : https://math.vu.nl/~eliens/demo/pattern-interruptibleactions.html
- [101] Game Accessibility Guidelines, touches maintenues : https://gameaccessibilityguidelines.com/avoid-provide-alternatives-to-requiring-buttons-to-be-held-down/
- [102] Sea of Thieves, interaction par simple pression : https://support.seaofthieves.com/articles/360026570754
- [103] Maintenir une touche dans une interface (dev.to) : https://dev.to/tomj/why-holding-buttons-is-superior-to-confirmation-dialogs-in-ux-design-1fic
- ASR [8] : voir `TASKS/JEU-argent-sac-rangement.md`, source [8] (Cayo Perico).
- [104] GTA V, braquage de magasin (grandtheftwiki) : https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V (lue le 06/11 au soir)
- [105] GTA V et GTA Online, braquages (gta.wiki) : https://gta.wiki/w/Robberies (lue le 06/11 au soir)
- [106] Wikipedia, « Convenience store crime » : https://en.wikipedia.org/wiki/Convenience_store_crime (lue le 06/11 au soir)
- [107] Payday 2, Diamond Store (Payday Wiki, NV : résumé de recherche) : https://payday.fandom.com/wiki/Diamond_Store
- [108] abc30, coffres à ouverture différée : https://abc30.com/walgreens-time-delay-safe-security-pharmacies/2955309/ (lue le 06/11 au soir)
