# Arrestation, endurance, mise à l'abri : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Plaquage** : nos chiffres (1,5 m, 5 s au sol, 5 s avant de pouvoir replaquer) sont exactement ceux d'un script de plaquage de jeu de rôle GTA (TAM_Tackle). Menottes en 4 s : proche de QBCore (environ 3,5 s). On les garde.
> - **Endurance** : prise sur Payday 2, le seul jeu trouvé avec une endurance complète et chiffrée, et dont les vitesses sont presque les nôtres. 25 s de course pleine ; recharge en 17 s environ après 1 s de pause ; la course reprend au-dessus de 8 %. Les joueurs détestent une endurance qui gêne tout (Fortnite, Warzone) : la nôtre est large et sert surtout à finir une poursuite.
> - **Un défaut trouvé dans le code** : d'après le code, la course ne marche pas en réseau aujourd'hui (le serveur fait marcher l'invité qui court ; pas encore vu en jeu). Ce lot le corrige, avec la méthode d'Epic.
> - **Après l'arrestation** : aucun jeu trouvé ne garde la recherche (Jailbreak, Mad City, Need for Speed). Recommandé : chaleur à 0 et retour dans une planque tirée au hasard, loin des policiers. Jamais devant le commissariat : les joueurs détestent la police qui attend à la sortie (Jailbreak).
> - **Se déconnecter ne doit pas sauver le butin** (Jailbreak, Payday 3) : un bandit déjà plaqué qui quitte compte comme arrêté.
> - **Mesures de partie** : comme Dead by Daylight et Evolve. Victoires par camp (Evolve : 51,9 %), temps avant la première rencontre, durée des poursuites, arrestations par heure, butin à l'abri ou saisi.
> - **5 questions** pour toi (partie 8). **Réponses du 06/11 au soir** : « Oui, je valide tout » (1 A, 2 A, 3 A, 4 C, 5 A).

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé** (`GAME_DESIGN.md`, abrégé GD)

- **Qui peut être arrêté** : seulement un **recherché** (GD §8 l.298-304). La police ne touche jamais un non-recherché, ni un civil (GD §6 l.219). Les policiers ne sont jamais recherchés.
- **Plaquage** (GD §8 l.317-325) : un policier, humain ou IA, **à pied**, plaque un recherché **à pied** à moins de **1,5 m** (touche E). Le bandit reste au sol **5 s**. Le policier peut le **menotter en 4 s** (E maintenu). S'il échoue, le bandit se relève et **ne peut plus être plaqué pendant 5 s**. Aucun dégât. Ne marche pas sur un bandit en voiture. Modèle : *Jailbreak*, « le contact suffit ».
- **Mise à terre** (GD §6 l.176-181) : à 0 de santé, on est à terre, pas mort. Un policier peut menotter un bandit à terre. Un allié le relève en 5 s (santé 50), sinon il se relève seul après 30 s (santé 25).
- **Endurance** (GD §3 l.58) : les deux camps ; courir la vide ; à vide, on marche jusqu'à ce qu'elle remonte. « Sans elle, une course à pied ne finit jamais. » Chiffres attendus dans `Joueur.csv`. Aujourd'hui : marche 3,5 m/s, course 6 m/s (`Data/Joueur.csv`), **aucune endurance codée**.
- **Déroulé V1** (GD §8 l.308-315) : plaqué ou mis à terre → menotté en 4 s → transfert en fourgon et cellule, selon les règles de prison de `GAME_DESIGN.md` §9. Pas de réapparition directe qui contourne la détention. Le **butin** et les **armes** portés sont **saisis** ; une **prime** est prévue ; couteau et pistolet de départ sont rendus selon les règles de réapparition ; la planque est gardée. « Il n'y a pas de vies. »
- **Mise à l'abri** (GD §10 l.336) : rester **10 s** dans une planque ou un point d'extraction **sans être vu** par la police.
- **Voiture saisie** (GD §10 l.337) : à l'arrêt (< 5 km/h), un véhicule de police à moins de 6 m pendant 5 s ; le bandit n'est **pas** arrêté. C'est le lot **T08b** (session conduite, avec nous : `TASKS/JEU-COMPLET.md` l.773). L'affectation actuelle est celle du plan du jeu complet : lot **T08b**, `TASKS/JEU-COMPLET.md` l.773.
- **Équilibre** : environ **50 % de victoires par camp**, à mesurer (GD §10 l.338) ; c'est le rôle des **mesures de partie** prévues dans `TASKS/JEU-COMPLET.md` (lot T10a).
- **3 profils de réglage** (facile, moyen, dur) pour les essais internes du plaquage et de l'endurance. Ils sont sélectionnables uniquement dans les outils de développement ; le profil moyen est la référence de la V1 et aucun sélecteur de difficulté technique n'est livré aux joueurs.
- **Prison** (version 1, GD §9) : minuteur de 90 s au plus ; sauvetage par un allié (piratage de 10 s) ; interception du fourgon ; trahison (peine de 30 s, inscrite au profil).
- **Carte vivante** (`TASKS/TM3-fonctions-elements.md` l.223) : un porteur **plaqué** ou mis à terre lâche la caisse qu'il porte à deux mains ; un policier la **saisit**.

**Reste à décider** (plan `TASKS/JEU-COMPLET.md` §5.6 l.428-432 et l.1001 ; options en partie 8)

- La **chaleur** après l'arrestation (remise à 0 ou non).
- Le **lieu** de la réapparition (une planque loin de la police, ou autre).
- La **protection** à la réapparition (5 s proposées, sans source).
- Les **chiffres de l'endurance** (aucun aujourd'hui).
- Ce qui compte comme une **victoire** dans les mesures (sans définition aujourd'hui).
- Ce qui se passe si le bandit **se déconnecte** pendant qu'il est plaqué, à terre ou menotté.
- Trois petites règles que GD ne dit pas : 5 s menotté sur place (GD l.312 dit « réapparition directe »), un coup sur le policier qui annule les menottes, la mise à l'abri à pied seulement (partie 8.5).

**Contradictions et trous trouvés en lisant le code et les fiches**

- **La course ne marche pas en réseau aujourd'hui.** La vitesse de course n'est appliquée que sur la machine du joueur (`Source/HotPoint/Player/HotPointPersonnage.cpp` l.261 et l.290, sous `IsLocallyControlled()`). Le serveur ne voit pas la touche Maj d'un invité : il garde la vitesse de marche (l.65) et corrige l'invité qui court. Les essais de T02c n'ont pas de réseau (`HotPointPersonnage.h` l.6). C'est une lecture du code, pas encore vue en jeu : l'essai `HotPoint.T08a.EnduranceReseau` la confirmera d'abord. Une endurance « décidée par le serveur » exige donc de faire passer la course par le mouvement prédit d'Unreal (partie 7). C'est corrigé dans ce lot.
- **Affectation de la voiture saisie** : lot T08b, conformément à `TASKS/JEU-COMPLET.md` l.773.
- GD §8 l.325 range les chiffres du plaquage dans `Police.csv` (fichier d'Ibrahim) et ceux de l'endurance dans `Joueur.csv` (une seule ligne, partagée avec la session argent-sac). Les 3 versions demandent 3 jeux de chiffres qu'on change d'une touche : ils vont dans un fichier à nous, `Data/Arrestation.csv` (fiche T08a, « Données »). `GAME_DESIGN.md` l.325 sera mis à jour par la session documents (étape 12).
- **Aucune animation** de plaquage, de menottes ni de « se relever » dans le projet (recherche du 06/11 dans `Content/` et `D:\Hot Point\Exemples\GameAnimationSample` : rien sous ces noms). Elles appartiennent au lot TA1 (session personnages-joueurs, plan l.864-870).

## 2. Plaquer et menotter : ce que font les jeux appréciés

« O » = page ouverte et lue ; « S » = vu seulement dans l'extrait d'un moteur de recherche (non revérifié). Les numéros renvoient à la partie 9 (sources).

| Jeu | Comment on arrête | Portée et durées | Ce que perd l'arrêté | Où il revient | Garde-fous | Avis des joueurs | Sources |
|---|---|---|---|---|---|---|---|
| Jailbreak (Roblox) | **Maintenir E** près du criminel (généralisé le 03/09/2022). Taser : met au sol 2 s (3 s selon une autre section du wiki) | 10 studs ≈ **2,8 m** (1 stud = 0,28 m, d'après le taser de Prison Life [15] ; mon calcul). **1,5 s** entre deux arrestations. Taser : recharge 3,5 s s'il rate, 10 s s'il touche | Ses **objets** et sa **prime** ; **pas son argent** | Menotté **10 s** sur place (un complice le libère en maintenant E dans son dos), puis en cellule (5 s d'attente) ; prime ≥ 3 500 $ : haute sécurité | Policier qui ramasse l'argent d'un criminel : 45 s sans pouvoir arrêter. Arrêter un innocent coûte 25 $. Le policier touche la prime plus une somme fixe : 400 $ d'après une lecture de la page « Arrest », 25 $ puis 100 $ d'après sa section anecdotes (chiffre incertain [2][7]). Criminel qui se déconnecte ou se réinitialise : **sa prime va au policier le plus proche** | Policiers qui attendent à la sortie des braquages : frustrant. Serveurs pleins de policiers : évasion très dure (TV Tropes, avis résumés) | [1]-[8] O |
| Mad City (Roblox) | Maintenir E à courte portée ; les coéquipiers peuvent libérer un menotté | Portée non trouvée. **Depuis le 18/08/2023, on ne peut plus arrêter un joueur à terre** | Sa prime | Prime ≥ 10 000 $ : prison ; sinon base criminelle | Tuer au lieu d'arrêter : le policier n'a que **25 %** de la prime (arrêter : 100 %) | Non trouvé | [9]-[13] O |
| Prison Life (Roblox) | Menottes à petite portée ; taser 14,56 m, met au sol 3 s, recharge 3,4 s | **5 s** entre deux arrestations | — | En prison, **5 s** plus tard | 17/10/2025 : plus de réinitialisation quand on est tasé (avant, arrêter était « presque impossible ») | Gardes qui tasent au hasard (critique notée par le wiki) | [14][15] O |
| Jeu de rôle GTA (FiveM, QBCore, code lu) | **Plaquage** : Alt gauche, en courant | Plaquage : **< 2 m**, en courant à **> 2,5 m/s** ; la cible tombe **1 à 6 s** (au hasard), le plaqueur **0,15 s** ; **le serveur ne vérifie rien**. Menottes : **< 1,5 m** chez le joueur, le serveur **expulse au-delà de 2,5 m** ; animation d'environ **3,5 s**. Menottes souples (marche) ou fermes (immobile) | L'argent liquide est saisi (`/seizecash`) ; amende sur la banque | Prison : 1 « mois » = **60 s** réelles ; objets rendus à la sortie, perdus en cas d'évasion | Fuir en se déconnectant : interdit (10 à 20 min de présence obligatoire après un crime selon le serveur) | Plaquages payants jugés « juste un ragdoll au hasard » (forum cfx, 14/03/2025) | [16]-[24] |
| Plaquage payant (forum cfx) | Exemple publié | 2 m ; cible au sol **5 s** ; plaqueur **1,5 s** ; **3 s** entre deux plaquages | — | — | — | — | [20] O |
| GTA V (« Busted ») | Le joueur est arrêté s'il se laisse prendre (il peut résister : +2 étoiles) | — | Munitions, gilet, arme en main ; GTA III à San Andreas : armes et amende de 100 à 1 500 $ selon les étoiles | Devant le commissariat le plus proche | La recherche retombe (implicite, pas écrit) | — | [25] O |
| GTA Online | **Pas d'arrestation** : la police tire toujours. Le mode « Cops 'n' Crooks » a été annulé | — | — | — | — | — | [25] O, [26] S |
| Need for Speed (Most Wanted 2005 à Unbound) | Jauge « busted » : se remplit quand on est **à l'arrêt ou lent** avec des policiers tout près (« une douzaine de secondes », MW 2012) ; Unbound : on s'échappe en reprenant de l'élan | MW 2012 : environ 12 s | MW 2005 : amende et une marque de fourrière (3 marques : voiture saisie) ; Unbound : **les gains du jour ou de la nuit** ; Heat : bonus de réputation de la nuit | Point de voiture, planque | Unbound en ligne : l'arrêté **devient policier** | Jalopnik (14/12/2022) : « Getting busted means waving goodbye to your night's winnings » ; l'auteur finit par encaisser tôt. Steam, NFS Heat (12/06/2020) : perte jugée très agaçante | [27]-[35] |
| Payday 2 et 3 | Au sol, 30 s pour être relevé ; après 3 mises au sol, garde à vue | Garde à vue de **119 s** (Payday 2, Hard ou moins) ; Payday 3 : 60 à 90 s, plafond 150 s (S) | Les sacs tombent sur place ; retour avec 50 % des munitions | Échange d'otage | **Payday 3 (2023) : 30 s de garde à vue imposées à qui se reconnecte** après être tombé ou arrêté | — | [36]-[39] |
| Dead by Daylight | Le tueur porte le survivant ; il peut être forcé à le lâcher (assommé), et la jauge pour se dégager gagne alors 25 % | Se dégager : **16 s** d'adresse ; accrocher 1,5 s ; décrocher 1 s ; phases du crochet 70 s | — | — | Après le décrochage : **10 s de protection** contre la mise au sol et +10 % de vitesse (version 10.1.0, août 2026 [85]) ; anti-camping à 16 m | — | [40][41] O |

**Ce qu'on en retient**

1. **Le contact court suffit, avec une touche maintenue pour menotter.** Portées trouvées : 1,5 à 2,8 m pour les menottes (QBCore, Jailbreak), 1,5 à 4 m pour les plaquages (partie 4). Nos **1,5 m** sont au bas de ces fourchettes : la course à pied compte davantage.
2. **Le plaquage met au sol quelques secondes** : 1 à 6 s (QBCore, au hasard, critiqué), 5 s (exemple publié), 2 à 3 s (taser de Jailbreak). Nos **5 s** sont dans la fourchette, sans hasard.
3. **Menotter prend du temps** : environ 3,5 s (QBCore), 10 s de « fenêtre » dans Jailbreak. Nos **4 s** sont proches de QBCore.
4. **Un délai entre deux arrestations** existe partout : 1,5 s (Jailbreak), 3 s (plaquage publié), 5 s (Prison Life). Notre **protection de 5 s** après un plaquage raté joue ce rôle, et DbD donne 10 s après un sauvetage.
5. **Le serveur doit vérifier la distance.** QBCore ne le fait pas pour le plaquage (n'importe qui peut tricher) ; il le fait pour les menottes (expulsion au-delà de 2,5 m).
6. **On perd le butin, pas la fortune** : Jailbreak (objets et prime, pas l'argent), NFS Unbound (les gains de la nuit), Payday (les sacs). C'est notre règle (GD §8 : butin porté saisi, planque gardée).
7. **La déconnexion pour fuir est punie** : prime donnée au policier le plus proche (Jailbreak), 30 s de garde à vue imposées au retour (Payday 3), présence obligatoire de 10 à 20 min (serveurs FiveM).
8. **Arrêter un joueur à terre** : permis chez nous (GD §6), interdit par Mad City depuis 2023 (la raison n'a pas été trouvée). Mad City pousse plutôt à arrêter qu'à tuer (25 % de la prime si on tue). Chez nous, la police IA ne tire pas sur un « à interpeller » (GD §5) ; le coût pour un policier humain viendra avec l'Intégrité (version 1).
9. **Ce que les joueurs détestent** : les policiers qui attendent à la sortie (Jailbreak), le hasard du plaquage (FiveM), la perte de toute une nuit de gains (NFS). D'où notre réapparition **loin** des policiers, un plaquage sans hasard, et une perte limitée au butin porté.

## 3. Endurance et course : ce que font les jeux appréciés

| Jeu | Règle | Chiffres | Avis des joueurs | Sources |
|---|---|---|---|---|
| **Payday 2** (valeurs des fichiers du jeu) | Une seule barre d'endurance | Réserve **50** ; baisse de **2/s** en course ; remonte de **3/s** après **1 s** de pause ; la course ne reprend qu'au-dessus de **4** (8 %) ; un **saut coûte 2** (4 %) ; marche **3,50 m/s**, course **5,75 m/s**. L'armure change la réserve de ×1,025 à **×0,70**. Calcul : **25 s** de course pleine (environ 144 m) ; recharge complète en 1 + 16,7 s ; armure la plus lourde : 17,5 s | Non trouvé | [52][53][54] O |
| GTA Online | Compétence « Endurance » de 0 à 100 % | Au maximum : course **illimitée** ; avant, endurance vide = perte de vie. Durée au niveau bas : non trouvée | Non trouvé | [55] O |
| Red Dead Redemption 2 | Barre et « cœur » d'endurance | Le cœur se vide en 90 min réelles ; secondes de course : non trouvées | Non trouvé | [56] O |
| Hunt: Showdown | Barre de course à part | Vide, elle **ralentit** la course sans arrêter le joueur ; chiffres non trouvés | Non trouvé | [57] O |
| Fortnite (chapitres 4 et 5) | Sprint tactique limité par l'endurance | Chapitre 5 : sprint 20 % plus lent et recharge +1 s ; **retour arrière** au patch 28.10 | Colère des joueurs (« courir dans la boue ») ; Epic est revenu en arrière | [58][59][60] |
| Call of Duty Warzone, Modern Warfare 4 | Sprint tactique limité | — | Sondage de mai 2024 : **65 % de 19 414 votants** veulent un sprint illimité ; MW4 (bêta d'août 2026) retire le sprint tactique par défaut | [61][62] |
| Dying Light 2 | Endurance du parkour | Retirée du parkour en août 2025 (elle reste au combat) | Choix des développeurs pour la fluidité | [63] O |
| Dead by Daylight | Pas d'endurance ; le chasseur est plus rapide | Survivant **4,0 m/s**, tueur **4,6 m/s** (115 %). Une limite de **40 s** de course avait été prévue (vitesse « fatigué » 3,5 m/s, 87,5 %), jamais activée. « Bloodlust » : le tueur gagne +0,2 / +0,4 / +0,6 m/s après 15 / 25 / 35 s de poursuite, pour finir les boucles sans fin. Poursuite perdue au-delà de 18 m et 8 s hors de vue | Chiffre officiel (juillet 2024) : environ **1 min de poursuite** par survivant et par partie ; un joueur parle de 22 s par poursuite au haut niveau | [42][45][46] O |

**Ce qu'on en retient**

1. **Payday 2 est le seul jeu trouvé avec une endurance complète et chiffrée**, et ses vitesses sont presque les nôtres : marche 3,50 m/s (nous 3,5), course 5,75 m/s (nous 6). Rapport course / marche : Payday 1,64 ; DbD 1,77 ; nous 1,71 (calcul). On reprend donc **son modèle tel quel**, en unités : réserve **50**, baisse **2/s** en course (25 s), recharge **3/s** après **1 s** sans courir (16,7 s), reprise au-dessus de **4** (8 %), **2** par saut (4 %).
2. **Qui gagne la poursuite à pied** : à vitesse égale, l'écart ne bouge pas. Dès que le fuyard est vide (3,5 m/s), le poursuivant reprend 2,5 m/s, soit 10 m en 4 s (calcul). **Une petite différence de réserve suffit à décider.** C'est ce que veut GD §3 (« sans elle, une course à pied ne finit jamais »).
3. **Les joueurs détestent une endurance qui gêne les déplacements ordinaires** (Fortnite, Warzone, Dying Light 2), pas une endurance qui décide une poursuite. D'où : une barre **généreuse** (25 s, soit environ 150 m), bien **visible**, et aucune autre punition (le sac ne ralentit pas : ASR 5.3). Seul le saut coûte un peu, comme dans Payday 2 (4 % de la barre) : sauter sans fin ne doit pas remplacer la course.
4. **Les trois versions de l'ARRÊT J1** se tirent des chiffres trouvés, sans invention : la réserve de Payday avec l'armure la plus lourde (× 0,70, soit **35** unités) sert de réserve « réduite » pour le camp qu'on veut désavantager. Les vitesses de baisse et de recharge ne changent pas : **17,5 s** de course, recharge en **11,7 s**, reprise à **11 %** (calcul).
5. **Pas retenu au prototype** :
   - l'élan du poursuivant de DbD (« Bloodlust ») : la police a déjà le nombre (10 contre 5) et les policiers IA ; GD l.383 s'inquiète plutôt d'une police **trop forte** à pied. La durée des poursuites est mesurée par T10a (fiche T08a, A18) ;
   - la perte de vie à endurance vide (GTA Online) : elle mélangerait l'endurance et la santé.

## 4. Plaquage et protection : les chiffres

| Jeu ou script | Portée | Au sol | Délai avant de replaquer | Si le plaquage rate | Sources |
|---|---|---|---|---|---|
| **TAM_Tackle** (FiveM) | **1,5 m** | **5 s** | **5 s** | — | [66] O |
| QBCore (le plus répandu) | < 2 m, en courant à plus de 2,5 m/s | 1 à 6 s au hasard | aucun | aucune pénalité | [17][64] O |
| esx_ktackle (police seulement) | 3,0 m | environ 6 s | 10 s | — | [65] O |
| vzn-tackle | 4,0 m | 5 s | 10 s | 29 % de réussite sur une cible qui court ; 30 % de chances que le plaqueur tombe 1,5 à 2 s | [67] O |
| Exemple du forum cfx | 2,0 m | 5 s (plaqueur au sol 1,5 s) | 3 s | — | [20] O |
| Dead by Daylight (frappe du tueur) | élan de 0,3 s, environ 2 m | — | ralenti 2,7 s après un coup | ralenti 1,5 s après un raté | [42] O |

| Protection après une capture ratée | Durée | Sources |
|---|---|---|
| Dead by Daylight, après un décrochage | 5 s (2022, extrait) → 15 s + 10 % de vitesse (novembre 2025) → **10 s + 10 % de vitesse** (version 10.1.0, août 2026, page ouverte) ; s'arrête si la victime fait une action bruyante (essai 9.3.0) | [47][50][84][85] |
| World of Warcraft (joueur contre joueur) | durées des contrôles 100 % → 50 % → 25 % → immunité ; remise à zéro après 18 à 20 s | [69] O |
| League of Legends | un contrôle ne descend jamais sous 0,3 s | [70] O |

**Ce qu'on en retient**

1. **Nos chiffres de GD §8 sont exactement ceux de TAM_Tackle** : 1,5 m, 5 s au sol, 5 s avant de pouvoir replaquer. Ils sont gardés pour la version « moyen ».
2. **Pas de hasard** (contrairement à QBCore, critiqué [20]) et **pas d'élan** : le contact suffit (GD §8, comme Jailbreak). Il n'y a donc pas de « plaquage raté » au sens de DbD : un appui sur E hors de portée ne fait rien.
3. **Un plaquage qui ne finit pas en arrestation est rare** : les menottes (4 s) tiennent dans le temps au sol (5 s). Il rate seulement si un allié frappe le policier, si le policier tombe à terre, ou s'il tarde. Les 5 s de protection suffisent alors ; le bonus de vitesse de DbD n'est **pas retenu** (il servirait surtout dans ce cas rare). Les mesures de T10a compteront ces plaquages sans arrestation.
4. **La portée « dure »** se prend chez QBCore (**2,0 m**) ; le temps au sol « dur » chez esx_ktackle (**6 s**) ; la protection « facile » chez DbD (**10 s**).

## 5. Après l'arrestation : recherche, réapparition, protection, déconnexion

| Jeu | Recherche après l'arrestation | Où l'on revient | Protection | Déconnexion pour fuir | Sources |
|---|---|---|---|---|---|
| Jailbreak | La prime **tombe à l'arrestation** (elle est encaissée par le policier) ; depuis 2023, elle **reste après la mort** | En cellule (prime ≥ 3 500 $ : haute sécurité). Un criminel tué revient à une base criminelle ; un détenu tué reste en prison : le wiki conseille donc de **tuer** les détenus plutôt que de les arrêter | — | Qui quitte, se réinitialise ou change d'équipe : **le policier le plus proche encaisse sa prime** | [2][4][5][76] O |
| Mad City | Arrêté ou tué : la prime tombe | Prime < 10 000 $ : base criminelle ; au-dessus : prison | — | Non trouvé | [10] O |
| Prison Life | — | Arrêté : détenu ; tué : entrepôt, loin de la prison | — | Non trouvé | [77][78] O |
| NFS Heat | Recherche et multiplicateur **remis à zéro** ; perte d'une part de la banque ; fin de la nuit | Garage | — | Non trouvé | [82] O |
| GTA V | La recherche retombe (implicite) | Devant le commissariat | — | — | [25] O, [79] S |
| GTA Online | Pas d'arrestation ; recherche gardée à la mort | — | Mode fantôme 2 min contre celui qui vous tue 3 fois en 5 min ; mode passif (30 s pour en sortir, 5 min avant de le reprendre) | « Bad Sport » pour qui quitte tôt (chiffres non trouvés) | [80][81] O, [100] S |
| Dead by Daylight | — | — | Après un sauvetage : **10 s** (10.1.0, août 2026 ; 15 s avant) ; à l'essai en 9.3.0 : 30 s, **perdues dès une action bruyante** ; anti-camping avec 7 s de grâce | Sanctions qui montent (rien, 5 min, 15 min… jusqu'à 72 h) ; un robot remplace le joueur | [83][84][85][97] O, [98] S |
| Sea of Thieves | — | Un navire coulé réapparaît **hors de vue** de celui qui l'a coulé (patch 1.0.2) | — | Non trouvé | [86] S |
| Combat Arms | — | — | Bouclier de **3 s**, coupé si l'on tire | — | [87] S |
| Payday 2 et 3 | — | — | — | Quitter et revenir ne libère pas (Payday 2) ; **30 s de garde à vue imposées au retour** (Payday 3) | [36][38] O |
| DayZ, Rust, FiveM | — | — | — | Le corps reste en jeu : 15 s (DayZ, extrait), sans limite (Rust, extrait), clone de 15 s visible à 100 m (FiveM, code lu) ; serveurs FiveM : inventaire vidé si l'on quitte une scène | [92][93] S, [94][95] O |

**Ce qu'on en retient**

1. **Aucun jeu trouvé ne garde la recherche après une arrestation** : Jailbreak, Mad City et NFS Heat la remettent à zéro. Seule la **mort** garde la prime (Jailbreak, depuis 2023). Chez nous, la mise à terre ne change pas la chaleur ; l'arrestation la remettrait à 0 (décision 8.1).
2. **Revenir à un point fixe connu crée un piège** : les joueurs se plaignent des policiers qui attendent à la sortie (Jailbreak, partie 2) ; Sea of Thieves fait réapparaître hors de vue. Nos 6 planques de la ville neuve sont toutes à plus de 550 m du commissariat (mon calcul d'après `Lieux_VilleNeuve.csv` : de 551 m pour PLANQUE_5 à 1 556 m pour PLANQUE_3).
3. **La protection est courte et se perd si l'on agit** : 10 s (DbD), 3 s coupées par un tir (Combat Arms). Elle n'a de sens que si le bandit reste recherché : avec une chaleur remise à 0, personne ne peut le plaquer de toute façon (GD §8).
4. **La déconnexion ne doit pas sauver le butin** : la règle la plus simple pour un serveur qui décide de tout est celle de Jailbreak (le policier le plus proche est crédité). Payday 3 ajoute une attente au retour ; au prototype, rien n'est gardé entre deux connexions (PR l.45), donc rien à attendre.
5. **Un défaut à éviter** : si être tué coûte moins qu'être arrêté, la police tue au lieu d'arrêter (Jailbreak) ou l'inverse (Mad City paie moins la mort). Chez nous, la police IA ne tire pas sur un « à interpeller » (GD §5) et un bandit mis à terre peut être menotté (GD §6) : les deux chemins finissent pareil, par l'arrestation. Les mesures compteront les arrestations après plaquage et après mise à terre.

## 6. Mise à l'abri, prison (version 1) et mesures de partie

**Mise à l'abri et extraction**

| Jeu | Règle | Durée | Ce qui interrompt | Sources |
|---|---|---|---|---|
| Jailbreak, Mad City | Livrer le butin à une base criminelle | Non trouvée | Les policiers attendent devant (critiqué) | [74][75][10] O |
| NFS Heat | Rentrer au garage transforme la recherche en réputation | — | — | [82] O |
| Hunt: Showdown | Extraction | **20 s** (2018) ; 30 s ailleurs | Bouger ou être mis à terre (extrait) | [104] O, [105] S |
| The Division | Couper la corde, attendre l'hélicoptère | 6 s, puis environ 90 s | Les sacs tombent si la corde est coupée | [101][102] O, [103] S |
| The Finals | Voler une caisse en cours d'encaissement | 6 à 7 s | Être interrompu | [106] S |
| Arc Raiders | Ascenseur ou trappe | environ 90 s (bruyant) ou 15 s (discret) | **Sortir de la zone arrête le compte** | [107] S |

Ce qu'on en retient : nos **10 s** (GD §10) sont dans la fourchette des extractions courtes (6 à 20 s). Le compte repart à zéro si le bandit est vu, sort de la planque, ou est plaqué ou mis à terre (Hunt, Arc Raiders). Plusieurs planques et points d'extraction répartis évitent le « camping » devant une base unique (Jailbreak).

**Prison (version 1, lot T08d)**

| Jeu | Durée | Sortie | Sources |
|---|---|---|---|
| Payday 2 | **119 s** (Hard ou moins) ; au-dessus, échange d'otage (5 s + 30 s par civil tué) | Échange ; quitter ne libère pas | [36] O |
| Payday 3 | 60 à 90 s, +10 à 20 s par otage tué, plafond 150 s | Échange | [39] S |
| Dead by Daylight | 70 s par phase (2 phases), un allié décroche en 1 s | Sauvetage ; anti-camping | [83] O |
| Jailbreak | Pas de minuteur : il faut s'évader ; un allié libère un menotté en **10 s** (plus après une 2e arrestation) | Évasion | [1][2] O |
| FiveM (qb-prison) | 1 « mois » = 60 s, sans maximum ; travaux en prison (−1 à 2 mois) | Évasion : barre de 5 à 10 s puis mini-jeu de 30 s ; alarme 5 min | [18] O |
| Sea of Thieves | Cachot : au moins 5 min avant un vote de libération | Vote de l'équipage | [89] O |

Ce qu'on en retient : **90 s au plus** (GD §9) est au bas de la fourchette des jeux (60 à 150 s). La plainte principale des joueurs est l'**ennui** d'une longue peine [91]. Le sauvetage de **10 s** (GD §9) est celui de Jailbreak. Aucune peine réduite contre une dénonciation n'a été trouvée : la trahison de GD §9 (30 s) n'a pas de repère dans les jeux ; son chiffre est celui de GD.

**Mesures publiées par les jeux asymétriques**

| Jeu | Ce qu'ils mesurent | Chiffres | Sources |
|---|---|---|---|
| Dead by Daylight | Taux d'élimination visé | **environ 60 %**, parties avec déconnexion exclues (février 2024) | [111] S |
| Dead by Daylight | Taux par tueur ; taux d'évasion ; choix des joueurs | 52 à 63 % (septembre 2022) ; graphiques 2025-2026 | [112][113] O |
| Dead by Daylight | Temps de poursuite | environ 1 min par survivant et par partie | [46] O |
| Dead by Daylight | Abandons | comptés à part (10.2.0) | [114] O |
| Evolve | Victoires par camp ; durée d'une partie ; **temps avant la première rencontre** | monstre 51,9 % ; 9 min 46 par partie ; **2 min 23** pour trouver le monstre | [115] O |
| Evolve | Victoires des chasseurs en version d'essai | 51,5 % | [116] S |
| Jailbreak, Mad City, serveurs GTA RP | — | Non trouvé | — |

Ce qu'on en retient : notre but de **50 % par camp** (GD §10) est celui qu'Evolve a atteint (51,9 %) ; DbD vise 60 % pour le tueur. Les mesures utiles, tirées de DbD et d'Evolve : victoires par camp, temps avant la première rencontre, durée des poursuites, arrestations par heure, part du butin mis à l'abri, déconnexions pendant une poursuite (comptées à part, comme DbD). Les deux conférences GDC trouvées (Friday the 13th, Jaffe) ne donnent pas de mesures [117][118].

## 7. Méthode technique dans Unreal 5.8 (en-têtes vérifiés le 06/11)

Les chemins sont relatifs à `C:\Program Files\Epic Games\UE_5.8\Engine\` ; « l. » = ligne relue pour cette étude.

### 7.1 Endurance et course, prédites et décidées par le serveur

- **Pourquoi** : aujourd'hui la course n'existe que sur la machine du joueur (partie 1). Si l'endurance était un simple chiffre répliqué, le joueur courrait chez lui pendant que le serveur le ferait marcher : saccades et triche possible.
- **Méthode retenue** : un composant de mouvement à nous, dérivé de `UCharacterMovementComponent`, branché dans le constructeur du personnage.
  - Branchement : `FObjectInitializer::SetDefaultSubobjectClass` (`Source/Runtime/CoreUObject/Public/UObject/UObjectGlobals.h` l.1459) sur `ACharacter::CharacterMovementComponentName` (`Source/Runtime/Engine/Classes/GameFramework/Character.h` l.501).
  - **« Je veux courir » voyage dans chaque mouvement enregistré** (`Source/Runtime/Engine/Classes/GameFramework/CharacterMovementComponent.h`) : drapeau `FLAG_Custom_0` (l.3136), écrit par `FSavedMove_Character::GetCompressedFlags` (l.3117), relu par `UpdateFromCompressedFlags` (l.2462). Le mouvement enregistré garde aussi l'endurance (`SetMoveFor` l.3087, `PrepMoveFor` l.3114, `CanCombineWith` l.3108, `Clear` l.3084). Il est créé par `FNetworkPredictionData_Client_Character::AllocateNewMove` (l.3257), via `GetPredictionData_Client` (l.2343).
  - **La vitesse** : `GetMaxSpeed` (l.1324) rend la course seulement si elle est demandée, que l'endurance n'est pas vide, que le joueur n'est pas « épuisé », qu'il est au sol, qu'il n'a rien de lourd dans les mains et qu'il n'est pas plaqué. Elle applique aussi les facteurs de vitesse : objet lourd (75 % ou 100 % selon l'objet, ni course ni saut ; `OnObjetLourd`, argent-sac) et mitrailleuse en main (70 %, GD §6, `Data/Armes.csv` ; `OnArmeEnMain`, Weapons). Un facteur change rarement (prendre ou lâcher) : une seule petite correction possible à ce moment.
  - **L'endurance baisse et remonte** dans `OnMovementUpdated` (l.2243). Le même calcul tourne chez le joueur (prédiction, aucune attente) et sur le serveur (décision).
  - **Écart entre les deux** : le client envoie son endurance avec ses mouvements (`FCharacterNetworkMoveData` étendu, `Source/Runtime/Engine/Classes/GameFramework/CharacterMovementReplication.h` l.95, `ClientFillNetworkMoveData` l.133, `Serialize` l.140 ; conteneur l.174, posé par `SetNetworkMoveDataContainer`, `CharacterMovementComponent.h` l.2702). Le serveur compare dans `ServerCheckClientError` (l.2433). Au-delà d'un seuil, il renvoie la bonne valeur dans une réponse étendue (`FCharacterMoveResponseDataContainer`, `CharacterMovementReplication.h` l.343, `ServerFillResponseData` l.362, `Serialize` l.367 ; posée par `SetMoveResponseDataContainer` l.2728 ; reçue par `ClientHandleMoveResponse` l.2622). Le client rejoue alors ses mouvements à partir de la valeur du serveur.
  - **Éprouvée** :
    - documentation d'Epic, « Understanding Networked Movement in the Character Movement Component » (sections « Extending Saved Move Data » et « Handling Client Error and Corrections ») : https://dev.epicgames.com/documentation/en-us/unreal-engine/understanding-networked-movement-in-the-character-movement-component-for-unreal-engine ;
    - page de la communauté « Authoritative Networked Character Movement » (drapeau de course dans le mouvement enregistré, rejoué après une correction) : https://unrealcommunity.wiki/authoritative-networked-character-movement-ss8pvvmn ;
    - extension libre (MIT) *PredictedMovement* de Vaei : endurance prédite, état « épuisé », correction par `ServerCheckClientError` au-delà d'un seuil, préparée pour 5.8 (journal des versions) : https://github.com/Vaei/PredictedMovement. Lue comme modèle ; rien n'est copié. Si du code est repris, une ligne va dans `Docs/Licences/LISTE.md`.
  - **Pas retenu** :
    - `Mover` : expérimental (plan `TASKS/JEU-COMPLET.md` l.1054) ;
    - un appel « je cours » séparé du mouvement : il contourne la prédiction (forum d'Epic : https://forums.unrealengine.com/t/custom-ucharactermovementcomponent-replicating-more-than-just-the-compressed-flags/463518).
- **Policier IA** : même composant ; son contrôleur (T07b) demande à courir comme un joueur. Mêmes règles.

### 7.2 Plaquage

- **La demande** : le policier appuie sur E en regardant le bandit. Le chemin existe : `ServeurDebutInteraction` (`Source/HotPoint/Player/HotPointPersonnage.cpp` l.455). Il envoie aussi l'heure à laquelle il voyait la cible, comme le tir de T05b (`ServeurDemandeTirer(..., double TempsVue)`, `Source/HotPoint/Weapons/HotPointArmes.h` l.122).
- **Ce que vérifie le serveur** : le demandeur est policier, à pied, debout ; la cible est recherchée (état Core), à pied, ni à terre, ni plaquée, ni protégée ; la distance est d'au plus 1,5 m.
  - La distance se mesure sur la position de la cible **à l'instant où le policier la voyait**, rejouée par l'historique des positions de T05b (`UHotPointArmes::PositionA`, `HotPointArmes.cpp` l.126-152). Le recul est borné par `rembobinage_max_s` (0,3 s, `Data/Tir.csv`).
  - Pourquoi : à 6 m/s de course et 100 ms d'aller-retour, la cible a bougé de 0,6 m entre ce que voit le policier et ce que sait le serveur (mon calcul). Sans ce rejeu, un plaquage vu « au contact » serait souvent refusé.
- **L'état « plaqué »** : un état répliqué sur un composant du personnage, comme « à terre » (`UHotPointSante`, `ReplicatedUsing = OnRep_ATerre`, `Source/HotPoint/Weapons/HotPointSante.h`). Le déplacement est coupé par `DisableMovement` (`CharacterMovementComponent.h` l.1365) sur le serveur. La posture est appliquée chez tout le monde par la fonction de réplication (modèle `UHotPointSante::AppliquerPosture`).
- **Les fins** (fin du plaquage, fin de la protection) : une heure du serveur répliquée, lue avec `AGameStateBase::GetServerWorldTimeSeconds` (`Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h` l.72). Chaque écran affiche le même compte à rebours.
- **Policier IA** : la même fonction du serveur, appelée par son contrôleur (T07b), sans passer par le réseau.

### 7.3 Menottes

- **Action maintenue, chronométrée par le serveur** : le mécanisme existe déjà (`CibleMaintenue`, `DureeMaintienServeur`, `HotPointPersonnage.cpp` l.240-256). Il annule si la cible sort de la portée (+ 80 cm de marge pour le réseau), si elle n'est plus disponible, ou si le policier monte en voiture ou tombe à terre.
- Le personnage répond déjà à E pour « Relever » (T05a, `UHotPointSante::InfoReleve`). « Plaquer » et « Menotter » s'ajoutent de la même façon (prévu par le commentaire de `HotPointPersonnage.h` l.21).
- **Fin** : l'événement Core `OnArrestation(Policier, Bandit)` existe déjà (`Source/HotPoint/Core/HotPointEvenements.h`, `DiffuserArrestation`).

### 7.4 Saisie et réapparition

- **Ordre sur le serveur** : d'abord `DiffuserArrestation` (le sac, les poches et l'objet porté sont saisis par leurs modules, qui écoutent) ; ensuite le personnage est détruit et un nouveau est créé.
  - Modèle déjà codé pour le policier : `UHotPointSante::Reapparaitre` (`HotPointSante.cpp` l.172-187 : `UnPossess`, `Destroy`, `RestartPlayer`).
  - Le nouveau personnage repart avec le couteau, le pistolet et 36 munitions : c'est l'équipement de départ de T05b. Les armes en plus disparaissent avec l'ancien personnage.
- **Lieu** : `AGameModeBase::RestartPlayerAtTransform` (`Source/Runtime/Engine/Classes/GameFramework/GameModeBase.h` l.443), à la planque choisie.
  - Les planques sont les lignes `PLANQUE` de `DT_Lieux`, lues directement (les modules ne s'appellent pas entre eux), et `HotPointLieuxGeometrie::EstDedans` (module `Data`) dit si une position est dedans (accord avec la session fouille, fiche T06a, tableau « Partage »). Sur la ville neuve : les 6 planques de `Data/VilleNeuve/Lieux_VilleNeuve.csv`.

### 7.5 Mise à l'abri

- Le bandit appuie sur « E — Mettre à l'abri » (GD l.51) ; le serveur écoute `OnPlanque` (diffusé par la fouille, fiche T06a, E12) et `OnVuParPolice` (police), vérifie avec `HotPointLieuxGeometrie::EstDedans` et compte les 10 s.
- La progression n'est envoyée qu'au joueur concerné : `COND_OwnerOnly` (`Source/Runtime/CoreUObject/Public/UObject/CoreNetTypes.h` l.20) avec `DOREPLIFETIME_CONDITION` (`Source/Runtime/Engine/Public/Net/UnrealNetwork.h` l.277).
- Fin : un nouvel événement Core « mis à l'abri » (à demander à Ibrahim), écouté par la session argent-sac, qui range le butin dans la réserve.

### 7.6 Mesures de partie (T10a)

- Un sous-système du monde, sur le serveur seulement (comme `UHotPointEvenements`), abonné aux événements Core.
- Une ligne par événement dans `Saved/Mesures/arrestation.csv`, au format commun à toutes les sessions (colonnes `partie` = `FApp::GetSessionId()`, `Source/Runtime/Core/Public/Misc/App.h` l.292, puis `temps_s` et `joueur` ; fiche T08a, A17) : `FPaths::ProjectSavedDir` (`Source/Runtime/Core/Public/Misc/Paths.h` l.290), `FFileHelper::SaveStringToFile` (`Source/Runtime/Core/Public/Misc/FileHelper.h` l.196) avec `FILEWRITE_Append` (`Source/Runtime/Core/Public/HAL/FileManager.h` l.20). Un résumé toutes les 10 min et à l'arrêt du serveur.
- **Pas retenu** :
  - l'extension `FileLogging` d'Epic (JSON dans `Saved/Analytics/`, `Plugins/Runtime/Analytics/FileLogging/Source/FileLogging/Private/FileLogging.cpp` l.39) : un CSV s'ouvre directement dans un tableur ;
  - `FCsvProfiler` (`Source/Runtime/Core/Public/ProfilingDebugging/CsvProfiler.h` l.60 et l.85) : il reste l'outil des images par seconde, déjà utilisé par le projet.

### 7.7 Essais

- **Réseau** : 2 joueurs simulés, 50 ms par sens, 1 % de pertes. Modèle : `Source/HotPoint/Tests/HotPointT05aTest.cpp` l.1080-1095 (`FLevelEditorPlayNetworkEmulationSettings`, `Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlayNetworkEmulationSettings.h` l.43, l.49, l.31).
- **Serveur dédié simulé** : `PIE_Client` (`Source/Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h` l.100), modèle `Source/HotPoint/Personnages/Tests/HotPointTP1ReseauTest.cpp` l.692.
- **Client tricheur** : chaque demande refusée (trop loin, pas recherché, trop tôt) est écrite au journal ; modèle de T05b (`HotPoint.T05b.*`).

## 8. Les décisions à prendre (posées au créateur dans la fiche T08a)

**Réponse du créateur (06/11, au soir)** : « Oui, je valide tout » : les 5 recommandations sont retenues (8.1 A, 8.2 A, 8.3 A, 8.4 C, 8.5 A).

### 8.1 La chaleur après l'arrestation

- **A : remise à 0** ; le statut « recherché » tombe.
  - Vient de : Jailbreak et Mad City (la prime tombe à l'arrestation) [2][4][10] ; NFS Heat (recherche remise à zéro) [82] ; GTA V (implicite) [25].
  - Dans POINT CHAUD : pas d'arrestations en boucle. Personne ne peut plaquer le bandit tant qu'il ne recommet pas un délit : aucune protection n'est alors nécessaire (point 3 de la partie 5).
  - La prime (version 1) : GD §8 l.313 dit qu'« une prime est ajoutée sur sa tête » à l'arrestation. C'est la prime que touchent les policiers (GD §5 l.139) : comme dans Jailbreak, elle est payée à l'arrestation, puis retombe à 0 avec la chaleur. La formulation de l.313 est envoyée à la session documents.
- **B : la chaleur redescend d'un palier seulement.** Aucun jeu trouvé ne fait ainsi.
  - Dans POINT CHAUD : le bandit reste recherché ; il faut une protection à la réapparition (DbD : 10 s, perdue dès une action bruyante [84][85]).
- **C : la chaleur est gardée.** Aucun jeu trouvé.
  - Dans POINT CHAUD : risque d'être repris dès la réapparition, contraire au principe « une perte limitée au butin porté » (partie 2).
- **Recommandé : A.** **Choisi par le créateur : A** (06/11).

### 8.2 Le lieu de la réapparition

- **A : une planque tirée au hasard parmi celles où aucun policier (humain ou IA) n'est à moins de 50 m.** S'il n'y en a aucune : la planque dont le policier le plus proche est le plus loin.
  - 50 m = la distance de l'étiquette rouge (GD §8 l.299) : au-delà, un policier ne reconnaît pas un recherché. Repère : Sea of Thieves fait réapparaître hors de vue [86].
  - Au hasard : la police ne peut pas deviner où attendre.
- **B : une « base des bandits » fixe**, comme Jailbreak et Mad City [74][10].
  - Avis : les policiers qui attendent à la sortie sont jugés frustrants [8].
- **C : devant le commissariat**, comme GTA V [25].
  - Dans POINT CHAUD : c'est là que les policiers réapparaissent (T08c) : un piège.
- **Recommandé : A.** **Choisi par le créateur : A** (06/11).

### 8.3 Le bandit qui se déconnecte pendant qu'il est plaqué, à terre ou menotté

- **A : c'est une arrestation** : le butin est saisi, le policier qui le tenait est crédité (mesures ; prime en version 1).
  - Vient de : Jailbreak (qui quitte donne sa prime au policier le plus proche) [4] ; Payday 3 (garde à vue imposée au retour) [38] ; serveurs FiveM (inventaire vidé si l'on quitte une scène) [95].
- **B : c'est une mise à terre** : le sac tombe au sol, un bandit ou un policier peut le prendre (règle d'argent-sac pour une fuite, ASR 5.8).
- **C : rien de spécial** : le butin part avec lui. Au prototype, rien n'est sauvegardé (PR l.45), donc il le perd quand même ; en version 1, se déconnecter sauverait le butin.
- **Recommandé : A**, **choisi par le créateur** (06/11) (pour un bandit déjà tenu : plaqué, à terre ou menotté ; un bandit en fuite qui se déconnecte suit la décision ASR 5.8 de la session argent-sac : tout tombe au sol).
  - Différence avec le plan (`TASKS/JEU-COMPLET.md` l.1001, « il tombe au sol ») : le plan parlait du bandit en fuite. Pour un bandit déjà tenu, faire tomber le sac priverait le policier de son arrestation au moment où il l'a gagnée.

### 8.4 Ce qui compte comme une victoire dans les mesures (but : environ 50 % par camp, GD §10)

- **A : par « cavale »** : une cavale commence quand le bandit devient recherché ; elle finit par une **arrestation** (victoire de la police) ou par le **retour à chaleur 0** sans arrestation (victoire du bandit). Comme le taux d'élimination de DbD, compté par partie [111][112].
- **B : par butin** : butin mis à l'abri (bandit) ou saisi (police), en pièces.
- **C : les deux**, A étant le chiffre principal et B affiché à côté.
- **Recommandé : C**, **choisi par le créateur** (06/11). A dit qui gagne les poursuites ; B dit si voler rapporte. Les déconnexions pendant une cavale sont comptées à part, comme DbD [111].

### 8.5 Trois petites règles que GAME_DESIGN ne dit pas

- **(a) 5 s menotté sur place avant la réapparition.** GD l.312 dit « réapparition directe ». Repères : Prison Life (réapparition 5 s plus tard [14]), Jailbreak (10 s menotté sur place [1]). Pourquoi : tout le monde voit l'arrestation, et le policier voit qu'il a gagné.
- **(b) Un coup ou une balle sur le policier annule les menottes.** GD ne dit rien. Repères : des complices libèrent un menotté (Jailbreak [1], Mad City [9]) ; dans DbD, le tueur assommé lâche le survivant [41]. Pourquoi : les alliés ont un rôle ; c'est une violence (le sauveur devient « armé », GD §5).
- **(c) La mise à l'abri à pied seulement.** GD §10 ne précise pas. Pourquoi : en voiture, la police IA ne voit pas le bandit (fiche T07a l.36) : la mise à l'abri serait sans risque ; et il faut sortir le butin pour le ranger (logique du réel, GD §3).
- Options : **A** oui aux trois ; **B** non aux trois (réapparition directe, menottes qu'on ne peut pas interrompre, mise à l'abri aussi en voiture) ; **C** une par une. **Recommandé : A.** **Choisi par le créateur : A**, oui aux trois (06/11).

### 8.6 Après la décision « comme un vrai criminel » (06/11 au soir) : le bandit mis à terre par un PNJ qui se déconnecte

- Le fait nouveau : un PNJ volé peut frapper ou tirer (15 % des volés au départ, `TASKS/TM2-circulation-pietons.md` l.36, repère du mod « JP-StreetRobbery » cité par T06d) ; santé à zéro, le bandit est à terre (GD §6 l.178-179) et lâche son sac (GD §4 l.78). Il peut donc être à terre **sans aucun policier autour**.
- La réponse 3 (« à terre qui se déconnecte = arrestation ») a été donnée pour un bandit **tenu par la police** : sa raison (ne pas priver le policier de son arrestation, Jailbreak, Payday 3 [4][38]) ne vaut que si un policier est là.
- **A : son butin tombe au sol**, comme pour un fuyard (ASR 5.8 d'argent-sac) ; avec un policier à moins de 50 m (distance de l'étiquette rouge, GD §8 l.300), la réponse 3 s'applique.
- **B : arrestation quand même** : butin saisi, aucun policier crédité (une « arrestation sans policier » dans les mesures).
- Dans les deux cas, se déconnecter ne sauve pas le butin. **Recommandé : A** : pas d'arrestation sans policier, et le sac au sol relance la course entre bandits et police (GD §4).
- **Choisi par le créateur (06/11 au soir) : A**, avec un délai : « oui au sol mais il reste 20 min, après ça disparaît, ça évite de saturer le jeu ». Le délai d'un sac au sol est la question Q7 de la session argent-sac (5, 3 ou 10 min proposées, fiche T06s) : la réponse lui est transmise.
- **Mise à jour du 07/11** : le créateur a ramené la durée d'un sac au sol à **5 min** (« on redescend à 5 min », fiche T06s S2, commit 7ef9d92) ; c'est la règle commune à tout sac au sol, y compris ce cas.
- Les autres effets de la décision ne demandent aucun choix (tableau de la fiche T08a, partie « Comme un vrai criminel ») : aucun chiffre d'`Arrestation.csv` ne change.

### Décisions d'autres sessions qui bloquent ce système

- `TASKS/JEU-COMPLET.md` §7, **décision 1** (carte du jeu) : les planques de la réapparition et le lieu des essais (quartier gris ou ville neuve).
- **Décision 2** (qui fait la police IA) : à qui livrer les fonctions de A4 (T07b, ordinateur d'Ibrahim ou ce PC).
- **ASR 5.8** (session argent-sac) : ce qui se perd à l'arrestation et à terre ; A8, A9 et 8.3 suivent sa réponse. Et sa question sur les **armes mises à l'abri** (A11).

## 9. Sources

**Limites**
- Reddit et ses miroirs sont bloqués pour nos outils : aucun avis Reddit lu directement (l'avis Fortnite vient d'un article qui le cite [59]).
- Les wikis Fandom refusent l'outil de lecture web ; ils ont été lus par leur interface publique (MediaWiki).
- « O » = page ouverte ; « S » = extrait de moteur de recherche seulement. Les chiffres des wikis et des guides ont pu changer depuis. Dead by Daylight change souvent ses valeurs (vérifier le patch en cours avant de les reprendre).
- Les chiffres de Payday 2 viennent des fichiers du jeu publiés sur GitHub ; seuls les nombres sont repris.
- Non trouvé : vitesses à pied de GTA V, durée de course de Hunt, Tarkov et Fortnite, statistiques d'équilibre de Jailbreak et Mad City, peine réduite contre dénonciation.

**Jailbreak, Mad City, Prison Life (Roblox)**
1. https://jailbreak.fandom.com/wiki/Handcuffs
2. https://jailbreak.fandom.com/wiki/Arrest
3. https://jailbreak.fandom.com/wiki/Taser
4. https://jailbreak.fandom.com/wiki/Bounty
5. https://jailbreak.fandom.com/wiki/Maximum_Security_Prison
6. https://jailbreak.fandom.com/wiki/Criminal
7. https://jailbreak.fandom.com/wiki/Rising_City_Bank
8. https://tvtropes.org/pmwiki/pmwiki.php/YMMV/JailbreakRoblox
9. https://mad-city.fandom.com/wiki/Police
10. https://mad-city.fandom.com/wiki/Criminal
11. https://mad-city.fandom.com/wiki/Bounties
12. https://mad-city.fandom.com/wiki/Taser
13. https://mad-city.fandom.com/wiki/Handcuffs
14. https://prison-life.fandom.com/wiki/Handcuffs
15. https://prison-life.fandom.com/wiki/Taser

**Jeu de rôle GTA (FiveM)**
16. https://github.com/qbcore-fivem/qb-policejob (client/interactions.lua, server/interactions.lua, server/commands.lua)
17. https://github.com/qbcore-fivem/qb-smallresources (client/tackle.lua, server/main.lua)
18. https://github.com/qbcore-framework/qb-prison
19. https://github.com/esx-framework/ESX-Legacy-Addons (esx_policejob)
20. https://forum.cfx.re/t/standalone-tackle-script/5312955
21. https://cornerstonedev.gitbook.io/phrp/getting-started/quickstart/character-expectations/combat-logging
22. https://wyldfire-roleplay.gitbook.io/wfrp-public-library/city-rules-and-regulations/city-constitution/combat-logging
23. https://fatduckgaming.com/server-docs/rules/fivem-rules
24. https://issuu.com/premierrpp/docs/premier_rp_rules_-_google_docs/s/24164656 (S)

**GTA**
25. https://gta.fandom.com/wiki/Busted
26. https://www.gamespot.com/articles/gta-online-cops-n-crooks-mode-was-canceled-after-george-floyd-protests-report/1100-6505929/ (S)

**Need for Speed**
27. https://nfs.fandom.com/wiki/Pursuit
28. https://nfs.fandom.com/wiki/Need_for_Speed:_Most_Wanted_(2012)/Pursuit
29. https://www.gamepressure.com/needforspeedmostwanted2012/pursuit/z14481
30. https://nfs.fandom.com/wiki/Need_for_Speed:_Rivals/Pursuit
31. https://nfs.fandom.com/wiki/Need_for_Speed:_Hot_Pursuit_(2010)/Hot_Pursuit
32. https://nfs.fandom.com/wiki/Need_for_Speed:_Unbound/Hot_Pursuit
33. https://jalopnik.com/need-for-speed-unbound-is-killing-me-but-i-cant-put-it-1849888192
34. https://steamcommunity.com/app/1222680/discussions/0/2440336074952738322
35. https://expertbeacon.com/do-you-lose-money-if-you-get-busted-in-nfs-heat/ (S)

**Payday**
36. https://payday.fandom.com/wiki/Police_Custody
37. https://payday.fandom.com/wiki/Master_Trader
38. https://payday.fandom.com/wiki/PC_update_history_(Payday_3,_2023)
39. re-actor.net, « Payday 3 – Guide to Loud » (S ; l'adresse redirige ailleurs aujourd'hui)

**Dead by Daylight**
40. https://deadbydaylight.fandom.com/wiki/Hooks
41. https://deadbydaylight.fandom.com/wiki/Wiggle
42. https://deadbydaylight.wiki.gg/wiki/Movement_speed
43. https://deadbydaylight.wiki.gg/wiki/Sprint_Burst
44. https://deadbydaylight.wiki.gg/wiki/Exhausted
45. https://deadbydaylight.wiki.gg/wiki/Bloodlust
46. https://forums.bhvr.com/dead-by-daylight/discussion/420795/new-stats-july-2024
47. https://forums.bhvr.com/dead-by-daylight/discussion/460954/9-3-0-mid-chapter
48. https://deadbydaylight.wiki.gg/wiki/Borrowed_Time
49. https://deadbydaylight.wiki.gg/wiki/Decisive_Strike
50. https://mp1st.com/news/dead-by-daylight-update-2-54-released-for-patch-6-1-0-this-july-19 (S)
51. https://www.playnews.gg/en/guides/dead-by-daylight-10-1-0-unhooking-loses-5-seconds-of-endurance-but-wipes-your-scratch-marks-for-10-and-mmr-no-longer-just-counts-kills (S)

**Endurance**
52. https://github.com/steam-test1/Payday-2-LuaJIT-Complete/blob/HEAD/lib/tweak_data/playertweakdata.lua (l.323-354)
53. Même dépôt : `lib/units/beings/player/playermovement.lua` et `lib/units/beings/player/states/playerstandard.lua`
54. Même dépôt : `lib/tweak_data/upgradestweakdata.lua` (l.59-67)
55. https://www.gtaboom.com/GTA_Online_Stats_Guide
56. https://www.rdr2.org/guides/red-dead-redemption-2-cores-guide/
57. https://huntshowdown.wiki.gg/wiki/Stamina
58. https://charlieintel.com/fortnite/fortnite-movement-nerfs-make-players-feel-like-theyre-running-in-mud-299890
59. https://www.videogamer.com/news/fortnite-players-demand-stamina-changes
60. https://www.dbltap.com/posts/leak-tactical-sprint-nerfed-in-fortnite-chapter-5-01h9nt6s6dkp (S)
61. https://charlieintel.com/call-of-duty/warzone-players-vote-on-major-movement-change-and-the-answer-is-clear-322787
62. https://mp1st.com/news/modern-warfare-4-beta-feedback-remove-tactical-sprint-default-increased-ttk
63. https://www.pushsquare.com/news/2025/08/new-dying-light-2-ps5-ps4-patch-has-completely-changed-the-game

**Plaquage et protection**
64. https://github.com/qbcore-framework/qb-smallresources/blob/HEAD/client/tackle.lua
65. https://github.com/Cr4zZyBipBiip/esx_ktackle (`config.lua`, `client/main.lua`)
66. https://github.com/ScuffedLabs/TAM_Tackle (`data/configuration.lua`)
67. https://github.com/VZN-Scripts/vzn-tackle (`config.lua`, `client/main.lua`)
68. = [20]
69. https://warcraft.wiki.gg/wiki/Diminishing_returns
70. https://wiki.leagueoflegends.com/en-us/Tenacity
71. https://primagames.com/tips/friday-13th-best-counselors-all-counselor-stats (S)
72. https://tarkovforge.com/skills/endurance (S)
73. https://breezewiki.discard.no/jailbreak/wiki/Handcuffs (S, page bloquée)

**Après l'arrestation, prison, déconnexion**
74. https://jailbreak.fandom.com/wiki/Volcano_Criminal_Base
75. https://jailbreak.fandom.com/wiki/Museum
76. https://jailbreak.fandom.com/wiki/Prison
77. https://prisonlife.fandom.com/wiki/Criminal
78. https://prisonlife.fandom.com/wiki/Guard
79. https://gta.wiki/w/Busted ; https://www.grandtheftwiki.com/Wanted_Level_in_GTA_V (S)
80. https://www.gtaboom.com/gta-online-has-a-new-anti-griefing-system-bb5b
81. https://charlieintel.com/gta/gta-online-passive-mode-what-it-does-how-to-turn-on-off-189492
82. https://www.ea.com/able/resources/need-for-speed/need-for-speed-heat/pc/text-manual
83. https://deadbydaylight.wiki.gg/wiki/Hook_Stage
84. https://devtrackers.gg/deadbydaylight/p/74041da8-9-3-0-ptb-patch-notes
85. https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1841579228678469 (Dead by Daylight 10.1.0)
86. https://stevivor.com/news/sea-thieves-patch-addresses-spawn-griefing/ (S)
87. https://combatarms.fandom.com/wiki/Spawn_Shield (S)
88. https://www.ea.com/games/battlefield/news/battlefield-briefing-launch-update-and-the-road-ahead (S)
89. https://seaofthieves.wiki.gg/wiki/Brig
90. https://github.com/esx-community/esx_jail
91. https://forums.shatteredkingdoms.org/viewtopic.php?p=386868 ; https://forum.arcaneodyssey.dev/t/player-jail-times-should-be-scrapped-as-a-mechanic/105467 (S)
92. https://feedback.bistudio.com/T161125 ; https://feedback.bistudio.com/W9190 (S)
93. https://steamcommunity.com/app/252490/discussions/0/630799997580405143 (S)
94. https://github.com/Randolio/randol_combatlog
95. https://sites.google.com/view/rhrules/1-general-rules/1-11-combat-logging
96. https://fivemx.com/anti-combatlog/ (S)
97. https://deadbydaylight.wiki.gg/wiki/Matchmaking_Bans
98. https://www.pcgamesn.com/dead-by-daylight/survivor-disconnect-bots (S)
99. https://www.gearupbooster.com/en/blog/escape-from-tarkov-server-connection-lost.html (S)
100. https://mp1st.com/news/gta-online-update-1-06-patch-notes-alters-bad-sport-reward-systems (S)

**Mise à l'abri et extraction**
101. https://www.ubisoft.com/en-us/game/the-division/news-updates/4EGaE90LjVn6EuY4P0NGlX/discover-the-dark-zone
102. https://gamingbolt.com/?p=266538
103. https://www.pcgamer.com/uk/dark-zone-guide-the-division (S)
104. https://www.huntshowdown.com/news/hunt-showdown-early-access-release-notes
105. https://huntshowdown.fandom.com/wiki/Game_Modes (S)
106. https://games.gg/de/the-finals/guides/the-finals-cashout-mode-regeln-und-strategie-guide/ (S)
107. https://allthings.how/arc-raiders-extraction-elevators-hatches-and-timers-explained/ (S)
108. https://www.alphr.com/escape-from-tarkov-find-exits/ (S)
109. https://expertbeacon.com/will-i-lose-everything-if-i-leave-a-game-in-sea-of-thieves/ (S)
110. https://www.funtrivia.com/trivia-quiz/VideoGames/Racing-Through-Need-for-Speed-Most-Wanted-1-331289.html (S)

**Mesures de partie**
111. https://lr.eu.psf.lt/r/deadbydaylight/comments/1arg1o4/developer_update_stats (S)
112. https://deadbydaylight.wiki.gg/wiki/Official_Stats
113. https://www.pcgamesn.com/dead-by-daylight/kill-rates-resident-evil
114. https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1847286114034014 ; https://steamstore-a.akamaihd.net/news/externalpost/steam_community_announcements/1845383656396647 (Dead by Daylight 10.2.0)
115. https://pcgamesn.com/evolve/evolves-monsters-have-won-the-most-matches-in-the-first-week-but-not-by-much
116. https://gameinformer.com/b/news/archive/2015/01/28/monsters-and-hunters-were-evenly-matched-and-other-statistics-from-evolve-s-open-beta (S)
117. https://gamedeveloper.com/design/at-gdc-see-how-i-friday-the-13th-the-game-i-was-tuned-for-asymmetrical-multiplayer
118. https://gdcvault.com/play/1022155/Metagame

