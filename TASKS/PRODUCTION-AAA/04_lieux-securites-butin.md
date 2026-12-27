# 04 — Lieux, sécurités et butin

> Session Production, agent du lot 04, 15/11/2026 vers 18 h 30. Lu : `IDEES-CREATEUR-1511-pour-le-QG.md`, `_SOCLE-COMMUN.md`, `00_VISION.md`, `GAME_DESIGN.md` §2, §4, §5, §6, §17 ; fiches T06a, T06c, T06d, TB1, TBE, TM3-fonctions-elements, TM3i ; `Dispositifs-de-surveillance.md`, `Objets-du-jeu.md`, `Carte-evenements-18-5.md` ; `Data/` (lieux, butin, banque, commerces, distributeurs, bâtiments) ; le code de `Source/HotPoint/Crime/Lieux` et `Source/HotPoint/Ville` (par la carte du code, puis lignes ciblées) ; 3 images de *ROB RUN*.
> **Corrigée le 15/11 au soir** après la relecture adverse : alignée sur la section L du socle (L21 alerte de lieu, L27 butin, L28 fourgon, L37 coques, L23, L25, L32) ; ce que L tranche prime sur le reste de la fiche. **Puis sur la section M** (règle du créateur du 15/11, 19 h 49 : ce qu'on perd), qui prime sur L (L19 et L16 remplacés) : ici elle ne touche que les armes de l'armurerie, la salle des scellés et le compteur de la police.
> **Tables recalées le 16/11** (`tables/A-CORRIGER.md` §1) : sommes du butin refaites en Python (section f), R9 recompté sur la table des bâtiments, une seule `SacObjets.csv`, aucune table des actes au lot 04.

Tout ce qui suit est une **proposition** : le QG écrit les règles dans `GAME_DESIGN.md`. Mots expliqués une fois : **serveur** = l'ordinateur qui fait tourner la partie et décide de tout ; **piège** = un système de sécurité d'un lieu (caméra, détecteur, faisceau…) ; **recharge** = temps avant qu'un lieu vidé se remplisse.

## (a) Ce que le créateur a demandé

| Date et source | Ses mots |
| --- | --- |
| 15/11, `IDEES-CREATEUR-1511` §3.3 | « chaque lieu qui est cambriolé a des systèmes de sécurité […] divers pièges plus ou moins complexes ; si elle se déclenche, la police reçoit une alerte du lieu exact » |
| 15/11, même fichier §5 point 10 (résumé du chef) | bâtiments au style de *ROB RUN*, « mais chaque bâtiment exploitable » |
| 13/11, `TM3-ville-neuve.md` l. 56 | « les balcons sont inutiles, ça ne sert à rien pour le moment, c'est que décoratif » |
| 11/11, `GAME_DESIGN.md` §17 | tous les bâtiments sont exploitables, « mais pas que, encore plus » ; repère cité : *ROB RUN* |
| 12/11, `GAME_DESIGN.md` §2 (résumé) | l'intérieur de **tous** les bâtiments se vole et sert de cachette ; de vrais lieux, pas du remplissage ; un seul musée |
| 07/11, `GAME_DESIGN.md` §4 | la banque est un très gros coup, ouvert à partir du **niveau 20** |
| 06/11, `GAME_DESIGN.md` §6 | « tout ce que tu as créé peut être volé ou bien servir à quelque chose dans un but précis comme le yacht » |
| 06/11, `GAME_DESIGN.md` §6 | « faut des PNJ qui gèrent des bars ou des bars-tabacs, afin qu'ils soient cambriolés » |

## (b) Les règles proposées

### R1. Trois niveaux de sécurité, visibles avant d'entrer (socle H)
- **N1** (petits lieux) : 1 à 2 pièges. **N2** (lieux surveillés) : 3 à 5 pièges. **N3** (grands coups) : 5 à 8 pièges, jamais plus de 8 (au-delà, on ne comprend plus ce qui nous a trahis).
- Le niveau se lit **avant d'entrer** : sur la carte (touche M), l'icône du lieu porte 1, 2 ou 3 traits ; sur la porte, une plaque d'une société d'alarme inventée (« Vigie 24 ») avec 1, 2 ou 3 bandes. Repère : les crânes de difficulté de *Payday 2*, les zones de *The Division*.
- Les personnes (employé, vigile, gardien) ne comptent pas dans le nombre de pièges : elles sont dans une colonne à part.

### R2. Le catalogue des pièges : chacun se voit, se contourne ou se coupe
Les outils sont décrits au lot 05 (prix, marché noir), les compétences au lot 06 (*Œil de lynx* : voir les pièges à 8 m puis 15 m ; *Coupe-circuit* : couper −20 % de temps par rang). Délai = temps propre au piège avant qu'il donne l'alerte (aucun délai du central ne s'ajoute, L21). **Aucun piège n'exige un outil acheté** : chacun a un contournement sans outil (le contrepoids est un sac de sable ou de gravats trouvé dans le lieu ; règle « pas de blocage » du lot 05).

| Piège | Niveaux | Se voit (sans compétence, à moins de 6 m) | Se contourne | Se coupe | Déclenche |
| --- | --- | --- | --- | --- | --- |
| **Contact de porte** | N1+ | boîtier blanc au-dessus de la porte, plaque | crocheter au lieu de forcer ; porte de service | coffret électrique | alarme sonore, 0 s |
| **Caméra fixe** | N1+ | boîtier et voyant rouge, cône dessiné au sol avec *Œil de lynx* | rester hors du cône ; masque (tenue non notée) | bombe de peinture 2 s (aveugle 15 min) ; coffret | si un délit est filmé : alerte 2 s + **tenue notée** |
| **Caméra tournante** | N2+ | balaie 90° en 8 s, petit moteur qui grince | passer dans l'angle mort | peinture ; coffret | comme la caméra fixe |
| **Bouton de l'employé** (existe, GD §4) | tout commerce ouvert | bouton rouge sous le comptoir | menacer l'employé (R8) | aucun outil : tenir l'employé en joue | alarme 3 s après qu'on le lâche, 0 s s'il est frappé |
| **Vitrine sous alarme** | N2+ | liseré argenté sur la vitre, autocollant | clé donnée par le vendeur menacé | ventouse et coupe-verre 6 s, silencieux | casser = alarme 0 s |
| **Détecteur de mouvement** | N2+ | voyant rouge qui clignote, cône de 90° sur 8 m | se déplacer accroupi ; 3 bips d'avertissement avant l'alarme | coffret ; brouilleur | alarme après 3 s de bips si on ne ralentit pas |
| **Porte à code ou à badge** | N2+ | clavier lumineux | code (bureau, employé menacé), badge volé | pied-de-biche : forcer = alarme | forcée : alarme 0 s |
| **Grille de fer** | N2+ (bijouterie, musée) | rail et grille roulée au-dessus de la porte | sortir en moins de 8 s ; il y a **toujours** une porte de service | pied-de-biche : bloquer la grille (E 3 s) | descend 8 s après l'alarme, ferme la porte avant |
| **Alarme silencieuse** (existe, GD §4) | armurerie, bijouterie, N3 | boîtier de ligne gris à antenne, sur la façade ou à l'arrière | forcer donne 0 s ; crocheter laisse 20 s | boîtier de ligne E 8 s ; brouilleur | alerte muette au lieu exact (0 s forcé, 20 s crocheté) |
| **Capteur de vibrations** | N2+ (coffres) | pastille métallique sur le coffre | code ou clé (pas de perçage) | perceuse silencieuse (lot 05) ; brouilleur | perceuse ou charge = alarme 0 s |
| **Faisceaux** | N3 | rouges, visibles à moins de 3 m (poussière) ; de loin avec *Œil de lynx* ou un fumigène | **bas** : sauter par-dessus ; **mi-hauteur** : passer accroupi ; balayants : attendre le passage | coffret ; brouilleur | toucher = alarme 0 s |
| **Capteur de poids** | N3 (œuvres, lingots, tableau) | socle à bordure lumineuse | poser un contrepoids à la place (même geste, 3 s) | brouilleur | soulever sans contrepoids = alarme 0 s |
| **Coffre minuté** (existe : `temporisation_s` 90) | N3 | grand cadran sur la porte du coffre | code du directeur, puis attendre 90 s (180 s à la banque centrale) | perceuse 160 s, bruyante (existe) | compte à rebours entendu à 30 m, aucune alerte si personne ne voit |
| **Sas** | banque centrale | porte double, voyant orange | sortir pendant le signal de 5 s | badge ; pied-de-biche 20 s | alarme : verrou 60 s |
| **Balise** (existe, GD §5) | N3, bijouterie | bip discret et icône « balise » dans le sac | jeter l'objet ; tunnel | brouilleur 60 s ; atelier de la planque (E 10 s, la retire) | un point de 30 m toutes les 30 s hors planque |

**Le coffret électrique** (un par lieu N2 et N3, dehors, souvent dans une cour) : E 6 s (*Coupe-circuit* : 4,8 puis 3,6 s). Il éteint **caméras, détecteurs, faisceaux et contacts de porte** du lieu pendant **3 minutes**. Il ne coupe ni l'alarme silencieuse (boîtier de ligne à part), ni le bouton de l'employé, ni les vigiles, ni les balises. **Au bout de 90 s de coupure**, la police reçoit « Panne suspecte : <lieu> » (lieu exact, sans tenue). Couper = acte `SABOTAGE` (+10 chaleur, existe). Repère : le brouilleur et les bipeurs de *Payday 2* (une fenêtre de temps, pas une invisibilité).
**Le brouilleur** (objet à usage unique) : fige tous les pièges à 10 m pendant 60 s, sans message de panne. C'est l'outil des experts.
**La coupure de courant du quartier** (événement de 24:00, lot 08 B4) : dans le quartier tiré, caméras, détecteurs, faisceaux et contacts de porte sont éteints **2 min**, **sans** message « Panne suspecte » (la panne est annoncée à tous). Comme le coffret, elle ne coupe ni l'alarme silencieuse, ni le bouton de l'employé, ni les vigiles, ni les balises.

### R3. L'alerte donne le lieu exact (L21), et le voleur la voit, sauf l'alarme silencieuse
- Tout piège déclenché envoie à la police une alerte **au lieu exact** (le bâtiment, avec son nom), **sans délai du central, à tous les paliers de chaleur** (L21 ; le délai du palier ne vaut que pour les autres sources, lot 03) : « [Alarme] Bijouterie du Centre — vitrine brisée — 2 suspects, survêtement rouge (caméra) ». La tenue n'est donnée que si une caméra ou un témoin a vu.
- L'alerte donne **le lieu, pas la position du voleur en continu** (socle H) : une fois sorti, il est suivi par la piste et la chaleur du lot 03.
- Le voleur voit la même alerte que la police, au même instant (GD §5 : « le bandit voit la même image que la police ») : bandeau rouge, **un seul texte** « La police sait : {lieu} » (clé de `Data/Interface/Annonces.csv`, lot 07, L23). **Sauf l'alarme silencieuse : rien à l'écran du voleur**, seul le voyant du boîtier de ligne passe au rouge (L21, lot 07 ; repère *Payday 2*) ; « Ce qui t'a perdu » (lot 07) le lui dit après coup.
- **Une alerte par lieu et par visite** (règle déjà codée : une alarme par visite).
- Chaleur en plus du cambriolage (détail lot 03) : piège d'un lieu N1 : rien de plus ; N2 : acte `ALARME_N2` +5 (table du lot 03) ; N3 : `ALARME_GRAND_COUP` +20 (existe).

### R4. Le butin : une échelle qui suit le risque
Principe (GD §4) : **aucun lieu ne rapporte plus qu'un lieu plus surveillé**. Fourchettes pour un lieu vidé entièrement, toute l'équipe ensemble (l'argent n'occupe pas de case du sac ; les objets en occupent une, et le sac en a 6). Repère : *Payday 2* et *GTA Online* (le gain suit le temps passé sous la menace).
- **N1** : 50 à 500 $. **N2** : 300 à 1 800 $. **N3** : 2 000 à 9 000 $ (chiffres de L27 pour la bijouterie, la villa, l'entrepôt, le fourgon, le marché couvert, la pharmacie et les bureaux).
- **Règle vérifiée par l'essai `L04.Tables`** (L27, lue ainsi) : pour deux lieux A et B, si B a une sécurité plus haute **et** un niveau requis plus haut que A, alors butin maximal de A ≤ butin minimal de B. Pour la tenir avec les chiffres de L27, la tour de bureaux passe au niveau 3 (comme la pharmacie), la maison à 150-300 $, l'armurerie à 500-800 $ et la gare à 500-900 $.
- Correction des données : aujourd'hui la bijouterie (N2, niveau 10) rapporte environ 5 000 à 9 000 $, plus que la banque (N3, niveau 20) : les bijoux passent de 800-1 500 $ à **150-300 $** (L27), avec un objet « bijoux de prestige » à 600 $ au coffre (section f).
- Le tableau maître compte **le lieu entier, pour toute l'équipe** ; le lot 05 le divise par une équipe moyenne de 2,5 pour le gain d'un joueur (L29).

### R5. Recharge : petits lieux souvent, grands coups une fois
- **N1 : 10 min** (existe). **N2 : 15 min**. **N3 : 20 min** (banque, villa, entrepôt du port).
- **Une fois par partie** : banque centrale, musée, yacht (déjà une fois). **Fourgon blindé : deux passages** (06:00 et 34:00, trajet et horaires : lot 08 B4), **chacun braquable une fois** (L28). Après le coup, la carte montre « Braqué » sur le lieu pour tout le monde : personne ne fait le trajet pour rien.
- Pendant la recharge : rideau « FERMÉ » (existe pour les commerces).

### R6. Niveau requis : le point principal, pas la porte
- Échelle 1 à 30 (socle G). Tableau maître ci-dessous. Tout le monde peut **entrer** partout (se cacher, traverser) ; seul le **point principal** (coffre, vitrine, œuvre, salle des coffres) demande le niveau.
- Le point s'ouvre si **au moins un membre du groupe à moins de 30 m** a le niveau ; les autres aident (porter, guetter, couper). Repère : les braquages de *GTA Online* (le chef d'équipe ouvre le coup).
- Sans le niveau : cadenas sur le point, « Niveau 20 : viens avec un joueur de niveau 20 », et le lieu verrouillé sur la carte (GD §6, touche M).

### R7. Toujours une deuxième sortie
Chaque lieu a **au moins 2 sorties** (N3 : 3, dont une par le toit ou le sous-sol). Aucun piège ne peut enfermer sans issue (la grille laisse la porte de service). Repère : *ROB RUN* (fuir par une porte et ressortir ailleurs), *Hitman*.

### R8. Les employés et les gardes menacés (règle de GD §4 gardée : 8 m, arme pointée, 6 s)
| Lieu | Qui | Armé ? | Ce que donne la menace (6 s) | Son alarme |
| --- | --- | --- | --- | --- |
| Supérette | caissier | la nuit (existe) | vide la recette du coffre dans le sac (existe) | bouton sous la caisse |
| Bar-tabac, station | buraliste, gérant | oui (existe) | coffre du bureau | bouton |
| Café, boulangerie, snack, restaurant rapide | employé | non | coffre du bureau | bouton |
| Pharmacie | pharmacien | non | **clé de la réserve** (la porte à code s'ouvre sans alarme) | bouton |
| Armurerie | armurier | oui, il riposte (25 %, existe) | **clé du râtelier** (pas de vitrine cassée) | bouton |
| Bijouterie | vendeuse ou vendeur | non | **clé des vitrines** (aucune alarme de bris) | pédale sous le comptoir |
| Gare, marché, tour de bureaux | guichetier, placier, agent d'accueil | non | caisse ou badge du bureau | bouton |
| Banque | guichetiers, directeur | non | caisses ; le directeur donne le **code du coffre** (TB1 B25) | boutons |
| Bijouterie, banque, villa, musée, port, yacht | vigile, gardien | oui (tire sur un voleur arme en main) | il **pose son arme** et lève les mains | radio : alerte 0 s s'il voit avant d'être tenu en joue |

Menacer reste une **violence** (GD §4, acte `BRAQUAGE_GERANT`) : le voleur devient « armé » si un témoin le voit. Les clients et les caméras continuent de voir.

### R9. Les bâtiments exploitables, au style de *ROB RUN* (utile avant décoratif)
958 bâtiments sur la carte (`Batiments_VilleNeuve.csv`, comptés en Python le 16/11). Pour tenir la promesse « on entre partout » sans 958 intérieurs uniques, **6 familles**, chacune avec sa fonction. Règle de façade : chaque élément sert (porte, fenêtre ouvrable, gouttière ou échelle de secours vers le toit) ; **aucun balcon**, aucun décor qui ne sert à rien. Vitrines larges sur les lieux à braquer (on voit le braquage depuis la rue, comme dans *ROB RUN* : la police aussi).

| Famille | Nombre | Entrées et passages | Cachette | Toit | À voler | Fonction |
| --- | --- | --- | --- | --- | --- | --- |
| **Immeuble** (logement) | 914 (75 à hall, 839 à boutique) | hall **traversant** (rue → cour) | local à poubelles du hall (un sac caché) | cage d'escalier jusqu'au toit ; saut vers le toit voisin si l'écart ≤ 1,5 m | 1 appartement sur 4 crochetable (6 s) : tiroir 20-80 $, objet 20 %, **un seul passage par partie** | fuir en hauteur, casser la vue |
| **Boutique de rez-de-chaussée** | 839 (dans les immeubles) | 1 sur 4 a une arrière-boutique qui donne sur la cour | réserve | — | caisse fermée 20-60 $ (N1, sans employé), **seulement dans les boutiques à arrière-boutique** (deux sorties, R7) | couper un îlot à pied |
| **Maison, villa** | 3 + 1 | porte, fenêtre arrière, garage | garage (une voiture hors de vue) | — | lieux N1 et N3 (tableau maître) | cacher une voiture |
| **Bureaux** | 2 tours + la banque centrale | hall, escalier | sanitaires | toit = poste de guet | casiers, ordinateurs, **badge** (sert à la banque centrale) | préparer un grand coup |
| **Entrepôt, parking** | 8 (dont celui du port) + 2 | grande porte : on y **entre en voiture** | entre les caisses | rampe ou toit du parking | caisses (port) | changer de voiture à l'abri des caméras |
| **Monuments** (gare, marché couvert) | 2 | traversants, plusieurs portes | foule (on se mêle aux civils) | — | gare et marché : lieux N2 et N1 | se perdre dans la foule |

**Les lieux du tableau maître n'ont pas de famille de jeu** : leur butin, leurs pièges et leur recharge viennent de leur ligne de lieu, jamais de la famille (sinon un lieu compterait deux fois son butin, L27). Dans la table, sur les 37 bâtiments qui portent un lieu, 25 ont la case `famille` vide (commerces, banque, bijouterie, armureries, commissariat, 2 planques, 2 stations-service, restaurant rapide) ; 12 gardent la famille de leur bâtiment, qui ne leur donne que ses passages (3 maisons, villa, entrepôt du port, 2 tours, banque centrale, gare, marché, 2 parkings). Compte : 914 + 4 + 3 + 10 + 2 + 25 = 958.
Butin des familles volontairement petit : la vraie richesse reste dans la quarantaine de lieux du tableau maître. Points de fouille créés **seulement quand un joueur passe à moins de 40 m** (coût serveur, R-risque 3).

### Tableau maître des lieux
Codes = `Data/VilleNeuve/Lieux_VilleNeuve.csv` (38 lieux posés). « À créer » = bâtiment présent sans ligne de lieu.

| Lieu | Codes sur la carte | Séc. | Pièges (et personnes) | Butin total ($) | Niveau | Recharge | Fonction en plus |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Supérette | SUPERETTE_1 à _4 | N1 | caméra fixe, contact de porte (+ caissier, bouton) | 100-300 | 1 | 10 min | manger (lot 05) ; _1 ouverte la nuit |
| Maison | MAISON_1, _2, _4 | N1 | contact de porte (1 sur 3), voisin témoin | 150-300 (armes à part) | 1 | 10 min | garage : cacher une voiture |
| Café | BAR_1, BAR_2 | N1 | caméra, contact (+ cafetier) | 50-150 | 1 | 10 min | se mêler aux clients |
| Boulangerie | BOULANGERIE_1, _3, _5 | N1 | caméra, contact (+ boulanger) | 50-150 | 1 | 10 min | manger |
| Snack, restaurant rapide | SNACK_3 ; drive à créer | N1 | caméra, contact (+ employé) | 50-150 | 1 | 10 min | manger |
| Distributeur | 20 en 14 grappes | N1 | caméra, alarme du forçage (existe) | 55-160 | 1 | 10 min | carte volée (T06d) |
| Bar-tabac | TABAC_1, _3 | N1 | caméra, contact (+ buraliste armé) | 150-450 (cartouches) | 3 | 10 min | — |
| Station-service (boutique) | à créer (2 bâtiments) | N1 | caméra, contact (+ gérant armé) | 150-400 | 3 | 10 min | réparer la voiture (lot 08) |
| Boutique de tenues | BOUTIQUE_1 | N1 | caméra, contact | 60-180 | 3 | 10 min | changer de tenue (barre « oubli » +1/3, GD §5) |
| Marché couvert | MARCHE_1 | N1 | 2 caméras (+ placier, bouton) | 250-500 | 3 | 10 min | foule, traversant |
| Pharmacie | PHARMACIE_1, _2 | N2 | caméra tournante, détecteur (réserve), porte à code (+ pharmacien) | 300-450 (soins compris) | 3 | 15 min | soins (GD §4) |
| Armurerie | ARMURERIE_1, _3 | N2 | caméra, détecteur (dépôt), capteur de vibrations (coffre), alarme silencieuse (+ armurier armé) | 500-800 (armes à part : trouvées en partie, perdues à la mort ou à l'arrestation confirmée comme tout ce qu'on porte, M1 ; au sol 4 min, M2, décidé par le créateur le 16/11) | 6 | 15 min | armes et munitions |
| Tour de bureaux | TOUR_BUREAUX_1, _2 | N2 | caméra, porte à badge, détecteur la nuit (+ agent d'accueil) | 300-700, badge 15 % | 3 | 15 min | toit de guet ; badge |
| Gare | GARE_1 | N2 | 2 caméras tournantes, détecteur (consigne la nuit) (+ guichetier) | 500-900 | 6 | 15 min | foule ; consigne : cacher un sac 1 min |
| Bijouterie | BIJOUTERIE_1 | N2 | caméra tournante, 3 vitrines sous alarme, grille de fer, alarme silencieuse, balise (+ vendeur, 1 vigile) | 1 200-1 800 | 10 | 15 min | le coup éclair (30 s sur place) |
| Villa du collectionneur | VILLA_1 | N3 | 2 caméras, faisceaux (couloir), capteur de poids (tableau), alarme silencieuse, balise (+ gardien) | 2 000-3 000 | 13 | 20 min | tableau porté à deux mains |
| Entrepôt et porte-conteneurs | ENTREPOT_2 + cargo | N3 | caméras sur 2 grues, détecteur (bureau), alarme silencieuse, balise des cartons (+ 2 gardiens) | 2 200-3 200 | 16 | 20 min | manifeste : désigne le bon conteneur ; grue = guet |
| Banque | BANQUE_1 | N3 | 2 caméras tournantes, alarme silencieuse, faisceaux (couloir), coffre minuté, balise (+ guichetiers, directeur, 2 vigiles, 2 gardes armés postés, hors des 7 places, socle A) | 2 000-4 200 | 20 | 20 min | distributeurs en façade |
| Yacht du milliardaire | YACHT_QUAI (vers 18:00) | N3 | 3 caméras (coffret du phare), alarme du coffre, capteur de poids, balise des caisses (+ 4 vigiles, guetteur) | 4 500 (3 caisses) + montre 400 | 22 | une fois | événement annoncé à tous |
| Salle des scellés | COMMISSARIAT_1 | N3 | 3 caméras, porte blindée (crocheter 15 s, jamais forcer), alarme du commissariat (+ policiers qui réapparaissent à l'intérieur, L32) | ce que la police a saisi : 100 % de ce que portaient les arrêtés, armes comprises (M2, M3) | 25 | 10 min après un vol | reprendre le butin saisi (R10) |
| Musée | MUSEE_1 (asset attendu) | N3 | caméras, capteurs de poids, faisceaux balayants (nuit), grille de galerie, alarme silencieuse (+ 2 vigiles en ronde) | 4 500-6 000 | 27 | une fois | œuvres inventées, portées à deux mains |
| Banque centrale | BANQUE_INTERNATIONALE_1 | N3 | caméras, porte à badge, faisceaux balayants, capteur de vibrations, sas, coffre minuté 180 s, alarme silencieuse, balise (+ 2 vigiles) | 6 000-9 000 | 30 | une fois | le plus gros coup |
| Fourgon blindé | FOURGON, trajet fixe (lot 08 B4) | N3 | alarme des portes, balise des sacs (+ 2 convoyeurs) | 3 000 (4 sacs de 750) | 18 | 2 passages (06:00, 34:00), chacun une fois (L28) | moteur cassé = arrêté (règle primordiale) |

Hors tableau : planques (PLANQUE_1, _4), points d'extraction (3), parkings (2) : pas de butin, une fonction (GD §10). Agences bancaires (`AGENCE_1`, `_2` de `Banque.csv`) : **retirées de la version 1** (pas de place sur la carte de 1,5 km² ; lignes gardées en réserve). Grandes surfaces : retirées le 13/11 par la session lieux (S13) ; la gare et le marché couvert prennent leur rôle. **Voitures rares** (31 carrosseries, lot 08) : objectif de vol sans lieu, alarme de la voiture (forcée E 2 s) et traceur = la balise de R2 ; valeur de livraison proposée 600-1 200 $ selon la rareté, niveau 6 (le lot 05 la range dans la famille « voitures »).

### Les grands coups, en bref (en plus de `TM3-fonctions-elements.md` §3-4, gardé)
- **Musée** (demande du créateur du 12/11 ; repères : *Payday 2* « The Diamond », *Hitman*, *Thief*) : ouvert de 10 h à 18 h. **Le jour** : visiteurs, vigiles en ronde, on repère et on vole les petites antiquités des vitrines (3 × 200-400 $). **La nuit** : fermé, faisceaux balayants dans la galerie. Trois œuvres sur capteur de poids : tableau (8 kg, marche à 90 %, 1 500 $), statue (25 kg, deux mains, 70 %, 2 000 $), couronne (1 kg, dans le sac, 1 200 $). Le **contrepoids** remplace une œuvre sans alarme. À l'alarme, la grille de la galerie descend en 8 s ; sortie de secours par la verrière du toit.
- **Banque centrale** : badge volé (tour de bureaux ou homme d'affaires) pour la porte de service ; sas ; coffre minuté 180 s ; faisceaux balayants à traverser au bon moment.
- **Salle des scellés** (R10) : voir les trois questions.

### R10. Reprendre le butin saisi
Les scellés gardent **tout ce que la police a saisi** aux voleurs arrêtés sans être délivrés : butin, argent ramassé, armes, gilets, outils (M2 ; la poche sûre n'y est jamais, elle revient à son voleur). Ce que les voleurs reprennent aux scellés **sort du compteur de la police** (100 % du butin des arrêtés, M3) et redevient du butin à extraire (compteur : lot 01) ; une arme reprise est un objet trouvé en partie : elle ne retourne pas à la réserve de son ancien propriétaire. M2 est décidé (16/11) : à la mort, tout tombe au sol 4 min ; les arrestations remplissent les scellés. Repère : la vengeance d'équipe de *Hunt: Showdown* et *Rust*.

## (c) Les trois questions

| Règle | (1) Abus et parade | (2) Vécu du perdant | (3) Identité |
| --- | --- | --- | --- |
| R1 niveaux visibles | aucun : c'est une information | le débutant sait où il peut aller sans se faire prendre tout de suite | oui : choisir son risque avant d'entrer |
| R2 pièges | « tout couper, toujours » : la coupure dure 3 min, donne « Panne suspecte » au bout de 90 s et +10 chaleur ; le brouilleur est rare et cher | un voleur pris sait **ce qui l'a trahi** (nom du piège dans l'alerte et au bilan) | oui : le cambriolage devient un métier |
| R3 lieu exact | déclencher une alarme exprès pour attirer la police ailleurs (diversion) : voulu, comme dans *Payday 2* ; il coûte de la chaleur et la tenue est notée | le policier a enfin un but clair ; le voleur reçoit la même info au même moment, sauf l'alarme silencieuse (rien à son écran, mais le voyant rouge du boîtier se voit avant d'agir, L21) | oui : « le point chaud, c'est toi » commence au lieu |
| R4 échelle du butin | piller les supérettes en boucle : 100-300 $, la chaleur monte (palier 3 : zone toutes les 10 s) et, **proposé au lot 06** (absent de sa fiche aujourd'hui), l'XP du coup est divisée par 2 au 2e pillage du même lieu dans la partie | perdre un petit coup coûte peu ; perdre un grand coup est une histoire | oui : plus on vole gros, plus on est chaud |
| R5 une fois par partie | une équipe « prend » la banque centrale tôt pour priver les autres : c'est une course, donc de la tension ; les autres ont les 2 fourgons, le yacht, les scellés | la carte dit « Braqué » : aucun trajet perdu | oui : un grand coup est un événement de la partie |
| R6 niveau du groupe | un joueur de niveau 30 ouvre tout pour des débutants : accepté, ce sont ses amis (*GTA Online*) | le débutant joue quand même le grand coup avec son groupe | neutre |
| R7 deux sorties | la police bloque une porte : il en reste une | aucun piège sans issue, jamais de mort « gratuite » | oui : s'échapper reste possible |
| R8 menace | tenir l'employé pendant que l'équipe vide tout : voulu (*Payday 2*) ; c'est une violence, les clients et caméras voient | l'employé n'est pas un joueur | oui |
| R9 tout bâtiment ouvert | piller les appartements des 914 immeubles : 20-80 $ pour 6 s de crochetage, un voisin témoin, un seul passage par partie ; une caisse de boutique seulement là où il y a deux sorties | partout une issue, une cachette ; jamais coincé pour 20 $ derrière une seule porte | oui : la ville devient un terrain de fuite |
| Butin recalé (16/11) : banque en argent seul, recette de la bijouterie au coffre la nuit | « relancer » un coffre pour un lingot : plus d'objet tiré au hasard à la banque ; voler la bijouterie la nuit : même total | le butin annoncé est celui qu'on trouve, à toute heure | oui : le gain suit le risque (L27) |
| R10 scellés | la police laisse les scellés vides de garde : ses joueurs réapparaissent juste à côté ; se faire arrêter exprès pour « ranger » ses armes aux scellés : il perd une vie et tout ce qu'il portait (M1), et rien de repris ne revient à sa réserve | l'arrêté a tout perdu (M1), mais son équipe peut se venger et reprendre butin et armes | oui : arrêter ne clôt rien tant que le butin n'est pas gardé |
| Grille de fer | piéger un voleur à l'intérieur : la porte de service reste, la grille se bloque au pied-de-biche | tension, pas de mort sans recours | oui |

## (d) Ce qui existe déjà

**Code** (fichiers et classes vus dans les en-têtes ; comportement repris des fiches, **non relancé par moi**) :
- `Source/HotPoint/Crime/Lieux/` : `AHotPointLieu` (alarme sonore ou muette, une par visite, recharge, `EstOuvertFouille`), `AHotPointObjectif` (points de fouille), `UHotPointLieux` (sous-système des lieux), tirage du butin (`HotPointTirageButin`).
- `Source/HotPoint/Ville/Commerces/` : `AHotPointCommerce`, `AHotPointEmploye`, `IHotPointRoleEmploye`, `AHotPointArticle`, `AHotPointCameraVille` (caméra masquable), `AHotPointEnregistreur`, `UHotPointSonnerie` (sonnerie calculée), `UHotPointCommerces`.
- `Source/HotPoint/Ville/Banque/` : `AHotPointBanque` (vigiles, `CoffretElectrique`), `AHotPointPorteCoffres`, `AHotPointPointBanque`. `Source/HotPoint/Ville/Distributeurs/` : `AHotPointDistributeur`, `UHotPointDistributeurs`.
- `Source/HotPoint/Player/HotPointInteractif.h` : `IHotPointInteractif` (touche E). `Source/HotPoint/Data/HotPointLignesLieux.h` : colonne `niveau_requis` (« 0 au prototype »).
- **Absent du code** (recherche faite) : aucun mot « Laser », « Detecteur », « Brouilleur », « Balise », « Dispositif » : les pièges N2 et N3 ne sont pas codés, sauf caméra, coffret et coffre de la banque.
- Essais existants : `HotPoint.T06a.*` (19, dont Crocheter, Forcer, Alarme, Recharge, Reseau, ServeurDedie, Tricheur, Charge15) et `HotPoint.S13.*` (Reseau, ServeurDedie, Tricheur, Rattrapage, Charge14, Armurerie, BanquePhotos, Tables, Regles). D'après l'index : T06a 23/24 verts, S13.Charge14 rouge (5 688 octets/s pour 5 600) : **non vérifié**.

**Données** (lues) :
- `Data/Lieux.csv` : 24 lignes (6 du quartier d'essai, 18 de la ville neuve). Colonnes utiles : `cameras`, `gardes`, `vigiles`, `alarme`, `alarme_bouton_muette`, `zone_privee`, `ouvert_de_h`, `ouvert_a_h`. Manquent : maisons, villa, entrepôt, banque centrale, musée, tours de bureaux, marché, gare, boutique, station.
- `Data/VilleNeuve/Lieux_VilleNeuve.csv` : 38 lieux posés. `Batiments_VilleNeuve.csv` : 958 bâtiments (918 logements dont 839 à boutique au rez-de-chaussée, 75 à hall et 4 maisons ; 8 entrepôts, 3 bureaux…), colonne `lieu` remplie pour 37.
- `Data/TypesLieux.csv` : 17 types, `niveau_requis` = 0 partout, `restock_s` 600 (900 pharmacie et banque, 1 200 banque centrale).
- `Data/Butin.csv` (57 lignes) et `Data/SacObjets.csv` : BIJOUX 800-1 500 $, LINGOT 500, MONTRE_OR 400, SAC_BILLETS 600 ; bijouterie : caisse 300-900, vitrines (bijoux 100 %, montre 60 %), coffre (bijoux, lingot 15 %).
- `Data/Banque.csv` : BANQUE_1, AGENCE_1, AGENCE_2 (perceuse 160 s, temporisation 90 s, recharge 900 s). `Data/Commerces.csv` : 14 types (dont GUICHETIER, VIGILE, BIJOUTERIE). `Data/Distributeurs.csv` (forcer 5 s, 55-160 $), 20 distributeurs posés.
- `Data/ChaleurActes.csv` : CAMBRIOLAGE 15, SABOTAGE 10, ALARME_GRAND_COUP 20, CAISSE_LINGOTS 15, VITRE_BRISEE 2, BRAQUAGE_GERANT 20.
- Pas de `Data/Dispositifs.csv` ni de `Data/Signalements.csv`.
- Texte anglais visible : `nom_affiche` « Bank » (BANQUE_1) et « Distributeurs de la Bank ».

**Fiches** : T06a (lot 2b fait), T06c, T06d, TB1 (code fait par S13 le 11/11, essai du créateur attendu), TBE (armurerie pilote verte le 13/11), TM3-fonctions-elements (repères du yacht posés), `Dispositifs-de-surveillance.md` (proposition, seule la parade « menace » validée). Bilan du 14/11 : armurerie et banque dans leurs coques ; **bijouterie et supérette en plein air** (leurs coques : lot 08, 10 h, L37).

## (e) Ce qui manque

1. Les pièges N2 et N3 (détecteur, vitrines sous alarme, grille, boîtier de ligne, faisceaux, capteur de poids, sas, balise) et la brique commune « piège ».
2. L'alerte « lieu exact » commune à tous les pièges, et le bandeau du voleur.
3. Les niveaux N1/N2/N3 dans les données, sur la carte et sur la porte ; le niveau requis réellement appliqué.
4. Les lignes de lieu des maisons, villa, entrepôt, banque centrale, musée, tours, marché, gare, boutique, station, drive.
5. Les intérieurs : bijouterie et supérette sans bâtiment (coques : lot 08, L37) ; yacht sans intérieur ; musée sans asset.
6. Les 6 familles de bâtiments (hall traversant, toit, appartement crochetable).
7. Les objets du musée, du port et de la villa ; les outils (ventouse, contrepoids, brouilleur, bombe de peinture) : lot 05.
8. Les noms fictifs en français à la place de « Bank ».
9. La liaison entre le nouveau joueur (pack `RPG_Engine`) et la touche E de nos lieux : **non vérifiée**.
10. Les vigiles et gardes postés : aujourd'hui un simple champ `Vigiles` de `AHotPointBanque` (carte du code) ; aucun comportement commun (ronde, voir, radio, menace, riposte).
11. Le braquage du fourgon blindé (2 passages, L28) et l'effet de la coupure de courant du quartier sur les pièges.

## (f) Données

**1. `Data/Dispositifs.csv`** (nouvelle table ; nom déjà prévu par GD §4) : le catalogue des pièges.

| Name | niveau_min | vue_m | contourner | couper | couper_s | coupure_s | alerte | delai_s | revient_s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| CONTACT_PORTE | 1 | 6 | CROCHETER | COFFRET | 6 | 180 | SONORE | 0 | 0 |
| CAMERA_FIXE | 1 | 6 | HORS_CHAMP;MASQUE | PEINTURE;COFFRET | 2 | 900 | CAMERA | 2 | 0 |
| CAMERA_TOURNANTE | 2 | 6 | ANGLE_MORT | PEINTURE;COFFRET | 2 | 900 | CAMERA | 2 | 0 |
| VITRINE_ALARME | 2 | 6 | CLE_VENDEUR | VENTOUSE | 6 | 0 | SONORE | 0 | 0 |
| DETECTEUR | 2 | 6 | ACCROUPI | COFFRET;BROUILLEUR | 6 | 180 | SONORE | 3 | 0 |
| PORTE_CODE | 2 | 6 | CODE;BADGE | — | 0 | 0 | SONORE | 0 | 0 |
| GRILLE | 2 | 6 | SORTIE_SERVICE | PIED_DE_BICHE | 3 | 0 | AUCUNE | 8 | 0 |
| ALARME_SILENCIEUSE | 2 | 6 | — | BOITIER_LIGNE;BROUILLEUR | 8 | 180 | MUETTE | 20 | 0 |
| VIBRATIONS | 2 | 3 | CODE;CLE | PERCEUSE_SILENCIEUSE;BROUILLEUR | 0 | 60 | SONORE | 0 | 0 |
| FAISCEAUX | 3 | 3 | SAUTER;ACCROUPI;ATTENDRE | COFFRET;BROUILLEUR | 6 | 180 | MUETTE | 0 | 0 |
| POIDS | 3 | 3 | CONTREPOIDS | BROUILLEUR | 3 | 60 | SONORE | 0 | 0 |
| COFFRE_MINUTE | 3 | 10 | CODE | PERCEUSE | 0 (lu dans `Banque.csv` `perceuse_s`, 160) | 0 | AUCUNE | 0 | 0 |
| SAS | 3 | 6 | SORTIR_5S | BADGE;PIED_DE_BICHE | 20 | 0 | SONORE | 0 | 0 |
| BALISE | 2 | 0 | JETER;TUNNEL | BROUILLEUR;ATELIER | 10 | 60 | TRACEUR | 0 | 30 |

**2. `Data/Dispositifs_Lieux.csv`** (nouvelle) : un piège posé par ligne. Colonnes : `Name, lieu, dispositif, repere, cone_deg, portee_m, hauteur_m`. Exemples : `BIJOUTERIE_1_VITRINE_1, BIJOUTERIE_1, VITRINE_ALARME, VITRINE_1, , , ` ; `BANQUE_1_FAISCEAUX_1, BANQUE_1, FAISCEAUX, COULOIR_COFFRES, , 4, 0.3`. La bijouterie a **3 vitrines** (VITRINE_1 à _3). Seule source du nombre de caméras d'un lieu : `Lieux.csv` `cameras` vaut 0 partout (lu ici).

**3. `Data/TypesLieux.csv`** : colonnes **à ajouter** `securite` (1, 2, 3), `sorties_min`, `une_fois_par_partie` (0/1), `butin_min`, `butin_max` (contrôle de l'essai) ; colonnes **à remplir** `niveau_requis` et `restock_s` d'après le tableau maître ; types **à ajouter** : VILLA, MUSEE, TOUR_BUREAUX, MARCHE, GARE, STATION, RESTAURANT_RAPIDE, APPARTEMENT, BOUTIQUE_RDC.
Valeurs du 16/11 : BIJOUTERIE `objectifs` CAISSE;VITRINE;VITRINE;VITRINE;COFFRE. `une_fois_par_partie` 1 donne `restock_s` 0 (banque centrale, musée, yacht, appartement : un seul passage). FOURGON : 0 et 0, car chaque passage (360 et 2 040 s, lus dans `EvenementsMonde.csv`, lot 08) se braque une fois. BOUTIQUE_RDC : `sorties_min` 2 (R7 sans exception). **Attention** : aujourd'hui `restock_s` 0 donne une recharge de 0,1 s (`HotPointLieu.cpp` l. 548) ; le code doit lire `une_fois_par_partie` avant qu'on reprenne ces lignes.

**4. `Data/Butin.csv` et `Data/SacObjets.csv`** (lignes à changer ou ajouter) :

| Fichier | Ligne | Changement |
| --- | --- | --- |
| SacObjets | toute la table | **une seule** `SacObjets.csv`, celle du lot 04, avec la colonne `famille` du lot 05 et la ligne RADAR_POLICE (famille vide) ; `tables/05/SacObjets.csv` retirée le 16/11 |
| SacObjets | BIJOUX | 800-1 500 → **150-300** (L27) |
| SacObjets | BIJOUX_PRESTIGE (nouvelle) | 600, charge 0,5 |
| SacObjets | SAC_FOURGON (nouvelle) | 750, un sac par case (4 par fourgon) |
| SacObjets | TABLEAU, STATUE, COURONNE, ANTIQUITE, CARTON_ELECTRONIQUE (nouvelles) | 1 500 (deux mains, 8 kg) ; 2 000 (deux mains, 25 kg) ; 1 200 ; 200-400 ; 400 (25 kg) |
| Butin | BIJOUTERIE_CAISSE_PIECES | 300-900 → **150-300** |
| Butin | BIJOUTERIE_VITRINE_MONTRE_OR, BIJOUTERIE_COFFRE_LINGOT | **retirées** (la montre reste au yacht) |
| Butin | BIJOUTERIE_COFFRE_BIJOUX | objet BIJOUX → **BIJOUX_PRESTIGE** |
| Butin | BIJOUTERIE_COFFRE_PIECES_NUIT (nouvelle) | 150-300, `quand` FERME : la nuit, la recette de la caisse est au coffre (comme à la banque) |
| Butin | MAISON_COFFRE_PIECES, MAISON_RESERVE_PIECES | 30-90 → **100-200** ; 10-30 → **25-50** ; MAISON_COFFRE_MONTRE_OR, MAISON_COFFRE_BIJOUX, MAISON_RESERVE_ORDINATEUR **retirées** |
| Butin | BANQUE_COFFRE_LINGOT, _BIJOUX, _MONTRE_OR | **retirées** : un objet tiré au hasard dans chacun des 6 coffres menait à 7 200 $ ; les lingots restent au yacht ; BANQUE_COFFRE_BADGE gardé (6 %, 0 $) |
| Butin | APPARTEMENT_TIROIR_PIECES, BOUTIQUE_RDC_CAISSE_PIECES (nouvelles) | 20-80 ; 20-60 |

Sommes du lieu entier (Python, 16/11, comme le code : objectifs du lieu sinon du type, `disponible_si`, colonne `quand`, un objet par groupe et par point ; armes, munitions et soins à 0 $ ; non relancé dans le jeu) :
- **Banque** (2 caisses, 6 coffres : `objectifs` de BANQUE_1 dans `Lieux.csv`) : jour 2 × 160-280 + 6 × 280-490 = 2 000-3 500 $ ; nuit, caisses fermées, 6 × 400-700 = 2 400-4 200 $ ; **2 000-4 200 $**.
- **Bijouterie** (caisse, 3 vitrines, coffre) : jour 150-300 + 3 × 150-300 + 600 ; nuit 3 × 150-300 + 600 + recette 150-300 ; **1 200-1 800 $** dans les deux cas.
- **Maison** (coffre, 2 réserves) : 100-200 + 2 × 25-50 = **150-300 $**.
Reste (non corrigé ici) : les autres commerces ne tiennent leur minimum qu'aux heures d'ouverture ; la nuit, caisse fermée : supérettes 60-180 $, armureries 300-480 $, pharmacies 0 $. À trancher à la vérification croisée (`tables/A-CORRIGER.md` §4), par exemple la recette au coffre la nuit partout.

**5. `Data/Lieux.csv`** : lignes à ajouter pour les 20 lieux manquants (codes du tableau maître), plus **YACHT_QUAI** (type YACHT, « Yacht du milliardaire », 4 vigiles, 1 garde = le policier de la guérite, zone privée ; position lue dans `Reperes_VilleNeuve.csv`) et **FOURGON** (type FOURGON, 2 convoyeurs comptés en vigiles ; trajet : lot 08). BANQUE_1 : `vigiles` 4 → 2 (+ 2 gardes : 4 personnes armées, tableau maître). `cameras` : 0 partout (lu dans `Dispositifs_Lieux.csv`). `nom_affiche` : BANQUE_1 « Banque de la Corniche », BANQUE_INTERNATIONALE_1 « Banque centrale de l'Île », grappe « Distributeurs de la Banque de la Corniche » ; « Distributeurs de l'marché… » et « de l'gare… » deviennent « du marché couvert des Halles » et « de la gare centrale ».
**5 bis. `Data/Banque.csv`** : BANQUE_1 et BANQUE_INTERNATIONALE_1 : `niveau_requis` 0 et `recharge_s` 0 (lus dans `TypesLieux.csv`), `vigiles` 0 (lu dans `Lieux.csv`), `coffret_coupure_s` 900 → 180 (les 3 min de R2) ; BANQUE_INTERNATIONALE_1 : `temporisation_s` 90 → 180. Le code de la banque qui lit ces colonnes dans `Banque.csv` est à rebrancher sur les tables propriétaires (non vérifié colonne par colonne).
**6. `Data/VilleNeuve/Batiments_VilleNeuve.csv`** (propriétaire : lot 08) : colonne `famille` (IMMEUBLE, BOUTIQUE_RDC, MAISON, BUREAUX, ENTREPOT, MONUMENT ; vide pour 25 bâtiments-lieux, R9) et `toit_accessible` (0/1).
**7. Actes de chaleur** : aucune table au lot 04. `ALARME_N2` (5, sans violence) est dans la seule table des actes, `tables/03/ChaleurActes.csv` (lot 03).
**8. Textes** : « La police sait : {lieu} » et « Panne suspecte : {lieu} » sont des clés de `Data/Interface/Annonces.csv` (lot 07, L23) ; aucun texte d'écran dans nos tables. Horaires du fourgon et de la coupure : `EvenementsMonde.csv` (lot 08) ; ici, seulement leur effet.

## (g) Le serveur décide

- **Le serveur décide** : l'état de chaque piège (actif, coupé, aveuglé, déclenché), si un voleur est dans un cône ou touche un faisceau (d'après **sa** position et **sa** vitesse à lui), le temps de chaque geste (crocheter, couper, menacer 6 s), l'alerte et son texte, le butin tiré, le niveau requis du groupe, la recharge, la grille, le sas, le compte à rebours du coffre, la balise.
- **Le client envoie seulement** des intentions : « je maintiens E sur ce coffret », « je pointe mon arme sur cet employé ». Il reçoit l'état des pièges proches (à moins de 150 m, comme les commerces aujourd'hui) pour les dessiner.
- **Le client n'a JAMAIS le droit de décider** : qu'il n'a pas touché un faisceau, qu'il était accroupi, qu'un piège est coupé, combien vaut un objet, qu'il a le niveau, qu'une alerte n'est pas partie. Un client tricheur qui l'envoie est ignoré (essai `Tricheur`).
- *Œil de lynx* : le serveur dit quels pièges sont « révélés » pour ce joueur ; les positions des pièges sont du décor connu de tous, ce n'est pas un avantage caché.

## (h) Écrans et sons touchés

Détail : lot 07.
- **Carte (M)** : niveau 1-3 traits, cadenas et niveau requis, état « Ouvert / Fermé / Braqué, rouvre dans 7 min ».
- **Dans le monde** : plaque « Vigie 24 » sur la porte ; avec *Œil de lynx*, contour jaune des pièges et une étiquette (« Détecteur — accroupi ou coffret ») ; barre d'action pour couper ; cadran du coffre minuté.
- **Bandeau** voleur et police : un seul texte, « La police sait : {lieu} » (clé de `Annonces.csv`, lot 07) ; rien chez le voleur pour l'alarme silencieuse (voyant rouge du boîtier seulement) ; radio de la police avec le nom du piège.
- **Bilan de fin** : « Trahi par : caméra tournante de la bijouterie ».
- **Sons** : sonnerie d'alarme (calculée aujourd'hui, son réel demandé), 3 bips du détecteur, ronronnement des faisceaux, grince de la caméra tournante, chute de la grille, tic-tac du coffre, bip de balise, « Hé, toi ! » du vigile, coupure électrique (clac + ventilation qui s'arrête). Chaque son en moins de 100 ms (barre triple A).

## (i) Essais automatiques à écrire

Preuve à l'écran : capture du vrai lanceur `Tools\Jouer.bat` sans fenêtre. L'option « partir devant un lieu » existe dans `Tools/Essayer_armurerie.bat` mais **pas** dans `Jouer.bat` (vérifié) : à ajouter (chose n° 2).

| Essai proposé | Vérifie | Preuve à l'écran |
| --- | --- | --- |
| `HotPoint.L04.Tables` | chaque lieu a niveau, sécurité, sorties, butin dans sa fourchette ; ≤ 8 pièges ; butin maximal d'un lieu ≤ butin minimal de tout lieu de sécurité **et** de niveau plus hauts (L27) ; somme des points = total du tableau maître | — (données) |
| `HotPoint.L04.Piege.Camera` | délit filmé → alerte 2 s au lieu exact, tenue notée ; caméra peinte → rien pendant 15 min | bandeau « La police sait » |
| `HotPoint.L04.Piege.Detecteur` | debout → 3 bips puis alarme ; accroupi → rien | voyant rouge allumé |
| `HotPoint.L04.Piege.Faisceaux` | sauter le bas, passer accroupi sous le mi-haut, attendre le balayant | faisceaux visibles à 3 m |
| `HotPoint.L04.Coffret` | coupure 3 min ; message « Panne suspecte » à 90 s ; +10 chaleur ; coupure du quartier : 2 min, sans message, alarme silencieuse toujours active | caméras éteintes |
| `HotPoint.L04.AlerteLieuExact` | même texte et même instant côté police et côté voleur, à tous les paliers, sans délai du central ; **sauf alarme silencieuse : rien chez le voleur** (L21) | les deux écrans côte à côte |
| `HotPoint.L04.Vigile` | le vigile voit un voleur arme en main → radio 0 s ; tenu en joue 6 s → pose son arme ; ne prend aucune des 7 places | vigile mains levées |
| `HotPoint.L04.Fourgon` | 2 passages ; chacun braqué une fois ; 4 sacs de 750 $ ; moteur cassé = fourgon arrêté | fourgon ouvert |
| `HotPoint.L04.Vitrines` | clé du vendeur → pas d'alarme ; casser → alarme ; ventouse → silence | vitrine vidée |
| `HotPoint.L04.Grille` | descend 8 s après l'alarme ; porte de service toujours ouverte | grille baissée |
| `HotPoint.L04.NiveauRequis` | coffre fermé sans le niveau, ouvert si un membre du groupe à 30 m l'a | cadenas « Niveau 20 » |
| `HotPoint.L04.Recharge` | 10/15/20 min ; grands coups une fois ; « Braqué » sur la carte | carte M |
| `HotPoint.L04.Batiment.Sorties` | chaque lieu a ses sorties reliées à la rue par la navigation | — |
| `HotPoint.L04.Reseau` | 2 joueurs (50 ms, 1 % de pertes) voient le même piège au même état | captures hôte et invité |
| `HotPoint.L04.Tricheur` | « pas touché », « accroupi », « niveau 30 » envoyés par un faux client : refusés | — |
| `HotPoint.L04.Charge14` | 14 joueurs, tous les pièges de la ville actifs : < 64 ko/s par client | relevé chiffré |

## (j) Découpage en choses finies

Ordre conseillé (une chose finie à la fois ; heures = session Claude Code avec Unreal, essais réseau et capture compris ; un Blueprint binaire, le réseau et l'IA coûtent cher). Jalon : 2 PC = première partie à 2 PC ; 7c7 = partie 7 contre 7 avec IA ; montrable = version montrable.

| n° | Chose finie | Heures | Dépend de | Sans Unreal | Jalon | Question au créateur à son essai |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Données : `Dispositifs.csv`, `Dispositifs_Lieux.csv`, colonnes de `TypesLieux.csv`, 20 lignes de lieu, butin revu (L27), noms fictifs + petit script de contrôle des fourchettes | 5 | — | oui | 2 PC | — |
| 2 | Option « partir devant un lieu » dans `Jouer.bat` (capture comprise) | 3 | — | non | 2 PC | — |
| 3 | Brique commune « piège » côté serveur (états, sommeil à 150 m, envoi aux clients proches) + caméra fixe + essais `L04.Tables`, `Reseau`, `Tricheur` | 12 | 1 | non | 2 PC | — |
| 4 | Alerte « lieu exact » côté serveur, sans délai du central (L21) ; l'affichage (bandeau, fil radio, carte) est fait par le lot 07 | 5 | 3 ; lot 03 n° 15 (sources de la piste) ; lot 07 (écrans, `Annonces.csv`) | non | 2 PC | « Comprends-tu tout de suite que la police sait où tu es ? » /20 |
| 5 | Supérette N1 complète (contact de porte, caméra, caissier) dans sa coque | 6 | 3, 4 ; lot 08 (coques, L37) ; touche E du nouveau joueur (jalon joueur complet) | non | 2 PC | « Braquer la supérette » /20 |
| 6 | Coffret électrique, bombe de peinture, effet de la coupure du quartier | 6 | 3 ; lot 08 n° 18 (événement) | non | 7c7 | « Couper le courant avant d'entrer : agréable ? » /20 |
| 7 | Niveau sur la carte et sur la porte + niveau requis du groupe (30 m) | 5 | 1 ; lot 06 (niveau du profil) ; lot 07 (carte M) | non | 7c7 | « Vois-tu où tu peux aller ? » /20 |
| 8 | Recharge 10/15/20 min, « Braqué » sur la carte | 4 | 1, 3 ; lot 07 (carte) | non | 7c7 | — |
| 9 | Pharmacie N2 : détecteur, porte à code, clé du pharmacien | 6 | 3, 4 | non | 7c7 | « Passer accroupi sous le détecteur » /20 |
| 10 | Alarme silencieuse + boîtier de ligne (armurerie) | 5 | 3, 4 | non | 7c7 | — |
| 10 bis | Vigiles et gardes postés, hors des 7 places : ronde, vue, radio, menace 6 s, riposte (IA, réseau, Blueprint verrouillé) | 14 | 3, 4 ; lot 03 (base de la police IA à pied) | non | 7c7 | « Les vigiles sont-ils justes ? » /20 |
| 11 | Bijouterie N2 : vitrines, clé, ventouse, grille, vigile | 12 | 3, 4, 10, 10 bis ; lot 08 (coque, L37) | non | 7c7 | « Le coup éclair de la bijouterie » /20 |
| 12 | Balise du butin + atelier de la planque | 5 | 3 ; lot 03 n° 15 (traceur) | non | 7c7 | — |
| 13 | *Œil de lynx* et *Coupe-circuit* branchés | 4 | 3, 6 ; lot 06 (compétences) | non | 7c7 | « Voir les pièges : utile ou trop facile ? » /20 |
| 14 | Famille « immeuble » sur un îlot pilote : hall traversant, toit, appartement crochetable | 12 | 1 ; lot 08 n° 1 (carte) et colonne `famille` (lot 08) | non | 7c7 | « Fuir par les toits » /20 |
| 15 | Familles boutique de rez-de-chaussée, bureaux, entrepôt-parking (points créés à 40 m) | 10 | 14 | non | 7c7 | — |
| 16 | Tour de bureaux, gare, marché couvert (badge, consigne) | 10 | 3, 15 | non | 7c7 | — |
| 17 | Faisceaux (sauter, accroupi, balayants) dans la banque | 8 | 3 ; gestes du nouveau joueur | non | 7c7 | « Traverser les faisceaux » /20 |
| 18 | Banque alignée (coffre minuté, directeur, gardes, alerte, 20 min) | 6 | 10 bis, 17 | non | 7c7 | « Le braquage de la banque » /20 |
| 19 | Villa : tableau, capteur de poids, contrepoids | 10 | 3, 10 bis ; porter à deux mains (lot 05) | non | montrable | « La villa » /20 |
| 20 | Entrepôt du port : manifeste, conteneur, cartons | 10 | 19 | non | montrable | — |
| 21 | Yacht : intérieur, coffre, caisses de lingots | 14 | 19 ; lot 08 (quai) | non | montrable | « Le coup du yacht » /20 |
| 21 bis | Fourgon blindé : 2 passages (L28), portes, convoyeurs, 4 sacs de 750 $, balise | 10 | 3, 10 bis, 12 ; lot 08 n° 18 (trajet, horaires) et n° 7 (moteur cassé) | non | 7c7 | « Braquer le fourgon » /20 |
| 22 | Salle des scellés (butin, argent et armes saisis, M2) + retrait du compteur de la police | 9 | 3 ; lot 02 (saisie, M2) ; lot 01 (compteur, M3, remplace L16) ; lot 05 (objets perdus, M1) | non | 7c7 | « Reprendre ce que la police a saisi : ça vaut le risque ? » /20 |
| 23 | Banque centrale : badge, sas, 180 s, faisceaux balayants | 16 | 16, 17, 18 | non | montrable | « Le plus gros coup » /20 |
| 24 | Musée : 3 œuvres, rondes, grille de galerie | 16 | 19 ; asset du musée (créateur, 3 choix demandés) | non | montrable | « Le musée » /20 |
| 25 | Charge à 14 joueurs, tous pièges actifs (< 64 ko/s par client) | 6 | 1 à 18, 21 bis, 22 ; lot 08 n° 19 (banc 14 joueurs) | non | 7c7 | — |

Total : **229 heures** (149 avant la relecture : ajout des vigiles et du fourgon, heures du réseau et de l'IA revues ; +1 h au n° 22 pour les armes saisies, section M). Prêtes tout de suite : n° 1 (sans Unreal) et n° 2, puis n° 3. Faites par d'autres lots, 0 h ici : coques de la supérette et de la bijouterie (lot 08, L37), bandeau et carte (lot 07), annonces (lot 07, L23), outils (lot 05), compétences (lot 06), horaires du fourgon et de la coupure (lot 08).

## (k) Risques

1. **Le nouveau joueur** (pack `RPG_Engine`) n'appelle peut-être pas notre touche E (`IHotPointInteractif`) ni nos gestes accroupi et saut : tout le lot en dépend. Non vérifié.
2. **Coques manquantes** : bijouterie et supérette sans bâtiment (bilan 14/11) : chose du lot 08 (10 h, 3 choix d'assets demandés au créateur, L37) ; musée sans asset ; yacht sans intérieur.
3. **Coût serveur** : 958 bâtiments et des centaines de pièges. Parade : pièges endormis tant que personne n'est à 150 m, points de fouille des familles créés à 40 m ; S13.Charge14 est déjà rouge de peu.
4. **Trop de pièges** : un jeu « de repérage » lent. Parade : 8 au plus, *Œil de lynx*, alerte qui nomme le piège.
5. **Piège invisible** (faisceaux) frustrant. Parade : visibles à 3 m, et le bilan dit ce qui a trahi.
6. **Inflation du butin** si les familles rapportent trop : plafonds bas et un seul passage par appartement.
7. **Images par seconde** : vitrines, grilles et faisceaux dans des intérieurs chargés pendant une poursuite (mesures de l'armurerie : 41 à 132 images/s, non expliquées).
8. **Vigiles IA** (n° 10 bis) : une IA de plus à faire tourner sur le serveur, hors des 7 places ; parade : 2 vigiles au plus par lieu, endormis à plus de 150 m d'un voleur. Charge réelle : non vérifiée.
9. **Lecture de L27** : l'essai compare deux lieux seulement si le second a une sécurité **et** un niveau plus hauts ; lu autrement (par niveau seul), la villa (2 000-3 000 $) et l'entrepôt (2 200-3 200 $) de L27 se contrediraient. À confirmer par le QG.
10. **Alarme silencieuse** muette chez le voleur (L21) : risque de « pris sans comprendre » ; parade : voyant du boîtier visible avant d'agir, « Ce qui t'a perdu » au bilan (lot 07).
11. **M2 tranché le 16/11** (socle Q1 : ce que porte un voleur mort tombe au sol 4 min) : plus de variante ; l'armurerie et les scellés suivent cette réponse.

**Objection au socle** : le socle H cite la « grande surface » en N2 ; elle n'existe plus sur la carte depuis le 13/11 (décision S13). Je garde le mot du socle pour une version future et je donne son rôle à la gare et au marché couvert.

## (l) Contradictions avec GAME_DESIGN.md

1. **§2, « Des lieux à braquer »** — texte actuel : « les **20 lieux** de la section 4 ». Remplacer par : « les lieux de la section 4 (tableau maître du dossier `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md`) ».
2. **§4, point 1, tableaux des types et des commerces** — texte actuel : nombres « recalculés pour 2 km² » et « Grande surface braquable : 2 ». Remplacer par : « Lieux de la carte de 1,5 km² (`Data/VilleNeuve/Lieux_VilleNeuve.csv`) : 4 supérettes, 3 maisons, 1 villa, 2 armureries, 1 bijouterie, 1 entrepôt du port, 1 banque, 1 banque centrale, 1 musée, 2 pharmacies, 2 bars-tabacs, 2 cafés, 3 boulangeries, 1 snack, 1 boutique de tenues, 1 marché couvert, 1 gare, 2 tours de bureaux, 1 station-service et 1 restaurant rapide (à créer), 20 distributeurs. Les grandes surfaces et les agences bancaires sont retirées de la version 1. Chaque lieu a un niveau de sécurité N1, N2 ou N3. »
3. **§4, « Discret ou bruyant »** — texte actuel : « alerte après **20 s** et zone **2 fois plus large** si crocheté ». Remplacer par : « alerte après **20 s** si crocheté, tout de suite si forcé ; l'alerte donne toujours le **lieu exact** (créateur, 15/11). »
4. **§4, « Dispositifs de surveillance »** — texte actuel : « Une supérette a 1 dispositif, une banque 4 ou 5 […] Un dispositif neutralisé revient après un temps réglé (hypothèse : 15 min). » Remplacer par : « Trois niveaux de sécurité (créateur, 15/11) : N1 (1 à 2 pièges), N2 (3 à 5), N3 (5 à 8). Chaque piège se voit, se contourne ou se coupe ; le coffret électrique coupe caméras, détecteurs, faisceaux et contacts 3 min, et la police reçoit « Panne suspecte » au bout de 90 s ; une caméra peinte reste aveugle 15 min. Catalogue : `Data/Dispositifs.csv`. »
5. **§4, « Un point fouillé est vide ; le lieu refait son stock après 10 min »** — remplacer par : « Un point fouillé est vide ; le lieu refait son stock après 10 min (N1), 15 min (N2) ou 20 min (N3) ; banque centrale, musée et yacht : une fois par partie ; fourgon blindé : deux passages (06:00 et 34:00), chacun braquable une fois (L28). »
6. **§5, tableau de la piste, ligne « Alarme d'un lieu »** — texte actuel : précision « 30 m », traitée par le central selon le palier. Remplacer la précision par : « le lieu exact (nom et bâtiment), sans délai du central, à tous les paliers ; le délai du palier ne vaut que pour les autres sources » (L21). Ligne « Alarme silencieuse d'un gros lieu » : remplacer « 30 m, × 2 si crocheté » par « le lieu exact ; rien à l'écran du voleur, seul le voyant du boîtier passe au rouge » (L21).
7. **§4, « Les gros coups sont débloqués par le niveau »** — ajouter : « Niveau de chaque lieu (échelle 1 à 30) : tableau maître du dossier 04 ; seul le point principal demande le niveau, et il s'ouvre si un membre du groupe à moins de 30 m l'a. »
8. **§5, « le bandit voit la même image que la police »** — ajouter : « sauf l'alarme silencieuse : rien à l'écran du voleur (L21). Texte unique de l'alerte : « La police sait : {lieu} » (`Data/Interface/Annonces.csv`). »
9. **§4, principe du butin (« aucun lieu ne rapporte plus qu'un lieu plus surveillé »)** — ajouter : « Fourchettes par lieu entier : N1 50-500 $, N2 300-1 800 $, N3 2 000-9 000 $ ; bijouterie 1 200-1 800 $ (bijoux 150-300 $), villa 2 000-3 000 $, entrepôt du port 2 200-3 200 $, fourgon blindé 3 000 $ (4 sacs de 750 $), marché couvert 250-500 $, pharmacie 300-450 $, tour de bureaux 300-700 $ (L27). Un lieu ne rapporte jamais plus qu'un lieu à la fois plus surveillé et de niveau plus haut. »
10. **§3 et §4, gardes des lieux** — ajouter : « Vigiles et gardes postés des lieux (y compris les 2 gardes armés de la banque) : hors des 7 places de force de l'ordre (socle A). »
11. **§4, grands coups, ajout (salle des scellés, section M du socle)** — texte à coller : « Salle des scellés du commissariat (N3, niveau 25) : elle garde tout ce que la police a saisi aux voleurs arrêtés sans être délivrés (100 %, butin, argent ramassé et armes ; jamais la poche sûre). Ce que des voleurs y reprennent sort du compteur de la police et redevient du butin à extraire ; une arme reprise ne retourne pas à la réserve de son ancien propriétaire. »

## (m) 04.5 supérette (Codex, 18/12/2026)

### Méthode avant réalisation

- Trois devantures aux poses de SUPERETTE_1 à _3. Repère de la fouille en cm, façade vers +X, 8 m en profondeur et 12 m en façade. Conserver le plan S13, les rayons et les articles de StorePropsCollection, le comptoir Vendors_And_Customers, les civils et les matières de VilleNeuve. Réutiliser les éléments fournis sans modifier les originaux. Porte vitrée, accès de service indépendant, plaque N1, contact et caméra visibles. Contrôler les passages et la hauteur sur les captures.
- Règles de GAME_DESIGN §4, R2, R3, R7, R8, L21, L37 et T06c. Comme dans les repères déjà étudiés en (b) et TASKS/JEU-commerces.md (Payday 2, GTA Online, ROB RUN, Hitman), choisir entre vitesse et discrétion. Pas de délit pour un client ordinaire. Forcer alerte dès le début, crocheter et passer par le service évitent le contact. La caméra ne juge que les délits visibles. Le caissier remet la recette du coffre après 6 s sous la menace à 8 m, le bouton est muet 3 s après relâchement. Le butin vient une seule fois des objectifs du lieu. Une deuxième issue laisse une chance au perdant. Le bruit attire la police au magasin, sans suivre le voleur.
- Risques à vérifier en priorité : le joueur FPS hérite directement de ACharacter et les anciens contrôles prennent AHotPointPersonnage. Adapter les entrées, garder le caissier, le sac, les horaires, le tirage et la recharge de T06a et T06c. Éviter la double alerte entre l'ancien crime Alarme et UHotPointPieges. Refuser police, distance, mur, interruption et double remise. Vérifier 600 s et les deux états d'ouverture.
- Skills utilisés
  - ue-networking — contrôle côté serveur et déroulé 60, deux clients, retard 100 ms et pertes 1 % sur 17778.
  - ue-networking-replication — demandes sur le personnage possédé, état persistant répliqué et réveil à chaque changement. [Epic, appels réseau](https://dev.epicgames.com/documentation/en-us/unreal-engine/remote-procedure-calls-in-unreal-engine).
  - ue-mcp — inspection dans l'éditeur 5.9 local, sauvegarde limitée aux Blueprints et acteurs de la mission. [Epic, un fichier par acteur](https://dev.epicgames.com/documentation/en-us/unreal-engine/one-file-per-actor-in-unreal-engine).
- Références moteur 5.9 sous Engine/Source/Runtime/Engine, Classes/GameFramework/Actor.h (autorité et réveil), Classes/Components/ActorComponent.h, Classes/Components/StaticMeshComponent.h, Classes/Components/TextRenderComponent.h, Classes/Engine/World.h et Public/Net/UnrealNetwork.h. Critère de sortie : compilation, filtres de la mission et L04 verts, journaux des trois processus et captures examinées. La note reste au créateur.

#### Contrôle des accès avant livraison

La première partie a montré l'ancienne façade derrière le coulissant. Le contrôle par déplacement direct du joueur jusqu'au caissier ne suffit pas. Relever les triangles du bloc urbain aux trois adresses dans l'éditeur par MCP. Sur copie des seuls blocs concernés, retirer les anciennes faces du rez-de-chaussée, conserver le reste de la rue et vérifier la collision. Utiliser Geometry Script déjà chargé dans Unreal 5.9, en-têtes `Plugins/Runtime/GeometryScripting/Source/GeometryScriptingCore/Public/GeometryScript/{MeshAssetFunctions,MeshSelectionFunctions,MeshBasicEditFunctions}.h`. Comparer les faces avant et après afin d'éviter de supprimer une façade voisine. Aligner le sol sur les 14 cm de `Batiments_VilleNeuve.csv`, dégager les deux accès et exiger le franchissement réel du seuil dans le déroulé 60.

### Réalisation et décisions

- `BP_Superette` est placé trois fois dans `L_VilleNeuve`. Chaque instance fait apparaître côté serveur `BP_ContactPorte` et `BP_CameraFixe`, reliés aux objets existants du commerce. L'enseigne « Marché Soleil » et les vitrines encadrent la porte coulissante. Les noms de quartiers et les horaires viennent des tables. Le quatrième emplacement reste hors de la mission.
- Les maillages de ville 02, 10 et 12 ont chacun perdu exactement quatre triangles sur copie, ceux des deux pans de façade entre le sol et 4,50 m. Les trois acteurs de blocs référencent ces copies. `Tools/commerces/unreal/ouvrir_superettes.py` contrôle les dimensions, le nombre de faces et la collision. `superette.py` pose les boutiques. Les données de hauteur et de mobilier ont été ajustées pour que la dalle recouvre le terrain et que les rayons ne passent plus par la vitrine.
- Un passant peut ouvrir avec E sans crime aux heures d'ouverture. La nuit, la recette des boutiques fermées est au coffre. Le voleur peut contourner le contact par la sortie arrière, mais la caméra surveille aussi les délits à l'intérieur. Le coffret extérieur coupe les capteurs pendant 180 s. Masquer la caméra la coupe pendant 900 s. L'entrée forcée déclenche le contact dès l'appui, même si le voleur lâche ensuite. La police connaît le magasin, sans position continue du braqueur.
- Au comptoir, maintenir E sur le caissier engage le braquage de caisse de 20 s. Tenir le caissier en joue pendant 6 s à moins de 8 m permet la remise du coffre s'il cède. La tolérance de visée couvre une brève interruption mais ne permet pas de payer avec l'arme baissée. Le relâchement laisse au caissier le temps d'appuyer sur son bouton muet après 3 s. Un caissier blessé peut aussi appeler. La riposte reprend le tirage du commerce. La visite ne donne qu'une alerte locale, même si plusieurs dispositifs réagissent.
- Caisse, coffre et réserve partagent le stock de la fouille existante. Maintenir E pour crocheter, Maj + E pour forcer. Le serveur recalcule camp, partie, portée, visée, obstacle, disponibilité et durée, puis remplit le sac. Le joueur qui arrive après le premier voit le point occupé ou vide. Le stock revient après 600 s. Les raccords nécessaires hors dossier Pièges sont dans Ville/Commerces, Crime/Lieux, les deux fichiers partagés du joueur et de l'interface, les tables de butin, de mobilier et de repères et le lanceur réseau.

### Reprise dans le jeu actuel (27/12)

Depuis ce travail, la ville a été refaite (25/12) et la touche E est devenue commune à tous les lieux (T26b, 20/12). Consigne du créateur (27/12) : entre le travail de Codex et celui de Claude, celui de Codex passe ; le code plus récent ne s'écrase pas.

| Travail de Codex | Dans le jeu |
|---|---|
| Enseigne « Marché Soleil », filet orange, plaque « Vigie 24 », écriteau « Sortie » | Repris, posés sur les façades actuelles des trois adresses |
| Porte coulissante vitrée | Reprise, à la taille de la baie actuelle (1,30 m sur 2,50 m). E l'ouvre aux heures d'ouverture ; fermé, crocheter 6 s ou forcer 2 s ; de l'intérieur elle s'ouvre toujours ; elle se referme après 5 s |
| Contact de porte | Repris : forcer le déclenche dès l'appui, même si le voleur lâche ; crocheter ou passer derrière, jamais |
| Alerte de la caméra | Reprise : fouille, menace ou braquage filmés, police prévenue 2 s plus tard, avec la tenue si le voleur n'est pas masqué ; rien ne sonne |
| Coffret électrique | Repris, dehors, contre le mur du fond : E tenu 6 s, contact et caméra coupés 3 min |
| Recette de nuit au coffre ; caissier payé seulement s'il est encore visé | Repris |
| Sortie du caissier devant la porte de service | Reprise, recalée sur la porte percée le 25/12 (−4 m) |
| Touche E à part (`UHotPointActionMagasin`) | Non reprise : deux composants sur la même touche se gêneraient ; les mêmes gestes passent par `UHotPointMains`, jugés par le serveur |
| Murs, sol, plafond, trois immeubles percés, positions, rayons | Non repris : faits pour l'ancienne ville ; ils restent dans la branche `agent/codex/superette` |
| Déroulé 60 et ses sondes | Remplacés par `HotPoint.L04.Reseau.Superette` (serveur dédié, 2 clients, 100 ms, 1 % de pertes, demandes d'un client modifié) |

- **Ajouté pour la ville** : la porte s'ouvre seule devant un civil ou un policier IA (ils n'appuient pas sur E) ; le rideau de fer, qui dépassait en travers du trottoir la nuit, est retiré de ces trois magasins.
- **Skills utilisés** : `ue-networking-replication` (état de la porte et des pièges répliqué, le client ne fait que demander) ; `finishing-a-development-branch` (essais verts avant de retirer un dossier, aucun fichier unique effacé).
- Code : `Source/HotPoint/Pieges/HotPointSuperette.*`, posé par `AHotPointCommerce::PoserActeurs`.
