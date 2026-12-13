# Le commissariat : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Réapparition** : les jeux mettent la police près de ses voitures (Jailbreak a supprimé le départ qui en était loin [34]). Contre les bandits qui attendent à la sortie, un serveur « gendarmes et voleurs » de GTA San Andreas protège 15 s des tirs [74], et Society protège tant qu'on n'attaque pas [53]. Proposé : un vestiaire fermé aux bandits, qui donne sur la cour, et 15 s de protection, perdues à la première attaque.
> - **Armoire** : partout, elle est gratuite, immédiate et sans délai. Les jeux Roblox y donnent de plus grosses armes ; chez nous, les armes réservées à la police sont prévues pour la version 2 (`GAME_DESIGN.md` §15). L'armoire et le coffre de la voiture de police remplissent donc les munitions jusqu'au plafond, d'un appui sur E.
> - **Voitures** : deux façons. Soit les voitures attendent garées dans la cour, et un bandit peut en voler une (Jailbreak [38]). Soit une borne fait apparaître la voiture à la demande (serveurs de jeu de rôle GTA [54][62]). À toi de choisir.
> - **Accueil** : dans GTA V, le hall du commissariat est ouvert à tous, et aller plus loin rend recherché [4]. On fait pareil : hall public, couloirs réservés à la police.
> - **Version 1** : 5 cellules (une par bandit), une peine de 90 s au plus (déjà écrit), la salle des scellés (sans plafond : réponse du créateur à la question Q2 d'argent-sac, 06/11 au soir), la réparation en 30 s, la fourrière à décider.
> - **Comme un vrai criminel** (ta décision du 06/11, 21 h 40) : l'agent d'accueil peut être braqué, frappé ou tué, comme tout PNJ. Deux questions de plus : ce qu'il fait quand on le braque (5.8), et si un bandit entré dans le vestiaire peut se servir à l'armoire (5.9).
> - **7 questions, toutes répondues le 06/11 au soir** (« Oui, toutes ») : 5.1 B, 5.2 A, 5.3 A, 5.5 A, 5.6 A, 5.8 A, 5.9 A.

**Comment lire.** Les crochets [n] renvoient aux sources de la section 6. « GD » = `GAME_DESIGN.md` ; « TMF » = `TASKS/TM3-fonctions-elements.md` ; « plan » = `TASKS/JEU-COMPLET.md` ; « l. » = ligne. Les pages des wikis Jailbreak et Mad City ont été lues par un agent dans le navigateur le 06/11. Les chiffres que j'ai relus moi-même sur la page sont marqués « (relu) ».

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**

- **Policier à terre** : un collègue le relève en 5 s ; sinon, il réapparaît au commissariat après **30 s** (GD l.180 ; `Data/Sante.csv`, colonne `reapparition_police_s`). Avant le commissariat, il réapparaît au point de départ de la carte.
- **Arriver dans la police** : un joueur qui choisit la police prend la place d'un policier IA (GD l.31) et apparaît au commissariat (plan l.355). 10 policiers au plus (GD l.30).
- **Équipement** : chaque joueur réapparaît avec un couteau, un pistolet et 36 munitions légères ; plafond de 90 munitions légères et 200 lourdes (GD l.157, l.171 ; `Data/Munitions.csv`). Le policier humain se réarme « au coffre de sa voiture ou au commissariat » (GD l.171). Les armes réservées à la police sont prévues pour la version 2 (GD l.394).
- **Voitures de police** : 10 carrosseries de police (`Data/Carrosseries.csv`). Une épave reste 3 min, puis la voiture revient intacte à son point de départ (GD l.203). En version 1, une voiture de police abîmée est réparée ou remplacée au commissariat en **30 s** (GD l.203).
- **Voler une voiture de police** est une violence : 20 points de chaleur, et le bandit devient « armé » (GD l.98 ; `TASKS/T04b-piste.md` l.430 ; `TASKS/JEU-piste.md` l.195 : GTA V donne 2 étoiles contre 1 pour une voiture ordinaire).
- **Les policiers ne sont jamais recherchés** (GD l.304). La police ne menotte que les recherchés (GD l.301).
- **Arrestation au prototype** : réapparition directe du bandit, jamais au commissariat (plan l.430 : la sortie du commissariat serait un piège). **Version 1** : fourgon, cellule, peine de **90 s** au plus, sauvetage par un allié en 10 s, interception du fourgon, trahison à 30 s (GD l.312, §9).
- **Salle des scellés** (version 1, niveau 9) : tout le butin saisi y est rangé, **sans plafond** (réponse du créateur à T06s Q2 : B, 06/11 au soir, qui remplace les 5 000 de TMF l.298) ; porte arrière crochetée en **15 s**, pas de forçage ; 3 caméras ; l'alarme alerte tout le commissariat (TMF l.297-302).
- **Comme un vrai criminel** (décision du créateur, 06/11, 21 h 40 ; GD §5, §6, §13) : tout civil ou PNJ peut être volé, braqué, frappé ou tué ; un PNJ volé s'en rend compte tout de suite, et parfois frappe ou tire. Braquer, frapper ou tuer est une violence (GD §5) ; actes `BRAQUAGE_CIVIL` et `CIVIL_TUE` de la piste (`TASKS/T04b-piste.md` A7, A8). Au commissariat, le seul PNJ est l'agent d'accueil (5.8) ; la police IA garde ses propres règles.
- **Gardes de sécurité** (décision du créateur, 06/11 au soir) : le vigile (`CIVIL_15`) devient un garde de sécurité armé, posté aux lieux à surveiller ; il défend le lieu, déclenche l'alerte et ne menotte pas. Ce n'est pas un policier : il ne prend pas de place de police, ne réapparaît jamais au commissariat, et aucun n'y est posté (la police y est). Un bandit qu'il met à terre passe par l'arrestation de la police (`TASKS/T08a-arrestation.md`).
- **Le lieu sur la ville neuve** : `COMMISSARIAT_1`, à (−151,8 ; 351,3), tourné à 180°, **30 × 20 m**, dans le quartier COMMERCES (`Data/VilleNeuve/Lieux_VilleNeuve.csv` l.22). Il a déjà un drapeau, une enseigne « POLICE » et 4 barrières Vauban (TMF l.105). La fiche de la ville neuve prévoit **10 places de voitures** au commissariat (`TASKS/TM3-ville-neuve.md` l.101), mais rien n'est posé : ce sont 70 voitures garées de décor qui occupent les 40 m autour (`VoituresGarees_VilleNeuve.csv`).
- **Distances** depuis le commissariat (calculées sur `Lieux_VilleNeuve.csv`) : la supérette la plus proche à 117 m, l'armurerie à 131 m, la banque à 709 m, le lieu à braquer le plus loin à 1 133 m (`ARMURERIE_2`), la planque la plus loin à 1 556 m (`PLANQUE_3`).
- **Intérieur** : le plan met en vague 1 (TM3i-1, J2, sur la ville neuve) le hall et le couloir, le vestiaire et l'armoire, et la cour ; les cellules, les scellés et la place de réparation en vague 4 (version 1) (plan l.810-815, mis à jour le 06/11 ; TM3i L20 à L25). L'intérieur témoin, le bar-tabac (choix du créateur, 06/11), passe avant la vague 1.
- **Le plan** : en J2, réapparition, armoire et voitures ; en version 1, réparation, cellules, fourrière et scellés (plan l.227, l.686-700).

**Reste à décider**

- Où réapparaît exactement le policier, et comment éviter que des bandits l'attendent à la sortie.
- Ce que donne l'armoire, et si elle a un délai.
- Comment partent les voitures : garées dans la cour, ou à la demande.
- À quoi sert l'accueil, et ce qui arrive à un bandit qui entre.
- Combien de cellules, et où se fait le sauvetage (version 1, avec la session arrestation).
- Comment le butin saisi arrive aux scellés (version 1) : réglé entre les sessions le 06/11 (section 5.4).
- S'il y a une fourrière, et à quoi elle sert (version 1).
- S'il faut un deuxième poste de police.

## 2. Ce que font les jeux appréciés

### 2.1 Réapparition de la police

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| Jailbreak (Roblox) | Plusieurs postes (prison, deux villes) ou la maison du joueur ; à la prison, l'un de 4 endroits tiré au hasard | Avant 2023 : 80 % des policiers au QG central, pour rejoindre vite l'action | [32][33][35] |
| Jailbreak | Le départ « bureau de sécurité », loin des voitures, était le plus détesté : il a été supprimé | — | [34] |
| Mad City (Roblox) | Un seul poste, à la prison. Les bases des bandits tuent l'intrus après un avertissement ; le poste de police ne le fait pas | avertissement 5 s | [43] |
| Society (Roblox) | Un policier dans le poste ne peut pas être tué tant qu'il ne sort pas d'arme ; tout joueur qui vient d'apparaître est protégé tant qu'il ne bouge pas | — | [53] |
| Emergency Hamburg (Roblox) | Protection contre l'**arrestation** (pas contre les tirs) en arrivant dans la partie ; un joueur à terre réapparaît après un délai | 8 s ; 60 s (relu) | [51] |
| Serveur SA-MP « SF-CnR » (GTA San Andreas en ligne) | Un départ de police par ville (3 villes) ; protection contre les tirs à la réapparition | 15 s (relu dans le code) | [74][75][76] |
| Serveurs FiveM (jeu de rôle GTA) | Le poste et son trottoir sont une « zone verte » : aucun crime ; interdit d'y fuir pour échapper à la police. Un policier à terre réapparaît à l'hôpital, sans son équipement | réapparition 300 s | [71][61] |
| GTA V (solo) | Le joueur arrêté sort devant le commissariat le plus proche : munitions, gilet et arme en main confisqués | caution : montant non trouvé | [1] |
| GTA IV | Arrêté : commissariat le plus proche, toutes les armes confisquées | amende de 10 % de l'argent | [3] |
| Battlefield Hardline | Correctif du 28/04/2015 : les points d'apparition sont déplacés plus près des alliés et plus loin des ennemis | — | [23] |
| APB (policiers contre bandits en ligne) | Après une mort, retour rapide ; un bandit arrêté reste hors jeu plus longtemps | mort : moins de 10 s ; arrestation : jusqu'à 45 s | [27] |

### 2.2 Armoire à armes et munitions

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| Jailbreak | À l'apparition : pistolet, menottes, taser, herse. L'armurerie du poste donne en plus fusil à pompe et fusil d'assaut (avec un passe payant) | taser : 15 s de recharge s'il touche, 5 s s'il rate | [32][37] |
| Jailbreak | Un bandit qui a volé une carte d'accès peut aussi se servir à l'armurerie | — | [37] |
| Mad City | Râtelier du poste : environ 15 armes ; taser et menottes donnés d'office | — | [42][43] |
| esx_policejob (FiveM) | Armes achetées selon le grade : pistolet 10 000, matraque 0, taser 1 500 (500 dès « agent ») ; fusil dès « officier » (50 000) ; fusil à pompe dès « sergent » (70 000) | relu dans la configuration | [62] |
| qb-policejob (FiveM) | Pas d'armurerie dans le script ; le coffre de la voiture contient 2 gilets lourds, 10 sacs à preuves et 1 bélier | — | [54] |
| ox_inventory (FiveM) | Casier personnel au poste | 70 places | [66] |
| The Precinct | Comptoir d'armurerie au poste pour changer d'équipement et recharger ; le coffre de la voiture sert d'armurerie mobile | — | [11][12] |
| **Délai entre deux recharges** | **Aucun jeu n'en a** (cherché dans tous les jeux ci-dessus) | — | — |

### 2.3 Départ des voitures

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| Jailbreak | Voitures de police garées sur des places fixes de chaque poste ; un bandit peut les voler. Impossible de verrouiller sa voiture près d'un point de départ, pour ne pas bloquer la place | — | [38][39] |
| Mad City | Garage à côté du poste ; déplacé vers un quai quand la prison est devenue une île (mai 2023) | — | [43] |
| esx_policejob | Borne : la voiture sort sur la première place libre (rayon de 6 m), sinon message « bloqué » ; voitures selon le grade | 4 + 2 places au poste principal, rayon 6 m (relu) | [62][64] |
| qb-policejob | Borne : points de départ fixes, voitures selon le grade, plein fait ; ranger la voiture la supprime. Aucune limite par joueur ni délai dans le code | 3 places voiture, 2 hélicoptère | [54][55] |
| ER:LC (Roblox) | Garage du poste, voitures selon le grade, en général une par joueur | non vérifié (wiki de fans) | [49] |
| The Precinct | Une nouvelle voiture de patrouille s'appelle à tout moment | — | [13] |
| Police Simulator: Patrol Officers | Garage dans chaque poste (mise à jour du 18/07/2023) ; flotte répartie sur des parkings | 4 parkings | [17] |

### 2.4 Accueil

| Jeu | Ce qu'il fait | Sources |
| --- | --- | --- |
| GTA V | 13 commissariats sur la carte, un seul ouvert (Mission Row). Le hall est libre d'accès ; aller plus loin donne 3 étoiles de recherche | [4] |
| The Precinct | L'enregistrement du suspect se fait au comptoir d'accueil | [11] |
| qb-policejob | Point « prendre ou quitter son service » au poste ; relevé d'empreintes. Les amendes se paient à distance | [54][57] |
| Emergency Hamburg | On commence son service au poste (2 étages : bureaux, stand de tir, toit) | [51][52] |
| esx_policejob | Vestiaire : tenue selon le grade | [62] |
| Jailbreak, Mad City | Pas de comptoir ; tableau des primes au poste ou dans le hall de la prison | [40][43] |
| Déposer plainte au comptoir | Non trouvé | — |

### 2.5 Cellules (version 1)

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| Jailbreak | Menotté 10 s sur place (les complices peuvent le libérer), puis envoyé en cellule ; il doit s'évader de nouveau | cellule : 30 s, puis 20 s, puis 5 s (octobre 2025) ; prime de 3 500 et plus : prison haute sécurité | [36] |
| ER:LC | Envoyé en prison ; caution possible ; tribunal si l'avis de recherche est élevé (2025) | 1 min 30 (1 étoile) à 5 min 20 (5 étoiles) (guide de 2022) | [46][47][50] |
| Emergency Hamburg | Le policier transporte le suspect ; un menotté réapparaît seul au bout d'un délai, pour éviter les attentes trop longues | 5 min (relu) | [51][52] |
| qb-prison (FiveM) | Le policier tape la peine à moins de 2,5 m ; 1 « mois » = 1 min réelle. Évasion : 3 portails, piratage, alarme | 11 places ; piratage 5 à 10 s | [57][59][60] |
| SF-CnR | Peine = avis de recherche × 2 s, au poste le plus proche ; au-delà de 150 s, prison sur une île ; un explosif libère tous les prisonniers | une explosion toutes les 300 s au plus | [77][78][79] |
| Police Simulator | Transport dans sa propre voiture jusqu'aux cellules du poste le plus proche | 2 suspects à la fois | [18] |
| The Precinct | On conduit soi-même le suspect, ou on appelle une unité d'escorte | — | [14] |
| APB | L'arrestation sort le bandit du jeu jusqu'à 45 s, une mort moins de 10 s | — | [27] |

### 2.6 Salle des scellés (version 1)

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| qb-policejob | 3 points de scellés au poste ; tiroirs numérotés, réservés à la police ; poubelle vidée à chaque redémarrage | 500 places par tiroir | [54][56] |
| ox_inventory | Casiers numérotés réservés à la police ; le chef peut les vider | — | [67] |
| Script payant FiveM | Casiers cambriolables (thermite, explosif) ; convoi de police quand c'est plein | chiffres non publiés | [70] |
| APB (version d'essai, 2011) | L'argent du bandit arrêté devient une preuve ; le policier doit l'apporter à un casier tiré au hasard | — | [28] |
| The Precinct | On remet les preuves à la salle avant la fin du service | — | [12] |
| Battlefield Hardline, carte « Precinct 7 » | Le casier des preuves est la pièce la plus importante ; on y entre en coupant le courant ou par un toit voisin | 2 étages et un sous-sol | [24] |
| Payday 2, « Hoxton Breakout » jour 2 (siège du FBI) | Archives au sous-sol, accès à gauche du comptoir d'accueil ; serveur à voler | 4 piratages de 100 s ; perceuse 60 s | [26] |
| Mad City | QG de police tenu par des policiers IA, qui sert de petit casse | — | [44] |

### 2.7 Cour

| Jeu | Ce qu'il fait | Sources |
| --- | --- | --- |
| Jailbreak | Poste de la prison : 5 entrées (4 portes à carte d'accès, 1 conduit d'aération) ; portail ouvert par un bouton | [33] |
| ER:LC | Clôture ajoutée autour du poste (août 2025), sans raison donnée | [48] |
| Police Simulator | Parkings du poste personnalisables | [17] |
| GTA V | La fourrière est dans le commissariat de Mission Row | [4] |

### 2.8 Fourrière (version 1)

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| GTA Online | La voiture du joueur part en fourrière ; on la reprend en payant ; entrer sans payer donne 2 étoiles ; elle est détruite si on en demande une autre | 250 $ ; 1 000 $ par l'assistante | [5][6] |
| qb-policejob | Deux choix : « saisie » (seule la police la sort) ou « dépôt » au prix fixé par le policier | mise en fourrière : 5 s à moins de 5 m | [55][58] |
| esx_policejob | Mise en fourrière annulée si la voiture bouge | 10 s ; 3 000 (400 par défaut) | [63][65] |
| myImpound (FiveM) | Le policier fixe une caution | frais 225 ; nouvelle sortie possible après 10 min | [68] |
| Need for Speed Most Wanted (2005) | Arrêté : amende et un « avertissement » sur la voiture ; au 3e, la voiture est perdue | 3 avertissements | [29] |

### 2.9 Réparation (version 1)

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| GTA IV | Pay 'n' Spray : on entre en voiture, elle ressort réparée ; hors de vue de la police | 100 $ ; l'heure avance de 3 h | [8] |
| GTA V | Pay 'n' Spray retiré avant la sortie ; Los Santos Customs répare | prix non trouvé | [7][8] |
| Emergency Hamburg | Réparation instantanée payante, refusée si on est recherché et qu'un policier est proche | 59 Robux (relu) | [51] |
| CarX Street, mode police contre pilotes | Réparation à une station, une fois toutes les 60 s | 60 s | GD l.411 |
| qb-policejob | Aucune réparation au poste | — | [55] |

### 2.10 Caméras et alarme (version 1)

| Jeu | Ce qu'il fait | Chiffres | Sources |
| --- | --- | --- | --- |
| GTA Online, braquage de supérette | L'alarme du magasin s'entend autour du lieu, avec un point rouge sur la carte | 100 m (relu) | [87] |
| Battlefield Hardline, « Precinct 7 » | Pour entrer jusqu'aux preuves, on coupe le courant aux sous-stations ou on passe par un toit voisin | — | [24] |
| Jailbreak | Le poste de la prison a des portes à carte d'accès et un portail à bouton | 4 portes à carte | [33] |
| Payday 2, « Hoxton Breakout » jour 2 | Siège du FBI : archives au sous-sol, accès à côté du comptoir d'accueil, piratages | 4 piratages de 100 s | [26] |
| Notre carte vivante | Caméras d'un lieu : signalement `CAMERA_LIEU` (2 s, 10 m) ; scellés : 3 caméras, alarme de tout le commissariat | — | TMF l.43, l.297-302 |

### 2.11 Avis des joueurs

| Avis (reformulé) | Sources |
| --- | --- |
| Le départ le plus détesté de Jailbreak était celui qui était loin des voitures : il a été supprimé | [34] |
| Jailbreak a centralisé la police pour qu'elle rejoigne vite l'action | [35] |
| Des policiers campent la porte du poste de la prison et réarrêtent les prisonniers | [33] |
| Un créateur Roblox : tuer à la réapparition et camper les bases font beaucoup de disputes ; 5 à 10 s de protection ne suffisent pas pour atteindre une voiture ; une barrière autour de toute la base marche, mais tue les attaques | [80] |
| Ajouter des points de départ n'aide pas si la carte est en ligne droite | [81] |
| Battlefield Hardline : départs mal placés, joueurs qui campent | [25] |
| Des joueurs verrouillaient leur voiture sur les places de départ pour bloquer les autres (Jailbreak l'a interdit) | [39] |
| Mourir coûte peu, être arrêté coûte cher (Jailbreak) ; dans APB, les bandits trouvent l'arrestation injuste parce qu'elle dure plus qu'une mort | [41][27] |
| Emergency Hamburg libère un menotté au bout de 5 min, contre les attentes trop longues | [51] |
| Un serveur FiveM interdit de camper le poste pendant les transports de scellés | [72] |
| The Precinct : 87 % d'avis positifs ; la procédure d'arrestation devient pénible à la longue | [15][16] |
| Police Simulator : 74 % d'avis positifs sur 10 601 ; un testeur n'arrivait parfois pas à sortir du poste | [20][21] |
| GTA Online : les joueurs réclament un mode gendarmes et voleurs ; le mode « Cops 'n' Crooks » prévu pour 2020 n'est jamais sorti | [9][10] |

## 3. Ce qu'on en retient

1. **La police réapparaît près de ses voitures.** Le départ loin des voitures est le plus détesté (Jailbreak [34]) ; Jailbreak a même centralisé la police pour qu'elle rejoigne vite l'action [35]. Chez nous : le vestiaire donne directement sur la cour.
2. **L'attente devant la sortie est le problème n°1** (Jailbreak [33], Hardline [25], créateurs Roblox [80]). Les réponses : une protection courte contre les tirs (15 s [74] ; Emergency Hamburg protège 8 s, mais seulement de l'arrestation [51]), la perte de la protection dès qu'on attaque (Society [53]), des départs loin de l'ennemi (Hardline [23]). La « zone verte » totale marche, mais elle tue les attaques [80] ; or nos scellés sont un grand coup (TMF l.297).
3. **L'armoire est gratuite et sans délai partout** ([37][43][54][62]). Les grosses armes de l'armurerie (Jailbreak, Mad City) viendront chez nous avec les armes réservées à la police (GD l.394, version 2).
4. **Deux modèles de voitures** : garées et volables (Jailbreak [38]), ou à la demande sur une place libre (FiveM [62][54]). Aucun jeu ne limite le nombre ni le délai dans son code [54] ; la règle « une place libre dans un rayon de 6 m » évite les voitures empilées [64].
5. **Le hall public** (GTA V [4]) : le bandit peut entrer, mais aller plus loin le rend recherché. C'est le modèle des zones publique, privée et sécurisée de Payday (plan l.1090).
6. **Une arrestation ne doit pas durer bien plus qu'une mort** (APB [27], Jailbreak [41]) : Jailbreak a réduit la cellule de 30 s à 5 s [36]. Notre plafond de 90 s (GD §9) est dans la fourchette basse (ER:LC : 90 s à 320 s [46]).
7. **Les scellés sont un grand coup aimé** (Battlefield Hardline [24], Payday 2 [26]), avec des casiers réservés à la police ([54][67]).
8. **La fourrière sert quand les voitures appartiennent aux joueurs** (GTA Online [5], FiveM [58][68]). Chez nous, au prototype, aucune voiture n'appartient à personne.

## 4. La méthode technique dans Unreal 5.8 (vérifiée)

Les en-têtes sont dans `C:\Program Files\Epic Games\UE_5.8\Engine\` (abrégé `UE\`). « Lu » = ligne relue le 06/11 pour cette étude.

### 4.1 Ce qu'on a trouvé dans le moteur et dans notre code

- **Le piège de la réapparition** : aujourd'hui, un policier à terre réapparaît par `UHotPointSante::Reapparaitre` (`Source/HotPoint/Weapons/HotPointSante.cpp` l.172-187), qui appelle `AGameModeBase::RestartPlayer`. Celui-ci appelle `FindPlayerStart`, qui renvoie **toujours le même point** dès que le joueur en a eu un : `ShouldSpawnAtStartSpot` vaut vrai si `Controller->StartSpot` existe (`UE\Source\Runtime\Engine\Private\GameModeBase.cpp` l.1142-1145 et l.1149-1186, lus). Sans changement, le policier réapparaîtrait donc toujours à son point d'arrivée, jamais au commissariat.
- **Le choix d'un point libre existe déjà dans le moteur** : `ChoosePlayerStart_Implementation` parcourt les `APlayerStart`, écarte ceux qui sont occupés (`UWorld::EncroachingBlockingGeometry`) et tire au hasard parmi les libres (`GameModeBase.cpp` l.1093-1138, lu ; `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.3939 `FindTeleportSpot`, l.3942 `EncroachingBlockingGeometry`, lus).
- **Un point de départ peut porter une étiquette** : `APlayerStart::PlayerStartTag` (`UE\Source\Runtime\Engine\Classes\GameFramework\PlayerStart.h` l.28, lu). `FindPlayerStart` sait déjà chercher un point par son étiquette (`GameModeBase.cpp` l.1153-1165).
- **Le délai de 30 s existe déjà** (`Data/Sante.csv`, colonne `reapparition_police_s` ; `HotPointSante.cpp` l.123 et l.164). Le commissariat n'a donc **pas besoin** du point d'accroche dans `Weapons/HotPointSante.cpp` prévu par le plan (`TASKS/JEU-COMPLET.md` l.693) : il lui suffit de choisir le point.
- **Recharger les munitions** : `UHotPointArmes::ServeurAjouterMunitions(Calibre, Nombre)` existe (`Source/HotPoint/Weapons/HotPointArmes.h` l.72) ; le plafond est dans `Data/Munitions.csv` (léger 90, lourd 200).
- **Faire sortir une voiture de police** : notre code le fait déjà pour les essais de poursuite : `SpawnActorDeferred<AHotPointVoiture>`, type `POLICE…`, puis `FinishSpawning` (`Source/HotPoint/Vehicles/Poursuite/HotPointPoursuiteEssai.cpp` l.353-361) ; `TypeVoiture` est répliqué (`Source/HotPoint/Vehicles/Voiture/HotPointVoiture.h` l.297-301). Le moteur sait refuser une apparition sur une place occupée : `ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding` (`UE\Source\Runtime\Engine\Classes\Engine\EngineTypes.h` l.4411-4422, lu).
- **La touche E** : tout objet qui réagit à E implémente `IHotPointInteractif` (`Source/HotPoint/Player/HotPointInteractif.h` l.15-42) : un message, une durée de maintien, et l'action faite **sur le serveur** après vérification de la distance.
- **Le camp** : `EHotPointEquipe` (Aucune, Police, Bandit ; `Source/HotPoint/Core/HotPointTypes.h` l.12-17), écrit par le serveur seulement (`Core/HotPointEtatJoueur.h` l.43).

### 4.2 La méthode retenue

| Besoin | Méthode | En-têtes et fichiers |
| --- | --- | --- |
| Poser le commissariat | Un acteur répliqué `AHotPointCommissariat`, posé **par le serveur** au démarrage d'après `Data/Commissariat.csv` et la position du lieu : `COMMISSARIAT_1` de `Lieux_VilleNeuve.csv` sur la ville neuve ; une boîte grise sur le quartier gris. Tous ses points (réapparition, armoire, places de voitures, accueil, cellules, scellés, portail) sont écrits **relativement au lieu** dans le CSV, comme le prévoit le plan pour les intérieurs (`TASKS/JEU-COMPLET.md` l.1049). Après la pose : `SetNetDormancy(DORM_DormantAll)` ; à chaque changement : `FlushNetDormancy()` | `UE\Source\Runtime\Engine\Classes\GameFramework\Actor.h` l.3174, l.3178 (lus) ; `UE\Source\Runtime\Engine\Public\Subsystems\WorldSubsystem.h` l.16, l.43 `OnWorldBeginPlay` (lus) |
| Réapparaître au commissariat | Le mode de jeu demande au commissariat où faire apparaître un policier : `ChoosePlayerStart` renvoie un point libre étiqueté « Police » ; `ShouldSpawnAtStartSpot` renvoie faux pour un policier (fin du piège ci-dessus). Les bandits ne prennent jamais un point « Police ». Les points sont des `APlayerStart` créés par le serveur au démarrage (`PlayerStartTag = Police`). Deux fonctions de quelques lignes dans `Player/HotPointJeuGameMode` (écrites par la session commissariat, ces deux-là seulement : réponse de la session d'origine du 06/11 ; la session personnages-joueurs, dont l'écran de création est branché sur ce mode de jeu, est prévenue avant). Le personnage apparaît avec son propre réglage de collision (`SpawnCollisionHandlingMethod`, `Actor.h` l.873 ; `GameModeBase.cpp` l.1225-1231) : on veut « décaler si possible, toujours apparaître ». Dans les essais lancés de l'éditeur, le point « Jouer d'ici » (`APlayerStartPIE`) passe toujours en premier (`GameModeBase.cpp` l.1106-1110) : les essais ne l'utilisent pas | `UE\Source\Runtime\Engine\Classes\GameFramework\GameModeBase.h` l.405 `ChoosePlayerStart`, l.435 `RestartPlayer`, l.546 `ShouldSpawnAtStartSpot` (lus) ; `PlayerStart.h` l.28 |
| Protection à la réapparition (choix B de 5.1) | Le serveur note sur le personnage l'heure de fin de protection (propriété répliquée, pour l'icône). La santé refuse les dégâts et la mise à terre avant cette heure. Tirer, frapper, plaquer ou percuter avec sa voiture remet l'heure de fin à zéro. Le plaquage n'est pas concerné : un policier n'est jamais recherché, donc jamais plaqué (GD l.304). Une ligne dans `Weapons/HotPointSante.cpp` (Ibrahim) : c'est le seul ajout dans ce fichier | `GameStateBase.h` l.72 `GetServerWorldTimeSeconds` ; `Weapons/HotPointSante.h` l.43-53 |
| Arriver dans la police, changer de camp | Même chemin : quand le serveur met un joueur dans la police (choix du camp, T09a d'Ibrahim), il le fait réapparaître (`RestartPlayer`), donc au commissariat | `Core/HotPointEtatJoueur.h` l.43 `ServeurDefinirEquipe` |
| Armoire et coffre de la voiture de police | Un objet `IHotPointInteractif` : « E — Se réarmer », d'un appui (durée de maintien 0, comme dans tous les jeux étudiés). Le serveur vérifie le camp (police), la distance et, pour le coffre, que la voiture est à l'arrêt, puis remplit la réserve jusqu'au plafond par `ServeurAjouterMunitions`. Aucun délai entre deux recharges. Le coffre de la voiture de police utilise la même fonction (la voiture appartient à la conduite ; aucune session conduite n'est joignable le 06/11 : « qui le fait » est une question au créateur, posée par la session d'origine ; fiche T08c, E5) | `HotPointInteractif.h` l.22-24 (durée de maintien), l.33-42 ; `HotPointArmes.h` l.72 ; `UE\Source\Runtime\CoreUObject\Public\UObject\ObjectMacros.h` l.1060 `WithValidation` (lu) |
| Départ des voitures | **Choix A (5.2)** : au démarrage, le serveur pose une voiture de police garée sur chaque place de la cour (`SpawnActorDeferred`, type `POLICE…`, `bGaree`). Il suit ses 10 voitures : une voiture vide, sans joueur à moins de 150 m pendant 3 min, ou une épave après ses 3 min, disparaît et revient sur sa place, seulement si la place est libre (`DontSpawnIfColliding` ; sinon elle attend que la place se libère). **Choix B** : une borne « E — Prendre une voiture » ; le serveur prend la première place libre, retient une voiture par policier et retire la précédente si elle est vide | `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.3790-3814 `SpawnActor` (lu) ; `EngineTypes.h` l.4411-4422 ; `HotPointPoursuiteEssai.cpp` l.353-361 |
| Zones (accueil public, couloirs réservés, scellés) et positions | Sur la ville neuve, les positions viennent des repères de la session intérieurs (`Data/Interieurs/Reperes_Interieurs.csv`, noms convenus le 06/11) et les volumes de `Data/Interieurs/Volumes_Interieurs.csv` (dernière colonne `dedans`, 1 ou 0 : le hall public peut y être marqué « dehors ») ; sur le quartier gris, de `Data/Commissariat_Points.csv`, avec les mêmes noms et le même repère (origine au centre du lieu, x vers la façade). Le serveur pose des volumes (`UBoxComponent`) et lit qui est dedans (`GetOverlappingActors`) quand il en a besoin, sans calcul à chaque image | `UE\Source\Runtime\Engine\Classes\Components\BoxComponent.h` l.18 ; `UE\Source\Runtime\Engine\Classes\Components\PrimitiveComponent.h` l.1369 (lus) |
| Agent d'accueil (PNJ) | Un PNJ de la classe des civils (session pnj-civils), avec un rôle « accueil » : immobile au comptoir, déplacement coupé, comme les commerçants de la session commerces. Points de vie, mains levées, défense et corps viennent de cette classe (décision « comme un vrai criminel », 06/11). Il ne réagit qu'aux événements (arme vue dans le hall, braquage, intrus), comme le gérant du plan (`TASKS/JEU-COMPLET.md` l.1042). Modèle : le policier monté par la session personnages-joueurs (TP1), même squelette que les civils (accord de pnj-civils le 06/11). Événements `OnCivilCede` et `OnArmeVue` de la classe du civil, par `Core/` (demande à Ibrahim) | `TASKS/TM2-circulation-pietons.md` (bloc « Comme un vrai criminel ») ; `TASKS/TM2-methode-civils.md` l.208 (suite d'états du serveur) |
| Import du pack QAPoliceStation (tâche du 06/11) | Copie du dossier, éditeur fermé, sans les `.tga` (« Migrer » demande un projet source, et ce pack n'en a pas [91]) ; vérification de chaque asset et de chaque dépendance ; taille maximale de chaque texture calculée à partir de la densité d'UV mesurée par le moteur × 10,24 pixels par cm (première personne [90]) ; textures avec marques, symboles réels ou visages réalistes repeintes et réimportées à la place des originales. Détail : fiche T08c, E18 | `Engine/Classes/Engine/Texture.h` l.1353-1355 ; `Engine/Public/MeshUVChannelInfo.h` l.54-58 ; `IAssetRegistry.h` l.536 ; `AssetImportTask.h` l.48 |
| Retour des voitures (police, et voitures garées sur une place de police) | Un sous-système du monde, sur le serveur, note la position de départ de chaque voiture : au démarrage, puis à chaque voiture créée (`AddOnActorSpawnedHandler`). Il rend une voiture à son départ quand la règle de E7 le dit, ou quand la saisie (T08b) l'appelle | `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.3055 `AddOnActorSpawnedHandler` (lu) |
| Rattrapage en cours de partie | L'état du commissariat (voitures sorties, délais, alarme, contenu des scellés en V1) est une propriété répliquée de l'acteur : un joueur qui arrive la reçoit, comme la casse | `Source/HotPoint/VilleNeuve/CasseMonde.h` l.74-106 (`AHotPointCasseReseau`) |
| Essais réseau | Hôte + invité dans un seul programme, 50 ms par sens et 1 % de pertes ; serveur dédié simulé comme `HotPoint.TP1.ServeurDedie` | `Source/HotPoint/Tests/HotPointT02pTest.cpp` l.4510-4525 ; `UE\Source\Editor\UnrealEd\Classes\Settings\LevelEditorPlaySettings.h` l.506 `NetworkEmulationSettings` (lu) ; `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.685-692 |

**Ce qu'on ne prend pas** :
- **Une carte séparée pour l'intérieur** (téléportation à la porte) : la police ne verrait plus dedans, et les bandits non plus (`TASKS/JEU-COMPLET.md` l.1049).
- **Un `APlayerStart` posé à la main dans la carte** : la ville neuve est construite par programme ; tout est posé par le serveur d'après le CSV.
- **Un point d'accroche dans `HotPointSante.cpp` pour la réapparition** : inutile (4.1). Seule la protection (5.1 B) y ajoute une ligne.
- **Smart Objects et StateTree pour l'agent d'accueil** : il ne bouge pas ; les événements suffisent (même choix que pour le gérant, `TASKS/JEU-COMPLET.md` l.1042).

## 5. Les décisions à prendre

**7 questions pour le créateur** : 5.1, 5.2, 5.3, 5.5, 5.6, 5.8 et 5.9. Les deux dernières viennent de ta décision « comme un vrai criminel » (06/11, 21 h 40). **Réponse du créateur (06/11, au soir) : « Oui, toutes »**, soit 5.1 B, 5.2 A, 5.3 A, 5.5 A, 5.6 A, 5.8 A et 5.9 A. La 5.4 a été réglée entre sessions et la 5.7 relève de la session intérieurs : elles sont gardées ici pour mémoire.

Les décisions générales du plan (section 7) ne sont pas reposées ici. Celles qui bloquent le commissariat :
- **1** (la carte) : décide où il est posé, le quartier gris seulement ou aussi la ville neuve ;
- **5** (nouveaux lieux au prototype) : avec C, tout le commissariat passe en version 1 ;
- **8** (intérieurs) : avec A ou B, le hall, le vestiaire et la cour sont en vague 1 (session intérieurs, 06/11) ; avec C, il n'y a ni vestiaire ni accueil, et le policier réapparaît dans la cour ;
- **2** (organisation) : l'écran de réapparition, les icônes et la police IA sont chez Ibrahim.

La décision 7 (gardes) ne bloque pas : l'agent d'accueil ne prend pas de place de police. Il prévient par un bouton, comme un gérant (5.3) ; braqué, il réagit selon 5.8.

### 5.1 Où réapparaît le policier, et contre l'attente devant la sortie

- **A : dans un vestiaire fermé aux bandits, qui donne sur la cour ; pas de protection.**
  - Vient de : Jailbreak (départ près des voitures [34]) ; GTA V (zone réservée à la police [4]).
  - Avis : attendre devant la sortie reste le premier sujet de dispute [33][80].
- **B (recommandé ; **choisi par le créateur le 06/11**) : comme A, plus 15 s de protection dès la réapparition.**
  - Pendant ce temps, le policier ne peut être ni blessé ni mis à terre.
  - Il la perd dès qu'il tire, frappe, plaque ou percute avec sa voiture.
  - Vient de : serveur SA-MP SF-CnR, 15 s contre les tirs [74] ; Society, protégé tant qu'il n'attaque pas [53]. Emergency Hamburg (8 s) ne protège que de l'arrestation [51].
  - Avis : 5 à 10 s ne suffisent pas pour atteindre une voiture lointaine [80]. Chez nous, les voitures sont à quelques mètres du vestiaire.
  - Il faut une ligne chez Ibrahim : la santé (`Weapons/HotPointSante.cpp`) doit refuser les dégâts pendant la protection.
- **C : zone verte.** Personne ne peut attaquer au commissariat ni dans sa cour.
  - Vient de : les règles de serveurs FiveM [71].
  - Avis : ça marche, mais ça tue les attaques [80]. La salle des scellés (grand coup, TMF l.297) deviendrait impossible.

### 5.2 Les voitures de police et la cour

- **A (recommandé ; **choisi par le créateur le 06/11**) : 10 voitures garées dans une cour ouverte, sans portail.** Un policier monte dans celle qu'il veut (E).
  - Un bandit peut en voler une : alarme de la voiture, 20 points de chaleur, et il devient « armé » (GD l.98 ; `TASKS/T04b-piste.md` l.430).
  - Une voiture laissée vide, sans aucun joueur à moins de 150 m pendant 3 min, revient à sa place. Une épave aussi (GD l.203).
  - Une voiture qui n'est pas de police, laissée sur une place de la cour, repart à son propre point de départ selon la même règle. Ainsi, aucune place ne reste bloquée (le souci de Jailbreak [39]).
  - Vient de : Jailbreak, voitures garées sur des places fixes du poste [38] ; GD l.59, tout le monde conduit toutes les voitures ; places de départ ouvertes des serveurs FiveM [54][62]. Jailbreak a un portail à bouton au poste de la prison [33], mais un portail retarde chaque départ.
  - Avis : départ près des voitures [34] ; personne ne bloque une place [39].
  - Pour POINT CHAUD : aucun écran ni borne ; la règle « logique du réel » (GD l.37).
- **B : une borne « E — Prendre une voiture ».**
  - La voiture sort sur la première place libre, une par policier ; l'ancienne disparaît si elle est vide.
  - Vient de : esx_policejob (première place libre, sinon « bloqué » [64]) ; qb-policejob [54].
  - Avis : aucun relevé. Les voitures de police ne se volent alors que dehors.
- **C : les deux.** Des voitures garées, plus une borne quand la cour est vide.
  - Vient de : les deux modèles réunis (Jailbreak [38], FiveM [54][62]) ; aucun jeu trouvé qui fasse les deux.
  - Avis : aucun relevé.

### 5.3 À quoi sert l'accueil

- **A (recommandé ; **choisi par le créateur le 06/11**) : un hall public avec un agent d'accueil.**
  - N'importe qui y entre, mais seule la police ouvre la porte des couloirs.
  - Un bandit qui sort une arme dans le hall devient recherché, par la règle commune : le hall est marqué « dehors » (`dedans` = 0 dans `Volumes_Interieurs.csv`), et une arme sortie dehors rend recherché (GD l.298). Aucune exception à coder. Un bandit qui passe dans les couloirs devient recherché lui aussi (acte `CAMBRIOLAGE`).
  - L'agent d'accueil appuie sur le bouton d'alarme du comptoir (`ALARME_LIEU` : 0 s, 30 m, une fois ; GD l.110). C'est le moyen de prévenir de tout gérant (plan l.250). Depuis ta décision « comme un vrai criminel » (06/11, 21 h 40), il peut être braqué, frappé ou tué : sa réaction est la question 5.8.
  - Vient de : GTA V, hall libre et 3 étoiles au-delà [4] ; les zones publique et privée de Payday (plan l.1090).
  - Avis : aucun relevé sur le hall lui-même.
- **B : A, plus « prendre son service » au comptoir.** Changer de camp pour la police se fait alors dans le monde, comme sur FiveM et dans Emergency Hamburg [54][52]. Cela touche le choix du camp (T09a d'Ibrahim) et la question « changer de camp » (plan l.506).
- **C : hall fermé aux bandits.** Plus simple, mais le commissariat devient une forteresse. Les scellés (version 1) n'ont plus de porte publique pour le repérage. Le hall est alors « dedans » (`dedans` = 1), comme tout lieu (GD l.298).

### 5.4 Version 1 : comment le butin saisi arrive aux scellés (réglé le 06/11, pas de question)

- **Retenu : tout seul, au moment de la saisie.** C'est notre règle (« le butin et les armes portés sont saisis », GD l.313), comme les casiers réservés à la police [54][67].
- Accord écrit des sessions le 06/11 :
  - argent-sac : `TASKS/T06s-argent-sac-rangement.md`, éléments L2 et C1 ; elle tient le registre ;
  - arrestation : `TASKS/T08a-arrestation.md` l.301.
- Écartés :
  - le policier qui rapporte le sac (APB [28]) : il faudrait des règles nouvelles pour un policier qui porte du butin ;
  - le convoi quand la salle est pleine (script FiveM [70]) : ce serait un grand coup de plus.

### 5.5 Version 1 : la fourrière

- **A (recommandé ; **choisi par le créateur le 06/11**) : pas de fourrière.**
  - Une voiture saisie revient à sa place de départ au bout de 3 min, comme une épave (GD l.203, plan l.371). Le contenu de son coffre part aux scellés (accord avec argent-sac, T06s C1).
  - Vient de : la fourrière ne sert que pour les voitures qui appartiennent aux joueurs (GTA Online [5], FiveM [58][68]). Chez nous, aucune n'appartient à personne.
  - Une fourrière vide serait un objet sans fonction, contraire à la carte vivante (GD l.242).
- **B : la voiture saisie reste 10 min dans un enclos de la cour.**
  - Un bandit peut aller la reprendre (crocheter le portail).
  - Vient de : myImpound, nouvelle sortie possible après 10 min [68].
  - Peu d'intérêt tant que les voitures se trouvent partout.
- **C : on paie pour reprendre « sa » voiture** (GTA Online 250 $ [5]).
  - Il faut des voitures à soi. Or la session argent-sac n'en prévoit pas : son garage ne fait que repeindre, enlever un traceur et réparer (message du 06/11).

### 5.6 Un deuxième poste de police ?

- **A (recommandé ; **choisi par le créateur le 06/11**) : un seul commissariat.**
  - Vient de : Mad City, un seul poste [43].
  - Chez nous : le lieu à braquer le plus loin est à 1 133 m (section 1).
  - Le temps de trajet réel se mesure à l'ARRÊT J2 (plan l.778).
- **B : un deuxième point de départ de la police, loin du premier**, sans intérieur.
  - Vient de : Jailbreak, plusieurs postes [33] ; SF-CnR, un départ par ville [76].
- **C : le policier choisit où réapparaître.**
  - Vient de : Jailbreak, choix du poste [32].
  - Il faut un écran de choix (GD l.18 : pas de menu de partie).

### 5.7 Le pack « QA Police Station » (pour mémoire, pas une question de cette session)

- **Correction du 06/11 au soir** (session ressources) : le pack n'est plus à acheter, il est déjà sur le disque du créateur (`D:\Hot Point\Assette\QAPoliceStation`). Son import est confié à cette session (fiche T08c, E18). Le prix ci-dessous est sans objet.
- Ce que dit l'inventaire :
  - 467 maillages : vestiaire, 2 modèles de cellules, râteliers d'armes ;
  - de UE 4.20 à 5.8 ; « usage IA : non » ; style « Realistic » ;
  - 29,38 € HT en licence personnelle jusqu'au dimanche 08/11 à 5 h 59, puis 58,77 € HT.
- Recommandation de la session intérieurs (message du 06/11) : du gratuit d'abord, un achat seulement si le premier intérieur montre un manque. La boucle grise du commissariat n'en a pas besoin.

### 5.8 L'agent d'accueil face à un bandit (ta décision « comme un vrai criminel », 06/11, 21 h 40)

Elle ne se pose qu'avec 5.3 A ou B (un hall ouvert aux bandits).

**Dans tous les cas** :
- tout PNJ peut être braqué, frappé ou tué (GD §6), l'agent compris. C'est une violence (GD §5) : acte `BRAQUAGE_GERANT` pour le tenir en joue (GD §4, « Menacer l'employé », 07/11) et `CIVIL_TUE` (10) s'il est tué (`TASKS/T04b-piste.md` A8) ;
- il appuie sur le bouton d'alarme dès qu'il voit une arme (5.3), sauf s'il est tenu en joue à moins de 8 m (GD §4) ;
- tué, il est remplacé au bout de 30 s, le délai de réapparition de la police (`Data/Sante.csv`), hors de la vue des joueurs, comme les civils (GD §6) ;
- son corps suit les règles des civils (session pnj-civils, `TASKS/TM2-circulation-pietons.md`, bloc « Comme un vrai criminel »).

- **A (recommandé ; **choisi par le créateur le 06/11**) : il réagit comme un PNJ braqué, et ouvre la porte réservée.**
  - **Mise à jour du 07/11** : la règle « Menacer l'employé » du `GAME_DESIGN.md` §4 (décision du créateur du 07/11) remplace les chiffres du civil braqué. Tenu en joue à moins de 8 m, il n'appuie pas sur l'alarme ; au bout de 6 s, il ouvre la porte réservée ; si le bandit baisse l'arme, s'éloigne ou tire, l'alarme part 3 s plus tard. Avant le 07/11 : visé à 15 m, mains levées 10 s, E 3 s à 2 m (TM2).
  - Parfois il riposte (frappe ou tire) : la part commune des civils, 15 % des volés qui se défendent (repère de la session pnj-civils : mod « JP-StreetRobbery » pour RedM, `TASKS/TM2-circulation-pietons.md` l.36), sur sa propre ligne de `Data/PNJ/Civils.csv`. Ce n'est pas la part du vigile : depuis ta décision du 06/11 au soir, le vigile est un garde de sécurité armé posté pour défendre son lieu. L'agent deviendrait alors le choix B.
  - Derrière la porte, le bandit est un intrus : `CAMBRIOLAGE` et la caméra du couloir (fiche T08c, E10). En version 1, les portes du bloc et des scellés gardent leurs propres règles (E12, E13).
  - Le vestiaire n'est donc plus tout à fait fermé aux bandits : la protection de 15 s à la réapparition (5.1 B) compte d'autant plus.
  - Vient de : Payday 3, un otage forcé à tenir le bouton qui ouvre la salle forte [88] ; Payday 2, la carte d'accès portée par le directeur [89]. C'est le « négocier » de ta décision : « il obéit, donne ce qu'il porte ».
  - Avis : aucun relevé.
- **B : c'est un policier armé ; il riposte toujours.**
  - Braqué ou frappé, il tire, comme la police IA sur un bandit « armé » (GD §5). On ne peut rien obtenir de lui.
  - Vient de : la règle de notre police IA. Aucun jeu étudié ne montre d'agent d'accueil (section 2.4).
  - Le hall devient très dangereux pour un bandit qui sort une arme.
- **C : pas d'agent.**
  - Le comptoir est vide. Une arme sortie dans le hall rend toujours recherché (le hall compte « dehors »), mais sans alarme.
  - Seule la caméra du couloir surveille.

### 5.9 Un bandit entré dans le vestiaire peut-il se servir à l'armoire ? (même décision)

- **A (recommandé ; **choisi par le créateur le 06/11**) : oui, comme un policier.**
  - E, d'un appui : sa réserve remonte au plafond (90 et 200), sans délai, comme pour un policier.
  - Il est déjà recherché pour être entré (`CAMBRIOLAGE`) et vu par la caméra du couloir (fiche T08c, E10).
  - Vient de : Jailbreak, un bandit qui a volé une carte d'accès se sert aussi à l'armurerie [37] ; ta règle « que tout soit possible » (GD §6) et « chaque élément de la carte volable ou utile » (TMF).
- **B : non.** L'armoire ne sert qu'à la police : E n'y fait rien pour un bandit.

## 6. Sources

Pages consultées le 06/11/2026.

**GTA, The Precinct, Police Simulator, Battlefield Hardline, Payday 2, APB, Need for Speed**
- [1] https://gta.wiki/w/Busted
- [2] https://gta.wiki/w/Wasted
- [3] https://www.grandtheftwiki.com/Wanted_Level_in_GTA_IV
- [4] https://gta.wiki/w/Police_station
- [5] https://gta.wiki/w/LSPD_Auto_Impound
- [6] https://screenrant.com/gta-online-impounded-vehicle-recovery-discovered/
- [7] https://gta.wiki/w/Los_Santos_Customs
- [8] https://gta.wiki/w/Pay_%27n%27_Spray
- [9] https://gta.wiki/w/Cops_%26_Crooks_(DLC)
- [10] https://www.dexerto.com/gta/gta-online-players-demand-cops-robbers-update-1979769/
- [11] https://en.wikipedia.org/wiki/The_Precinct_(video_game)
- [12] https://thethumbwars.com/?p=5095
- [13] https://steamdeckhq.com/game-reviews/the-precinct/
- [14] https://www.destructoid.com/how-to-bring-in-suspects-and-arrest-them-in-the-precinct/
- [15] https://vaporlens.app/app/490110/the_precinct
- [16] https://www.well-played.com.au/the-precinct-review/
- [17] https://www.astragon.com/news/detail/the-garage-update-and-new-compact-police-vehicle-dlc-available-now-for-police-simulator-patrol-officers-1
- [18] https://astragon.com/news/detail/police-simulator-patrol-officers-new-the-holding-cells-update-becomes-available-today
- [19] https://www.cyberpowerpc.com/blog/police-simulator-patrol-officers-work-week-guide/
- [20] https://store.steampowered.com/app/997010/Police_Simulator_Patrol_Officers/
- [21] https://www.thexboxhub.com/police-simulator-patrol-officers-review/
- [22] https://automaton-media.com/articles/newsjp/battlefield-hardline-announced-new-dlc-robbery/
- [23] https://mp1st.com/news/battlefield-hardlines-first-big-update-rolls-today-here-are-the-final-patch-notes
- [24] https://www.ea.com/en-au/games/battlefield/news/precinct-7-a-snowy-suburb-au
- [25] https://www.well-played.com.au/battlefield-hardline-multiplayer-review/
- [26] https://wikiwiki.jp/payday2ch/HOXTON%20BREAKOUT%20DAY2
- [27] https://www.worthplaying.com/article/2010/7/12/reviews/75489-pc-review-all-points-bulletin/
- [28] https://digitaltrends.com/?p=296586
- [29] https://en.wikipedia.org/wiki/Need_for_Speed:_Most_Wanted_(2005_video_game)
- [30] https://www.gtabase.com/missions/gta-online/bail-office-bounties
- [31] https://steamcommunity.com/app/271590/discussions/0/676200171205302097

**Roblox (Jailbreak, Mad City, ER:LC, Emergency Hamburg, Society)**
- [32] https://jailbreak.fandom.com/wiki/Police
- [33] https://jailbreak.fandom.com/wiki/Police_Stations
- [34] https://jailbreak.fandom.com/wiki/Security_Office
- [35] https://jailbreak.fandom.com/wiki/Police_HQ
- [36] https://jailbreak.fandom.com/wiki/Arrest
- [37] https://jailbreak.fandom.com/wiki/Armories
- [38] https://jailbreak.fandom.com/wiki/Interrogator
- [39] https://jailbreak.fandom.com/wiki/Vehicle_Locking
- [40] https://jailbreak.fandom.com/wiki/Prison
- [41] https://tvtropes.org/pmwiki/pmwiki.php/VideoGame/JailbreakRoblox
- [42] https://mad-city.fandom.com/wiki/Police
- [43] https://mad-city.fandom.com/wiki/Police_Base
- [44] https://mad-city.fandom.com/wiki/Police_Headquarters
- [45] https://mad-city.fandom.com/wiki/Prison
- [46] https://progameguides.com/roblox/can-you-escape-jail-in-emergency-response-liberty-county-erlc/
- [47] https://devforum.roblox.com/t/emergency-response-liberty-county-09272025-update-log/3963400
- [48] https://devforum.roblox.com/t/emergency-response-liberty-county-08022025-update-log/3856704
- [49] https://emergency-response-liberty-county.pages.dev/jobs/police/ (wiki de fans, non vérifié)
- [50] https://devforum.roblox.com/t/emergency-response-liberty-county-08312025-update-log/3911609
- [51] https://devforum.roblox.com/t/emergency-hamburg-updates-and-information-en/2388146 (relu : 8 s, 60 s, 5 min, 59 Robux)
- [52] https://devforum.roblox.com/t/beginners-guide-emergency-hamburg/4812499
- [53] https://devforum.roblox.com/t/society-update-log/3495999

**FiveM (jeu de rôle GTA) : fichiers de réglages publics et règlements**
- [54] https://github.com/qbcore-framework/qb-policejob/blob/main/config.lua
- [55] https://github.com/qbcore-framework/qb-policejob/blob/main/client/job.lua
- [56] https://github.com/qbcore-framework/qb-policejob/blob/main/server/main.lua
- [57] https://github.com/qbcore-framework/qb-policejob/blob/main/server/interactions.lua
- [58] https://github.com/qbcore-framework/qb-policejob/blob/main/server/vehicle.lua
- [59] https://github.com/qbcore-framework/qb-prison/blob/main/client/main.lua
- [60] https://github.com/qbcore-framework/qb-prison/blob/main/client/prisonbreak.lua
- [61] https://github.com/qbcore-framework/qb-ambulancejob/blob/main/config.lua
- [62] https://github.com/esx-framework/ESX-Legacy-Addons/blob/main/%5Besx_addons%5D/esx_policejob/config.lua (relu : 4 + 2 places, rayon 6 m, armes et prix par grade, aucun plafond de policiers en service)
- [63] https://github.com/esx-framework/ESX-Legacy-Addons/blob/main/%5Besx_addons%5D/esx_policejob/client/main.lua
- [64] https://github.com/esx-framework/ESX-Legacy-Addons/blob/main/%5Besx_addons%5D/esx_policejob/client/vehicle.lua (relu : première place libre, sinon « bloqué »)
- [65] https://github.com/esx-framework/ESX-Legacy-Addons/blob/main/%5Besx_addons%5D/esx_garage/config.lua
- [66] https://github.com/overextended/ox_inventory/blob/main/data/stashes.lua
- [67] https://github.com/overextended/ox_inventory/blob/main/server.lua
- [68] https://forum.cfx.re/t/myimpound-impound-system-with-security-deposits-aircraft-and-boat-support-esx-qbcore/2591976
- [69] https://forum.cfx.re/t/free-police-impound-custom-penalties-minimum-duration-and-more/5312481
- [70] https://rpscripts.net/shop/law-enforcement-evidence-lockers
- [71] https://redlight-rp.gitbook.io/redlightrp/city-rules/green-zones
- [72] https://astralgaming.gitbook.io/astral/getting-started/incityrules/ems-and-police-interactions
- [73] https://www.dexerto.com/gta/xqc-apology-second-nopixel-gta-rp-ban-1528358/

**SA-MP « SF-CnR » (code public du serveur)**
- [74] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/irresistible/cnr/features/anti-spawn_kill.pwn (relu : `g_iTime + 15`)
- [75] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/sf-cnr.pwn
- [76] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/irresistible/cnr/spawn.pwn
- [77] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/irresistible/cnr/features/cop/jail.pwn
- [78] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/irresistible/cnr/features/cop/arrest.pwn
- [79] https://github.com/PatrickGTR/sf-cnr/blob/master/gamemodes/irresistible/cnr/features/cop/bail.pwn

**Avis de créateurs de jeux (forum Roblox) et divers**
- [80] https://devforum.roblox.com/t/how-does-one-make-an-effective-anti-spawn-killing-system/3266905
- [81] https://devforum.roblox.com/t/stopping-spawn-killers/1535209
- [82] https://closs.help.center/article/1035-will-i-be-banned-if-i-spawn-kill-as-a-cop
- [83] https://www.gamepressure.com/mafia-definitive-edition/police-how-to-avoid/zad994 (Mafia : aucun rôle de jeu pour le commissariat)
- [84] https://wccftech.com/gta-online-bottom-dollar-bounties-update-out-now-adding-bounty-hunts-dispatch-work-and-new-vehicles/
- [85] https://gamingbolt.com/?p=619536
- [86] https://vaporlens.app/app/997010/police_simulator_patrol_officers
- [87] https://gta.wiki/w/Shop_Robbery (relu : alarme entendue à moins de 100 m du magasin)
- [88] https://ggrecon.com/guides/payday-3-dirty-ice-vault-how-to-open-rewards (lu le 06/11 : seul, il faut prendre un otage et l'amener au bureau du directeur ; il tient le bouton quelques secondes pendant que le joueur passe la carte rouge ; des vigiles portent la carte)
- [89] https://www.gameplayinside.com/shooter/payday-2/the-big-bank-heist/payday-2-the-big-bank-heist-stealth-guide/ (lu le 06/11 : la carte d'accès est sur la carte ou sur le directeur)
- [90] https://help.maxon.net/c4d/2025/en-us/Content/html/Texel_Density.html (densité de texels : exemple de 10,24 pixels par cm pour la première personne, 5,12 pour la troisième)
- [91] https://forums.unrealengine.com/t/how-to-transfer-assets-between-projects/276246 (copier à la main marche si l'arborescence est gardée ; sinon les références sont perdues ; « Migrer » emporte les dépendances)
- [92] https://en.wikipedia.org/wiki/ISO_7010 (signaux E001 et E002, sortie de secours : pictogramme blanc sur fond vert)

**Ce qui n'a pas été trouvé** : la durée de protection de Jailbreak et de Mad City ; un délai entre deux recharges d'armes, où que ce soit ; une limite de voitures par joueur dans les scripts publics ; le nombre de cellules de Jailbreak et de Mad City ; une plainte déposée au comptoir dans un jeu ; une réparation au poste avec des chiffres ; une fourrière dans les jeux Roblox ; les durées de prison actuelles d'ER:LC (le seul guide date de 2022). Reddit était inaccessible aux outils de recherche ; les avis viennent des wikis, du forum des créateurs Roblox, de cfx.re, de Steam et de la presse.
