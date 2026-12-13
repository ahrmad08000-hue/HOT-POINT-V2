# Commerces et commerçants : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur** (validé le 06/11 : « Oui, tout A »)
> - **Manger soigne** : +10, +25 ou +50 (ta réponse B à la question 12, 07/11 ; +20, +50, +100 avant), pour 1 à 4 $. Pas de faim obligatoire : les joueurs la détestent.
> - **Voler, braquer, frapper, tuer** (décision du créateur du 06/11 au soir) : à l'étalage, à la caisse, au coffre la nuit, ou arme au poing ; parfois le gérant frappe ou sort un pistolet (partie 8 bis).
> - **Combien et quand** : les proportions et les horaires de la vraie vie ; la nuit, une supérette, la station et le drive restent ouverts.
> - **Tes 8 réponses** (06/11) : A partout ; elles sont en partie 8. Les **3 questions de plus** (riposte, gérant tué, otages, partie 8 bis) : tu m'as confié le choix.
> - **Mise d'accord du 07/11** (partie 8 quater) : règles du QG (sac à 6 emplacements, pharmacie lieu de soins, menacer l'employé, soins) et packs du créateur ; **une question de plus, la 12** : la nourriture soignait plus que les soins du QG ; **ta réponse : B**, elle soigne +10, +25, +50.
> - **Le mélange choisi** (partie 8 ter) : « le quartier se souvient, la police enquête ». On voit avant d'entrer si le gérant est armé (étui derrière le comptoir) ou filmé (autocollant) ; un commerce braqué s'arme 1 h ; frappé, le gérant appuie sur son bouton : tuer n'est jamais silencieux ; gérant tué : scène de crime dès qu'on trouve le corps, puis un proche reprend ; la police peut lire l'enregistreur de la caméra (la voiture du bandit), le bandit peut le casser ; en version 1, le commerçant reconnaît une tenue signalée et refuse de servir celui qu'on recherche pour avoir tué un commerçant (la **marque du boucher**) ; transport d'otages et boucliers humains autorisés.

Étude de l'étape 1 du cycle complet (`TASKS/_CYCLE_COMPLET.md`) pour le système **commerces** (session commerces, fiche `TASKS/T06c-commerces.md`). Forme reprise de `TASKS/JEU-argent-sac-rangement.md`.

**Comment lire les sources.** Six recherches, six listes à la fin :
- **[B n]** : voler dans un commerce (25 jeux et scripts de serveurs) ;
- **[N n]** : la nourriture ;
- **[R n]** : horaires, commerçants et clients dans les jeux, et le réel en France ;
- **[G n]** et **[Rr n]** : riposte, braquage, coups, gérant tué, otages, dans les jeux et dans le réel (partie 8 bis) ;
- **[I n]** : jeux récents et attentes des joueurs, pour le mélange de la partie 8 ter.

Chaque chiffre est marqué : **(v)** = lu sur la page elle-même ; **(e)** = vu seulement dans le résumé d'un moteur de recherche, page fermée (fragile) ; **(c)** = calcul fait ici à partir de chiffres sourcés. « Non trouvé » = aucun chiffre fiable, rien n'est inventé.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**

- **Les règles du commerçant** : jusqu'au 06/11 au soir, un commerçant n'était jamais blessé et n'avait jamais d'arme. **Décision du créateur du 06/11 au soir** (« comme un vrai criminel », `GAME_DESIGN.md` §5, §6, §13 ; plan §4) : tout PNJ peut être volé, braqué arme au poing, frappé ou tué ; un vol est remarqué tout de suite ; parfois le PNJ frappe ou tire (partie 8 bis). Chaque réaction reste un **signalement** de la piste (`GAME_DESIGN.md` §5), jamais une information magique.
- **Forcer et crocheter** (`GAME_DESIGN.md` §4) : forcer = Maj + E maintenu 2 s, alarme tout de suite ; crocheter = E maintenu 6 s, pas d'alarme tant qu'aucun policier ne voit le bandit. Un point fouillé est vide ; le lieu refait son stock après 10 min.
- **Signalements** (`GAME_DESIGN.md` §5) : alarme d'un lieu 0 s, 30 m ; témoin civil 15 s, 50 m et direction, une fois par témoin ; un civil sans téléphone n'appelle pas. Validés avec la carte vivante (06/11) : `CAMERA_LIEU` (2 s, 10 m) et `VU_VIGILE` (0 s, 5 m, toutes les 2 s). La session piste précise (06/11) : un seul événement `OnRapport` pour les témoins et les caméras ; la caméra ne note la tenue qu'en version 1 (au prototype : la voiture, ou « à pied ») ; une arme sortie dans un commerce **sans vol** n'est pas un délit (T06b-1) : elle donne seulement un appel radio, sans cercle ni chaleur.
- **Chaleur** (`Data/ChaleurActes.csv`) : `CAMBRIOLAGE` 15, `BUTIN_PAR_100_PIECES` 3 ; prévu par T06a : `CAMBRIOLAGE_DISCRET` 5 ; carte vivante : `VOL_CIVIL_DISCRET` 2. **Tout vol sur un civil rend recherché** (décision du créateur du 06/11).
- **Montants** (`Data/Butin.csv`, posés sans source) : supérette 100 à 300 pièces, maison 50 à 150, armurerie 300 à 600. Carte vivante : hypermarché 400 à 900, station-service 100 à 300, restaurant rapide 50 à 150, petits commerces des îlots 20 à 80. **Aucun lieu nouveau ne paie plus qu'un lieu plus surveillé** (`GAME_DESIGN.md` §4, plan §3).
- **Santé** (`GAME_DESIGN.md` §6, `Data/Sante.csv`) : 100 points ; aucune régénération ; mis à terre à 0 ; relevé par un allié avec 50, seul avec 25. **Rien ne remonte la santé aujourd'hui** (aucune fonction de soin dans le code : `Source/HotPoint/Weapons/HotPointSante.h` l.40-53).
- **Payer** (session argent-sac, 06/11) : on paie depuis sa **réserve de planque**, partout, comme la carte bancaire de GTA Online paie depuis la banque. Interface de Core `IHotPointBourse::Payer(Montant, Raison)`, refusée s'il n'y a pas assez (rien n'est débité). La police n'a pas de pièces avant la prime de la version 1.
- **Poches** (étude `TASKS/JEU-argent-sac-rangement.md`, recommandation 5.4 A) : 3 poches pour les petits objets. **Remplacé par le QG le 07/11** : plus de poches, un sac à 6 emplacements (partie 8 quater).
- **Heure du jeu** (`GAME_DESIGN.md` §6) : une journée dure **2 h réelles**, donc **1 h de jeu = 5 min réelles** (décision du créateur à son essai du 06/11, `GAME_DESIGN.md` §6, commit 430cdea7 de la carte ; avant : 48 min) ; le serveur décide l'heure (`Source/HotPoint/VilleNeuve/HotPointCiel.*`), sur la ville neuve seulement. Elle repart à 19 h 30 à chaque démarrage du serveur (`HotPointCiel.h` l.70, `.cpp` l.227-228).
- **Diversité** (`GAME_DESIGN.md` §13, `Data/PNJ/Civils.csv`) : hommes et femmes, toute la palette de peau, de corpulence, d'âge, de cheveux et de barbe ; rien n'est lié à un commerce ni à un quartier ; marques, logos, drogues et médicaments réels ou fictifs autorisés selon les règles de conception actuelles.
- **Coût** : un PNJ n'existe que si un joueur est dans le rayon actif (60 à 250 m, carte vivante) ; plafond de 60 civils sur le serveur (fiche TM2) ; risque vers 100 personnages qui marchent (`TASKS/TM2-methode-civils.md`, étape 8).

**Reste à décider** : rien de plus pour ce système (les 8 questions de la partie 8 sont répondues ; les 3 de la partie 8 bis, confiées à la session par le créateur, sont tranchées en partie 8 ter) ; restent les décisions générales du plan. Les chiffres que le plan laissait « sans source » sont fixés en partie 7.

## 2. Voler dans un commerce : ce que font les jeux appréciés

| Jeu | Caisse et coffre | Durée | Réaction du commerçant | Police prévenue | Recharge | Nombre | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|---|---|
| GTA V (solo) | 400 à 950 $, environ 600 $ en moyenne (v) ; pas de coffre | non trouvé | Met l'argent dans un sac. Parfois un fusil à pompe (v). Épargné, il **reconnaît** le joueur : il s'enfuit ou se cache en appelant (v) | Tout de suite : 1 étoile, 2 en sortant (v) | Fermé « un court moment » (v) | 20 en tout, dont un seulement en ligne (v) | Environ 300 $ « si on a de la chance » (v) | [B1][B2][B6] |
| GTA Online | 1 000 à 3 000 $, plus 500 $ au plus dans une 2e caisse (v) | Jauge d'intimidation ; secondes non trouvées | Remplit un sac ; peut refuser et tirer ; des clients peuvent intervenir (v) | 2 étoiles dès l'arme sortie ; jusqu'à 5 sans changer de masque (v) | 15 à 20 min selon des joueurs (v) | 20 (v) | Le caissier embusqué au fusil derrière la réserve a ravi les joueurs (v) | [B3][B5][B8] |
| GTA Online, événement « Shop Robbery » (2023) | Un PNJ braque ; rendre l'argent : 20 000 $ (v) | 2 min (v) | **L'alarme s'entend à 100 m** (v) | 2 étoiles si on garde l'argent (v) | 20 min (v) | 25 lieux (v) | non trouvé | [B4] |
| GTA Vice City | Par paliers, 50 à 1 000 $ (v) | 4 paliers (v) | Si on baisse l'arme : **alarme** et il se cache sous le comptoir (v) | 2 puis 3 étoiles (v) | non trouvé | 15 (v) | non trouvé | [B12] |
| GTA San Andreas (cambriolage de nuit) | 20 × (objets)² par livraison (v) | Seulement de 20 h à 6 h (v) | Jauge de bruit : les habitants se réveillent (v) | **10 s** pour fuir (v) | — | — | non trouvé | [B13] |
| Red Dead Redemption 2 | 50 $ dans les coups uniques (v) ; arrière-boutique « quelques centaines » (e) | non trouvé | Ouvre la caisse sous la menace (v) | **Par un témoin** qui court prévenir, qu'on peut arrêter (v) | Magasins fermés à clé la nuit (e) | non trouvé | « Seulement si on manque vraiment d'argent » (v) ; la prime dépasse le butin (v) | [B16][B17][B20][B21] |
| Payday 2 | Coffres presque vides (e) | Brouilleur 20 s (v) | Civils : **bouton d'alarme**, **téléphone** ou fuite (e) ; icône de téléphone pendant l'appel (v) | Quand l'appel aboutit ; le brouilleur bloque le téléphone, **pas l'alarme câblée** (v) | — | Supérette : 1 employé, « peu ou pas de clients » (v) | La compétence qui garde les civils en vie est jugée indispensable (v) | [B25][B26][B27][R8][R9] |
| Jailbreak (Roblox) | Station-service 750 (e) | Tenir E environ 10 s (e) | — | Dès le début (e) | Très courte (e) | 2 petits commerces (e) | « Argent de consolation » (e) | [B32][B33][B35] |
| Serveur FiveM : qb-storerobbery | Caisse 250 à 1 350 (v) ; coffre : **même tirage** + 10 % de montres (v) | Crochetage de caisse **25 s** (v) | Pas de caissier | Tout de suite, caméra envoyée à la police (v) | Caisses 30 min, coffres 40 à 80 min (v) | 32 caisses, 19 coffres (v) | non trouvé | [B37][B38][B39] |
| Serveurs FiveM : esx_holdup, Risk, loaf | esx 3 000 à 50 000 (v) ; loaf : sac 750 à 4 000, coffre 5 000 à 7 500 (v) | esx : rester 200 à 350 s (v) ; Risk : 15 min (v) | loaf : le caissier revient après 10 min (v) | Au lancement (v) | esx 30 min (v) ; **Risk 10 min**, 3 vols à la fois au plus (v) ; loaf 5 min (v) | esx 9, Risk 21 (v) | loffe_robbery : argent versé en double, rafles d'autres joueurs, l'auteur déconseille son script (v) | [B41][B42][B43][B44] |
| Skyrim | Or des marchands 500 à 1 000 (v) | — | Témoin = prime de la moitié de la valeur (v) | Intrusion : **30 s** avant l'appel aux gardes (v) | Or remis à zéro toutes les 48 h (v) | — | Le seau sur la tête du marchand : salué comme de la créativité (v) | [B48][B49][B50] |
| Kingdom Come: Deliverance | non trouvé | — | Le témoin alerte, la réputation baisse (v) | Fouilles des gardes (v) | Objets volés marqués quelques jours (v) | — | KCD2 : amendes sans témoin jugées injustes (e) | [B52][B53] |
| Mafia II | Station-service 40 à 60 $, bar et restaurant 50 à 160 $, armurerie 500 à 700 $ (v) | — | L'armurier se défend (v) | « Les flics arrivent vite » (v) | Fermé jusqu'à la fin du chapitre (v) | — | non trouvé | [B54][B55] |
| Mafia III, Watch Dogs | Watch Dogs : environ 1 000 $ (v) | — | — | **Par un témoin** : cabine téléphonique (Mafia III), triangle d'appel au-dessus de la tête (Watch Dogs) ; on peut l'en empêcher (v) | — | Watch Dogs : magasins, bars, restaurants (v) | Mafia III : le témoin trop lent rend « la police inutile » (v) | [B56][B57][B58][R10] |
| Saints Row 2 | Coffre de l'arrière-boutique (e) | Viser jusqu'aux mains levées (e) | Si ses mains retombent : **alarme** (e) | 2 niveaux (e) | non trouvé | non trouvé | non trouvé | [B59] |

**Ce qu'on en retient**

1. **Même fourchette pour tous les petits commerces** dans GTA V et GTA Online : supérette, magasin d'alcool et station paient pareil [B1][B3]. Mafia II, lui, sépare : le bar paie environ 2 fois la station, l'armurerie 12 fois [B54].
2. **Notre écart entre petits et gros coups tient** : supérette 1, bijouterie 5,8, banque 14. Il est bien plus plat que les jeux solo (GTA V : 1 pour 2 000 face au coup de la bijouterie [B2][B11]) et proche des serveurs de gendarmes et voleurs [B41][B46] (c).
3. **L'alerte** est immédiate dans les jeux en ligne (GTA, qb, Jailbreak) [B1][B3][B39][B32]. Elle passe par un témoin dans les jeux solo (RDR2, Mafia III, Watch Dogs) [B20][B56][B58]. Les repères de délai vont de 10 s (San Andreas) [B13] à 30 s (Skyrim) [B48] ; un témoin trop lent rend la police inutile (critique de Mafia III) [B57]. **Nos 15 s tombent dans cette fourchette.**
4. **Alarme câblée ou téléphone : c'est éprouvé** (Payday 2 [B25]). Le bouton prévient tout de suite ; le téléphone prend du temps et se voit (icône au-dessus de la tête [B27], triangle de Watch Dogs [R10]). C'est exactement notre `ALARME_LIEU` (0 s) contre notre `TEMOIN` (15 s).
5. **Recharge** : de 5 à 30 min dans les scripts de serveurs [B37][B41][B42][B43], 15 à 20 min dans GTA Online selon des joueurs [B5]. **Nos 10 min sont au bas de la fourchette, comme Risk** [B42]. Le coffre recharge souvent plus lentement que la caisse (qb) [B38] : on garde pourtant 10 min pour tout le lieu, règle déjà fixée (`GAME_DESIGN.md` §4).
6. **Durée de l'action** : aucun jeu trouvé n'a une caisse aussi rapide que nos 2 s de forçage (Jailbreak environ 10 s [B32], qb 25 s [B39]). Nos 2 s sont une règle du créateur (`GAME_DESIGN.md` §4) : on la garde, l'essai dira.
7. **Le commerçant qui reconnaît le voleur** : GTA V, GTA Online (masque), RDR2 (bandana), Mafia II (vêtements) [B1][B3][R2][R12]. Question 8.7 (version 1).
8. **La tension vient du face-à-face** dans GTA et Saints Row (arme pointée) [B3][B12][B59]. Nos règles l'excluent. Payday montre que des civils qui courent vers un bouton ou un téléphone suffisent à faire monter la tension [B25][B26].
9. **Avis des joueurs** : vol peu payé, mais imprévu apprécié [B8][B16][B50]. Sur les serveurs, les plaintes visent les bogues réseau : argent versé deux fois, caisse raflée par un autre [B44]. **Le serveur décide seul qui touche l'argent ; un seul joueur à la fois sur une caisse.**
10. **Fermé la nuit** : Skyrim (8 h-20 h, crocheter une porte coûte une petite prime) [B48][B49], San Andreas (cambriolage de 20 h à 6 h) [B13], RDR2 (fermé à clé) [B23].

## 3. Acheter à manger : ce que font les jeux appréciés

| Jeu | Fonction | Chiffres | Temps pour manger, en combat | Quantité portée | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|
| GTA San Andreas | Soin **+ faim obligatoire** + gras et muscles | Faim après 48 h de jeu (v) ; vendeur de rue : 1 $, environ **50 %** de la santé (v) ; on vomit au 12e repas (v) | Sur place | Rien (v) | « Manger dans San Andreas » reste l'exemple de la corvée pénible (v) ; une partie du public s'y est opposée, la faim a disparu de GTA IV et V (v) | [N15][N16][N18][N21][N22] |
| GTA IV | Soin seul | Burger à 1 $ : **santé pleine** (v) ; hot-dog 5 $ (v) | Sur place | Rien | non trouvé | [N18][N20] |
| GTA V (solo) | Soin seul | La santé remonte seule jusqu'à 50 % (v) ; soda 1 $ : santé pleine (v) ; snacks **1, 2 et 4 $** (v) | Mangé à l'achat (v) | **Rien** (v) | non trouvé | [N1][N13][N14] |
| GTA Online | Soin, **porté et mangé en plein combat** | Snacks 2 à 5 $ (v) ; santé rendue : chiffres de joueurs contradictoires (v)(e) | **Sans délai** à couvert ou en voiture (v) ; plus rapide encore depuis 2022 (v) | Environ 5 à 30 selon le snack (e) | Un joueur échappe à la police en avalant plus de 50 snacks sous les balles (v) ; « remplacez les snacks par des trousses de soin » (v) | [N1][N4][N5][N6][N8] |
| Red Dead Redemption 2 | Remplit des réserves (« cœurs ») | Vides en 90 min réelles (v) | Hors combat | Sacoche | Micro-gestion jugée inutile (v) | [N21][N25] |
| Red Dead Online | Cœurs et soin, **en PvP** | Bêta : une boîte = 60 % d'une mission (v)(c) | **Interdit juste après un tir reçu d'un joueur** (mise à jour du 13/12/2019) ; animation qu'on ne peut plus couper (v) | Sacoche | Prix jugés sans rapport avec les gains : colère des joueurs (v) | [N27][N28] |
| Sleeping Dogs | Soin et **bonus** (régénération, dégâts…) | Durées non trouvées | Au stand, hors combat (v) | non trouvé | Bonus « très utiles » (v) | [N31][N32] |
| Yakuza 6 | Expérience et soin | Jauge de faim plafonnée à 100 (v) | Au restaurant | Plats à emporter | non trouvé | [N34] |
| Saints Row 2 et 3 | SR2 : soin immédiat ; SR3 : supprimé | 4 objets portés (e) | **Coupé par le tir et le sprint** (e) | 4 (e) | non trouvé | [N36] |
| Mafia II | Soin | Montant non trouvé (v) | non trouvé | non trouvé | non trouvé | [N37] |
| Cyberpunk 2077 | Bonus (remontée doublée hors combat) | +5 % de santé max, 0,5 %/s (v) | Depuis l'inventaire (v) | non trouvé | « Je n'en ai jamais utilisé une seule » (v) | [N39][N40][N43] |
| Sea of Thieves (PvP) | **Seul soin du jeu : manger** | Banane +20, mangue +50, ananas +100 (v) | Manger en sprintant coupe l'action (v) | **5 fruits** (v) | Soin jugé trop fort pour les gros équipages (v) | [N46][N47] |
| Minecraft (PvP) | Soin d'urgence | **1,6 s** pour manger (v) | Exposé pendant 1,6 s (v) | 64 | non trouvé | [N48] |
| Fortnite (2018) | Petit soin | Pomme +5 (v) | Environ 1 s (e) | Rien | « En-cas stratégique » (v) | [N50] |
| DayZ, Rust, Fallout 4, The Long Dark | **Faim obligatoire** | Rust : **tout coup reçu coupe le soin de la nourriture** (v) ; The Long Dark : bonus « bien nourri » au lieu d'une punition (v) | Rust : soin coupé (v) | — | DayZ : faim « nulle » pour les uns, trop facile pour les autres (v) ; Fallout 4 : des mods pour couper les pénalités (e) | [N51][N52][N53][N55][N56][N57] |

**Ce qu'on en retient**

1. **Après San Andreas, les GTA ont gardé la nourriture comme soin et retiré la faim** [N15][N17][N20][N13]. La faim obligatoire divise même les joueurs de jeux de survie [N51][N52][N56]. Aucune source ne pousse vers une faim obligatoire dans un jeu d'action arcade.
2. **Chez nous, la santé ne remonte jamais seule.** La nourriture devient donc le seul moyen de repasser de 25 ou 50 à 100 : c'est le rôle qu'elle avait dans San Andreas (« principale source de santé ») [N17]. Elle a une vraie fonction sans rien ajouter d'autre.
3. **Les soins des jeux appréciés sont simples** : la moitié ou tout pour une petite somme (San Andreas, GTA IV et V) [N18][N20][N13] ; trois paliers +20, +50, +100 dans Sea of Thieves, seul jeu en PvP où manger est le seul soin [N46].
4. **Le vrai danger en PvP est le « snack en plein combat »** : GTA Online laisse manger sans délai [N1][N4][N5]. Red Dead Online l'a interdit juste après un tir reçu [N27] ; Rust coupe le soin au premier coup [N53] ; Sea of Thieves et Saints Row 2 coupent l'action si l'on court [N46][N36].
5. **Le temps pour manger est le contrepoids le plus utilisé** : 1,6 s dans Minecraft [N48], environ 1 s dans Fortnite pour un tout petit soin [N50].
6. **On porte peu** : 5 fruits (Sea of Thieves) [N46], 4 objets (Saints Row 2) [N36] ; rien du tout dans GTA V, où l'on mange à l'achat [N1].
7. **Prix** : symboliques dans les GTA (un snack vaut 0,1 à 1 % d'un braquage de supérette) [N1][N12] (c). Un prix « qui compte » (60 % d'une mission dans la bêta de Red Dead Online) a fâché les joueurs [N28].
8. **Les bonus discrets passent inaperçus** (Cyberpunk [N43]). Ceux de Sleeping Dogs plaisent parce qu'ils se voient [N32].
9. **La nourriture se vole aussi** : à l'étalage dans GTA V et GTA Online [N1].

## 4. Horaires, commerçants et clients : ce que font les jeux appréciés

| Jeu | Horaires | Clients | Commerçant : routine et réactions | Reconnaît le voleur | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|
| Red Dead Redemption 2 et Red Dead Online | Histoire : **6 h à minuit** ; en ligne : **24 h sur 24** (v) ; ville « bouclée » environ 6 h de jeu après 12 délits en 60 min (v) | non trouvé | Ouvre la caisse sous la menace ; vider les rayons alerte vite la loi (v) ; témoins à œil blanc ou rouge (v) | Masque ou bandana : pas reconnu ; même tenue qu'un crime d'avant : reconnu (v). En ligne : boutiques fermées au joueur recherché (v) | Astuce partagée sur Reddit pour sauter la nuit devant une boutique fermée (e) | [R1][R2][R3][R4] |
| GTA V et GTA Online | Tout ouvert 24 h sur 24 ; fermé un moment après un braquage (v) | Des civils présents peuvent intervenir (v) | Sac de 1 000 à 3 000 $ lancé par-dessus le comptoir ; arme parfois (v) ; le caissier d'une boutique de vêtements se cache puis verrouille les portes (v) | Oui, au retour : il appelle ou s'enfuit (v) | non trouvé | [R6][R7] |
| Payday 2 | — | Supérette : **« peu ou pas de clients »** (v) | Civils : bouton, téléphone ou fuite ; attachés, ils n'appellent plus (v) | Pas tant qu'on repère sans masque ni arme (v) | non trouvé | [R8][R9] |
| Watch Dogs | — | — | Un civil qui voit un crime ou une arme appelle ; **un triangle se remplit au-dessus de sa tête** (v) | Certains reconnaissent le héros (v) | non trouvé | [R10][R11] |
| Mafia II et III | — | — | Mafia III : les citoyens téléphonent, zone de recherche pendant plusieurs minutes (v) | Mafia II : revenir dans un magasin braqué rend recherché ; changer de vêtements efface (v) | non trouvé | [R12][R13] |
| Skyrim | **8 h à 20 h** ; aubergistes à toute heure (v) | non trouvé | Routines quotidiennes (v) ; intrusion après la fermeture : 30 s avant l'appel aux gardes (v) | Objets volés refusés (v) | Des mods dans les deux sens : boutiques toujours ouvertes, ou fermées pour que les marchands dorment (e) | [R15][R16][R17][R18] |
| Oblivion | Une marchande dort de minuit à 6 h, **ouvre à 8 h**, 12 h au comptoir, ferme à 20 h (v) | non trouvé | Elle porte la clé de sa boutique (v) | Rancune de la victime (v) | non trouvé | [R19][R20][R21] |
| Kingdom Come: Deliverance | Heures **décalées** selon le marchand : 7 h 16, 8 h 15, 9 h 02 (v) | non trouvé | Garde de boutique (v) | KCD2 : objets volés reconnus près de leur ville (e) | Forum officiel : 2 joueurs gênés par l'ouverture vers 9-10 h, 2 d'accord (v) | [R22][R24][R26] |
| Stardew Valley | Épicerie 9 h-17 h (e) | non trouvé | Le marchand quitte parfois le comptoir pendant les heures affichées (v) | — | Environ 6 joueurs agacés par **le commerçant absent pendant les heures affichées**, 3 compréhensifs (v) | [R27][R28][R29] |
| Bully | Boutiques 8 h-23 h, **panneau ouvert ou fermé** ; supérette 24 h sur 24 (v) | non trouvé | Patrouilles après 23 h (v) | non trouvé | non trouvé | [R30][R31][R32] |
| Shenmue | Épicerie 9 h-19 h ; **supérette 24 h sur 24** (v) | non trouvé | Emploi du temps par personnage (v) | — | Critique : l'attente forcée d'événements à heure fixe (v) | [R33][R34][R35] |

**Ce qu'on en retient**

1. **En ligne, il reste toujours quelque chose d'ouvert la nuit.** Rockstar ferme de 6 h à minuit en solo, mais ouvre 24 h sur 24 dans Red Dead Online [R1]. GTA, Bully et Shenmue gardent une supérette ouverte toute la nuit [R6][R30][R34]. Chez nous, une nuit de 8 h de jeu dure 40 min réelles (c).
2. **Les joueurs n'en veulent pas aux horaires, mais au commerçant absent pendant les heures affichées** et à l'attente forcée [R28][R26][R35]. Donc : un panneau d'horaires sur la porte (Bully [R31]), et un gérant toujours là pendant ses heures, sauf après un vol ou une fuite (rideau baissé, plaque « VIDÉ » ou « FERMÉ — réouverture dans N min »).
3. **Une routine de commerçant toute prête** : arriver, ouvrir à heure fixe, comptoir, fermer, repartir (Oblivion [R19], Kingdom Come [R22]). Les heures sont un peu décalées d'un commerce à l'autre : de 2 à 16 min de jeu dans Kingdom Come [R22].
4. **Peu de clients à la fois** dans une petite boutique (Payday 2 [R8]) ; le réel donne 1 ou 2 à la fois (partie 5).
5. **L'appel du témoin se voit** (triangle de Watch Dogs [R10], icône de téléphone de Payday [B27]) : chaque camp sait qu'un appel part.
6. **Reconnaître le voleur à sa tenue** est courant (GTA V, RDR2, Mafia II) [R6][R2][R12]. Red Dead Online va plus loin : un joueur recherché ne peut plus entrer dans les boutiques [R1].

## 5. Le réel en France (logique du réel simplifiée)

| Commerce | Horaires usuels | Nombre en France | Pour 10 000 habitants (c) | Butin réel d'un braquage | Sécurité habituelle | Sources |
|---|---|---|---|---|---|---|
| Bureau de tabac (souvent bar-tabac) | Libres ; en moyenne **12 h par jour** (v) ; exemples **7 h-20 h** ou 6 h 30-20 h (e) ; environ 32 clients par heure (c) | **22 550** (2024) (v) | 3,3 | Une vingtaine de **cartouches ≈ 1 300 €** (Lyon 2013) (v) ; plus de 5 000 € de jeux à gratter (v) ; coffre exceptionnel 80 000 € (v) ; 211 braquages à l'arme à feu en 2017 (v) | Aide de l'État : 10 000 € sur 5 ans (alarme, brouillard, flash, coffre, **balise cachée dans les cartouches**, 5 caméras) (v) | [R37][R38][R39][R40][R41][R42][R43][R44][R45] |
| Café-bar | Ouverture vers 7 h (e) ; fermeture fixée par le préfet : **1 h au plus tard** dans le Val-d'Oise, 4 h ailleurs (e) | **38 800** (2023) (v) | 5,7 | Bar braqué à la fermeture : **800 €** (v) ; chiffre d'affaires médian ≈ 450 € par jour (c) ; 118 braquages en 2017 (v) | Peu d'argent en caisse, coffre (v) | [R39][R44][R47][R48][R49][R50][R51] |
| Supérette | Horaires de semaine non trouvés | **35 721** (v) | 5,2 | **1 500 €** à 19 h 15 (v) ; 160 braquages en 2017 (v) | Peu d'argent en caisse, coffre scellé (v) | [R44][R51][R54][R55] |
| Hypermarché | Exemple **8 h 30-20 h 30** (e) | **1 306** hypermarchés (v) ; **15 185** grandes surfaces (v) | 0,19 ; grandes surfaces 2,2 | non trouvé ; 42 braquages en 2017 (v) | non trouvé | [R44][R54][R56][R58] |
| Pharmacie | Libres (v) ; **garde de nuit à partir de 20 h** (v) ; la nuit, parfois volets fermés et passage par le commissariat (e) | **20 334** (v) | 3,0 | **Caisses peu garnies** (tiers payant) (v) ; surtout des médicaments (v) | — | [R54][R59][R60][R61][R63][R64] |
| Boulangerie | Aucune loi ; **vente vers 7 h** (v) ; fermeture non trouvée | **50 122** (v) | 7,4 | non trouvé | non trouvé | [R54][R66][R68] |
| Station-service | Pompes par carte **24 h sur 24** (e) ; boutique non trouvée | **10 764** (v) | 1,6 | non trouvé ; 55 braquages en 2017 (v) | Automates sans employé (e) | [R44][R69][R70] |
| Restauration rapide | Drive souvent **24 h sur 24**, salle jusqu'à 1-2 h (e) | **24 000** (v) | 3,5 | non trouvé | non trouvé | [R72][R73] |

**Compléments**
- **Clients à la fois** : tabac ≈ 32 clients par heure [R38], pharmacie ≈ 200 par jour [R78], boulangerie ≈ 340 par jour [R68] (c). Avec une visite de 3 à 5 min (durée **supposée**, non sourcée), cela fait **1 ou 2 clients à la fois** (c), comme la supérette de Payday 2 [R8].
- **Conduite officielle pendant un braquage** (CCI et Police nationale) : ne pas s'opposer, mains visibles, mémoriser le signalement, prévenir la police une fois le danger passé, **fermer le commerce** [R51].
- **Délai d'arrivée de la police** : 9 min en moyenne après un appel au 17 (2024) [R75], soit 45 s réelles à l'échelle du jeu (c) ; nos délais de la piste sont plus courts (20 s au palier 1, `GAME_DESIGN.md` §5) : c'est voulu (jeu arcade).
- **Moments des braquages** : aucune statistique nationale. Indices : patrouilles renforcées aux heures d'ouverture et de fermeture [R77] ; exemples à la fermeture [R50][R43] et en fin de journée [R42][R55].

**Ce qu'on en retient**

1. **Les proportions entre types de commerces sont connues** (Insee 2025) [R54][R40][R48][R58][R70][R73]. On les applique à nos **6 supérettes** (`GAME_DESIGN.md` §4) pour fixer les autres nombres (partie 7). Cela correspond à une petite ville d'environ 11 500 habitants (6 ÷ 5,2 × 10 000) (c).
2. **Les montants réels se comparent** : bar 800 € contre supérette 1 500 € [R50][R55], soit à peu près la moitié (c) ; vingt cartouches ≈ 1 300 € [R41], soit presque une caisse de supérette (c) ; pharmacie : peu d'argent [R64].
3. **Le soir, la recette va au coffre** [R51] : chez nous, la caisse d'un commerce fermé est vide.
4. **Le commerçant est invité à ne pas résister, et il ferme après le vol** [R51] : c'est la conduite la plus courante, mais pas la seule (riposte, partie 8 bis).
5. **La balise cachée dans les cartouches existe pour de vrai** [R45] : idée pour le traceur du sac (`TRACEUR_SAC`, version 1, session piste).
6. **Les jeux à gratter ne sont pas retenus** : plus de 5 000 € réels [R42], soit plus de 600 pièces (c), au-dessus de l'armurerie (règle « aucun lieu nouveau ne paie plus qu'un lieu plus surveillé ») ;.

## 6. Méthode technique éprouvée dans UE 5.8

Vérifiée en lecture dans le projet et dans les en-têtes du moteur (`C:\Program Files\Epic Games\UE_5.8\Engine\`, noté **UE**), le 06/11, sans ouvrir Unreal.

**Règle du projet qui commande tout le reste** (`ARCHITECTURE.md` §2, point 4) : chaque module ne dépend que de **Core** et **Data**, et parle aux autres par les **événements de Core**. Il peut aussi se servir de ce que les autres modules **exposent** (`ARCHITECTURE.md` §3, colonne « Expose aux autres ») : l'interface de la touche E (Player), l'heure du jeu (VilleNeuve). Les commerces (`Ville/Commerces/`) n'appellent donc ni les points de fouille (Crime), ni la santé (Weapons), ni l'argent (Crime) directement.

| Besoin | Méthode retenue | Preuves |
|---|---|---|
| Un commerce, son état, le rattrapage | Un acteur par commerce, **créé par le serveur**, répliqué, **en sommeil réseau** (`DORM_DormantAll`), réveillé par `FlushNetDormancy()` avant chaque changement. État de quelques octets : `Etat` (Ouvert, Fermé, FerméAprèsFuite, FerméAprèsMort, Vide), `FinRecharge` et `DebutAlarme` en **temps absolu du serveur**, `bGerantPresent`. Le sommeil est tenu connexion par connexion : un joueur qui arrive reçoit l'état actuel une fois, sans code de plus | `UE\Source\Runtime\Engine\Classes\GameFramework\Actor.h` l.3172-3178 (`SetNetDormancy`, `FlushNetDormancy`), l.4648 (`SetNetCullDistanceSquared`) ; `UE\Source\Runtime\Engine\Classes\Engine\EngineTypes.h` l.3597-3612 (`ENetDormancy` ; `DORM_Initial` seulement pour un acteur placé dans la carte) ; `UE\Source\Runtime\Engine\Private\NetDriver.cpp` l.5499-5503 (sommeil par connexion) ; `UE\Source\Runtime\Engine\Classes\GameFramework\GameStateBase.h` l.72 (`GetServerWorldTimeSeconds`) ; modèle du projet : `Source/HotPoint/VilleNeuve/CasseMonde.h` l.40-108, `CasseMonde.cpp` l.263-272 ; doc Epic [R-doc1] |
| Affichage chez chaque joueur | `ReplicatedUsing` avec `REPNOTIFY_Always` : rideau, panneau, porte appliqués à chaque réception. Son de l'alarme joué chez chaque client, seulement si `DebutAlarme` est récent (un retardataire n'entend pas une vieille alarme, comme la casse) | `UE\Source\Runtime\Engine\Public\Net\UnrealNetwork.h` l.286-293 (`DOREPLIFETIME_CONDITION_NOTIFY`) ; `UE\Source\Runtime\CoreUObject\Public\UObject\CoreNetTypes.h` l.41-42 ; `UE\Source\Runtime\Engine\Classes\Kismet\GameplayStatics.h` l.754 (`SpawnSoundAtLocation`) ; `UE\Source\Runtime\Engine\Classes\Sound\SoundAttenuation.h` l.452-458 ; `CasseMonde.cpp` l.735 |
| Panneau « FERMÉ » en gris | `UTextRenderComponent` (J2) ; panneau texturé ensuite, comme les enseignes de la ville neuve | `UE\Source\Runtime\Engine\Classes\Components\TextRenderComponent.h` l.43-44, l.104 (`SetText`) |
| Caisse, coffre du bureau, stock | Les **points de fouille de T06a** (session fouille), posés par elle d'après `Lieux.csv`, `TypesLieux.csv` et `Butin.csv` (elle seule écrit ces fichiers). La caisse n'est disponible qu'**ouvert** : colonne `disponible_si` = `CAISSE:OUVERT` (T06a, élément E14), évaluée par l'objectif lui-même avec la fonction d'heure commune (ligne « Horaires ») ; « OUVERT » = dans les heures, et pas pendant une visite commencée fermé (règle de la fouille, qui retient à chaque visite s'il était ouvert à son début ; T06a, commit 42690b5) | `TASKS/T06a-lieux-fouille-butin.md` E2, E9, E14 ; `Source/HotPoint/Player/HotPointInteractif.h` l.15-42 |
| Le gérant voit qu'on attaque un objectif | Par Core : `OnFouille(Bandit, Lieu, TypeObjectif, Etape, bForcer)` (demandé à Ibrahim par la fouille). **Repli** sans lui : `OnCrime` (alarme au début d'un forçage ; butin à la fin d'un crochetage). Le **bouton** du gérant = un `OnCrime{Type=Alarme, Lieu, Auteur}` diffusé par le commerce ; le lieu démarre alors son alarme (sonnerie, lampe, 180 s : T06a E5), et la piste n'en fait qu'un `ALARME_LIEU` par lieu tant qu'elle sonne | `Source/HotPoint/Core/HotPointEvenements.h` l.53 ; T06a E5, E14 ; `TASKS/T04b-piste.md` l.265 |
| Acheter, prendre à l'étalage | La touche E existante (interface exposée par Player) : le client n'envoie que « E sur cette cible » ; le serveur revérifie la portée et la disponibilité (`DonnerInfoInteraction` redemandé au serveur). **Un présentoir par produit** (acteur du module commerces), donc aucun message nouveau. Contrôles : distance, commerce ouvert, gérant présent, poche libre, joueur ni en voiture ni à terre ; le paiement passe par l'interface de Core `IHotPointBourse::Payer(Montant, Raison)` (session argent-sac), qui refuse s'il manque des pièces (rien n'est débité) | `Source/HotPoint/Player/HotPointPersonnage.cpp` l.455-478 (`ServeurDebutInteraction`), l.404-412 (`EstAPortee`) ; `HotPointPersonnage.h` l.104-108 ; `TASKS/T06s-argent-sac-rangement.md` l.421 |
| Manger | Le soin passe par Core : un événement `OnSoin(Joueur, Points)` (à ajouter à Core par Ibrahim) que la santé écoute sur le serveur : plafonnée à la santé maximale, refusée à terre. Aujourd'hui, aucune fonction de soin n'existe | `Source/HotPoint/Weapons/HotPointSante.h` l.40-53, l.69-73 |
| Le drive (version 1) | En voiture, le code refuse toute interaction (`EstEnVoiture()`), mesure la portée depuis la caméra (5,25 m derrière la voiture), et E fait descendre, Maj lance la nitro. Méthode : une **zone du guichet** (boîte posée par le serveur devant la fenêtre) ; le serveur accepte « commander » ou « forcer » d'un conducteur dont le **siège** est dans la zone et la voiture arrêtée (moins de 5 km/h, comme la saisie de `GAME_DESIGN.md` §8) ; les touches et le message en voiture sont demandés à la session conduite (propriétaire de `Player/` et `Vehicles/`) | `Source/HotPoint/Player/HotPointPersonnage.cpp` l.411, l.458 ; `Source/HotPoint/Vehicles/` (`HotPointVoiture.cpp` l.885, touche Maj) |
| Le gérant | La **classe de civil de TM2** (accord de la session pnj-civils) avec un rôle « commerce » : santé, mort et corps selon la règle commune des civils (décision du 06/11 au soir : il peut être frappé ou tué) ; contrôleur d'IA C++ sur le serveur seulement, `bWantsPlayerState = false`. Machine à états en C++ (Comptoir, Alarme, Fuite, Appel, Absent, Retour), comme la police. Immobile au comptoir : déplacement coupé (`DisableMovement`, tick coupé) ; animation calculée seulement à l'écran (`OnlyTickPoseWhenRendered`) | `UE\Source\Runtime\AIModule\Classes\AIController.h` l.87, l.187-189 (`MoveToLocation`) ; `UE\Source\Runtime\Engine\Classes\GameFramework\CharacterMovementComponent.h` l.1365 (`DisableMovement`) ; `UE\Source\Runtime\Engine\Classes\Components\ActorComponent.h` l.1002 (`SetComponentTickEnabled`) ; `UE\Source\Runtime\Engine\Classes\Components\SkinnedMeshComponent.h` l.96-116, l.794, l.933 ; projet : `Source/HotPoint/Police/HotPointPolicierIA.h` l.24-38, `.cpp` l.22, l.403 ; `Source/HotPoint/Weapons/HotPointArmes.cpp` l.473, 604, 652 |
| L'arme à feu dans le commerce | L'événement `OnObjetIllegalSorti` ne part **qu'au changement d'arme, et seulement dehors** : avec T06b-1, une arme sortie dans un commerce n'enverra plus rien. Il faut donc un **état** lisible par tous : un drapeau répliqué « objet illégal en main » sur l'état du joueur (Core), mis par Weapons à chaque changement, dedans comme dehors (demandé à Ibrahim). Le commerce le lit deux fois par seconde pour les joueurs dans son volume. Aujourd'hui, le couteau en main vaut une arme **rangée** dans le code ; `GAME_DESIGN.md` §8 compte pourtant le couteau sorti comme illégal : le gérant suivra le drapeau, quoi qu'Ibrahim y mette | `Source/HotPoint/Weapons/HotPointArmes.cpp` l.294-307 ; `HotPointArmes.h` l.46, l.55 ; `Source/HotPoint/Core/HotPointEtatJoueur.h` l.17-47 (aucun drapeau de ce genre) ; `GAME_DESIGN.md` l.306 |
| La fuite par la porte de service | Le gérant suit des **points de passage** donnés par l'intérieur (comptoir → porte de service → dehors) avec `MoveToLocation` ; les clients n'ont que leurs propres points (porte, file, comptoir) : ils ne passent jamais par l'arrière-boutique, sans zone de navigation spéciale. Pas de `UNavModifierComponent` : la police construit le maillage au départ, et un modificateur marquerait aussi le sol (règle de T06a, E13) | `UE\Source\Runtime\AIModule\Classes\AIController.h` l.187-189 ; T06a E13 ; `Source/HotPoint/Police/HotPointPolice.cpp` l.63-102 |
| Horaires | **Une seule source** : les heures de chaque lieu dans `Lieux.csv` (`ouvert_de_h`, `ouvert_a_h`, écrites par la fouille d'après la partie 7). Une fonction pure du module Data, écrite par la session commerces, dit si un lieu est ouvert à une heure donnée (passage de minuit compris) ; les objectifs (Crime) et les commerces l'appellent avec la même heure. L'heure vient d'une **horloge commune du module Data** (`UHotPointHorloge` : heure et temps du serveur de référence, minutes par jour), que le ciel de la ville neuve tient à jour au démarrage, à chaque `ForcerHeure` et chez chaque client ; ainsi Crime et Ville lisent la même heure sans dépendre de VilleNeuve. Heures vides = toujours ouvert ; deux heures égales = toujours fermé (exemplaire fermé du quartier gris) ; sans ciel, une plage d'heures compte comme ouverte (règle commune avec la fouille) | `Source/HotPoint/VilleNeuve/HotPointCiel.h` l.70-89, `.cpp` l.184-198, l.302-310 ; T06a E14 |
| Signalements et chaleur | `OnCrime` (alarme, actes de chaleur) ; `OnRapport` pour les témoins et les caméras (événement demandé à Ibrahim par la session piste) | `Source/HotPoint/Core/HotPointEvenements.h` l.53 ; `Source/HotPoint/Core/HotPointTypes.h` l.38-65 ; message de la session piste du 06/11 |
| Les données | Méthode du projet : CSV lu par un analyseur simple, embarqué avec le jeu | `Source/HotPoint/VilleNeuve/CasseCalcul.cpp` l.21-171 ; `Config/DefaultGame.ini` l.25-26 |
| Les essais | Banc réseau de TP1 : 2 joueurs simulés, 50 ms par sens, 1 % de pertes ; serveur dédié simulé ; client tricheur qui appelle la demande serveur directement | `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.390-414, l.635-692 |
| Gérant braqué, qui riposte, couché ou mort (décision du 06/11 au soir) | L'état du gérant (au comptoir, mains levées, riposte, couché, en fuite, mort) est un octet répliqué sur son pion (`ReplicatedUsing`), décidé par le serveur ; les gestes se jouent chez chaque client d'après cet état. Santé, mort, corps, tir et visée viennent de la **classe de civil de TM2** (session pnj-civils) : dégâts par `UHotPointSante::RecevoirDegats` avec le pion du PNJ pour auteur (accord TM2 et T08a) ; le tir du PNJ est vérifié par le serveur avec un lancer de rayon | `Source/HotPoint/Weapons/HotPointSante.h` l.40 (`RecevoirDegats`) ; `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.2161 (`LineTraceSingleByChannel`) ; `UE\Source\Runtime\Engine\Public\Net\UnrealNetwork.h` l.286-293 ; `TASKS/TM2-circulation-pietons.md` (« riposte et arrestation ») |
| Faute « dos tourné » | Le serveur compare la direction du regard du bandit (`APawn::GetBaseAimRotation`, répliquée pour les autres joueurs) à la direction du gérant : plus de 90° pendant 1 s (hypothèse réglée à l'essai) | `UE\Source\Runtime\Engine\Classes\GameFramework\Pawn.h` l.459 |
| Faute « arme vide » | État « arme vide » (munitions du chargeur) lu sur l'état du joueur, demandé à Ibrahim avec l'état « arme en main » | `Source/HotPoint/Weapons/HotPointArmes.h` l.46 ; `Source/HotPoint/Core/HotPointEtatJoueur.h` l.17-47 |
| « À terre ! » | Événement `OnOrdreATerre(Bandit, Position)` de Core (touche F, session personnages-joueurs ; demandé à Ibrahim par la session banque) ; le commerce couche ses PNJ dans son volume | `TASKS/TP1-personnages-bandits.md` (« À terre ! », commit f1d7fb4) |
| Seul un bandit braque | Le serveur lit le camp du joueur | `Source/HotPoint/Core/HotPointEtatJoueur.h` l.25 (`GetEquipe`) |
| Mélange de la partie 8 ter : étui plein ou vide, enregistreur intact ou cassé, méfiance, retour de l'arme | Deux booléens et deux heures de fin (temps absolu du serveur) de plus dans l'état répliqué du commerce (même acteur en sommeil réseau, réveillé à chaque changement) | `UE\Source\Runtime\Engine\Classes\GameFramework\Actor.h` l.3172-3178 ; `UE\Source\Runtime\Engine\Public\Net\UnrealNetwork.h` l.286-293 |
| Tir d'intimidation | Le commerce écoute `OnCrime` de Core : un crime de type `Tir` dont l'auteur est le braqueur en cours et la victime vide (toutes les armes à feu) divise le temps restant (une fois) ; aucun appel direct à Weapons | `Source/HotPoint/Core/HotPointEvenements.h` l.53 ; `Source/HotPoint/Core/HotPointTypes.h` l.28 et l.52 ; `Source/HotPoint/Weapons/HotPointArmes.cpp` l.672-677 |
| Enregistreur : ce qu'il garde, consulter (policier), casser (bandit) | La caméra de l'entrée note les voitures où un joueur monte ou descend (`OnMonte`, `OnDescendu` de Core), dans son cône et avec une ligne de vue vérifiée par le serveur, sur 5 min ; interactif de la touche E, vérifié par le serveur, avec le camp du joueur ; consulter envoie un `OnRapport` (source `ENREGISTREUR`, acceptée par la piste, T04b S21) | `Source/HotPoint/Core/HotPointEvenements.h` l.65-67 ; `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.2161 ; `Source/HotPoint/Player/HotPointInteractif.h` l.15-42 ; `Source/HotPoint/Core/HotPointEtatJoueur.h` l.25 |
| Marque du boucher (version 1) | Aucune donnée à part : le commerçant lit la description de la piste (« correspond » ou non, type du signalement) ; rien à répliquer de plus | `GAME_DESIGN.md` §5 (description, « ne correspond plus ») |
| Le gérant ne tire pas sur un tiers | Avant chaque balle, le serveur trace la ligne du gérant à sa cible ; un autre personnage touché en premier : il ne tire pas | `UE\Source\Runtime\Engine\Classes\Engine\World.h` l.2161 |

**Ce qu'on ne prend pas, et pourquoi**
- **Smart Objects** (places au comptoir) : le module tire un plugin expérimental (`UE\Plugins\Runtime\WorldConditions\WorldConditions.uplugin` l.15) et un plugin bêta (`UE\Plugins\Experimental\GameplayTargetingSystem\TargetingSystem.uplugin` l.15), plus GameplayAbilities et Mass. Pour 3 ou 4 places par commerce, un tableau du serveur suffit.
- **StateTree** : la règle du prototype est la machine à états en C++ (`ARCHITECTURE.md` l.48) ; `UStateTreeAIComponent` (`UE\Plugins\Runtime\GameplayStateTree\Source\GameplayStateTreeModule\Public\Components\StateTreeAIComponent.h` l.15-16) est à revoir en version 1.
- **SignificanceManager** (`UE\Plugins\Runtime\SignificanceManager\Source\SignificanceManager\Public\SignificanceManager.h` l.29-30) : inutile pour une dizaine de commerçants ; l'Animation Budget Allocator retenu par TM2 fait déjà ce travail pour les animations (`TASKS/TM2-methode-civils.md` l.98). **AnimationSharing** : écarté par TM2, utile seulement au-delà de plusieurs centaines de personnages (`TASKS/TM2-methode-civils.md` l.111).
- **FastArray** : demande le module NetCore, absent du projet ; inutile pour quelques champs.

## 7. Les chiffres retenus pour POINT CHAUD

| Chiffre | Valeur | D'où il vient |
|---|---|---|
| **Nombre de commerces** (ville neuve) | 6 supérettes (déjà fixé) ; **4 bars-tabacs**, **3 cafés**, **3 pharmacies**, **8 boulangeries**, **3 snacks** et le restaurant rapide, **2 stations-service** (celle de la carte et une autre), **3 grandes surfaces braquables** sur les 15 | Proportions réelles appliquées aux 6 supérettes [R54][R40][R48][R58][R70][R73] (c) : tabacs 22 550 ÷ 35 721 × 6 = 3,8 ; cafés 38 800 × 6 ÷ 35 721 = 6,5, dont les 4 bars-tabacs ; pharmacies 3,4 ; boulangeries 8,4 ; fast-foods 4,0 ; stations 1,8 ; grandes surfaces 2,6. Le plan disait 3 grandes surfaces au plus : confirmé. Question 8.6 |
| Butin d'un commerce « grand » (bar-tabac, station) | Comme la supérette de la fouille : **caisse 40 à 120**, **coffre du bureau 40 à 120**, **réserve 20 à 60** (station) ; total 100 à 300 | Butin **par objectif** de la fouille (T06a E2 : la somme d'un lieu garde les fourchettes du plan ; caisse et coffre au même montant, comme qb-storerobbery, qui tire le coffre comme la caisse, plus 10 % de montres [B38], relu le 06/11 ; règle commune à tous les lieux depuis le 06/11) ; même fourchette pour tous les petits commerces dans GTA V et GTA Online [B1][B3] ; station 100-300 (carte vivante) |
| Butin d'un commerce « petit » (café, boulangerie, snack ; la pharmacie jusqu'au 07/11 : **remplacée par le QG**, caisse 100-200 et soins, partie 8 quater) | **Caisse 25 à 75**, **coffre du bureau 25 à 75** ; total 50 à 150 | Réel : bar 800 € contre supérette 1 500 €, soit environ la moitié [R50][R55] (c) ; pharmacie : caisses peu garnies [R64]. Caisse et coffre au même montant (règle de la fouille, [B38]). Boulangerie et snack : montant réel non trouvé, rangés avec le café (commerce de bouche) |
| Guichet du drive | **Caisse 50 à 150** (tout dans la caisse : ouvert 24 h sur 24, aucun coffre accessible) | Carte vivante (50-150) |
| Caisse d'un commerce fermé | **Vide** (« la recette est au coffre ») ; coffre et réserve accessibles ouvert ou fermé, mais dans l'arrière-boutique, sous les yeux du gérant quand c'est ouvert | Réel : peu d'argent en caisse, recette mise au coffre, compter la caisse une fois fermé [R51] ; plan §3 (« fermé : caisse vide, coffre et réserve pleins ») |
| Stock du bar-tabac | **10 à 30 cartouches** de **9 pièces**, soit 90 à 270 ; bar-tabac en tout 170 à 510 (moyenne 340) | Réel : une vingtaine de cartouches ≈ 1 300 € [R41] ; 1 500 € de supérette ↔ 200 pièces [R55], donc 1 pièce ≈ 7,5 € ; 65 € la cartouche ≈ 9 pièces (c) ; écart de ±50 % comme `Butin.csv`. Sous l'armurerie (moyenne 450, au plus 600) : règle respectée |
| Grandes surfaces, vitrines des îlots | 400 à 900 ; 20 à 80 | Carte vivante (TMF), inchangés |
| Recharge | **10 min** pour tout le commerce | `GAME_DESIGN.md` §4 ; bas de la fourchette des jeux (5 à 30 min) [B42] |
| Alarme du commerce | Entendue à **100 m** | Événement « Shop Robbery » de GTA Online [B4] (le plan la donnait sans page lue) |
| **Nourriture** : soin | Petit **+20**, moyen **+50**, repas **+100** (**remplacé le 07/11** par la réponse B du créateur à la question 12 : **+10, +25, +50**, partie 8 quater) | Sea of Thieves : +20, +50, +100 [N46] ; San Andreas ≈ 50 % [N18] ; GTA IV et V : santé pleine [N20][N13] |
| Nourriture : prix | **1, 2 et 4 pièces** | Prix des snacks de GTA V (1, 2 et 4 $) [N1] ; 0,5 à 2 % d'une caisse de supérette (c), loin des 60 % critiqués de Red Dead Online [N28] |
| Temps pour manger | **1,6 s**, sans courir ni tirer ; coupé par la course ou par un coup reçu (l'aliment reste en poche ; dans le sac depuis le 07/11) | Minecraft [N48] ; Sea of Thieves (course) [N46] ; Rust (coup reçu) [N53] ; Red Dead Online [N27] |
| Nourriture portée | Petit et moyen : **dans une poche** (3 poches, partagées avec les petits objets volés ; **depuis le QG du 07/11 : une pile dans un emplacement du sac**, partie 8 quater) ; repas : sur place seulement. Un aliment n'est pas du butin : ni recherché, ni changé en pièces à l'abri | Poches : `JEU-argent-sac-rangement.md` 5.4 A ; on porte peu : 4 à 5 objets [N36][N46] ; GTA V : rien de porté [N1] ; repas sur place : San Andreas, GTA IV [N16][N20] ; accord de la session argent-sac (06/11, `T06s` l.120) |
| Faim | **Aucune** | [N15][N21][N22][N51][N52][N56] |
| Vol à l'étalage | Prendre un aliment : **E maintenu 1 s** ; acte `VOL_ETALAGE` **2** ; le gérant voit et appelle (`TEMOIN`, 15 s) ; recherché | Durée : ramasser un sac (`GAME_DESIGN.md` §4) ; 2 points comme `VOL_CIVIL_DISCRET` (carte vivante) ; vol à l'étalage dans GTA [N1], vider les rayons alerte la loi dans RDR2 [R3] ; « tout vol rend recherché » (décision du 06/11) |
| Réaction du gérant (**remplacée le 06/11 au soir par la partie 8 bis** : chances de riposte sourcées) | **Un objectif attaqué sous ses yeux (crocheter ou forcer) : il appuie sur le bouton** (alarme du lieu : `ALARME_LIEU`, 0 s), puis se cache derrière le comptoir. **Objet illégal en main dans le commerce : il s'enfuit** par la porte de service, puis appelle (`TEMOIN`, 15 s). Une seule réaction par visite | Aucune chance chiffrée publiée (« non trouvé ») : on remplace le tirage du plan (§4, étape 3) par une règle lisible, éprouvée dans Payday (alarme câblée ou téléphone) [B25][R9] et Vice City ou Saints Row (alarme quand la menace retombe) [B12][B59] ; fuite devant une arme : règle validée (TMF) ; conduite réelle : ne pas s'opposer, prévenir une fois le danger passé [R51] |
| Commerce fermé après la fuite du gérant (sans vol) | **10 min**, puis il revient | Le caissier revient après 10 min (script loaf) [B43] ; réel : fermer le commerce après les faits [R51] |
| Clients | **0 à 2** à la fois par petit commerce | Payday 2 : supérette « peu ou pas de clients » [R8]. Calcul indicatif à partir des flux réels [R38][R68][R78] avec une visite de 3 à 5 min (durée supposée) : 1 ou 2 (c) |
| Horaires (heure de jeu) | Bar-tabac **7 h-20 h** ; café **7 h-1 h** ; supérette **6 h-0 h**, et **une supérette 24 h sur 24** ; boulangerie **7 h-20 h** ; snack **7 h-1 h** ; pharmacie **8 h-20 h** (et une de garde la nuit, version 1 ; **remplacé par le QG le 07/11 : 9 h-20 h, sans garde**, partie 8 quater) ; boutique de la station et drive **24 h sur 24** ; grande surface **8 h 30-20 h 30** | Tabac [R38][R39] ; café : ouverture [R39], fermeture du préfet [R47] ; supérette : RDR2 [R1] (horaires réels non trouvés) et la supérette de nuit de GTA, Bully, Shenmue [R6][R30][R34] ; boulangerie : ouverture [R66], fermeture non trouvée, prise sur le tabac ; snack : fermeture de la restauration rapide [R72], ouverture non trouvée, prise sur le café ; pharmacie : Skyrim [R15] et début de la garde [R60] ; station [R69] ; drive [R72] ; grande surface [R56] |
| Décalage des gérants | Chaque commerce ouvre et ferme **2 à 16 min de jeu** après l'heure (10 à 80 s réelles), écrit dans ses propres heures de `Lieux.csv` (par exemple 7 h 16) | Kingdom Come : 7 h 16, 8 h 15, 9 h 02 [R22] |
| Horaires de l'armurerie | **8 h-20 h** | « La plupart des marchands » de Skyrim [R15] ; horaires réels non trouvés |
| Heure de départ de l'essai du créateur | **10 h** (forcée au lancement) | Le serveur repart à 19 h 30 (`HotPointCiel.cpp` l.227-228) : sans cela, l'essai tomberait à la fermeture |
| Délais de la piste | Bouton 0 s ; témoin 15 s | `GAME_DESIGN.md` §5 ; dans la fourchette des jeux, 10 à 30 s [B13][B48] |

## 8. Les décisions à prendre

Les décisions générales du plan (`TASKS/JEU-COMPLET.md` §7) sont posées par la session d'origine. Celles qui bloquent les commerces : **1** (carte : les horaires n'existent que sur la ville neuve), **2** (organisation : le soin, l'état « objet illégal en main », les messages E et le policier posté sont chez Ibrahim), **4** (le gérant pendant un vol), **5** (bars et bars-tabacs au prototype), **6** (horaires), **7** (le policier posté des grandes surfaces, version 1), **8** (intérieurs). La fiche dit ce que change chaque autre réponse. Les 8 questions ci-dessous sont celles du système commerces. **Réponse du créateur, 06/11 au soir, mot pour mot : « Oui, tout A »** : chaque recommandation A est retenue.

### 8.1 À quoi sert la nourriture ?

- **A. Elle soigne.** On l'achète ou on la vole. Un petit en-cas rend 20 points de santé, un sandwich 50, un repas 100 (le repas se mange sur place). Manger prend 1,6 s ; courir ou recevoir un coup arrête le repas. On garde un en-cas ou un sandwich dans une poche.
- **B. Elle soigne, mais seulement sur place.** Rien ne s'emporte : pour se soigner, il faut entrer dans un commerce.
- **C. Il faut manger pour ne pas s'affaiblir** (la faim, comme dans GTA San Andreas).

D'où ça vient et ce qu'en pensent les joueurs : A vient de GTA IV et V, de Sea of Thieves (trois tailles, peu porté) [N20][N13][N1][N46], avec les garde-fous de Red Dead Online et de Rust contre le « snack en plein combat » [N27][N53]. B vient de GTA V solo et de Sleeping Dogs [N1][N31]. C est détestée ou contestée partout, et Rockstar l'a retirée [N21][N22][N51][N56].

**Recommandé : A.** Une vraie raison d'acheter ou de voler à manger, sans corvée.

### 8.2 Quand arrive la nourriture ?

- **A. Dès les premiers commerces en gris (J2)**, avec le bar, le bar-tabac et la supérette.
- **B. En version 1**, avec la boutique.

La boutique et ses interactions font partie du jeu complet ; les systèmes sont développés en fonction de leurs dépendances, sans être écartés pour préserver un prototype. La nourriture n'est pas la boutique de tenues, mais c'est une dépense nouvelle.

**Recommandé : A.** C'est ce que tu as demandé (« acheter à manger des vrais »), et c'est le seul soin du jeu. Les prix restent symboliques jusqu'aux mesures de gains de la version 1.

### 8.3 Un joueur recherché peut-il acheter ?

- **A. Oui.** Le commerçant ne sait pas qu'il est recherché. Entrer se soigner reste risqué : la police le cherche.
- **B. Non.** Les commerces lui sont fermés, comme dans Red Dead Online [R1]. Il doit d'abord se faire oublier.

**Recommandé : A.** C'est plus vivant. En version 1, le commerçant qui reconnaît une tenue signalée sonnera (question 8.7).

### 8.4 La police et la nourriture

La police n'a pas de pièces avant la prime de la version 1 (session argent-sac).

- **A. Elle est servie gratuitement en ville** (« c'est la maison qui offre »). Un policier attablé au bar-tabac rend le vol plus risqué.
- **B. Elle mange gratuitement au commissariat seulement** (salle de repos).
- **C. Elle reçoit une petite solde** pour payer comme tout le monde.

**Recommandé : A.** Rien de nouveau à coder ; avec des prix de 1 à 4 pièces, l'écart avec les bandits est minime ; et la police présente dans les commerces fait vivre la ville.

### 8.5 Bars et tabac : que montre-t-on ?

- **A. Des cafés, sans alcool ni cigarette consommés, et sans marque.** On y achète café, soda, sandwich. Le tabac ne se voit qu'en cartouches sans marque, derrière le comptoir, comme butin. Les clients sont tirés dans toute la palette des civils (`GAME_DESIGN.md` §13).
- **B. De l'alcool et des cigarettes visibles, sans marque.** 

**Recommandé : A** (plan, partie 7).

### 8.6 Combien de commerces ?

- **A. Les proportions de la France réelle**, à partir de nos 6 supérettes : 4 bars-tabacs, 3 cafés, 3 pharmacies, 8 boulangeries, 3 snacks et le restaurant rapide, 2 stations, 3 grandes surfaces braquables (partie 7).
- **B. La moitié** : 2 bars-tabacs, 2 cafés, 2 pharmacies, 4 boulangeries, 2 snacks, 1 station, 2 grandes surfaces.
- **C. Les chiffres provisoires du plan** : 4 bars, 4 bars-tabacs, 2 pharmacies, sans boulangerie ni snack.

**Recommandé : A.** Chaque type n'a qu'un intérieur, recopié ; le coût ne dépend que des commerces près des joueurs.

### 8.7 Le commerçant qui reconnaît une tenue signalée (version 1)

- **A. Oui.** Il sonne dès que le bandit entre, comme dans GTA V, RDR2 et Mafia II [R6][R2][R12]. Changer de tenue (boutique, planque) l'évite.
- **B. Non.**

**Recommandé : A**, en version 1 : il faut d'abord la « tenue signalée » de la piste (`GAME_DESIGN.md` §5).

### 8.8 Les modèles des commerçants (fabriqués par la session civils)

Chaque modèle est une personne fixe (peau, âge, corpulence), faite d'un seul bloc comme les civils : la diversité vient de l'ensemble des modèles.

- **A. 3 tenues de travail, chacune en homme et en femme : 6 modèles**, plus une serveuse de terrasse (le serveur existe déjà). Tablier pour le café, le bar-tabac, la boulangerie et le snack ; polo de caissier pour la supérette, la station et la grande surface ; blouse blanche pour la pharmacie. Les 6 personnes sont choisies pour couvrir la palette (peaux, âges).
- **B. Une tenue par métier, en homme et en femme** : 10 modèles pour les 5 métiers de J3, 18 avec la version 1.
- **C. Des civils déjà faits**, avec un tablier ajouté.

**Recommandé : A.** Hommes et femmes, plusieurs peaux et âges, sans surcharger la chaîne des civils.

## 8 bis. « Comme un vrai criminel » (décision du créateur du 06/11 au soir)

Le créateur, mot pour mot (06/11, 21 h 40) : « on s'en fou, modifié la régle on peut eléminé des pnj ou des civile faire en sorte que tout soit possible et optimisé tout ca comme un vrais criminele si il a une arme il peut le faire si il veut négosié ou lé volé il peut mais si il le vole il le pnj s'en rends comte toutes suite et meme parfois le pnj peut sortie une arme et tirer sur la persone qui veut le voler ou il peut le tapé ». Écrit dans `GAME_DESIGN.md` §5, §6 et §13 . Cette décision **remplace** les règles « jamais blessé », « jamais d'arme » et « pas de civil menacé » des parties 1 à 8. Deux recherches de plus : **[G n]** (jeux) et **[Rr n]** (réel), listes à la fin.

### Riposte du commerçant

| Source | Chiffres | Quand | Avis des joueurs |
|---|---|---|---|
| GTA V, GTA Online | « Parfois », « une chance » ; pistolet ou fusil à pompe (v) | Sur une **faute du braqueur** : arme vide, dos tourné, braquages répétés (v) | Le caissier embusqué a ravi les joueurs (v) ; la riposte sur arme vide est vue comme un détail réussi (v) [G1][G3][G5][G6] |
| Mafia II | Armurier : fusil à pompe ; certains bars et restaurants : carabines ; stations : rien (v) | Selon le type de commerce (v) | — [G19] |
| Saints Row 1 et 2 | « Parfois » couteau ou pistolet (v) | Au moment où on le vise (v) | — [G24] |
| Scripts FiveM | 5 %, 10 à 35 %, 15 %, 25 %, 30 % (v) ; dps-shops : supérette **10 %** de base, armurerie **70 %**, pharmacie **0 %** ; +25 % pendant 1 h après un braquage ; dégaine en **1,8 s**, précision 25 ; ne poursuit pas au-delà de **40 m** ; retour au comptoir après **120 s** (v) | Pendant le braquage (v) | Plaintes seulement sur les bogues (v) [G43][G44][G45][G46][G48][G49] |
| Réel (États-Unis, supérettes) | Résistent : **9 %** face à une arme à feu, **20 %** face à un couteau, **30 %** sans arme ; **49 %** quand le voleur prend de la marchandise (v) | — | — [Rr2] |
| Réel (tous commerces) | Résistance active 28 %, toute résistance 45 % (v) ; une riposte rend le braqueur violent dans 82 % des cas, contre 9 % si la victime obéit (v) | — | — [Rr1][Rr6][Rr7] |
| Réel (France) | Commerçants armés : non trouvé ; la gendarmerie déconseille de s'armer (v) ; ripostes au gaz ou avec une table qui font fuir les braqueurs, et ripostes qui finissent par une balle (v) | — | — [Rr17][Rr18][Rr19][Rr25] |

### Braquage arme au poing, coups, otages, gérant tué

| Sujet | Jeux | Réel |
|---|---|---|
| **Durée du braquage** | Vice City : paliers à 2, 6, 10 et 14 s (v) [G2] ; scripts : 15 s, **20 s**, 40 à 50 s, 200 à 350 s (v) [G43][G44][G52][G53] ; façon GTA Online : jauge de peur 25 s en visant, puis environ **21 s** pour le sac (animation nommée « holdup_victim_20s ») (v) [G50] | 2 à 3 min (gendarmerie) ; un tiers des braquages en moins d'une minute (vidéos) ; le commerçant ouvre ou donne lui-même dans 69 % des cas (v) [Rr6][Rr25] |
| **Ce qui arrête le braquage** | Arme baissée [G2][G24][G55] ; braqueur trop loin : 7,5 m, 10 m ou 20 m (v) [G50][G52][G53] ; mains levées **6 s** avant de baisser la tête (v) [G45] | — |
| **Frapper** | K.O. temporaire (Red Dead) ; un coup arrête l'appel du témoin (Mafia III) ; les civils couchés se relèvent s'ils ne sont pas tenus (Payday) (v) [G18][G21][G33] ; agression bien moins punie que le meurtre (Skyrim 40 contre 1 000) (v) [G27] | — |
| **Gérant tué** | Scripts : nouveau caissier après **10 min** (v) [G45][G51], ou à la fin de la recharge [G50] ; le remplaçant est plus méfiant pendant 1 h (+25 %) [G45] ; jeux solo : fermé longtemps ou pour toujours (RDR2, Mafia II, Skyrim, Fallout) [G15][G16][G19][G28] ; en ligne, des commerces vides ont bloqué les joueurs (GTA Online, mai 2017) [G8] ; Red Dead Online ferme les boutiques 10 min seulement au fautif [G17] | Rideau baissé et hommage les premiers jours ; puis réouverture par la famille, le jour même ou après quelques mois, avec plus de sécurité ; parfois fermeture de près de 20 ans (v) [Rr21][Rr22][Rr23][Rr24] |
| **Otages** | Payday 2 : +30 s une seule fois ; Payday 3 : prix des échanges qui monte ; tuer l'otage met fin à la négociation ou fait perdre la manche ; serveurs FiveM : garde-fous contre les faux otages (v) [G33][G35][G36][G41][G56][G57][G58] | Bien moins de 1 % des braquages (ordre de grandeur) ; une crise dure 4 h 45 en médiane (v) [Rr8][Rr10][Rr11] |

**Ce qu'on en retient**

1. **La riposte plaît quand elle punit une faute** (arme vide, dos tourné, retour au même commerce) [G1][G3][G5][G6]. Une petite chance de base, plus forte sur faute, colle aux sources [G45].
2. **Les chances réelles dépendent de la situation** [Rr2] : 9 % face à une arme à feu, 20 % face à un couteau, 30 % sans arme, 49 % quand on prend la marchandise. Elles tombent dans la fourchette des jeux (10 à 30 %, [G43][G44][G45][G49]).
3. **Le type de commerce compte** : armurier très dangereux (70 % [G45], fusil dans Mafia II [G19]) ; pharmacie jamais (0 % [G45]).
4. **Un gérant qui tire doit laisser une chance** : 1,8 s avant de dégainer, précision faible [G45]. Chez nous, la riposte suit la règle commune des civils (au plus 10 s après l'acte, cesse quand la cible tombe, jamais contre un policier ; accord TM2 et T08a), et le gérant reste derrière sa couverture (session interieurs).
5. **Braquage court** : 20 s pour remplir le sac [G43][G50] ; il s'arrête si l'arme est baissée ou si le braqueur s'éloigne [G2][G50][G55].
6. **Frapper** : dans les jeux, un coup arrête l'appel et le K.O. est temporaire [G18][G21][G33]. Chez nous, le gérant a la santé des civils (règle de la session pnj-civils) : touché, il riposte ou fuit ; à 0, il meurt (pas d'état « à terre » pour un PNJ).
7. **En ligne, un commerce ne doit pas rester vide longtemps** [G8][G17] ; un meurtre coûte plus qu'un vol [G14][G27] ; le remplaçant se méfie [G45].
8. **Otages et boucliers humains** : malgré leur rareté dans certaines situations réelles [Rr8][Rr11] et les garde-fous nécessaires en jeu [G35][G56][G57][G58], le créateur autorise ces mécaniques. La banque et les commerces peuvent utiliser « À terre ! », le transport d'otages et les boucliers humains ; les règles détaillées sont à concevoir avec la police et les civils.

### Chiffres retenus

| Chiffre | Valeur | Source |
|---|---|---|
| Braquer : portée | Arme en main, le gérant à la portée de la touche E (2 m) | Les braqueurs sont au comptoir ; loffe démarre à moins de 5 m [G50] |
| Braquer : durée | **20 s** de E maintenu, l'arme en main ; arrêté si E relâché, arme rangée, ou joueur au-delà de la portée | [G43] ; sac de « GTA Online » imité par loffe : environ 21 s [G50] ; arme baissée [G2][G55] ; règle de la fouille (T06a) pour la portée |
| Arme en main sans braquer | Le gérant lève les mains **6 s**, puis s'enfuit par derrière et appelle | dps-shops [G45] ; fuite et appel : règle d'avant, gardée |
| Riposte pendant un braquage à l'arme à feu | **10 %** (pharmacien 0 %, armurier 70 %) | Réel 9 % [Rr2] ; dps-shops [G45] |
| Riposte pendant un braquage au couteau | **20 %** | Réel [Rr2] |
| Attaque d'un objectif sous ses yeux, sans arme sortie | **30 %** il frappe ; sinon il appuie sur le bouton | Réel [Rr2] |
| Vol à l'étalage vu | **49 %** il intervient (frappe) ; sinon il appelle | Réel [Rr2] |
| Faute du braqueur (arme vide, dos tourné plus de 1 s pendant le braquage) | Riposte **sûre** (sauf si sa chance vaut 0 : pharmacien, guichetier) | GTA Online [G1] ; 1 s : hypothèse réglée à l'essai |
| Même commerce braqué dans l'heure (réelle) | **+25 points** de riposte | dps-shops [G45] |
| Gérant qui tire | Pistolet ; **1,8 s** avant le premier tir ; précision **25 %** ; au plus **10 s** après l'acte, derrière sa couverture, jamais contre un policier | dps-shops [G45] ; règle commune des civils (accord TM2 et T08a) ; pistolet : une des 4 armes du jeu (`GAME_DESIGN.md` §6) |
| Gérant qui frappe | **10 points** de dégâts et l'action du bandit coupée (barre E arrêtée) | Plus petite perte de santé de nos règles (saut de voiture, `GAME_DESIGN.md` §3) ; aucun chiffre de jeu trouvé pour un coup de commerçant |
| Gérant frappé | Santé des civils ; touché, il riposte ou fuit ; à 0, il meurt (pas d'état « à terre ») | Règle commune des civils (session pnj-civils) |
| Gérant tué | Fermé jusqu'à la fin de la recharge, 10 min au moins, puis un proche, armé et plus méfiant 1 h (partie 8 ter) | [G45][G51][G8][G17] ; partie 8 ter |
| « À terre ! » (touche F) | Gérant et clients couchés ; ils n'appellent pas tant qu'un bandit armé est là ; ils se relèvent **10 s** après le départ du dernier bandit armé, puis appellent | Règle de la banque choisie par le créateur (QB7 B ; 10 s : hypothèse de la banque, réglée à l'essai) ; Payday : les civils couchés se relèvent s'ils ne sont pas tenus [G33] ; réel : s'allonger en cas de tirs [Rr25] |

### Questions de plus (posées en une fois, 06/11 au soir ; **confiées à la session par le créateur, réponse en partie 8 ter**)

#### 8.9 Qui a un pistolet sous le comptoir ?

Les **chances** de riposte viennent des sources : 1 braquage à l'arme à feu sur 10, 2 sur 10 au couteau, 3 attaques sur 10 sans arme, la moitié des vols à l'étalage ; l'armurier 7 fois sur 10, le pharmacien jamais ; une faute (arme vide, dos tourné) fait riposter à coup sûr [Rr2][G1][G45]. Quand il riposte contre un bandit **arme en main**, le gérant **tire s'il a un pistolet, sinon il frappe** ; contre un voleur sans arme en main, il frappe (fiche T06c, A7). Reste à choisir qui en a un :

- **A. Tous les gérants, sauf le pharmacien** (comme les scripts FiveM, où la riposte est toujours armée [G45]).
- **B. Un commerce sur deux**, tiré au hasard à l'ouverture (« une chance que le commerçant soit armé », GTA Online [G1]).
- **C. Seulement l'armurier et les commerces ouverts la nuit** (supérette de nuit, station) : le type de commerce compte, comme dans Mafia II [G19].

**Recommandé avant le mélange : A.** (Retenu : partie 8 ter.) Avec 1 riposte sur 10, « parfois il sort une arme et tire » (tes mots) arrive sans que chaque braquage devienne une fusillade ; c'est aussi le plus lisible pour les joueurs.

#### 8.10 Que devient un commerce dont le gérant est tué ?

- **A. Fermé jusqu'à la fin de la recharge (10 min au moins), puis un remplaçant**, plus méfiant pendant 1 h (+25 % de riposte) ; rideau baissé et fleurs devant pendant la fermeture. Comme la banque et les serveurs FiveM [G45][G51].
- **B. Fermé une journée de jeu (2 h réelles)**, comme RDR2 qui rouvre « quelques jours de jeu » plus tard [G15][G16].
- **C. Fermé jusqu'au redémarrage du serveur**, comme Skyrim ou Fallout [G28][G32].

**Recommandé avant le mélange : A.** (Retenu : A, complété en partie 8 ter.) Avec 15 joueurs, un commerce vide longtemps gâche le jeu des autres [G8][G17] ; la méfiance du remplaçant garde une trace du meurtre.

#### 8.11 Les otages dans les commerces

- **« À terre ! »** : le bandit peut coucher gérant et clients (touche F) ; personne n'appelle tant qu'un bandit armé est là. Cette mécanique peut coexister avec le transport d'otages.
- **B. Otages** : un bandit retient une personne ; tant qu'il la tient, les policiers IA attendent dehors (dans Payday, un otage retarde l'assaut de 30 s, une seule fois [G35]) ; tuer l'otage met fin à cette protection [G35][G41].
- **Bouclier humain** : le bandit peut se déplacer en tenant un personnage devant lui ; les règles de protection, de tir, de comportement policier et de libération sont à concevoir.

**Recommandé avant le mélange : A.** (Retenu : A, partie 8 ter.) Rare dans le réel [Rr8][Rr11], beaucoup de règles et d'abus en jeu [G35][G56][G57][G58], et cohérent avec ta réponse pour la banque.

## 8 ter. Le mélange retenu pour les questions 8.9 à 8.11 (choix confié par le créateur, 06/11 au soir)

Le créateur, mot pour mot : « je pense que plusiuer possibilié peuvent etre opté elle sont toutes intéréssante a toi de trovué" un combo parfait, en comparant des jeux existant et en re iamginant un systeme révolutionaire des dérniers jeux sorti, ce que les joeur attends faut propsoé quelquechose de inovant ». Une recherche de plus, **[I n]** (relue par un agent neuf : 30 points, tous corrigés) : 13 jeux comparés, de 2012 à 2026 (GTA VI d'après ses présentations, Kingdom Come: Deliverance II, Payday 3, Ready or Not, Hitman Freelancer, Red Dead Redemption 2 et Red Dead Online, ARC Raiders, Where Winds Meet, Mafia: The Old Country…), avec les avis des joueurs ; liste à la fin.

### Ce que les joueurs attendent

1. **Des PNJ qui se souviennent**, à petite échelle : le gérant braqué reconnaît celui qui revient [I37] ; la police de GTA VI aussi [I3]. Chez nous, la mémoire des PNJ de la session ia-du-jeu (`TASKS/TIA-ia-du-jeu.md`, IA19) leur en donne la parole ; les règles ci-dessous en donnent les actes.
2. **Une police qui enquête** au lieu de tout savoir d'un coup [I37] : GTA VI montre ce que la police sait (vidéo, tenue, voiture, arme), et chaque indice peut s'effacer [I2][I4].
3. **Des conséquences à la mesure du crime** : un massacre doit coûter plus qu'un braquage [I40][I5].
4. **Comprendre pourquoi on est pris** : le reproche fait à Kingdom Come II, ce sont les PNJ « devins » qui accusent sans témoin visible [I12][I13].
5. **Des braquages qui ne se ressemblent pas** : chaque magasin de GTA VI se joue autrement [I1].
6. **Les otages ne valent que s'ils servent vraiment** : les développeurs de Payday 3 reconnaissent qu'ils servent peu [I18] ; des serveurs de jeu de rôle sur GTA refusent même les otages tenus par l'ordinateur [I34].
7. **Une IA qui parle, mais qui ne décide pas** : les joueurs veulent surtout que l'IA rende les PNJ plus vivants et attrape les tricheurs [I38] ; mais dans Where Winds Meet, des joueurs ont convaincu les PNJ à IA de leur donner la récompense sans faire la quête [I31][I32]. Le créateur a voulu des PNJ qui parlent par l'API Claude (session ia-du-jeu), avec sa règle « l'IA choisit les mots, les règles choisissent les actes » (`TASKS/TIA-ia-du-jeu.md`) : tout ce qui suit (riposte, marque, enregistreur) reste une règle écrite, et l'IA ne fait que dire les phrases du gérant.

### L'idée neuve : « le quartier se souvient, la police enquête »

Dans GTA VI, les indices d'un braquage nourrissent une police tenue par l'ordinateur [I1][I2]. **Chez nous, ils nourrissent 10 policiers humains** : chaque choix du bandit chez le commerçant (braquer, frapper, tuer, casser l'enregistreur) laisse ou efface des indices **visibles des deux côtés**, que les policiers exploitent pour le retrouver dans la rue, comme on reconnaît la cible parmi des suspects dans le mode Freelancer de Hitman [I21]. Le braquage devient une petite enquête entre joueurs, pas seulement une poursuite. Tout repose sur ce qui existe déjà : signalements, description, « ne correspond plus » quand on change de voiture ou de tenue, étiquette rouge à 50 m ou à 20 m (`GAME_DESIGN.md` §5 et §8). Avec 10 policiers pour 5 bandits, c'est ce qui donne le plus de jeu à la police.

### 8.9 Qui a une arme : un risque qui se lit avant d'entrer, et qui monte

- **Au départ, selon le type de commerce** (comme Mafia II, où l'armurier a un fusil à pompe et certains bars une carabine, mais pas les stations [G19]) : l'**armurier**, le **bar-tabac**, la **boutique de la station** et la **supérette ouverte la nuit**. Bar-tabac et supérette sont, en France, les petits commerces les plus visés par les braquages à l'arme à feu [Rr8] ; la station et la supérette de nuit sont les commerces ouverts la nuit (option C de la question 8.9). En vrai, les commerçants armés ne sont pas chiffrés et la gendarmerie le déconseille [Rr25][Rr26] : c'est un **choix de jeu**, pour que « parfois il sort une arme et tire » (mots du créateur) arrive là où l'on braque le plus. Les autres n'en ont pas au départ ; le pharmacien jamais.
- **Ça se lit avant d'entrer** : un **étui noir fixé derrière le comptoir**, visible depuis l'entrée, plein quand le gérant est armé, vide sinon ; un **autocollant « vidéoprotection »** sur la porte quand il y a une caméra. Des indices à lire, comme ceux de Hitman Freelancer [I21] ; GTA VI va dans ce sens (PNJ à arme cachée, magasins tous différents) [I1][I3]. On ne lie **pas** le danger à l'allure du gérant (âge, carrure, peau) : le jeu ne lie jamais l'apparence d'un personnage à un crime (`GAME_DESIGN.md` §13), et chaque commerce tire son modèle au hasard (fiche T06c, règle 7).
- **Ça monte** : un commerce braqué, ou dont le gérant a été tué, **s'arme** (s'il ne l'était pas : l'étui se remplit) et reste méfiant **1 h réelle** (+25 points de riposte), puis revient à son profil de départ. Sources : +25 points pendant 1 h (dps-shops [G45]) ; des gardes plus nombreux et plus attentifs après des crimes répétés (KCD2 [I10]) ; en vrai, la famille rouvre avec des caméras neuves et un comptoir reculé [Rr23]. « S'arme pendant 1 h » : hypothèse réglée à l'essai. Une chance de 0 reste 0 (le pharmacien ne s'arme jamais).
- **La menace doit être crédible** : l'arme pointée fait obéir ; l'arme vide fait riposter à coup sûr (GTA V [I8] ; déjà retenu, partie 8 bis).
- **Intimider va plus vite, mais s'entend** : un tir qui ne touche personne pendant le braquage **divise par deux le temps restant**, une fois par braquage. Dans GTA Online, crier ou tirer dans les rayons vide la caisse plus vite [I7] ; dans le script loffe, la peur monte en 25 s en visant, en 5 s en tirant [G50] ; « par deux » : hypothèse réglée à l'essai. Le prix : c'est un tir (2 points ou plus selon l'arme, et un signalement de coup de feu immédiat). Un tir qui touche le gérant est une attaque (il riposte ou fuit, A7).
- **Les chances de riposte ne changent pas** (partie 8 bis) : contre un bandit arme en main, il **tire s'il a une arme, sinon il frappe** ; contre un voleur sans arme, il frappe. Il ne tire jamais quand un autre que sa cible est sur la ligne de tir : un bandit ne peut pas s'en servir pour blesser un policier.
- **L'arme de l'étui** se vole (c'est un vol : on devient recherché) ; l'étui est vide quand le commerce est fermé ; l'arme prise revient 10 min plus tard (la durée de recharge des lieux).

### 8.10 Gérant tué : tuer n'est jamais silencieux ; une scène de crime, un enregistreur, puis un proche reprend

- **Tuer ne doit pas être le meilleur choix** (les guides de KCD2 conseillent de ne laisser aucun témoin [I10]) : frappé sans mourir, le gérant qui ne riposte pas **appuie sur son bouton** avant de fuir (comme les boutons d'alerte remis aux buralistes [Rr29]) ; un tir s'entend ; le corps est trouvé ; l'enregistreur parle s'il n'est pas cassé ; la violence rend « armé » (la police tire). **Accepté par la piste** (06/11 au soir, `TASKS/T04b-piste.md` A8) : `GERANT_TUE` vaut 20, comme braquer, au lieu de 10 : tuer coûte toujours plus (20, plus les coups ou les tirs) ; la description garde le motif « commerçant tué ».
- **Scène de crime, seulement quand le corps est trouvé** (par un civil, par un policier qui entre, ou au plus tard quand le corps est retiré, 180 s) : rideau baissé, ruban de police et fleurs devant la porte, fermé jusqu'à la fin de la recharge et **10 min au moins** (scripts [G45][G51] ; en vrai, rideau baissé et hommage les premiers jours [Rr21]). Avant, le commerce a seulement l'air vide. Puis **un proche reprend le commerce**, armé et méfiant 1 h (comme le frère qui reprend le magasin dans Red Dead Redemption 2, d'après des joueurs [I26], page vue seulement en résultat de recherche ; en vrai, les fils rouvrent avec plus de sécurité [Rr23]).
- **L'enregistreur de la caméra** (commerces à caméra : bar-tabac, pharmacie, station, grandes surfaces, armurerie ; dans le bureau) : une **caméra de l'entrée** note, sur les 5 dernières minutes, les voitures où un joueur monte ou descend dans son champ (ligne de vue vérifiée). Un policier qui le **consulte** sur place (E maintenu 3 s) envoie à la piste la voiture de chaque bandit filmé pendant un délit, si elle est plus récente que sa description (et sa tenue en version 1). Le bandit peut le **casser** (Maj + E maintenu 2 s, comme forcer) : c'est une attaque d'un objet du commerce, que le gérant voit ; comme effacer la vidéo dans GTA VI [I1][I2]. Le signalement immédiat de la caméra intérieure (`CAMERA_LIEU`) part toujours ; l'enregistreur ajoute ce qui demande d'aller sur place.
- **Le vrai dilemme** : un gérant **frappé** survit et reste un témoin (il voit tout dans son commerce, règle de la partie 8 bis ; même seul avec le joueur, le marchand de KCD2 sait qui l'a frappé [I12]) ; un gérant **tué** ne témoigne plus, mais tout ce qui précède reste.
- **La marque du boucher, en version 1** (marchands de KCD2 qui refusent le voleur reconnu [I10] ; Hostilité de Red Dead Online, qui rend un joueur agressif plus visible [I25] ; profil criminel attendu dans GTA VI [I5]) : la réponse A du créateur à la question 8.7 fait déjà sonner le commerçant qui reconnaît une **tenue signalée** ; si le signalement dit « commerçant tué », il **refuse aussi de le servir**. Rien de magique : il reconnaît la tenue diffusée, pas la personne (il ne sait pas qui est recherché, question 8.3 : A) ; changer de tenue l'évite ; le bandit voit sa tenue signalée (icône de la piste). Une première version faisait reconnaître le tueur partout, sans source : la relecture l'a écartée (`GAME_DESIGN.md` §5 : « jamais rien par magie »).

### 8.11 Otages, boucliers humains et foule qui réagit

- Le transport d'otages et les boucliers humains sont autorisés dans les commerces. « À terre ! » (touche F) reste une option pour coucher gérant et clients ; il peut retarder les témoins, sans supprimer l'alarme. Les témoins qui fuient appellent (`TEMOIN`), avec la voiture s'ils l'ont vue (`GAME_DESIGN.md` §5). Le braquage commence dès la menace, même si le bandit l'interrompt.

### Ce qu'on ne prend pas, et pourquoi

- **Le périmètre de police imposé** autour d'un commerce braqué (GTA VI [I1]) : nos policiers sont surtout des humains, et un policier « se balade librement : pas de mission imposée » (`GAME_DESIGN.md` §3).
- **Un danger lié à l'allure du gérant** (âge, carrure) : contraire aux règles de contenu (`GAME_DESIGN.md` §13) et au tirage au hasard des modèles (fiche T06c, règle 7).
- **Une mémoire cachée des PNJ** (KCD2) : jugée injuste par les joueurs [I13] ; tout ce que la police sait se voit.
- **Une IA qui décide des actes** (Where Winds Meet : bernée par les joueurs [I31][I32]) : chez nous, l'IA de la session ia-du-jeu ne fait que parler ; chaque acte du gérant vient des règles de cette étude.
- **Otages et bouclier humain** : mécaniques autorisées ; règles communes à harmoniser avec la banque, les civils et la police.

### Garde-fous

- **Tuer pour ne pas laisser de témoin** (conseil des guides de KCD2 [I10]) : le bouton du gérant frappé, le tir qui s'entend, le corps trouvé, l'enregistreur, la violence ; en version 1, la marque du boucher.
- **Pousser le gérant à se faire tuer par la police** (abus connu de Red Dead Redemption 2 [I24]) : le gérant ne riposte jamais contre un policier (règle des civils), ne tire pas quand un autre est sur la ligne et ne poursuit personne hors de son commerce.
- **Sentiment d'injustice** : l'étui, l'autocollant, la tenue signalée, l'enregistreur intact ou cassé, l'icône de téléphone : tout se voit des deux côtés ; un PNJ ne sait que ce qu'il a vu ou ce qu'un signalement a diffusé.
- **Fermer toute la ville sans risque** : une arme sortie sans vol ne ferme le commerce que 2 min après le départ du bandit armé (fiche T06c, A4).
- **Réseau à 15 joueurs** : deux booléens et deux heures de fin de plus par commerce ; la marque ne demande rien (description de la piste) ; le serveur décide de tout.

### Chiffres du mélange

| Chiffre | Valeur | Source |
|---|---|---|
| Armé au départ | Armurerie, bar-tabac, station ; supérette si elle est ouverte la nuit ; les autres non ; pharmacie jamais | Mafia II (armurier, bars) [G19] ; cibles réelles [Rr8] ; station : choix de jeu (ouverte la nuit) ; le réel le déconseille [Rr25][Rr26] |
| Arme de l'étui prise | Vol ; revient **10 min** plus tard ; étui vide quand c'est fermé | Durée de recharge des lieux (fiche T06a E9) |
| Méfiance après un braquage ou un meurtre | **1 h réelle** : +25 points de riposte, et armé | dps-shops [G45] ; « armé » : KCD2 [I10], réel [Rr23] ; hypothèse réglée à l'essai |
| Tir d'intimidation | Temps restant **× 0,5**, une fois par braquage | GTA Online [I7] ; loffe [G50] ; 0,5 : hypothèse réglée à l'essai |
| Gérant tué : fermeture | Fin de la recharge, **10 min au moins** ; puis un proche, armé et méfiant 1 h | [G45][G51] ; [I26] ; [Rr23] |
| Enregistreur : consulter | **E 3 s**, policier seulement, une fois par délit filmé | Hypothèse réglée à l'essai (entre ramasser, 1 s, et fouiller un corps, 4 s) |
| Enregistreur : mémoire et caméra de l'entrée | **5 min** ; **30 m** dans le cône, avec ligne de vue | Hypothèses réglées à l'essai |
| Enregistreur : casser | **Maj + E 2 s** | Même durée que forcer (`GAME_DESIGN.md` §4) |
| Marque du boucher (version 1) | Tant que la tenue signalée « correspond » ; alarme une fois par entrée ; refus de vente si « commerçant tué » | Question 8.7 (A) ; KCD2 [I10] ; Red Dead Online [I25] |
| Fermeture après une fuite sans vol | **2 min** après le départ du dernier bandit armé | Hypothèse réglée à l'essai (les 10 min des scripts [B43] valent pour un vol) |


## 8 quater. Mise d'accord du 07/11 : règles du QG et packs du créateur

**Les règles du QG du 07/11** (`GAME_DESIGN.md` §4 et §6 ; la règle la plus récente gagne) qui touchent les commerces :

| Règle du QG | Ce qui change ici | Fiche |
|---|---|---|
| **Plus de poches** : un sac à 6 emplacements, une pile par type | Les aliments vont dans un emplacement ; taille des piles proposée à l'argent-sac : 5 petits, 3 moyens (comme les soins : 5 pansements, 3 autoinjecteurs) | A1, A2, A3 |
| L'argent, ce sont des **billets** | « pièces » veut dire « argent » ; prix inchangés | — |
| **Soins** : pansement +15 en 2 s, autoinjecteur +35 en 3 s, trousse +60 en 8 s | La nourriture (+20, +50, +100 en 1,6 s) soignait plus vite et plus fort que les soins : **question 12**, répondue B (+10, +25, +50) ; les pansements ne sont plus une nourriture | A2, O7 |
| **La pharmacie, lieu de soins** (3 lieux, 9 h-20 h, caisse 100-200, rayon et réserve de soins, stock refait en 15 min, pas d'achat, la police ne s'y sert pas) | Le pharmacien et ses horaires aux commerces ; le lieu, ses points et ses soins à la fouille (E23) ; plus de pharmacie de garde la nuit | L6 |
| **Menacer l'employé** (8 m, 6 s, clé ou code ; alarme 3 s après si l'arme baisse, s'éloigne ou tire) | Élément nouveau A9 ; le coffre s'ouvre par la clé (avant : jamais par le braquage) ; **décision du créateur du 07/11, 14 h 40** : c'est un braquage, donc une violence (`BRAQUAGE_GERANT`), signalé seulement par un témoin ; blessé ou tué avant 6 s, l'employé ne donne rien | A9, A6, O2 |
| « L'employé ne peut pas être blessé » | **Tranché par le créateur le 07/11, 14 h 40 : « Vrai criminel gagne »** : le gérant, le caissier et le pharmacien se frappent, se blessent ou se tuent | A7, S9, P6 |
| **Dispositifs de surveillance** neutralisables (`Data/Dispositifs.csv`, fouille) | La caméra devient un dispositif du lieu, coupée au coffret pendant 15 min ; la colonne `camera` de `Data/Commerces.csv` est retirée (une seule source) ; l'enregistreur ne sert que si le lieu a une caméra | O8, O12 |
| Les employés sont des PNJ de version 1, « pas dans le prototype gris » | **Réponse du créateur du 07/11 : « B »** : le gérant est là dès la version grise (J2), comme le plan du 06/11 (`GAME_DESIGN.md` §4) | P1, A9 |

**Question 12 : nourriture et soins** (posée au créateur le 07/11) :

- **A. On garde les chiffres de la nourriture, mais on ne mange pas en combat** : manger est refusé pendant 10 s après un dégât reçu ou donné. Red Dead Online interdit de manger peu après un dégât reçu d'un joueur [N27] ; Rust coupe le soin lent au premier coup [N53] ; dans GTA Online, des joueurs demandent de remplacer les snacks par des trousses de soin, à cause du « snack en plein combat » (partie 3 ; [N1][N4][N5][N6][N8]) ; 10 s : hypothèse réglée à l'essai. La nourriture soigne au calme, les soins en combat.
- **B. On la rend plus faible que les soins** : +10, +25, +50 (la moitié ; hypothèse).
- **C. On ne change rien.**

**Recommandé : A.** Chacun garde sa place : les soins du QG, rares et rapides, pour le combat ; la nourriture, bon marché, pour se refaire entre deux coups.

**Réponse du créateur (07/11), mot pour mot : « B : plus faible »**, puis : « la nourriture ne soigne pas plus que les bandages et les médicaments, elle soigne moins, et je valide ça ». La nourriture soigne +10, +25, +50 (la moitié ; hypothèse réglée à l'essai), moins que le pansement (+15), l'autoinjecteur (+35) et la trousse (+60) ; on peut manger à tout moment.

**Les packs du créateur du 07/11** (utilisés seulement, sans chercher leur provenance ni lire leurs textes ou leurs liens) : `StorePropsCollection` (caisse, comptoirs, vitrines, rayons, frigos, caméras, écran, téléphone, environ 100 produits, paquets de cigarettes) et `Vendors_And_Customers` (gestes de caissier, de barman, de serveur, de cuisinier et de clients, sur le squelette du mannequin UE4 ; comptoir de caisse, comptoir de bar, tabourets, pizza, burger). Ce que la fiche en prend : P1, P2, P3, O1, O3, O7, O8, O11, O12 ; écartés : bière, vin, cigarette fumée, shaker, ivresse (question 8.5 : A). **Reciblage** des gestes sur Manny, méthode vérifiée dans les en-têtes 5.8 : IK Rig réglé tout seul (`UIKRigController` : `SetSkeletalMesh`, `ApplyAutoGeneratedRetargetDefinition`, `ApplyAutoFBIK`, `Engine/Plugins/Animation/IKRig/Source/IKRigEditor/Public/RigEditor/IKRigController.h` l.56-62, l.367, l.372), IK Retargeter aux chaînes et aux os alignés tout seuls (`UIKRetargeterController` : `SetIKRig`, `AutoMapChains`, `AutoAlignAllBones`, `RetargetEditor/IKRetargeterController.h` l.77, l.286, l.439), puis tout le lot par `UIKRetargetBatchOperation::RunBatchRetarget` (`RetargetEditor/IKRetargetBatchOperation.h` l.117-178, l.193-194 ; `DuplicateAndRetarget` est déprécié en 5.8, l.205) ; une seule fois pour toutes les sessions, comme la méthode des civils (`TASKS/TM2-methode-civils.md` l.59).

## 9. Sources

### [B] Voler dans un commerce


**GTA**

- **[B1]** gta.wiki, « Robberies » : https://gta.wiki/w/Robberies (V). 20 magasins, sac, reconnaissance, fermeture « un court moment », étoiles.
- **[B2]** Grand Theft Wiki, « Armed Robbery in GTA V » (version archivée du 28/11/2014) : https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V (V). 400 à 950 $, moyenne d'environ 600 $, reconnaissance pendant quelques jours, fusil à pompe.
- **[B3]** GTABase, « Store Robberies » (GTA Online) : https://www.gtabase.com/gta-online/jobs/store-robberies (V). 1 000 à 3 000 $, 2 étoiles, jusqu'à 5 étoiles sans changer de masque, 20 magasins.
- **[B4]** gta.wiki, « Shop Robbery » : https://gta.wiki/w/Shop_Robbery (V). Événement du 16/02/2023, 20 000 ou 25 000 $, 2 min, 20 min de recharge, 25 lieux.
- **[B5]** Steam, GTA V Legacy, « Gas Stations Not Appearing/Reopening », 17/07/2017 : https://steamcommunity.com/app/271590/discussions/0/1457328927848775015 (V). Avis : magasins encore fermés après 15 à 20 min ; il faut s'éloigner ou changer de session.
- **[B6]** Steam, GTA V Legacy, « Can't pull out guns in stores? », 10/04/2016 : https://steamcommunity.com/app/271590/discussions/0/365163686076191020 (V). Avis : environ 300 $ par boutique « si on a de la chance » ; magasin fermé un moment en ligne ; tirer sur les commerçants est parfois agréable.
- **[B7]** Steam, GTA V Legacy, 20/05/2015 : https://steamcommunity.com/app/271590/discussions/0/613958868354572773 (V). Avis : attendre 15 à 20 min (en ligne) ; magasins parfois fermés au hasard en solo.
- **[B8]** Dexerto, 08/02/2023 : https://www.dexerto.com/gta/gta-online-in-game-robbery-clever-shop-owner-2055846/ (V). Avis (Reddit) : le caissier embusqué au fusil à pompe derrière la porte de la réserve a amusé et impressionné les joueurs.
- **[B9]** gta.wiki, « The Fleeca Job » : https://gta.wiki/w/The_Fleeca_Job (V). 201 250 $ en normal, 251 563 $ en difficile.
- **[B10]** gta.wiki, « The Pacific Standard Job » : https://gta.wiki/w/The_Pacific_Standard_Job (V). 1 500 000 $ en normal, 1 875 000 $ en difficile.
- **[B11]** gta.wiki, « The Jewel Store Job » : https://gta.wiki/w/The_Jewel_Store_Job (V). Butin brut 4 946 153 $ ; part de Michael 1 223 073 $.
- **[B12]** GTABase, « Robberies » (Vice City) : https://www.gtabase.com/gta-vice-city/side-missions/robberies (V). 15 magasins, paliers jusqu'à 1 000 $, alarme si on baisse l'arme.
- **[B13]** gta.wiki, « Burglary » (San Andreas) : https://gta.wiki/w/Burglary (V). De 20:00 à 06:00, jauge de bruit, 10 s avant 3 étoiles.
- **[B14]** GTA Intel, 29/08/2026 : https://gtaintel.com/news/gta-6-heists-robberies-explained (V). GTA VI : le commerçant résiste, la police se souvient de la voiture, des vêtements et du visage, receleur.
- **[B15]** GTABase, « GTA 6 will let you rob almost any store », 21/09/2026 : https://www.gtabase.com/articles/gta-6/gta-6-will-let-you-rob-almost-any-store (V). « Quelques milliers de $ » au plus, coffres à combinaison, intervention des employés. Article de fans avant la sortie.
- **[B61]** SegmentNext, magasins de GTA V : https://segmentnext.com/gta-5-stores-heists-and-robbery-guide-how-to (R). 19 magasins, 880 $ au LTD de Grove Street.

**Red Dead**

- **[B16]** RDR2.org, guide des braquages : https://www.rdr2.org/guides/story-mode/red-dead-redemption-2-robbery-guide/ (V). Avis du guide : « attempt it only if you're truly strapped for cash » ; tuer en silence rapporte le plus.
- **[B17]** PrimeWikis, braquages de boutiques de RDR2 : https://primewikis.com/guides/rdr2-shop-robberies-guide/ (V). 50 $ (Valentine, Strawberry) ; si on tue, la prime dépasse le gain.
- **[B18]** Steam, RDR2, 21/05/2023 : https://steamcommunity.com/app/1174180/discussions/0/3823038052310824627 (V). Avis : prime de 1,50 $ ; une caisse coûte -0,01 d'honneur ; difficile d'échapper à la loi.
- **[B19]** Steam, RDR2, « Bandit Challenge 3 », 30/01/2025 : https://steamcommunity.com/app/1174180/discussions/0/601894977920875861 (V). Avis : un PNJ prévient toujours la loi ; poignarder le commis évite l'alarme dans certaines villes.
- **[B20]** RDR2.org, « Wanted System » : https://www.rdr2.org/wiki/wanted-system/ (V). Œil blanc ou rouge, intimidation du témoin, prime au bureau de poste, 12 h avant les chasseurs de primes.
- **[B21]** Gamepressure, « Wanted System » de RDR2 : https://www.gamepressure.com/red-dead-redemption-2/wanted-system/z2b7e4 (V). Le témoin s'enfuit prévenir la loi ; on l'arrête par coup de semonce, lasso ou en le tuant.
- **[B22]** GameFAQs, RDR2, Valentine : https://gamefaqs.gamespot.com/boards/200179-red-dead-redemption-2/77153430 (R). Avis : coffre « peut-être 40 $ », « 20 $ de plus ».
- **[B23]** GameRevolution, magasins fermés de RDR2 : https://www.gamerevolution.com/guides/450569-red-dead-redemption-2-closed-stores-skip (R). Fermés à clé la nuit.
- **[B24]** Games Learning Society : https://www.gameslearningsociety.org/wiki/how-do-you-rob-the-illegal-business-in-valentine-rdr2/ (R, source peu fiable). Arrière-boutique : « quelques centaines de $ ».

**Payday**

- **[B25]** Steam, guide « The Beginner's Guide to Stealth Mechanics » (mise à jour 67, mai 2015) : https://steamcommunity.com/sharedfiles/filedetails/?id=198446139 (V). Civils debout après 30 à 60 s, brouilleur de 20 s qui bloque les appels mais pas les alarmes câblées, 4 bipeurs au plus.
- **[B26]** Steam, Payday 2, 08/01/2022 : https://steamcommunity.com/app/218620/discussions/8/3194740972122479808/ (V). Avis : un coup de feu toutes les 60 s, 5 s pour réagir, 20 s = le civil n'écoute plus ; « Stockholm Syndrome » indispensable.
- **[B27]** Steam, Payday 2, « What exactly triggers a stealth fail? », 19/11/2019 : https://steamcommunity.com/app/218620/discussions/8/3356799628321119468/ (V). Avis : icône de téléphone pendant l'appel ; un brouilleur qui sauve la fin de partie est jugé déséquilibré.
- **[B28]** Payday Wiki, « Four Stores » : https://payday.fandom.com/wiki/Four_Stores (R). 15 000 $ dans 4 magasins ; gros coffres presque vides.
- **[B29]** Payday Wiki, « Stealth » : https://payday.fandom.com/wiki/Stealth (R). Civils : bouton d'alarme, téléphone ou fuite hors de la carte.
- **[B30]** Steamah, mécaniques d'infiltration de Payday 3 : https://steamah.com/payday-3-stealth-mechanics-guide/ (V). Sac inspecté 6 s au plus, clavier bloqué 10 ou 20 s.
- **[B31]** NAGuide, Payday 3 : https://naguide.com/?p=95719 (R). Un civil appelle la police même si on cache la faute.

**Roblox**

- **[B32]** Jailbreak Wiki (station-service) : https://jailbreak.fandom.com/wiki/File:GasStationATM.png (R). 750, 900 (VIP) ou 1 500 (gros sac) ; police prévenue dès le début.
- **[B33]** Jailbreak Wiki, « Robberies & Heists » : https://jailbreak.fandom.com/wiki/Robberies_%26_Heists (R). Petits commerces hors de la file des 4 braquages ; « reviens plus tard ».
- **[B34]** TheTopTens, pires lieux de braquage de Jailbreak : https://www.thetoptens.com/roblox/worst-heist-locations-roblox-jailbreak/ (R). Avis : station-service et Donut Shop classés parmi les moins bons.
- **[B35]** robloxjailbreakrobberytimes.pages.dev : https://robloxjailbreakrobberytimes.pages.dev (R, source peu fiable). Avis : petits commerces = « argent de consolation », recharges très courtes.
- **[B36]** Jailbreak Wiki, journal des mises à jour : https://jailbreak.fandom.com/wiki/Update_Log (R). Épicerie ajoutée en juin 2026, selon des sites secondaires.

**FiveM et autres serveurs**

- **[B37]** qb-storerobbery, `config.lua` : https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/config.lua (V). 30 min de recharge, 2 policiers, 10 % de post-it, 32 caisses, 19 coffres.
- **[B38]** qb-storerobbery, `server.lua` : https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/server.lua (V). 1 à 3 sacs de 250 à 450 ; Rolex 10 % ; coffre de nouveau disponible après 40 à 80 min.
- **[B39]** qb-storerobbery, `client.lua` : https://raw.githubusercontent.com/qbcore-framework/qb-storerobbery/main/client.lua (V). Crochetage de 25 s, appel immédiat, 5 min avant un nouvel appel.
- **[B40]** Documentation QBCore, qb-storerobbery : https://qbcore.org/docs/qbcore-resources/qb-storerobbery (V).
- **[B41]** esx_holdup, `config.lua` : https://raw.githubusercontent.com/esx-framework/esx_holdup/main/config.lua (V). 9 magasins, 3 000 à 50 000, 200 à 350 s, 2 policiers, 1 800 s de recharge.
- **[B42]** Risk Scripts, « Market Robbery » : https://risk-scripts.gitbook.io/risk-scripts/scripts/market-robbery (V). 10 min de recharge, 15 min de vol, 1 policier, 21 lieux, 3 vols simultanés au plus.
- **[B43]** loaf-scripts (gist de config) : https://gist.github.com/loaf-scripts/6cd23b74b34a8a60897b3c2f87905f86 (V). Recharge de 5 min, caissier revenu après 10 min, coffre de 5 000 à 7 500 disponible après 30 min, photo de vidéosurveillance.
- **[B44]** Forum cfx.re, « loffe_robbery », page 8 (10/2019 à 09/2020) : https://forum.cfx.re/t/release-esx-loffe-robbery/668033?page=8 (V). Avis : bogues, argent versé en triple, l'auteur déconseille son script ; 500 à 3 000 et 30 min dans la config d'un utilisateur.
- **[B45]** qb-bankrobbery, `sv_config.lua` : https://raw.githubusercontent.com/qbcore-framework/qb-bankrobbery/main/sv_config.lua (V). Récompenses en objets : Pacific, 4 à 8 lingots par casier.
- **[B46]** Olympus Entertainment Wiki, « Gas Station » (Arma 3, Altis Life) : https://wiki.olympus-entertainment.com/wiki/Gas_Station (R). 35 000 + 10 000 par policier, plafond 85 000, 4 min, distributeurs bloqués 5 min, aucun policier exigé.
- **[B47]** Olympus Entertainment Wiki, « Federal Reserve » : https://wiki.olympus-entertainment.com/wiki/Federal_Reserve (R). 50 min de recharge.

**Skyrim, Kingdom Come**

- **[B48]** UESP, « Skyrim:Crime » : https://en.uesp.net/wiki/Skyrim:Crime (V). Vol = moitié de la valeur, crochetage 5, intrusion 5 avec 30 s, vol à la tire 25.
- **[B49]** UESP, « Skyrim:Merchants » : https://en.uesp.net/wiki/Skyrim:Merchants (V). Or des marchands, remise à zéro toutes les 48 h, ouverture de 8 h à 20 h.
- **[B50]** The Escapist, « Skyrim bucket robbery is a testament to player creativity » (mise à jour 13/04/2021) : https://www.escapistmagazine.com/skyrim-bucket-robbery-is-a-testament-to-player-creativity/ (V). Avis : le seau sur la tête du marchand montre l'inventivité des joueurs ; ce n'est pas vraiment de la triche.
- **[B51]** GamesRadar, ancien responsable de Skyrim et le seau : https://www.gamesradar.com/games/the-elder-scrolls/ex-skyrim-lead-says-bethesda-never-even-tried-to-put-a-bucket-on-anyones-head-during-development-setting-players-up-for-one-of-the-most-iconic-exploits-in-rpg-history (R). Astuce non prévue par les développeurs.
- **[B52]** GamerGuides, KCD, « Stealing » : https://www.gamerguides.com/kingdom-come-deliverance/guide/introduction/useful-gameplay-tips/stealing (V). Objets volés marqués, fouilles, receleurs, quelques jours d'attente.
- **[B53]** Steam, KCD2 : https://steamcommunity.com/app/1771300/discussions/0/601896014188651543 (R ; page protégée par une vérification d'âge, fil exact non confirmé). Avis : boutique vidée la nuit sans témoin, puis plus de 10 000 d'amendes ; avis partagés sur l'équité du système.

**Mafia, Watch Dogs, Saints Row, Thief Simulator**

- **[B54]** Cyberly, astuces de Mafia II Definitive Edition : https://www.cyberly.org/game-cheats/pc/mafia-ii-definitive-edition.html (V). Montants par type de commerce ; fermé jusqu'à la fin du chapitre.
- **[B55]** Gamepressure, « Police » de Mafia II : https://www.gamepressure.com/mafiaii/police/z2265e (V). Les flics arrivent vite ; 4 niveaux de recherche ; pot-de-vin de « plusieurs centaines de $ ».
- **[B56]** Steam, Mafia III, 27/09/2016 : https://steamcommunity.com/app/360430/discussions/0/343787283769459991 (V). Avis : les témoins appellent depuis une cabine ou courent vers un policier ; on peut les neutraliser.
- **[B57]** WhatCulture, « Mafia 3: 8 Big Things It Got Wrong », point 2 : https://whatculture.com/gaming/mafia-3-8-big-things-it-got-wrong?page=7 (V). Avis : le témoin met trop de temps, la police est inutile.
- **[B62]** Prima Games, Mafia III, services des alliés : https://primagames.com/eguides/mafia-iii-eguide/basics/associates-services (R). Un service empêche les appels des témoins d'aboutir.
- **[B58]** Gamepressure, Watch Dogs, magasins, bars et restaurants : https://gamepressure.com/watchdogs/stores-bars-and-restaurants/z263de (V). Environ 1 000 $ ; un client peut appeler la police ; on peut l'assommer ou brouiller l'appel.
- **[B59]** Saints Row Wiki, « Hold Ups » : https://saintsrow.wiki/wiki/Hold_Ups (R). Viser jusqu'à ce que le commerçant lève les mains ; s'il les baisse, l'alarme sonne et 2 niveaux de recherche.
- **[B60]** Steam, page de Thief Simulator 2 : https://store.steampowered.com/app/1332720/Thief_Simulator_2/ (V). Sorti le 04/10/2023 ; maisons, banque, restaurants ; 84 % d'avis positifs sur 2 568.

### [N] La nourriture


Chaque source est paraphrasée ; au plus une courte citation par source.

- **[N1]** GTA Wiki, « Snacks » : https://gta.wiki/w/Snacks — [V] prix GTA V et Online ; achat ou vol à l'étalage ; menu d'interaction, menu des armes depuis The Criminal Enterprises ; plus rapide en voiture ; sodas de distributeur 1 $ non stockables ; stock rempli au lancement des missions (Bottom Dollar Bounties) ; cigarettes = légère perte de santé.
- **[N2]** GTA Wiki, « Meteorite Bar » : https://gta.wiki/w/Meteorite_Bar — [V] rend « une grande quantité » de santé ; 24/7, LTD, Rob's Liquor ; gratuit à l'Agence et chez l'assistante des bureaux.
- **[N3]** GTA Wiki, « P's & Q's » : https://gta.wiki/w/P%27s_%26_Q%27s — [V] « petit regain » de santé ; 1 $ (solo), 2 $ (Online).
- **[N4]** Steam, fil GTA V du 03/05/2015 : https://steamcommunity.com/app/271590/discussions/0/613956964596490558 — [V] un joueur : environ 1/20 de la santé par snack ; un autre : 3 ou 4 snacks pour remplir ; manger en voiture sans délai, à couvert instantané ; un joueur : « Replace snacks with healthkits, its such a dumb system ».
- **[N5]** MeinMMO, 03/09/2021, « GTA Online: Player eats his way through gunfight to survive » : https://mein-mmo.de/en/gta-online-player-eats-his-way-through-gunfight-to-survive,718483 — [V] 23 P's & Q's, 15 EgoChaser, 5 Meteorite, 10 eCola ; animation seulement à l'arrêt ou en marchant ; réactions amusées et admiratives.
- **[N6]** MeinMMO, « GTA Online: How quickly you can now equip armor and eat snacks » : https://mein-mmo.de/en/gta-online-how-quickly-you-can-now-equip-armor-and-eat-snacks,857982 — [V] mise à jour du 26/07/2022 : snack et gilet depuis le menu des armes.
- **[N7]** Push Square, 13/06/2023 : https://www.pushsquare.com/guides/gta-online-how-to-replenish-health-with-snacks — [V] snacks gratuits à l'Atelier auto et à l'Agence ; menu des armes en combat.
- **[N8]** GTAForums, « can you stoke up your inventory with more snacks? » : https://gtaforums.com/topic/760587-can-you-stoke-up-your-inventory-with-more-snacks/ — [E] plafonds 30/15/5/10 (page refusée, 403).
- **[N9]** HubPages, « GTA Online: Solo Survival » : https://discover.hubpages.com/games-hobbies/GTA-Online-Solo-Survival — [E] 5 %, 10 %, 20-25 %, 15 % (page refusée, 403).
- **[N10]** GTAForums, « Do all snacks regenerate health? » : https://gtaforums.com/topic/787754-do-all-snacks-regenerate-health/ — [E] EgoChaser +20, Meteorite +50 (page refusée, 403 ; contredit [9]).
- **[N11]** GTABase, « Store Robberies » (GTA Online) : https://www.gtabase.com/gta-online/jobs/store-robberies — [V] 1 000 à 3 000 $ par braquage, jusqu'à 500 $ de plus au 2e tiroir ; deux étoiles de recherche ensuite.
- **[N12]** Grand Theft Wiki, « Armed Robbery in GTA V » : https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V — [V] 400 à 950 $ par supérette (solo) ; 120-240 $ en cas d'échec.
- **[N13]** PlayerAssist, « GTA 5 Vending Machine Locations » : https://playerassist.com/gta-5-vending-machine-locations — [V] soda = santé pleine ; 10 boissons par distributeur ; 50 % dans les anciens GTA.
- **[N14]** PlayerAssist, « How to Restore Health in GTA 5 » : https://playerassist.com/?p=363775 — [V] remontée seule jusqu'à 50 % ; soda 1 $ bu sur place ; ambulance, sommeil.
- **[N15]** Grand Theft Wiki, « Statistics » : https://www.grandtheftwiki.com/Statistics — [V] faim après 48 h ; -2,5 % de gras par heure ; gras 0-3 % par repas ; vomir vers 9 à 12 gros repas ; 11 h sans service.
- **[N16]** Grand Theft Wiki, « Restaurants in GTA San Andreas » : https://www.grandtheftwiki.com/Restaurants_in_GTA_San_Andreas — [V] prix et gras des menus ; vomit au 12e repas ; 11 repas au plus en 6 h.
- **[N17]** Grand Theft Wiki, « Eating » : https://www.grandtheftwiki.com/Eating — [V] Vice City : santé à 100, 1 $ par point ; San Andreas : manger au moins tous les trois jours ; nourriture devenue la principale source de santé (extrait).
- **[N18]** GTA Wiki, « Vendors » : https://gta.wiki/w/Vendors — [V] SA 1 $, ~50 % ; IV 5 $ (hot-dogs, noix), 1 $ (kiosques) ; Chinatown Wars 5 $/3 $, moitié de la santé ; V : chariots inutilisables.
- **[N19]** Grand Theft Wiki, « Vending Machines » : https://www.grandtheftwiki.com/Vending_Machines — [V] SA 1 $, ~50 % ; IV 1 $, « une partie » de la santé.
- **[N20]** Grand Theft Wiki, « Burger Shot » : https://www.grandtheftwiki.com/Burger_Shot — [V] GTA IV : seul le « Bleeder » s'achète, 1 $, santé complète.
- **[N21]** WhatCulture, Jack Pooley, 29/10/2018, critique de RDR2 : https://whatculture.com/gaming/red-dead-redemption-2-review-7-ups-3-downs?page=4 — [V] le système de cœurs ajoute de la gestion inutile ; moins pénible que manger dans San Andreas.
- **[N22]** TheGTAPlace, forum, 19/03/2015 : https://thegtaplace.com/forums/topic/29010-gta5-oh/ — [V] une partie du public s'est opposée à l'obligation de manger ; retirée dans IV et V.
- **[N23]** Kotaku, 26/08/2026, « Rockstar confirms GTA 6 is bringing back San Andreas weight system » : https://kotaku.com/rockstar-confirms-gta-6-is-bringing-back-san-andreas-weight-system-2000728481 — [V] trop manger fait grossir ; rien sur la faim ni le soin.
- **[N24]** Notebookcheck, 26/08/2026 : https://www.notebookcheck.net/GTA-6-preview-reveals-gameplay-mechanics-diet-muscle-fatigue-and-more.1379858.0.html — [V] d'après l'interview de Rob Nelson (Rockstar North) à Dazed : la nourriture change le poids ; rien sur la faim ni le soin.
- **[N25]** RDR2.org, guide des cœurs : https://www.rdr2.org/guides/red-dead-redemption-2-cores-guide/ — [V] 90 minutes réelles de plein à vide ; provisions = cœurs, toniques = barres.
- **[N26]** GTABase, « Getting Started in Red Dead Online », 19/05/2019 : https://www.gtabase.com/red-dead-redemption-2/online/getting-started-in-red-dead-online-character-health-general-tips — [V] provisions dans la sacoche ; meilleure nourriture = plus de cœur ; magasins généraux et catalogue.
- **[N27]** GTABase, notes de la mise à jour 1.15 de RDR2 (13/12/2019) : https://www.gtabase.com/news/red-dead-redemption-2/title-updates/rdr2-title-update-1-15-patch-notes-red-dead-online-moonshiners — [V] nourriture et toniques interdits sous Dead Eye, en feu, ou peu après un dégât reçu d'un joueur ; fin du saut qui coupait l'animation.
- **[N28]** MeinMMO, 02/12/2018, « In Red Dead Online, baked beans are worth more than gold rings » : https://mein-mmo.de/en/in-red-dead-online-baked-beans-are-worth-more-than-gold-rings,294950 — [V] haricots 1,20 $, haricots rouges 1,50 $, missions ~2 $ ; plaintes des joueurs.
- **[N29]** GamersDecide, « RDO best food » : https://gamersdecide.com/articles/rdo-best-food — [E] haricots = moitié du cœur de santé et d'endurance ; on ne réapparaît pas avec des cœurs pleins.
- **[N30]** ExpertBeacon, « Does Arthur Morgan's Weight Really Matter » : https://expertbeacon.com/does-arthurs-weight-matter/ — [E] effets du poids en pourcentages contradictoires avec d'autres sites (page refusée).
- **[N31]** Wikipédia (anglais), « Sleeping Dogs (video game) » : https://en.wikipedia.org/wiki/Sleeping_Dogs_(video_game) — [V] santé rendue en commandant à manger ou à boire aux stands et distributeurs, avec bonus (régénération, dégâts).
- **[N32]** Before I Play, « Sleeping Dogs » : https://beforeiplay.com/index.php?title=Sleeping_Dogs — [V] nourriture → régénération, thé → résistance, massage → réputation, boisson énergisante → dégâts ; bonus « très utiles » après le premier niveau de réputation.
- **[N33]** Prima Games, guide Sleeping Dogs : https://primagames.com/eguides/sleeping-dogs-eguide/essentials/how-to-play/staying-healthy-staying-strong — [E] manger rend toute la santé et une régénération pleine pendant un temps limité ; le héros remonte seul à la moitié (page refusée, 403).
- **[N34]** Gamepressure, Yakuza 6, « Hunger and character development » : https://www.gamepressure.com/yakuza-6/hunger-and-character-development/z2ac95 — [V] jauge plafonnée à 100, baisse après les combats ; repas = XP ; plats à emporter = santé.
- **[N35]** Game8, Like a Dragon: Infinite Wealth, Sushi Zanmai : https://game8.co/games/Like-a-Dragon-Infinite-Wealth/archives/442187 — [V] 3 190 à 5 808 yens, +470 à +650 PV.
- **[N36]** Saints Row Wiki, « Health » (et pages liées) : https://saintsrow.wiki/wiki/Health — [E] SR1/SR2 : nourriture = soin immédiat, inventaire de 4 objets, interrompu par le tir ou le sprint ; SR3 : case remplacée par les armes de jet (page refusée, 403).
- **[N37]** Mafia Wiki, « Sandwich » : https://mafia.wiki.gg/wiki/Sandwich — [V] le sandwich rend de la santé ; diners, restaurants, frigos des planques.
- **[N38]** Giant Bomb, « Mafia II » : https://giantbomb.com/wiki/Games/Mafia_II — [E] la santé ne remonte seule que d'une partie après le dernier coup (page refusée, 403).
- **[N39]** Fextralife, Cyberpunk 2077, « Combat » : https://cyberpunk2077.wiki.fextralife.com/Combat — [V] hors combat, remontée jusqu'à 60 % ; « Nourishment » double cette remontée ; nourriture = santé, boissons = endurance ; effets non cumulables ; depuis l'inventaire seulement.
- **[N40]** Fextralife, Cyberpunk 2077, « Food » : https://cyberpunk2077.wiki.fextralife.com/Food — [V] page incomplète : +5 % de santé max, 0,5 %/s hors combat.
- **[N41]** SegmentNext, « Cyberpunk 2077 Damage Types & Status Effects » : https://segmentnext.com/cyberpunk-2077-damage-types — [E] boisson : +10 % d'endurance max, +50 % de remontée, 450 s.
- **[N42]** CD Projekt Red, notes de la mise à jour 2.0 : https://www.cyberpunk.net/en/news/49060/update-2-0 — [V] trousses de soin et grenades à charges qui se rechargent ; rien sur la nourriture.
- **[N43]** Forum GOG, 22/01/2021 : https://gog.com/forum/cyberpunk_2077/items_crafting_item_management_suggestions — [V] un joueur veut retirer la plupart des aliments : « I never used one on hard. Not once. »
- **[N44]** Steam, fil Cyberpunk sur les boutiques : https://steamcommunity.com/app/1091500/discussions/0/3111392579682557870 — [E] vendeurs de nourriture jugés inutiles (page non ouverte).
- **[N45]** Twinfinite, « Watch Dogs Legion: how to heal » : https://twinfinite.net/guides/watch-dogs-legion-heal-health/ — [E] la santé remonte seule.
- **[N46]** Sea of Thieves Wiki, « Food » : https://seaofthieves.wiki.gg/wiki/Food — [V] valeurs de soin, bouchées, 5 fruits au plus, correctifs sur le sprint ; nourriture ramassée, pas achetée.
- **[N47]** Dexerto, summit1g et le PvP de Sea of Thieves (20/10/2019) : https://www.dexerto.com/sea-of-thieves/summit1g-blasts-sea-of-thieves-devs-with-pv-p-rant-1165310 — [V] il demande de revoir les « matériaux de soin », jugés trop forts pour les gros équipages.
- **[N48]** Minecraft Wiki, « Golden Apple » : https://minecraft.wiki/w/Golden_Apple — [V] 1,6 s pour manger, Absorption 2 min, Régénération II 5 s, piles de 64.
- **[N49]** (non utilisée : page Bed Wars d'un autre jeu ; prix Hypixel NT)
- **[N50]** Inverse, 17/05/2018, « Fortnite Apples… Why They're a Game-Changer » : https://inverse.com/article/44940-where-to-find-fortnite-apples-and-why-they-re-a-game-changer — [V] +5 de santé jusqu'à 100 ; bandage +15 plafonné à 75 ; pommes sans place dans l'inventaire.
- **[N51]** Steam, fil DayZ du 09/03/2023 : https://steamcommunity.com/app/221100/discussions/0/3780247517056041827 — [V] plainte « absolute trash » contre la faim et la soif ; réponses pour et contre.
- **[N52]** Steam, fil DayZ de 11/2020 : https://steamcommunity.com/app/221100/discussions/0/2969524117997214830 — [V] « on meurt de faim en un jour » contre « rester rassasié est facile ».
- **[N53]** Corrosion Hour, « How to Get Food in Rust » (mise à jour 06/03/2025) : https://www.corrosionhour.com/how-to-get-food-in-rust/ — [V] faim > 100 = régénération ; eau soigne jusqu'à la moitié ; tout dégât coupe le soin lent ; avantage en PvP.
- **[N54]** Facepunch, Devblog 107 (21/04/2016) : https://rust.facepunch.com/news/devblog-107 — [V] calories et eau max divisées par deux ; l'eau ne soigne plus au-delà de 40 PV.
- **[N55]** Fextralife, Fallout 4, « Afflictions » : https://fallout4.wiki.fextralife.com/Afflictions — [V] paliers de faim et de soif avec leurs pénalités ; soin bien plus lent en Survie.
- **[N56]** Nexus Mods, forum « A few questions about Survival Mode » : https://forums.nexusmods.com/topic/4071860-a-few-questions-about-survival-mode — [E] mode jugé « fun-killer » par un joueur ; mods pour couper les pénalités (page refusée, 403).
- **[N57]** Shacknews, 21/12/2018, « How to get the Well Fed buff in The Long Dark » : https://shacknews.com/article/109145/how-to-get-the-well-fed-buff-in-the-long-dark — [V] +5 kg de charge, 72 h sans être affamé, perdu à zéro calorie.
- **[N58]** The Long Dark Wiki, « Hunger » : https://thelongdark.fandom.com/wiki/Hunger — [E] 2 500 calories max ; -1 % d'état par heure affamé ; « méthode de la famine » (page refusée, 402).

### [R] Horaires, commerçants, réel en France


Paraphrases courtes ; au plus une citation de moins de 15 mots par source. « API » = texte lu par l'API MediaWiki du wiki (même contenu que la page).


**Jeux**

- **[R1]** Red Dead Wiki (Fandom), « General Store » : https://reddead.fandom.com/wiki/General_Store (lu par l'API : https://reddead.fandom.com/api.php?action=parse&page=General_Store&prop=wikitext&format=json). RDR2 : 8 magasins, 6 h–minuit, remise d'honneur 50 % ; Red Dead Online : 24 h/24, inaccessibles si recherché, refus temporaire après violences. **V**
- **[R2]** RDR2.org, « Wanted System » : https://www.rdr2.org/wiki/wanted-system/. Témoins œil blanc/rouge, intimidation, masque, même tenue = identifié, bouclage après 12 délits en 60 min (≈ 6 h de jeu, boutiques fermées). **V**
- **[R3]** RDR2.org, « Robbery guide » : https://www.rdr2.org/guides/story-mode/red-dead-redemption-2-robbery-guide/. Ouvrir la caisse sous la menace, tuer en silence, vol des rayons vite signalé. **V**
- **[R4]** GameRevolution, « Red Dead Redemption 2 Closed Stores » : https://www.gamerevolution.com/guides/450569-red-dead-redemption-2-closed-stores-skip. Astuce Reddit (avancer le temps) ; horloge sur l'icône des vendeurs. **E** (403)
- **[R5]** Steam, RDR2, fil « Bandit Challenge 3 » : https://steamcommunity.com/app/1174180/discussions/0/601894977920875861. Braquer à l'ouverture, changer de ville, masque. **V**
- **[R6]** GTA Wiki (Fandom), « Robberies » : https://gta.fandom.com/wiki/Robberies (API). Sac de 1 000–3 000 $, jauge d'intimidation, arme du commerçant, étoiles, fermeture temporaire, reconnaissance au retour. **V**
- **[R7]** GTABase, « Store Robberies » : https://www.gtabase.com/gta-online/jobs/store-robberies. 20 magasins, 1 000–3 000 $ + jusqu'à 500 $, civils qui s'interposent. **V**
- **[R8]** Payday Wiki, « Four Stores » : https://payday.fandom.com/wiki/Four_Stores (API). Supérette à un employé et « peu ou pas de clients », pauses cigarette des vigiles, 15 000 $. **V**
- **[R9]** Payday Wiki, « Civilians » : https://payday.fandom.com/wiki/Civilians (API). Bouton d'alarme, téléphone, fuite ; attachés en 2 s, ils ne peuvent plus appeler. **V**
- **[R10]** Watch Dogs Wiki, « Civilians » : https://watchdogs.fandom.com/wiki/Civilians (API). Appel au 911, triangle d'alerte, reconnaissance par les infos, comportements de WD2. **V**
- **[R11]** Watch Dogs Wiki, « Jam Communications » : https://watchdogs.fandom.com/wiki/Jam_Communications (API). Brouillage des téléphones et des recherches de police. **V**
- **[R12]** Mafia Wiki, « Empire Bay Police Department » : https://mafiagame.fandom.com/wiki/Empire_Bay_Police_Department (API). Retour dans un magasin braqué = recherché ; changer de vêtements ou soudoyer par téléphone ; signalement diffusé. **V**
- **[R13]** Mafia Wiki, « New Bordeaux Police Department » : https://mafiagame.fandom.com/wiki/New_Bordeaux_Police_Department (API). Appels des citoyens, zone de recherche, coupure du téléphone. **V**
- **[R14]** Giant Bomb, « Mafia II » : https://giantbomb.com/wiki/Games/Mafia_II. Ruban de police et description des vêtements donnée par le commerçant. **E**
- **[R15]** UESP, « Skyrim:Merchants » : https://en.uesp.net/wiki/Skyrim:Merchants. « Most merchants are open from around 8am to 8pm » ; aubergistes à toute heure ; hommes de main après vols. **V**
- **[R16]** Elder Scrolls Wiki, « Radiant A.I. » : https://elderscrolls.fandom.com/wiki/Radiant_A.I. (API). Routines quotidiennes, représailles après un crime. **V**
- **[R17]** UESP, « Skyrim:Crime » : https://en.uesp.net/wiki/Skyrim:Crime (API). Intrusion : avertissement puis prime après 30 s ; objets volés refusés par les marchands. **V**
- **[R18]** Nexus Mods, mods de marchands : https://www.nexusmods.com/skyrim/mods/21143 et https://www.nexusmods.com/skyrim/mods/81073. Horaires 8 h–20 h ou boutique toujours ouverte. **E**
- **[R19]** UESP, « Oblivion:Rohssan » : https://en.uesp.net/wiki/Oblivion:Rohssan (API). Journée complète d'une commerçante, clé de boutique sur elle. **V**
- **[R20]** UESP, « Oblivion:Thoronir » : https://en.uesp.net/wiki/Oblivion:Thoronir (API). Même routine 8 h–20 h. **V**
- **[R21]** UESP, « Oblivion:Crime » : https://en.uesp.net/wiki/Oblivion:Crime (API). Prime, baisse d'estime, intrusion, objets volés refusés, rancune des victimes. **V**
- **[R22]** Kingdom Come Wiki, « Rattay Tailor », « Rattay Blacksmith », « Rattay Baker » : https://kingdom-come-deliverance.fandom.com/wiki/Rattay_Tailor ; https://kingdom-come-deliverance.fandom.com/wiki/Rattay_Blacksmith ; https://kingdom-come-deliverance.fandom.com/wiki/Rattay_Baker (API). Heures de travail et de coucher, ouverture tardive, garde de boutique. **V**
- **[R23]** GamerGuides, KCD « Keeping the peace » : https://gamerguides.com/kingdom-come-deliverance/guide/walkthrough/main-story-walkthrough/keeping-the-peace. Cloche du soir pour la fermeture des boutiques. **E**
- **[R24]** Kingdom Come Wiki, « Crime » : https://kingdom-come-deliverance.fandom.com/wiki/Crime (API). Fouille, confiscation des objets volés, réputation. **V**
- **[R25]** Deltia's Gaming, objets volés dans KCD2 : https://deltiasgaming.com/?p=139335. Marchands qui reconnaissent les objets volés et paient moins. **E**
- **[R26]** Forum officiel KCD, « Two things that I find a little annoying » (2018) : https://forum.kingdomcomerpg.com/t/two-things-that-i-find-a-little-annoying/50448. Avis partagés sur l'ouverture vers 9–10 h. **V**
- **[R27]** Stardew Valley Wiki, « Pierre's General Store » : https://stardewvalleywiki.com/Pierre%27s_General_Store. Comptoir 9 h–17 h, bâtiment 21 h, mercredi. **E** (403)
- **[R28]** Steam, Stardew Valley, « Whats with shopowners just leaving » (2016) : https://steamcommunity.com/app/413150/discussions/0/385428458173416450. ≈ 6 agacés, ≈ 3 compréhensifs. **V**
- **[R29]** Steam, Stardew Valley, « Town's people not working... » : https://steamcommunity.com/app/413150/discussions/0/352788917756454140. Journée perdue contre horaires affichés. **V**
- **[R30]** Bully Wiki, « Yum Yum Market » : https://bully.fandom.com/wiki/Yum_Yum_Market (API). Ouverte 24 h/24. **V**
- **[R31]** Bully Wiki, « Bullworth Town » (et fiches « Aquaberry Outlet », « The Happy Mullet ») : https://bully.fandom.com/wiki/Bullworth_Town (API). Panneau ouvert/fermé, fermeture à 23 h, 8 h–23 h. **V**
- **[R32]** Bully Wiki, « Curfew » : https://bully.fandom.com/wiki/Curfew (API). Couvre-feu 23 h, évanouissement 2 h, patrouilles. **V**
- **[R33]** Shenmue Wiki, « Abe Store » : https://shenmue.fandom.com/wiki/Abe_Store (API). 9 h–19 h. **V**
- **[R34]** Shenmue Wiki, « Tomato Convenience Store (Dobuita) » : https://shenmue.fandom.com/wiki/Tomato_Convenience_Store_(Dobuita) (API). Ouverte 24 h/24. **V**
- **[R35]** Shenmue Wiki, « Shenmue » : https://shenmue.fandom.com/wiki/Shenmue (API). PNJ à emploi du temps ; critiques sur l'attente d'événements à heure fixe. **V**
- **[R36]** WhatCulture, critique de Shenmue III : https://whatculture.com/gaming/shenmue-iii-review-10-ups-6-downs?page=4. Rideaux baissés à heure fixe, vie nocturne. **E**

**Réel**

- **[R37]** Service-public (Entreprendre), « Exploitation d'un bureau de tabac » : https://entreprendre.service-public.gouv.fr/vosdroits/F23604. « La fermeture hebdomadaire est facultative » ; présence minimale 60 %. **V**
- **[R38]** Rapport Barbier sur les buralistes (2015) : https://fr.vapingpost.com/wp-content/uploads/2015/10/2-rapport-barbier-partie2-diversification-ecig.pdf. 12 h par jour en moyenne, 6–7 jours, près de 10 millions de clients par jour, ≈ 26 000 débits. **V** (texte extrait du PDF)
- **[R39]** Annuaires et annonces (horaires de cafés-tabacs) : https://fr.mappy.com/poi/53ca1974e4b05c124b47cc7d ; https://www.lhotellerie-restauration.fr/vente-fonds-commerce/vente-cafe-bar-brasserie-tabac-pmu/28-eure-et-loire/annonce.asp?n=627665. **E**
- **[R40]** Europe 1 (AFP), 17/03/2025 : https://www.europe1.fr/societe/chute-des-ventes-de-tabac-les-buralistes-reclament-plus-de-sanctions-contre-les-trafiquants-668410. 22 550 buralistes, paquet à 13 € pour certaines marques. **V**
- **[R41]** Lyon Capitale, 06/08/2013 : https://www.lyoncapitale.fr/?p=80461. Une vingtaine de cartouches ≈ 1 300 €, couteau. **V**
- **[R42]** LyonMag, 30/09/2021 : https://www.lyonmag.com/article/118117/pres-de-lyon-braquage-d-un-bureau-de-tabac-a-rillieux-la-pape. Plus de 5 000 € de jeux à gratter, fin de journée. **V**
- **[R43]** LyonMag, 29/08/2023 : https://www.lyonmag.com/article/131775/braquage-d-un-bar-tabac-a-vaulx-en-velin-un-butin-a-80-000-euros-selon-les-proprietaires. Coffre arraché vers minuit, 80 000 € selon les propriétaires. **V**
- **[R44]** IHEMI (ex-ONDRP), Flash n°16, septembre 2018 : https://www.ihemi.fr/sites/default/files/publications/files/2019-12/flash_16.pdf. Vols à main armée avec arme à feu par secteur, 2015–2017. **V** (texte extrait du PDF)
- **[R45]** Douane, « Aide à la sécurité des débits de tabac » : https://www.douane.gouv.fr/fiche/aide-la-securite-des-debits-de-tabac. Enveloppe de 10 000 € sur 5 ans et barème par équipement. **V**
- **[R46]** Assemblée nationale, question écrite n°15265, réponse au JO du 9/04/2013 : https://www.assemblee-nationale.fr/dyn/14/questions/QANR5L14QE15265. Facteurs de risque, mesures de prévention, opération anti hold-up. **V** (PDF)
- **[R47]** Arrêtés préfectoraux sur les débits de boissons : https://www.savoie.gouv.fr/contenu/telechargement/36006/258302/file/2021-04%20arr%C3%AAt%C3%A9%20d%C3%A9bits%20de%20boissons%20FORMAT%20AFFICHE.pdf ; https://pyrenees-orientales.gouv.fr/index.php/contenu/telechargement/41322/324274/file/AP-du-17-12-2021-portant-reglement-de-police-des-debits-de-boissons-dans-les-PO-.pdf ; https://www.sarcelles.fr/wp-content/uploads/2025/02/A-2025-080.pdf. **E**
- **[R48]** Sénat, proposition de loi n°930 (2025-2026) : https://www.senat.fr/leg/ppl25-930.pdf. Cafés et bistrots : près de 200 000 en 1960, 38 800 en 2023. **V** (PDF)
- **[R49]** Insee Première n°2123, 29/07/2026 : https://www.insee.fr/fr/statistiques/9032715. 36 200 établissements, chiffre d'affaires médian 164 750 € en 2023. **V**
- **[R50]** maCommune.info, 25/02/2014 : https://www.macommune.info/braquage-du-bar-les-glycines-deux-suspects-en-garde-a-vue-95738. Fermeture vers minuit, pistolet, 800 €. **V**
- **[R51]** CCI Lyon Métropole et Police nationale, « Guide sécurité commerces » : https://lyon7rivegauche.com/wp-content/uploads/2023/04/Guide-securite-commerces.pdf. Conduite pendant un vol à main armée, gestion des espèces. **V** (texte extrait du PDF)
- **[R52]** Code du travail, article L3132-13 : https://code.travail.gouv.fr/code-du-travail/l3132-13 ; DREETS Normandie : https://normandie.dreets.gouv.fr/sites/normandie.dreets.gouv.fr/IMG/pdf/commerces_de_detail_alimentaire_loi_macron_2015.pdf. Repos à partir de 13 h le dimanche. **E**
- **[R53]** Sud Radio, ouverture le dimanche (étude Nielsen 2019) : https://www.sudradio.fr/societe/louverture-le-dimanche-enjeu-majeur-pour-la-grande-distribution. **E**
- **[R54]** Insee, dossier complet France (BPE 2025, RP2023) : https://www.insee.fr/fr/statistiques/2011101?geo=FE-1. Grandes surfaces 15 185, épiceries-supérettes 35 721, boulangeries-pâtisseries 50 122, stations 10 497, pharmacies 20 334, population 68 094 280. **V**
- **[R55]** maCommune.info, 11/01/2017 : https://www.macommune.info/braquage-dans-un-casino-shop-a-bregille-155866. ≈ 1 500 €, gaz lacrymogène, 19 h 15. **V**
- **[R56]** Mes commerces Île-de-France, hypermarchés ouverts le dimanche : https://mescommerces.iledefrance.fr/annuaire/ville/le-pre-saint-gervais-93/hypermarche-ouvert-le-dimanche. **E**
- **[R57]** Bonial, magasins ouverts le dimanche : https://www.bonial.fr/magazine/magasins-ouverts-dimanche-tout-savoir/. **E**
- **[R58]** Circana, « L'hypermarché en chiffres », données 2022 : https://medias.reussir.fr/lesmarches/2023-06/2023-05/chiffres_cles_hypermarches_de_circana.pdf. 1 306 points de vente, 22 313 passages par semaine, panier 47,20 €, 6 758 m². **V** (texte extrait du PDF ; un article de presse cite 1 036, le PDF dit 1 306)
- **[R59]** Le Quotidien du pharmacien, « Les horaires d'ouverture en cinq points », 17/12/2012 : https://www.lequotidiendupharmacien.fr/archives/les-horaires-douverture-en-cinq-points. Horaires libres, pas de limite d'amplitude. **V** (partie gratuite seulement)
- **[R60]** InfosYvelines, « Pharmacie de garde : mode d'emploi » (08/06/2026) : https://www.infosyvelines.fr/articles/yvelines-pharmacie-de-garde-comment-trouver-mode-emploi. Créneaux et honoraires de garde, 3237. **V**
- **[R61]** Ville de Mantes-la-Jolie, pharmacie de garde : https://manteslajolie.fr/information/fil-infos/pharmacie-de-garde-1569/pdf ; Le Quotidien du pharmacien, « Deux-Sèvres : quand la police fait faux bond aux pharmacies de garde » : https://www.lequotidiendupharmacien.fr/archives/deux-sevres-quand-la-police-fait-faux-bond-aux-pharmacies-de-garde. Volets fermés, passage par le commissariat. **E**
- **[R62]** Le Quotidien du pharmacien, démographie 2024 : https://www.lequotidiendupharmacien.fr/exercice-pro/moins-de-pharmacies-moins-de-titulaires-mais-plus-dadjoints-en-2024. 19 627 officines en métropole. **E**
- **[R63]** Ordre national des pharmaciens, « Menaces et braquages en officine » : https://www.ordre.pharmacien.fr/les-communications/focus-sur/les-actualites/menaces-et-braquages-en-officine-deux-decisions-marquantes-en-faveur-de-la-protection-des-pharmaciens. Argent et médicaments codéinés volés, violences, 2025–2026. **V**
- **[R64]** Le Quotidien du pharmacien, « L'officine pour cible », 09/03/2015 : https://www.lequotidiendupharmacien.fr/gestion-de-lofficine/agencement-equipement/lofficine-pour-cible. Une douzaine d'attaques en 3 mois, caisses peu garnies. **V** (partie gratuite)
- **[R65]** Gendarmerie, démantèlement d'un trafic de médicaments (2024) : https://www.gendarmerie.interieur.gouv.fr/gendinfo/criminalite-organisee-et-enquetes/2024/criminalite-organisee-la-section-de-recherches-de-clermont-ferrand-et-l-oclaesp-demantelent-un-trafic-de-medicaments-en-bande-organisee. **E**
- **[R66]** MAPA Assurances, horaires d'ouverture d'une boulangerie (10/12/2025) : https://www.mapa-assurances.fr/boulangerie/horaires-ouverture-boulangerie. « Aucune loi ne fixe les jours et heures d'ouverture des boulangeries. » **V**
- **[R67]** Payfit, convention boulangerie, repos hebdomadaire : https://payfit.com/fr/ccn/boulangerie-patisserie/repos-hebdomadaire/. **E**
- **[R68]** CNBPF, communiqué de lancement de la grande consultation (2024) : https://boulangerie.org/wp-content/uploads/Communique-de-presse-lancement.pdf. Plus de 35 000 boulangeries, 12 millions de consommateurs par jour. **V** (texte extrait du PDF)
- **[R69]** Fortuneo, paiement par carte à une station 24 h/24 : https://www.fortuneo.fr/faq/comment-fonctionnent-les-paiements-par-carte-bancaire-a-une-station-essence-24h-24h. **E**
- **[R70]** Connaissance des Énergies (données UFIP), « Combien y a-t-il de stations-service en France ? » : https://www.connaissancedesenergies.org/questions-et-reponses-energies/combien-y-t-il-de-stations-service-en-france. 10 764 fin 2025. **V**
- **[R71]** SIA Partners, « La station-service du futur » : https://www.sia-partners.com/fr/publications/publications-de-nos-experts/la-station-service-du-futur-des-automates-et-beaucoup-de. **E**
- **[R72]** Horaires des fast-foods : https://www.lasourisglobe-trotteuse.fr/mcdo-ouvert-nuit-paris/ ; arrêté de Pau : https://pau.fr/sites/default/files/media/document/2024-12/AP-2024-0165%20HORAIRES%20DE%20FERMETURE%20DES%20ETABLISSEMENTS%20DE%20RESTAURATION%20RAPIDE_0.pdf. **E**
- **[R73]** Sud Radio, entretien avec Bernard Boutboul (Gira), 25/02/2026 : https://www.sudradio.fr/mettez-vous-daccord/fast-foods-essor-france-bernard-boutboul-interview. « Il y a 24.000 fast-foods. » **V**
- **[R74]** Copeps, « Analyse économique du secteur de la restauration rapide (INSEE) » : https://copeps.fr/actualites/insee-restauration-rapide/. ≈ 50 000 établissements en 2025 (source primaire peu précise). **V** (sur la page)
- **[R75]** Services Publics+, Police nationale : https://www.plus.transformation.gouv.fr/police-nationale. 9 min en moyenne après un appel au 17 (2024). **V**
- **[R76]** Sénat, question écrite de Mme Ventalon (25/05/2023), réponse du 16/11/2023 : https://www.senat.fr/questions/base/2023/qSEQ230506958.html. Gendarmerie : délai moyen inférieur à 15 min en 2023. **V**
- **[R77]** Assemblée nationale, question écrite n°49063 (13e législature, 2009) : https://questions.assemblee-nationale.fr/dyn/13/questions/QANR5L13QE49063.pdf. Hausse des braquages avec arme à feu de 15 % en 2008, passages de police aux heures d'ouverture et de fermeture, élucidation de 26 % à 34 %. **V** (PDF)
- **[R78]** Le Quotidien du pharmacien, « Officines : 4 millions de personnes par jour » : https://www.lequotidiendupharmacien.fr/archives/officines-4-millions-de-personnes-par-jour. **V**

### Documentation Epic

- **[R-doc1]** Sommeil réseau des acteurs : https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-network-dormancy-in-unreal-engine (`DORM_Initial` seulement pour les acteurs placés dans la carte ; `FlushNetDormancy` force une mise à jour).
- **[R-doc2]** Smart Objects : https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine (réservation de places ; rien sur le réseau).
- **[R-doc3]** StateTree : https://dev.epicgames.com/documentation/en-us/unreal-engine/state-tree-in-unreal-engine.
- **[R-doc4]** Animation Budget Allocator : https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-budget-allocator-in-unreal-engine.

Légende des listes : (V), [V] ou V = lu sur la page ; (R), [E] ou E = vu seulement dans un résultat de recherche ; [C] ou C = calcul. Paraphrases courtes, au plus une citation de moins de 15 mots par source.

### [G] Riposte, braquage, coups, gérant tué, otages : les jeux

**GTA**
- [G1] gta.wiki, « Robberies » : https://gta.wiki/w/Robberies (v). Riposte (pistolet, fusil à pompe), arme vide, dos tourné, batte, fermeture « un court moment », nouveau caissier après une mission ou le sommeil, étoiles, GTA VI.
- [G2] gta.wiki, « Store Robberies » (Vice City) : https://gta.wiki/w/Store_Robberies (v). Paliers 2, 6, 10 et 14 s tirés du script du jeu ; 50 à 1 000 $ ; arme baissée = alarme ; caissier tué d'une balle = 1 étoile.
- [G3] Grand Theft Wiki, « Armed Robbery in GTA V » : https://www.grandtheftwiki.com/Armed_Robbery_in_GTA_V (v). Fusil à pompe « parfois » après paiement, reconnaissance, 400 à 950 $, 120 à 240 $ si tué.
- [G4] GTABase, « Store Robberies » (GTA Online) : https://www.gtabase.com/gta-online/jobs/store-robberies (v). Jauge d'intimidation, 1 000 à 3 000 $, refus et arme.
- [G5] Dexerto, 08/02/2023 : https://www.dexerto.com/gta/gta-online-in-game-robbery-clever-shop-owner-2055846/ (v). Caissier embusqué au fusil à pompe ; joueurs amusés.
- [G6] GamingBolt, « 10 new things fans have discovered » (GTA V) : https://gamingbolt.com/grand-theft-auto-5-10-new-things-fans-have-discovered (v). Le caissier voit l'arme vide et tire (découverte d'un joueur sur Reddit).
- [G7] Steam, GTA V Legacy, 17/07/2017 : https://steamcommunity.com/app/271590/discussions/0/1457328927848775015 (v). Magasins encore fermés après 15 à 20 min ; s'éloigner ou changer de session.
- [G8] GTABoom, « GTA Online's Store Clerks Mysteriously Disappeared » (03/05/2017) : https://www.gtaboom.com/gta-onlines-store-clerks-mysteriously-disappeared/ (v). Environ 1 jour sans caissier, tutoriel et objectifs bloqués.
- [G9] Grand Theft Wiki, « Store Robbery » : https://www.grandtheftwiki.com/Store_Robbery (v). GTA IV : 1 étoile environ 10 s après le vol de caisse (repère, non cité plus haut).
- [G60] Steam, GTA V Legacy, 12–13/09/2018 : https://steamcommunity.com/app/271590/discussions/0/1742220290366192762 (v). Plus aucun commerçant pour un joueur ; vol par un autre joueur soupçonné, puis un tricheur ; frustration.
- [G42] GTA Intel, guide du casse Pacific Standard : https://gtaintel.com/news/gta-online-pacific-standard-heist-guide (e). Deux joueurs tiennent les clients en joue.

**Red Dead**
- [G10] Red Dead Wiki, « Robbery » : https://reddead.fandom.com/wiki/Robbery (v). La personne volée peut tirer (1er jeu) ; réaction hostile possible (RDR2).
- [G11] RDR2.org, guide des défis « bandit » : https://www.rdr2.org/guides/bandit-challenges-guide/ (v). Les commerçants peuvent se défendre ; s'approcher pour éviter de tirer.
- [G12] Steam, RDR2, « Bandit Challenge 3 » : https://steamcommunity.com/app/1174180/discussions/0/601894977920875861 (v). Un PNJ prévient toujours la loi ; poignarder évite l'alerte à Saint Denis et Valentine, pas à Rhodes.
- [G13] RDR2.org, « Wanted System » : https://www.rdr2.org/wiki/wanted-system/ (v). 12 délits en 60 min = ville bouclée, boutiques fermées environ 6 h de jeu.
- [G14] Red Dead Wiki, « Bounty » : https://reddead.fandom.com/wiki/Bounty (v). Tableau sans jeu précisé (vol 20 $, tuer en ville 40 $, policier 50 $) ; RDR2 : maximum 1 500 $, chasseurs au-dessus de 150 $.
- [G15] GamingBible, 02/05/2023 : https://www.gamingbible.com/news/red-dead-redemption-2-tricks-npc-committing-crime-984020-20230502 (v). Boutique fermée jusqu'à ce qu'un certain temps de jeu passe.
- [G16] Steam, RDR2 : https://steamcommunity.com/app/1174180/discussions/0/1735507300803490083 (v). Nouveau commerçant quelques jours de jeu plus tard ; les commerçants reviennent avec le temps.
- [G17] Forum RDR2.org, « anti-grief measure », page 2 : https://www.rdr2.org/forums/topic/3698-i-think-i-found-an-anti-grief-measure-already-in-game/page/2 (v). Red Dead Online : boutiques fermées pour le joueur qui a blessé quelqu'un, environ 10 min.
- [G18] Red Dead Wiki, « Fists » : https://reddead.fandom.com/wiki/Fists (v). K.O. temporaires ; surtout le 1er jeu.
- [G61] RDR2.org, guide des braquages (histoire) : https://www.rdr2.org/guides/story-mode/red-dead-redemption-2-robbery-guide/ (v). Choisir « voler », le commerçant ouvre la caisse.

**Mafia, Saints Row, Watch Dogs**
- [G19] Cyberly, astuces de Mafia II Definitive Edition : https://www.cyberly.org/game-cheats/pc/mafia-ii-definitive-edition.html (v). Montants, armurier au fusil à pompe, fermé jusqu'à la fin du chapitre.
- [G20] Mafia Wiki, « Gameplay Mechanics in Mafia III » : https://mafiagame.fandom.com/wiki/Gameplay_Mechanics_in_Mafia_III (v). Un coup met un civil à terre ; mises au sol définitives ; témoins qui appellent.
- [G21] Mafia Wiki, « Telephone » : https://mafiagame.fandom.com/wiki/Telephone (v). Un coup avant la fin de l'appel l'arrête.
- [G22] Gamepressure, Mafia 3, conseils : https://www.gamepressure.com/mafia3/general-tips/z0924a (v). Étourdir le témoin avant la cabine ; police plus lente dans les quartiers pauvres.
- [G23] Twinfinite, « Mafia III: How to rob stores » : https://twinfinite.net/guides/mafia-iii-how-to-rob-stores/ (e, page bloquée). Assommer un commerçant seul, puis vider la caisse.
- [G24] Saints Row Wiki, « Hold Ups » : https://saintsrow.fandom.com/wiki/Hold_Ups (v). Couteau ou VICE 9 « parfois », station-service et vieil homme plus agressifs, viseur à garder, bouclier humain.
- [G25] Watch Dogs Wiki, « Pedestrians » : https://watchdogs.fandom.com/wiki/Pedestrians (v). Appel en cours visible, désarmer ou brouiller ; passants armés dans Watch Dogs 2.
- [G26] Gamepressure, Watch Dogs, magasins : https://gamepressure.com/watchdogs/stores-bars-and-restaurants/z263de (v). Viser suffit ; environ 1 000 $.

**Skyrim, Fallout, Kingdom Come**
- [G27] UESP, « Skyrim:Crime » : https://en.uesp.net/wiki/Skyrim:Crime (v). Agression 40, meurtre 1 000, vol = moitié de la valeur, tueurs envoyés par un parent du mort.
- [G28] UESP, « Skyrim:Merchants » : https://en.uesp.net/wiki/Skyrim:Merchants (v). Remplaçant entre parenthèses « seulement si le premier meurt » ; 23 marchands en ont un (compté).
- [G29] Steam, Skyrim Special Edition : https://steamcommunity.com/app/489830/discussions/0/1733213724892620793 (e, page protégée par l'âge). Boutique de Belethor fermée ; « environ 113 marchands ».
- [G30] Kingdom Come Wiki, « Crime » : https://kingdomcomedeliverance.fandom.com/wiki/Crime (v). Agression 200 groschen ou 10 jours ; meurtre 6 jours.
- [G31] Forum Kingdom Come, « Killed Swordsmith in Rattay » : https://forum.kingdomcomerpg.com/t/killed-swordsmith-in-rattay-is-he-dead-forever/42880 (v). Nouveau commerçant du même métier ; 1 200 contre 560 groschen.
- [G32] CyberPost, « Do Diamond City residents respawn » : https://cyberpost.co/do-diamond-city-residents-respawn/ (e, page bloquée). Fallout 4 : boutique fermée pour toujours.

**Payday, Rainbow Six**
- [G33] Payday Wiki, « Civilians » : https://payday.fandom.com/wiki/Civilians (v). Crier, attacher (2 s / 0,5 s), otages, Stockholm Syndrome, réceptionniste armée, argent retiré pour un civil tué.
- [G34] Payday Wiki, « Police Custody » : https://payday.fandom.com/wiki/Police_Custody (v). Échange : 5 s + 30 s par civil tué ; 119 s ; échange obligatoire en très difficile.
- [G35] Payday Wiki, « Assault Waves » : https://payday.fandom.com/wiki/Assault_Waves (v). +30 s (10 s) une seule fois ; Payday 3 : coût croissant, otage tué = fin de négociation.
- [G36] Payday Wiki, « Civilians (Payday 3) » : https://payday.fandom.com/wiki/Civilians_(Payday_3) (v). Bouclier humain, policiers au pistolet, échange contre des soins.
- [G37] Payday Wiki, « Trade Broker » : https://payday.fandom.com/wiki/Trade_Broker (v). Un otage peut valoir 7 ; jugé surpuissant.
- [G38] Re-Actor, guide de Payday 3 (combat) : https://re-actor.net/payday-3-guide-to-loud-breaching-equipment-damage-mechanics/ (e, la page redirige ailleurs). 1 min, +15 s, 1/3/5 otages, 5 à 10 s.
- [G39] Steam, Payday 2, 08/01/2022 : https://steamcommunity.com/app/218620/discussions/8/3194740972122479808/ (v). Un coup de feu toutes les 60 s, 5 s puis 20 s ; Stockholm Syndrome indispensable.
- [G40] Steam, guide « The Beginner's Guide to Stealth Mechanics » : https://steamcommunity.com/sharedfiles/filedetails/?id=198446139 (e, erreur 429 ; chiffre déjà relevé dans `recherche_vols_commerces.md`). Civils relevés après 30 à 60 s.
- [G41] Rainbow Six Wiki, « Hostage (Siege) » : https://rainbowsix.fandom.com/wiki/Hostage_(Siege) (v). Otage tué = défaite immédiate ; escorte à l'arme secondaire.

**FiveM et mods**
- [G43] Forum cfx.re, « [ESX/QBCore] Store Robbery Script » : https://forum.cfx.re/t/esx-qbcore-store-robbery-script/5184507 (v). Riposte 15 %, 20 s, recharge 5 min.
- [G44] Forum cfx.re, « [PAID][ESX][QB] Shop Robbery » : https://forum.cfx.re/t/paid-esx-qb-shop-robbery/4804619 (v). 25 %, pistolet, caisse 15 s ; plaintes sur les bogues.
- [G45] dps-shops (GitHub) : https://github.com/DaemonAlex/dps-shops (v) et sa config : https://raw.githubusercontent.com/DaemonAlex/dps-shops/main/config.lua (v). 10 → 35 %, bonus, 1,8 s, alarme, 10 min, 30 s, +25 % pendant 1 h.
- [G46] Bx-NpcRob (GitHub) : https://github.com/BX-DEV-FIVEM/Bx-NpcRob (v). Résistance 5 %, alerte 30 %.
- [G47] Dawsmo, config du Store Robbery : https://dawsmo.gitbook.io/dawsmo-documentation/paid-scripts/store-robbery/configuration (v). Se rendre 70, fuir 60, se battre 40.
- [G48] RPScripts, « Shop Robbery (Brutal) » : https://rpscripts.net/shop/shop-robbery-brutal (v). 25 % par défaut, arrêt si le joueur s'éloigne. Fourchette 25 à 50 % vue sur une autre fiche de revendeur (e).
- [G49] GTA5-Mods, « Store Robbery Enhanced » : https://www.gta5-mods.com/scripts/store-robbery-enhanced-fastburst (v). 30 % de riposte, commentaires.
- [G50] loffe_robbery (GitHub, « GTA:O style shop robbery ») : https://github.com/Loffes/loffe_robbery ; fichiers lus : https://raw.githubusercontent.com/loffes/loffe_robbery/master/config.lua, `client.lua`, `server.lua` (v). Jauge 60 / 25 / 5 s, sac environ 21 s, 7,5 m, caissier revenu après 30 min.
- [G51] loaf-scripts, gist de config : https://gist.github.com/loaf-scripts/6cd23b74b34a8a60897b3c2f87905f86 (v). Caissier revenu après 10 min, recharge 5 min, conseil de l'auteur.
- [G52] Forum cfx.re, « FX Robbery » : https://forum.cfx.re/t/free-release-fx-robbery-shop-robberies/5264141 (v). 50 s / 40 s, 10 m, signal 60 s.
- [G53] esx_holdup, config : https://raw.githubusercontent.com/esx-framework/esx_holdup/main/config.lua (v). 200 à 350 s, 20 m, 1 800 s.
- [G54] qb-storerobbery, config : https://github.com/qbcore-framework/qb-storerobbery/blob/main/config.lua (v). Aucun réglage de caissier (crochetage de caisse seulement).
- [G55] Fat Duck Gaming, « Robbery and theft » : https://fatduckgaming.com/server-docs/activities-guides/robbery-and-theft (v). Arme baissée = il arrête ; 6 braqueurs au plus ; le moins payé.
- [G56] PHRP (Cornerstone), règles des casses : https://cornerstonedev.gitbook.io/phrp/getting-started/quickstart/crime-rules/heist-bank-robbery-and-other-crime-rules (v). 25 000 $ par otage, 6 ou 7 policiers, 4 + 1 braqueurs, pas d'amis en otage.
- [G57] Impulse Roleplay, section 9 : https://impulse-roleplay-1.gitbook.io/impulse-roleplay-rulebook/basics/section-9-heist-and-robbery-conduct (v). Otages sans lien, mort d'otage = force mortelle, 24/7 : 45 min.
- [G58] Règles « RH », otages : https://sites.google.com/view/rhrules/3-government-rules/3-3-hostage-rules (v). 100 000 $ au plus, 1 policier par groupe et par redémarrage, plafond de criminels.


### [Rr] Riposte, braquage, otages, gérant tué : le réel

- **[Rr1]** Jones J., Casteel C., Peek-Asa C., « Employee Resistance and Injury During Commercial Robberies », *Journal of Occupational and Environmental Medicine*, 57(5), mai 2015 — https://stacks.cdc.gov/view/cdc/201302 (PDF : https://stacks.cdc.gov/view/cdc/201302/cdc_201302_DS1.pdf)
- **[Rr2]** Faulkner K. A., Landsittel D. P., Hendricks S. A., « Robbery Characteristics and Employee Injuries in Convenience Stores », *American Journal of Industrial Medicine*, 40, 2001 — https://stacks.cdc.gov/view/cdc/198839 (PDF : https://stacks.cdc.gov/view/cdc/198839/cdc_198839_DS1.pdf)
- **[Rr3]** Amandus H. E. et al., « Convenience Store Robberies in Selected Metropolitan Areas. Risk Factors for Employee Injury », *JOEM*, 39(5), 1997 (résumé) — https://stacks.cdc.gov/view/cdc/197884
- **[Rr4]** Bureau of Justice Statistics, *Criminal Victimization in the United States, 2008 – Statistical Tables* (NCVS), tableaux 68 et 70 — https://bjs.ojp.gov/content/pub/pdf/cvus08.pdf
- **[Rr5]** Tark J., Kleck G., « Resisting Crime: The Effects of Victim Action on the Outcomes of Crimes », *Criminology*, 42(4), 2004 (résumé recopié) — https://www.mail-archive.com/firearmsregprof@lists.ucla.edu/msg00741.html
- **[Rr6]** Lindegaard M. R., de Vries T. D., Bernasco W., « Patterns of Force, Sequences of Resistance: Revisiting Luckenbill with Robberies Caught on Camera », *Deviant Behavior*, 39(4), 2018 — https://wimbernascoweb.netlify.app/Manuscripts/English/Lindegaard_etal2018_DB.pdf
- **[Rr7]** Lindegaard M. R., Bernasco W., Jacques S., « Consequences of Expected and Observed Victim Resistance for Offender Violence during Robbery Events », *Journal of Research in Crime and Delinquency*, 52(1), 2015 — https://wimbernascoweb.netlify.app/Manuscripts/English/Lindegaard_etal2015.pdf
- **[Rr8]** ONDRP (INHESJ), Scherr M., *Repères* n° 33 « Baisse des vols à main armée : est-elle durable ? », novembre 2017 — https://www.ihemi.fr/sites/default/files/publications/files/2019-12/reperes_33_0.pdf
- **[Rr9]** Assemblée nationale, question écrite n° 5434 (17e législature), « Sécurité des buralistes face à la recrudescence des braquages », réponse publiée au JO le 17/06/2025 — https://questions.assemblee-nationale.fr/dyn/17/questions/QANR5L17QE5434.pdf
- **[Rr10]** ONDRP (INHESJ), Langlade A., *Grand Angle* n° 36 « Les caractéristiques des prises d'otages et situations de forcenés en France entre 2010 et 2013 », mai 2015 — https://www.ihemi.fr/sites/default/files/publications/files/2019-12/ga_36_0.pdf
- **[Rr11]** Slate.fr, « Prise d'otage de l'avenue des Gobelins : la France compte deux à trois évènements de ce type chaque mois », 2013 (page refusée, vue en résultat) — https://www.slate.fr/france/79116/prise-otage-gobelins-paris-chiffres
- **[Rr12]** Europe 1, article sur le GIGN citant B. Thellier (vu en résultat) — https://www.europe1.fr/node/9318
- **[Rr13]** Gendarmerie nationale (Gendinfo), « Négocier la sortie de crise » (page refusée, vue en résultat) — https://www.gendarmerie.interieur.gouv.fr/gendinfo/dossiers/gign-3.0/negocier-la-sortie-de-crise
- **[Rr14]** Insee, « Homicides commis en France entre 2016 et 2020 » (source SSMSI) — https://www.insee.fr/fr/statistiques/5763555
- **[Rr15]** Assemblée nationale, question écrite n° 79021 (14e législature), « légitime défense », réponse publiée au JO le 05/01/2016 — https://questions.assemblee-nationale.fr/dyn/14/questions/QANR5L14QE79021.pdf
- **[Rr16]** Tendance Ouest (AFP), « Dix ans de prison pour le buraliste du Tarn » (vu en résultat) — https://www.tendanceouest.com/actualite-205497-dix-ans-de-prison-pour-buraliste-du-tarnla-defense-va-se-pourvoir-en-cassation.html
- **[Rr17]** Lyonmag, « Buraliste de Bron blessé par balle en 2011 : les braqueurs condamnés », 11/11/2014 — https://www.lyonmag.com/article/68774/buraliste-de-bron-blesse-par-balle-en-2011-les-braqueurs-condamnes
- **[Rr18]** macommune.info, « Braquage à Pontarlier : un buraliste blessé par balle », 14/08/2016 — https://www.macommune.info/braquage-a-pontarlier-un-buraliste-blesse-par-balle-148402
- **[Rr19]** Lyonmag, « Oullins-Pierre-Bénite : un buraliste fait fuir quatre braqueurs au gaz lacrymogène », 26/10/2026 — https://www.lyonmag.com/article/154581/oullins-pierre-benite-un-buraliste-fait-fuir-quatre-braqueurs-au-gaz-lacrymogene
- **[Rr20]** Tendance Ouest (AFP), « Bijoutier tué à Nice : perpétuité requise contre le tireur », 23/04/2015 — https://www.tendanceouest.com/actualite-102154-nice-afp-bijoutier-tue-a-nice-perpetuite-requise-contre-le-tireur
- **[Rr21]** BX1, gérant de magasin de nuit tué à Ixelles, 05/08/2026 — https://bx1.be/?p=824915
- **[Rr22]** ABC13 Houston, « Store clerk shot to death in SW Houston », 23/10/2016 — https://abc13.com/post/store-clerk-shot-to-death-in-sw-houston/1568485/
- **[Rr23]** Convenience Store (Royaume-Uni), « Family re-opens store after fatal raid », 24/07/2010 — https://conveniencestore.co.uk/family-re-opens-store-after-fatal-raid/211109.article
- **[Rr24]** WSET, « Convenience store reopens nearly two decades after murder », 04/02/2017 — https://wset.com/news/local/convenience-store-reopens-nearly-two-decades-after-murder
- **[Rr25]** Groupement de gendarmerie départementale des Deux-Sèvres, « Commerçants vigilants : je sais comment réagir en cas de vol à main armée dans mon commerce » — https://www.deux-sevres.gouv.fr/contenu/telechargement/17245/144170/file/12%20je%20sais%20comment%20reagir%20en%20cas%20de%20vama.pdf
- **[Rr26]** Groupement de gendarmerie départementale de la Drôme, « Bijoutiers – Sûreté », juin 2011 — https://www.drome.gouv.fr/contenu/telechargement/7469/68293/file/Plaquette_bijoutiers_et_surete.pdf
- **[Rr27]** Préfecture de l'Yonne, communiqué « Activation du plan anti hold-up », novembre 2012 — https://www.yonne.gouv.fr/index.php/contenu/telechargement/7776/48091/file/CDP-Activation-plan-anti-hold-up.pdf
- **[Rr28]** macommune.info, « Doubs : la police nationale rappelle les bons gestes en cas de vol à main armée dans un commerce », 02/12/2022 — https://www.macommune.info/doubs-la-police-nationale-rappelle-les-bons-gestes-en-cas-de-vol-a-main-armee-dans-un-commerce
- **[Rr29]** Lyon Capitale, « Région Auvergne Rhône-Alpes : 200 boutons pour protéger les buralistes » (page refusée, vue en résultat) — https://www.lyoncapitale.fr/?p=473416
- **[Rr30]** Kleck G., DeLone M., « Victim Resistance and Offender Weapon Effects in Robbery » (résumé NCJRS, vu en résultat seulement) — https://ojp.gov/ncjrs/virtual-library/abstracts/victim-resistance-and-offender-weapon-effects-robbery
- **[Rr31]** 24matins, « Marseille : le buraliste qui a tiré sur son braqueur a été remis en liberté » (titre vu en résultat) — https://www.24matins.fr/marseille-buraliste-avait-tire-braqueur-il-ete-remis-en-liberte-62547

### [I] Le mélange de la partie 8 ter : jeux récents et attentes des joueurs

(v) = page lue ; (e) = vue seulement dans un résultat de recherche. Les détails de GTA VI viennent des présentations et des aperçus de la presse, avant la sortie du jeu : ils peuvent changer. Pages déjà dans la liste [G] : [I7] = [G4], [I8] = [G6], [I9] = [G5], [I24] = [G15] ; [I26] reprend en partie [G16].

- [I1] Vice, 05/09/2026, GTA 6 : nouveaux détails (aperçus de TGG et TroisCouleurs) — https://www.vice.com/en/article/gta-6-new-gameplay-features-details-revealed/ (v)
- [I2] GameRant, 08/09/2026, police et Heat de GTA 6 — https://gamerant.com/gta-6-features-police-wanted-heat-systems-how-work/ (v)
- [I3] Gamereactor, 31/10/2026, d'après Edge (Rob Nelson, Rockstar North) — https://www.gamereactor.eu/gta-6-systems-police-that-remember-you-and-a-story-that-reacts/ (v)
- [I4] PCGames.de, 27/08/2026, analyse de la présentation Netflix (des propriétaires résistent, arme à feu) — https://www.pcgames.de/GTA-6-Spiel-55239/Specials/Netflix-Trailer-Show-Analyse-Infos-Geheimnisse-1552294/4/ (v)
- [I5] GTABase, 02/10/2026, profil criminel (états non confirmés par Rockstar) — https://www.gtabase.com/articles/gta-6/gta-6-criminal-profile-explained-professional-to-psycho (v)
- [I6] eGamers, aperçus GTA 6 (code du coffre obtenu d'un employé) — https://egamers.io/gta-6-hands-on-previews-dumped-a-mountain-of-fresh-gameplay-details/ (e)
- [I7] GTABase, braquages de magasins dans GTA Online — https://www.gtabase.com/gta-online/jobs/store-robberies (v)
- [I8] GamingBolt, 06/07/2022, GTA V : le gérant riposte si l'arme est vide — https://gamingbolt.com/grand-theft-auto-5-10-new-things-fans-have-discovered (v)
- [I9] Dexerto, gérant embusqué au fusil (GTA Online) — https://www.dexerto.com/gta/gta-online-in-game-robbery-clever-shop-owner-2055846/ (e)
- [I10] MeinMMO, 19/02/2025, guide du voleur KCD2 — https://mein-mmo.de/en/kingdom-come-deliverance-2-picking-locks-sneaking-pickpocketing-a-big-guide-for-thieves,1223739 (v)
- [I11] Gfinity, 10/02/2025, les PNJ de KCD2 dénoncent — https://www.gfinityesports.com/article/npcs-in-kingdom-come-deliverance-2-will-snitch-so-dont-leave-witnesses (v)
- [I12] PPE.pl, 22/01 (2026), testeurs de KCD2 et explication de Viktor Bocan — https://www.ppe.pl/news/396762/kingdom-come-deliverance-2-bylo-tak-dobre-ze-testerzy-mysleli-ze-gra-jest-totalnie-zabugowana.html (v)
- [I13] Steam, discussions KCD2 (plaintes « PNJ psychiques », défenseurs) — https://steamcommunity.com/app/1771300/discussions/0/601895828709209234 et https://steamcommunity.com/app/1771300/discussions/0/601895505111366921 (e)
- [I14] VGC, 15/06/2023, journal des développeurs de Payday 3 (négociation, échanges) — https://www.videogameschronicle.com/news/payday-3-developer-diary-details-the-games-evolved-heist-experience (v)
- [I15] MP1st, 29/05/2024, notes de mise à jour Payday 3 (Federal Negotiator) — https://mp1st.com/?p=260184 (v)
- [I16] GamerTweak, 25/09/2023, crier sur les civils dans Payday 3 — https://gamertweak.com/how-to-shout-at-civilians-in-payday-3 (v)
- [I17] SuperCheats, échanger des otages dans Payday 3 (coûts 1, 3, 5 ; annulation si otage tué) — https://www.supercheats.com/payday-3/how-to-trade-hostages-in-payday-3 (e)
- [I18] Blog officiel Payday 3, 18/10/2024, résumé de la séance de questions (otages peu utilisés) — https://www.paydaythegame.com/news/payday3/2024/10/blog-update33/ (e)
- [I19] Steam, 24-25/12/2023, règles d'engagement de Ready or Not — https://steamcommunity.com/app/1144200/discussions/0/4036979087644094033 (v)
- [I20] Reddit r/ReadyOrNotGame, 15/12/2023, valeurs de moral extraites des fichiers — https://www.reddit.com/r/ReadyOrNotGame/comments/18j0miu/possible_source_of_suspect_ais_unwillingness_to/ (e)
- [I21] GamingBolt, 28/10/2022, mode Freelancer de Hitman — https://gamingbolt.com/hitman-3-freelancer-overview-video-details-syndicates-showdowns-safehouse-and-more (v)
- [I22] Hitman Forum (décompte des suspects) — https://www.hitmanforum.com/t/how-many-undercover-assassins-and-lookouts/19225 ; wiki Hitman (enforcers) — https://hitman.fandom.com/wiki/Disguise (e)
- [I23] GosuNoob, braquer les commerces dans RDR2 — https://www.gosunoob.com/red-dead-redemption-2/rdr2-rob-side-business-without-bounty/ (v)
- [I24] GamingBible, 02/05/2023, le gérant que le shérif abat — https://www.gamingbible.com/news/red-dead-redemption-2-tricks-npc-committing-crime-984020-20230502 (v)
- [I25] GTABase, Red Dead Online : primes, Hostilité, plainte, trêve — https://www.gtabase.com/news/red-dead-redemption-2/guides/pvp-red-dead-online-crime-bounties-playing-styles-hostility-system-honor (v)
- [I26] TheGunZone et Steam, magasin rouvert par un nouveau gérant (un frère) — https://thegunzone.com/what-happens-if-you-kill-a-gunsmith-in-rdr2/ et https://steamcommunity.com/app/1174180/discussions/0/1735507300803490083 (e)
- [I27] Xbox Wire, 03/07/2019, aperçu de Watch Dogs: Legion — https://news.xbox.com/en-us/2019/07/03/e3-2019-watch-dogs-legion-preview/ (v)
- [I28] PC Gamer, chaos de Dishonored d'après Bethesda — https://www.pcgamer.com/dishonored-chaos-guide-stealth-no-detection-explanation ; wiki — https://dishonored.fandom.com/wiki/Chaos (e)
- [I29] Vice, 13/01/2026, mise en relation d'ARC Raiders (Virgil Watkins) — https://www.vice.com/en/article/arc-raiders-dev-provides-more-details-on-aggression-based-matchmaking-system/ (v)
- [I30] PC Gamer, Embark sur sa mise en relation (« un peu grossier », titre seul lu) — https://www.pcgamer.com/games/third-person-shooter/embark-dispels-myths-about-arc-raiders-aggression-based-matchmaking-we-dont-make-any-value-or-moral-judgments-its-a-bit-of-a-blunt-instrument (e)
- [I31] MeinMMO, 05/12/2025, astuce contre les PNJ IA de Where Winds Meet — https://mein-mmo.de/en/a-trick-in-where-winds-meet-makes-side-missions-much-easier-allowing-you-to-easily-outsmart-npcs,1540116 (v)
- [I32] OpenCritic / TheGamer, 29/11/2025, même faille — https://opencritic.com/news/24007/where-winds-meet-players-are-now-manipulating-ai-chatbots-to-help-fully-skip-side-quests (v)
- [I33] NVIDIA, ACE dans inZOI et Naraka — https://www.nvidia.com/en-gb/geforce/news/nvidia-ace-naraka-bladepoint-inzoi-launch-this-month (e)
- [I34] Wyldfire Roleplay, règles de crime (serveur FiveM) — https://wyldfire-roleplay.gitbook.io/wfrp-public-library/city-rules-and-regulations/city-constitution/crime-and-illegal-misconduct (v)
- [I35] QBCore, documentation du script de braquage de magasin — https://qbcore.org/docs/qbcore-resources/qb-storerobbery (v)
- [I36] TechRadar, critique de Mafia: The Old Country — https://www.techradar.com/gaming/mafia-the-old-country-review (e)
- [I37] AppTrigger, 09/07/2025, liste de souhaits pour GTA 6 — https://apptrigger.com/gta-6-wishlist-10-features-rockstar-games-needs-to-add-in-2025-01jzqdhc0jw2 (v)
- [I38] YouGov, 17/09/2024, l'IA voulue par les joueurs (397 joueurs, États-Unis) — https://yougov.com/articles/50543-catch-cheats-and-enhance-npcs-the-top-gamer-choices-for-ai-functions-in-game-development (v)
- [I39] Inworld AI (vendeur d'IA pour PNJ), rapport « Future of NPCs » — https://gameindustrylibrary.com/documents/future-of-npcs-report-unknown-time-unknown-time-2025 (e)
- [I40] Reddit r/GTA6, « The consequences of crime » — https://www.reddit.com/r/GTA6/comments/1fllt81/the_consequences_of_crime/ (e)
- [I41] Aftermath, critique du mode Freelancer (« the best kind of Hitman is more Hitman », titre) — https://aftermath.site/hitman-freelancer-the-best-kind-of-hitman-is-more-hitman/ (e)
