# 11 — COMMENT ON SE REPÈRE : RADARS, RADIOS, ARME SORTIE (19/12/2026)

> **Demande d'Ahrmad (19/12, 21:44)** : comment la police repère les voleurs ? des radars pour la police ? des radars et des radios pour les voleurs ? à quel niveau, comment ? **Arme sortie = menace, mais la position n'est pas dévoilée tant qu'il n'a pas tiré.**
> **Statut** : Ahrmad a **validé** (19/12) les 10 points de `08` et la règle « arme sortie » ci-dessous. **Tout le reste** de ce document est **décidé par Claude en autonomie** (Ahrmad : « je te laisse prendre les décisions »). Modifiable à tout moment.
> **Légende** : ✅ existe dans le dépôt (vérifié le 19/12, `HOT-POINT-V2`, commit `92ccf7f`) · 🟡 écrit dans une fiche, rien de construit · 🆕 proposé ici.
> **Aucun mur** : rien n'est interdit ; chaque pouvoir a un **prix**, un **bruit** ou un **contre**.
> **Lien** : les 5 « canaux » (bruit, vue, mouvement, chaleur, ondes) sont expliqués dans `12`.

## 0. Tes questions, en 8 lignes

| Ta question | Réponse |
|---|---|
| Le GDD dit-il comment les voleurs sont repérés ? | **Oui** : 17 sources de signalement dans `Data/Signalements.csv` (§1). Il manque 4 choses (§1.4). |
| La police peut-elle avoir des radars ? | **Aujourd'hui non** : aucun outil actif. **Proposé : 5 détecteurs**, par grade (§3). Tous donnent un **signalement approximatif**, jamais la position exacte. |
| Les voleurs peuvent-ils avoir un radar ? | **Oui : c'est ton idée du 15/11**, déjà **chiffrée** par le plan de production (🟡) : radar à police, **niveau 15**, **2 500 $ sale**, 150 m, 20 s (§4.1). Elle n'est **pas encore dans `GAME_DESIGN.md`** : je la **garde telle quelle** et je propose de l'y écrire. |
| Des radios pour détecter la police ? | **Oui** : **scanner radio** (niveau 7, 🟡) et **détecteur d'ondes** (niveau 9, 🆕) (§4.2). |
| À quel niveau ? | Une **échelle de 8 marches** du niveau 1 au niveau 16 (§4.2). Côté police : **par grade** (§3). |
| Comment ça marche ? | Chaque détecteur lit **un seul canal** ; chaque contre-mesure en coupe **un seul** (`12`). |
| Des objets peuvent-ils être construits, des armes équipées ? | **Oui** : `13`. |
| Arme sortie ? | **Menace locale, position cachée** jusqu'au premier tir (§2). |

## 1. Comment un voleur est repéré **aujourd'hui** (✅)

### 1.1 Le principe (✅ `GAME_DESIGN.md` §5)

**La police n'apprend jamais rien par magie** : chaque information est un **signalement** avec une **source réelle**, un **délai**, une **précision** et une **répétition**. Le voleur peut **éviter chaque source**. Le voleur **voit la même image** que la police : son propre point chaud, sa posture, ce qui le trahit.

### 1.2 Les sources (✅ `Data/Signalements.csv` : 17 lignes ; 16 ici)

| Source | Délai | Précision | Répétition | Lieu exact | Le voleur le voit |
|---|---|---|---|---|---|
| Alarme d'un lieu (`ALARME_LIEU`) | 0 s | 30 m | une fois | oui | oui |
| Piège d'un lieu (`PIEGE_LIEU`) | 0 s | 30 m | une fois | oui | oui |
| Alarme silencieuse (`ALARME_SILENCIEUSE`) | 0 s | 30 m | une fois | oui | **non** |
| Alarme de voiture volée (`ALARME_VOITURE`) | 0 s | 30 m | une fois | non | oui |
| Caméra d'un lieu (`CAMERA_LIEU`) | 2 s | 10 m | 15 s | oui | oui |
| Garde ou vigile (`VU_GARDE`) | 0 s | 5 m | 2 s | oui | oui |
| Vu par un policier IA (`VU_POLICIER_IA`) | 0 s | 5 m | 2 s | non | oui |
| Vu par un policier humain (`VU_POLICIER_HUMAIN`) | 0 s | 10 m | 5 s | non | oui |
| Coup de feu (`COUP_DE_FEU`) | 0 s | **60 m** | 5 s | non | oui |
| Rafale (`RAFALE`) | 0 s | 40 m | 5 s | non | oui |
| Témoin civil (`TEMOIN`) | **15 s** | **50 m** | 30 s | non | oui |
| Traceur du sac (`TRACEUR_SAC`) | 0 s | 30 m | 30 s | non | oui |
| Traceur de voiture (`TRACEUR_VOITURE`) | 0 s | 20 m | 20 s | non | oui |
| Caméra de carrefour (`CAMERA_CARREFOUR`) | 2 s | 10 m | 15 s | non | oui |
| Planque occupée trop longtemps (`PLANQUE_LONGUE`) | 0 s | 150 m | 120 s | non | oui |
| **Brouillage du radar détecté** (`RADAR`) | 0 s | **250 m** (le quartier) | une fois | non | oui |

*La 17e ligne, `MEDECIN_CLANDESTIN` (✅ `GAME_DESIGN.md` §9 bis : une réanimation chez un médecin clandestin = lieu exact, sans délai), n'est pas reprise ici : elle ne concerne pas le repérage d'un braquage.*

### 1.3 Ce que la police en fait (✅ `GAME_DESIGN.md` §5, `Chaleur.csv`)

| Palier | Délai du central | Précision | Zone donnée d'office (`Chaleur.csv`) |
|---|---|---|---|
| 1 | 20 s | × 2 | 300 m toutes les 60 s, sur le dernier délit |
| 2 | 10 s | × 1,5 | 150 m toutes les 30 s |
| 3 | 5 s | × 1 | 60 m toutes les 10 s, **seulement si un passant le voit** (25 m ; 27/12) |
| 4 | 2 s | × 0,5 | 20 m toutes les 5 s, **seulement si un passant le voit** (35 m ; 27/12) |

Le **point chaud** (position, rayon, âge, description) **grandit** de 3 m/s à pied, 12 m/s en voiture (plafond 400 m) et **disparaît après 90 s** sans nouveau signalement. Le **central** envoie chaque policier IA vers le point le plus **chaud et le plus frais**.

> **Écart trouvé (nouveau, R15)** : le texte de `GAME_DESIGN.md` §5 parle d'une zone d'office « dès le **palier 3** » ; `Chaleur.csv` en donne une **dès le palier 1**. **Décision** (règle de départage n° 2, `08` §0) : on garde **`Chaleur.csv`**, c'est ce qui est construit. À corriger dans le texte par Claude Code (`T63`).

### 1.4 Ce qui **manque** (4 manques)

| # | Manque | Pourquoi c'est un problème | Réponse |
|---|---|---|---|
| M1 | **Rien pour que la police cherche** (hors vue, ouïe, indices, chien) | Un policier **attend** un signalement ; il n'a **pas de jeu** entre deux alertes | 5 détecteurs (§3) |
| M2 | **Le voleur n'a aucune information avant le niveau 15** | Un voleur de niveau 5 ne sait jamais si la police approche | Échelle de 8 marches (§4.2) |
| M3 | **Personne ne peut lire ce que l'autre émet** (radar, brouilleur, drone) hors « Brouillage détecté » | Un radar de 20 s ne « coûte » que 5 de chaleur | Le **goniomètre** (§3) et le **détecteur d'ondes** (§4.2) |
| M4 | **Règle « arme sortie » floue** (`10` disait « menace », `GAME_DESIGN.md` §8 dit « recherché ») | Deux lectures possibles | §2 (tranché par toi) |

## 2. Arme sortie = menace **locale**, position **cachée** (✅ validé par Ahrmad, 19/12)

> Ta phrase : *« Arme sortie égale menace. Mais tant qu'il n'a pas tiré, la position ne sera pas directement dévoilée. Faut être bien sûr logique. »*

### 2.1 La règle

1. **Sortir une arme à feu dehors** rend **recherché** ✅ (`GAME_DESIGN.md` §8). C'est un **statut local** : un policier qui **te voit** peut te plaquer et te menotter ; l'**étiquette rouge** apparaît pour qui te voit (50 m).
2. **Sortir l'arme ne crée AUCUN signalement.** `ChaleurActes.csv` ✅ n'a **aucune ligne « arme sortie »** : **0 chaleur, 0 point chaud, 0 point sur la carte de la police**. La position n'est **pas** dévoilée.
3. L'arme est une **menace pour ceux qui la voient** (§2.2) : leur réaction est **locale**.
4. **Au premier tir, coup, braquage de civil ou de gérant** : la règle **normale** s'applique ✅ (`TIR_PISTOLET` +2 et signalement `COUP_DE_FEU` 60 m ; `BRAQUAGE_CIVIL` +10 ; `BRAQUAGE_GERANT` +20).
5. Avant ça, la police ne l'apprend que **par un œil ou un témoin** (§2.3) : **jamais** par magie.
6. **Rien n'est interdit** : sortir l'arme est toujours permis. Le prix, ce sont les **témoins** et le statut **recherché**.

### 2.2 Qui voit l'arme réagit (🆕, d'après `GAME_DESIGN.md` §6 « À terre ! » ✅)

| Qui te voit | Distance | Réaction | Ce que ça change |
|---|---|---|---|
| **Civil** | ≤ 15 m, en vue | selon son **caractère** (`04`) : **lève les mains**, **se couche** ✅ (« À terre ! »), **fuit**, **fige** | Il **n'appelle pas** tant que l'armé est là ✅ ; **10 s après**, il fuit et **appelle** (§2.3) |
| **Employé / gérant** | ≤ 8 m | **obéit** : donne clé ou code (✅ `MENACE_EMPLOYE_CLE`, 6 s ; **0 chaleur** ✅) | Il **se souvient** de toi (`09`) |
| **Garde ou vigile** | en vue | **sommation** : tu as **6 s** pour ranger ; sinon il tire l'**alarme silencieuse du lieu** (`ALARME_SILENCIEUSE` ✅) | Un garde est un **œil** (`VU_GARDE` ✅) |
| **Policier IA ou humain** | en vue | te **voit** : `VU_POLICIER` ✅ ; posture **« à interpeller »** ✅ : il te **plaque et te menotte, ne tire pas** (§5 ✅) | **Il ne tire que si tu as commis une violence signalée** ✅ |
| **Civil armé** (PNJ) | en vue | peut **sortir une arme et tirer** (✅ décision du 06/11, légitime défense) | Ce n'est **pas** une infraction pour lui ✅ |

**Arme baissée ou pointée** (🆕) : arme **baissée** le long du corps (pas de visée) → les civils se méfient **après 3 s** (comme le pistolet-mitrailleur caché, `10` §5 B) ; arme **pointée** (visée ou touche F ✅) → **réaction immédiate**. Le pistolet-mitrailleur compact **sous un manteau** reste **invisible** tant qu'il n'est pas sorti.

### 2.3 Comment la police l'apprend (toujours **indirect**)

| Chemin | Délai | Précision | Condition |
|---|---|---|---|
| **Un policier te voit** (`VU_POLICIER_*` ✅) | 0 s | 5 à 10 m | ligne de vue |
| **Un garde te voit** (`VU_GARDE` ✅) | 0 s | 5 m | garde non neutralisé |
| **Une caméra te voit** (`CAMERA_LIEU` ✅) | 2 s | 10 m | caméra **active** ; le constat note « **arme visible** » 🆕 |
| **Un témoin appelle** (`TEMOIN` ✅) | **15 s** | **50 m** | il t'a **vu**, a **fui**, a **son téléphone** ✅ (volé = pas d'appel) |
| **Tu tires** (`COUP_DE_FEU` ✅) | 0 s | 60 m | à partir de là : la règle normale |

> **Pourquoi c'est logique** : dans la vraie vie, un homme armé dans une ruelle vide ne déclenche rien ; devant des passants, quelqu'un **appelle** (avec du **retard** et une adresse **approximative**) ; devant un policier, il y a **interpellation**. Ces trois cas existent déjà dans le jeu. **Je n'ai rien ajouté d'automatique.**

### 2.4 Cinq scènes pour vérifier (à jouer en essai, `T60`)

| Scène | Attendu |
|---|---|
| Ruelle vide, arme sortie 60 s | **Aucun** signalement ; recherché ✅ |
| Rue pleine, arme **pointée** | Civils réagissent ; un témoin appelle **15 s** plus tard, **50 m** |
| Devant une caméra active | `CAMERA_LIEU` 2 s, 10 m, « arme visible » |
| Devant un policier | Plaquage et menottes, **pas de tir** |
| Premier coup de feu | `COUP_DE_FEU` 60 m, chaleur +2 ✅ : la règle normale |

### 2.5 Les 3 questions

| Idée | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| **Arme sortie : menace locale** | Se promener arme en main pour que la rue fuie | **Recherché** à vue ; un témoin appelle ; **aucune cachette** de la police qui passe | Oui : un vrai criminel **sait** quand sortir l'arme |
| **Aucune position dévoilée avant le tir** | Préparer un braquage arme en main sans risque | Les **yeux** (caméra, garde, témoin) restent là : la discrétion se **mérite** | Oui : « être logique » (Ahrmad) |
| **Arme baissée 3 s** | Cacher l'arme en marchant | 3 s seulement ; le **manteau** coûte une tenue | Oui |

## 3. Les détecteurs de la **police** (🆕, 5 nouveaux + 3 existants)

**Règle commune** : un détecteur **ne donne jamais la position exacte** ; il crée un **signalement** (`Signalements.csv`) avec un **délai**, une **précision**, une **répétition**. Il **occupe une place d'outil** du policier. Hypothèse (à vérifier dans `Data/PoliceForces.csv` avant de coder) : **1 place d'outil**, +1 au grade Capitaine, +1 au grade Commissaire. On **choisit** son détecteur à l'armoire (`05` P7) : **pas de policier qui a tout**.

| ID | Nom | Grade | Canal lu (`12`) | Portée | Limite | Ce qu'il donne (signalement 🆕) | **Il émet ?** | Contre |
|---|---|---|---|---|---|---|---|---|
| `POLICE_LECTEUR_PLAQUES` 🟡 | Lecteur de plaques | Lieutenant | VUE (plaques) | 15 m devant la voiture | continu en patrouille | `PLAQUE_LUE` : 0 s / 15 m / 20 s, **seulement** si la plaque est **déjà au dossier** (`02` §2.4) | non | changer de plaque (`03` §J) ; voiture hors dossier invisible |
| `POLICE_SONDE` 🆕 | Sonde d'intérieur | Lieutenant | MOUVEMENT | 15 m, à travers **murs de bâtiment** (pas coffre ni blindage) | balayage 3 s, résultat 6 s, 1 par 30 s | `SONDE` : 0 s / **8 m** / une fois ; **taches floues** (nombre, pas qui) | **oui** : un « tic » audible à **12 m** | **rester immobile** ; brouilleur (aveugle 10 m) ; s'éloigner |
| `POLICE_GONIO` 🆕 | Goniomètre | Capitaine | ONDES | 300 m | lecture 8 s, 1 par 20 s | `GONIO` : une lecture → **60 m** ; **deux** lectures de **deux policiers** en 8 s → **25 m** | non (passif) | couper l'émetteur ; **leurre d'ondes** ; émettre moins longtemps |
| `POLICE_DRONE` 🆕 | Drone de police | Commandant | VUE (caméra) | 80 m, hauteur 25 m | vol **30 s** ; 1 par équipe toutes les **3 min** | `VU_DRONE` : 0 s / 8 m / 3 s tant que vu ; **pas** à l'intérieur ni sous couvert | **oui** : audible à **30 m** ; **fragile** (1 balle) | l'entendre, l'abattre, se mettre à couvert, brouilleur (10 m) |
| `POLICE_CAPTEURS` 🆕 | Capteurs acoustiques du quartier | Commissaire (chantier du commissariat, `05` P7) | BRUIT | un **quartier** équipé (3 sur N) | un tir **silencieux** passe | un tir dans le quartier : `COUP_DE_FEU` passe de **60 m à 25 m** et **−2 s** | non | silencieux ✅ (portée ÷4) ; tirer ailleurs ; **3 tirs en 10 s** saturent |
| `CAMERA_THERMIQUE` 🆕 (`03` §O) | Caméra thermique | Commandant | CHALEUR | 30 m, pas à travers un mur | batterie | voit les chaleurs (touches de clavier chaudes 45 s, `09` §8.2) | non | mur, eau, couverture thermique 🆕 (`13`) |
| Chien pisteur 🆕 (`02` §2.6) | Chien | Capitaine | ODEUR (trace) | piste 90 s / 3 min | 1 par équipe de 4 | le **chemin pris**, jamais la position | non | voiture, eau, brouilleur d'odeur 🆕 |
| Jumelles 🟡 (`02` §2.1) | Jumelles | Lieutenant | VUE | zoom ×4 / ×8 | — | constats (tenue, voiture) | non | ombre, couvert, tenue |

**Pourquoi un goniomètre ?** Ton **radar à police** (idée du 15/11, chiffrée au plan 🟡) donne déjà à **toute la police** « Brouillage détecté » avec le **quartier** (250 m). Le **goniomètre** transforme ça en **jeu d'équipe** : un policier **proche** (≤ 300 m) qui lit la même émission la **resserre** à 60 m, et **deux** policiers la resserrent à 25 m. **Rien ne change pour les autres** policiers : le quartier de 250 m reste pour tous. Le voleur sait qu'un radar « se paie ».

### 3.1 Le détecteur de mouvement existant

`DETECTEUR_MOUVEMENT` 🆕 (`03` §N, 280 P) : **posé** dans un lieu, il montre les mouvements à 10 m. Il reste **tel quel**. `POLICE_SONDE` est sa version **portée à la main** (15 m, balayage 3 s, tic audible). *Inspiré de la sonde de mouvement d'Alien: Isolation (elle ne voit que ce qui bouge) et du capteur cardiaque de Pulse (R6 Siege, 9 m, batterie, vulnérable aux contre-mesures)* — voir §9.

## 4. Les détecteurs du **voleur**

### 4.1 Le radar à police (🟡 idée d'Ahrmad du 15/11, chiffrée par le plan de production, **gardé tel quel**)

Sources : ton idée dans `TASKS/IDEES-CREATEUR-1511-pour-le-QG.md` §3.4 (« très cher pour ne pas que ce soit accessible à tous ») ; les **chiffres** sont ceux du chef du plan (`_SOCLE-COMMUN.md` §F : « créateur, 15/11 ; chiffres du chef ») : `TASKS/PRODUCTION-AAA/_SOCLE-COMMUN.md` §F ; `05_voleur-economie.md` B7 ; `03_chaleur-police.md` R11 ; `Data/Signalements.csv` ligne `RADAR`.

| Règle | Valeur 🟡 (plan de production, pas encore dans `GAME_DESIGN.md`) |
|---|---|
| Achat | **marché noir du salon** (« darkweb »), **jamais en partie** ; **niveau 15** ; **2 500 $ sale** ; **usage unique** |
| Emporté | **1 par joueur et par partie** ; prend une place du sac (ou la poche sûre) |
| Effet | touche d'objet, **1 s** ; les forces de l'ordre (joueurs, IA, SWAT, militaires) à **≤ 150 m** apparaissent **20 s** sur la mini-carte du porteur et de son groupe, **rafraîchies chaque seconde** |
| Suite de radars | **1 par groupe toutes les 2 min** |
| Contre-jeu | toute la police reçoit « **Brouillage détecté** » + le **quartier** (250 m, `RADAR`) ; **chaleur +5** au porteur (`RADAR_POLICE`) |
| Perdu | mort : tombe avec le sac ; arrêté : saisi ; non utilisé : revient à la réserve |
| Trouvé | la **caisse du largage** (14:00) contient 1 radar **ou** 1 brouilleur, au hasard |

> **État de construction** : `Data/Boutique.csv` n'a **pas encore** la ligne `RADAR_POLICE` ; `RAPPORT-QG-LOBBY.md` dit « règle écrite, rien de construit ». **Rien à changer côté règle ; à construire** (`T64`).
> **Une précision** (fait vérifié) : `GAME_DESIGN.md` **ne contient pas** le radar ; il est dans `TASKS/PRODUCTION-AAA/`. Le « GDD du Projet » le rangeait parmi les idées non écrites : c'est **à moitié vrai** (pas une règle du GDD, mais **déjà chiffré** au plan). **Je propose de l'écrire dans `GAME_DESIGN.md`** (`T63`) : c'est ton idée, elle est prête.

### 4.2 L'échelle de détection du voleur (🆕, 8 marches)

Le radar du niveau 15 est la **marche 7**. Avant : rien. Je construis **6 marches avant** et **1 après**, pour que chaque niveau donne **un outil de plus à comprendre**.

| Marche | Niveau | Outil | Ce qu'il donne | Émet ? | Prix | État |
|---|---|---|---|---|---|---|
| 1 | **1** | **Écoute attentive** (maintenir une touche) | portée d'écoute **+50 %** ; direction ±20° (`02` §2.2 : **même règle que le policier**) ; **ni courir ni tirer** pendant ce temps | non | gratuit | 🆕 |
| 2 | **3** | **Voir ce qui me trahit** (**poignet**, `15` §3.2) | le spectre de ce qui te trahit ; **ton point chaud** ✅ | non | gratuit | ✅ |
| 3 | **5** | **Jumelles** | zoom ; **voit les dispositifs** à 60 m ✅🟡 ; 🆕 reconnaît le **grade** et le **chien** d'un policier à 60 m | non | 160 P | 🟡 |
| 4 | **7** | **Scanner radio** | lit les **appels** de la police avec **30 s de retard** (`03` §I) : « Vu », « Je poursuis », « Barrage ici »… : **où la police va** | non | 300 S | 🟡 |
| 5 | **9** | **Détecteur d'ondes** 🆕 | **passif** : direction (**8 secteurs**) et **distance en 3 bandes** (< 25 m, < 60 m, < 120 m) de toute **émission de police** : appel radio, drone, sonde, goniomètre en lecture. **Rien entre deux émissions.** Batterie : **3 min d'écoute** au total | **non** | 450 S | 🆕 |
| 6 | **9** | **Scanner d'alarme** | montre les dispositifs d'un lieu à 15 m (`03` §H) | non | 400 S | 🆕 |
| 7 | **15** | **Radar à police** | §4.1 | **oui** (ondes fortes, 20 s) | 2 500 $ sale | 🟡 |
| 8 | **16** | **Leurre d'ondes** 🆕 | une **fausse émission** à l'endroit où tu le poses, **60 s** : le goniomètre et le détecteur d'ondes l'entendent **là** | simule | 500 S | 🆕 |

**Le brouilleur** (✅ niveau 8, `03` §H : coupe caméras et alarmes **60 s** à 10 m) reçoit **trois précisions** 🆕 :
1. il **aveugle** la sonde et le drone de police à 10 m ;
2. **les témoins à moins de 10 m ne peuvent pas appeler pendant qu'il est actif** (comme le brouilleur de *Payday 2*, qui bloque les appels des civils) ; leurs appels **reprennent** ensuite, avec **15 s** de délai ;
3. il **émet** : le goniomètre le lit ; **chaleur +3** à la pose (comme le radar +5 🟡).

### 4.3 Ce que le voleur sait **sans** objet (✅)

L'**ouïe** (pas, radio à 20 m, sirènes ✅), la **vue**, les **pièges sonores** de la ville (`02` §2.2 : « le voleur les entend aussi » ✅), son **point chaud** et son **icône de posture** ✅. Un voleur de niveau 1 **n'est pas aveugle** : il **écoute**.

## 5. La matrice : chaque détecteur a son contre

| Détecteur | Canal | Contre **gratuit** | Contre **payant** | Contre **de lieu** |
|---|---|---|---|---|
| Œil du policier, jumelles | VUE | accroupi, ramper, ombre ✅ | tenue, voiture changée ✅ | couvert, fumigène ✅ |
| Oreille, capteurs | BRUIT | marcher, accroupi | silencieux 🆕, sous-sonique 🆕 | foule, pluie, trafic (masque, `12` §6) |
| Sonde, détecteur de mouvement | MOUVEMENT | **s'immobiliser** | brouilleur | murs blindés, coffre |
| Caméra thermique | CHALEUR | s'éloigner | couverture thermique 🆕 | mur épais, eau |
| Goniomètre, détecteur d'ondes | ONDES | **couper l'appareil** | leurre d'ondes, pochette blindée 🆕 | cave, bâtiment blindé |
| Drone | VUE + BRUIT | se mettre à couvert | brouilleur, **tir** | toit, pont, intérieur |
| Chien | ODEUR | voiture, eau | brouilleur d'odeur 🆕 | pluie forte ✅ |

## 6. L'équilibre (regard `balance-check`)

> **Skills utilisés : balance-check** (règle appliquée : chercher les **stratégies dégénérées**, où un choix domine tous les autres, et dire **NOT ASSESSED** quand les chiffres n'ont pas de donnée).

**Entrées lues** : `Data/Signalements.csv` FOUND · `Data/Chaleur.csv` FOUND · `Data/ChaleurActes.csv` FOUND · `Data/Dispositifs.csv` FOUND · `Data/Boutique.csv` : ligne `RADAR_POLICE` **ABSENT** · simulateur de partie pour les objets neufs **ABSENT**.

### 6.1 Santé : **NOT ASSESSED** pour les **chiffres** neufs ; **0 stratégie dégénérée trouvée sur le papier** (7 vérifiées)

| # | Stratégie testée | Domine ? | Pourquoi non |
|---|---|---|---|
| 1 | Détecteur d'ondes **+** radar = police aveugle | non | Le détecteur est **passif** : un policier **silencieux** (pas d'appel, pas de drone) est **invisible**. Le radar est **1 par groupe / 2 min** 🟡 et **se paie** (chaleur +5, quartier, 2 500 $) |
| 2 | Sonde de police partout | non | 15 m, balayage 3 s, **tic audible 12 m**, **rien** si immobile, **1 place d'outil** |
| 3 | Goniomètre annule le radar | non | Capitaine+, lecture 8 s / 20 s ; **leurre d'ondes** ; **couper** l'émetteur |
| 4 | « Je reste immobile = invisible » | non | **Piller, crocheter, forcer** sont des **mouvements** (`12` §4) ; la sonde lit **les gestes** |
| 5 | Brouilleur + témoins bloqués = braquage sans appel | non | 60 s, 10 m, **émet** (goniomètre), chaleur +3, **700 S**, **caméras** seulement coupées si déjà au sol |
| 6 | Drone de police spam | non | 30 s, **1 par équipe / 3 min**, audible 30 m, **1 balle** le casse, 1 400 P |
| 7 | Capteurs de quartier = tout entendu | non | **silencieux** 🆕, **saturation** à 3 tirs, **3 quartiers** seulement |

### 6.2 À mesurer (valeurs **sans plage cible** : non jugées)

Toutes les **portées, durées et prix** des 5 détecteurs de police, du **détecteur d'ondes** et du **leurre** : `no stated range — not judged`. **À mesurer** au simulateur (`TASKS/PRODUCTION-AAA/simulateur`) et à l'essai de sensation (note sur 20, règle d'Ahrmad).

## 7. Les 3 questions (résumé)

| Idée | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| **Goniomètre** | Le policier lit tout le temps | Il **n'a qu'une lecture / 20 s** et **expose** son poste (8 s immobile) | Oui : traquer par la **technique**, comme la vraie police |
| **Détecteur d'ondes** | Le voleur se croit invisible | Un policier **muet** passe : **silence ≠ sécurité** | Oui : on écoute avant de voler |
| **Leurre d'ondes** | Envoyer toute la police au mauvais endroit | **60 s** ; le **recoupement** (deux canaux) le **démasque** (`12` §7) | Oui : la ruse du criminel |
| **Brouilleur et témoins** | Braquer sans témoin | Chaleur +3, émission lisible, 700 S | Oui (*Payday 2*) |

## 8. Données et tâches pour Claude Code

| Fichier `Data/` | Contenu | État |
|---|---|---|
| `Signalements.csv` | + lignes `PLAQUE_LUE`, `SONDE`, `GONIO`, `VU_DRONE`, `TIR_QUARTIER` | 🆕 |
| `Detecteurs.csv` | une ligne par détecteur : canal, portée, durée, reprise, émet, prix, grade ou niveau, contre | 🆕 |
| `Boutique.csv` | + `RADAR_POLICE,OUTIL,VOLEUR,15,2500,SALE` ; + détecteur d'ondes, leurre | 🟡 (radar écrit au plan) |
| `ChaleurActes.csv` | + `BROUILLEUR_POSE` (+3) ; **aucune** ligne « arme sortie » (voulu) | 🆕 |
| `Emissions.csv`, `Canaux.csv`, `Masques.csv`, `Eveil.csv` | voir `12` §12 | 🆕 |

**Tâches** : `T60` essais de la règle « arme sortie » (§2.4) · `T61` détecteurs de la police (§3) · `T62` échelle du voleur (§4.2) · `T63` corriger `GAME_DESIGN.md` §5 (zone dès le palier 1, `08` R15) et §8 (renvoi vers §2 ici) et y écrire le radar · `T64` construire le radar du voleur (§4.1). Détail : `07` §3, vague G. **`T65` (données de la Signature, `12`) passe avant `T61` et `T62`.** **Essai réseau** (100 ms / 1 %) à chacun : le **serveur** décide de tout détecteur ; le client **affiche**.

## 9. Sources (jeux regardés le 19/12, liens vérifiés)

| Jeu | Ce que j'en retiens | Lien |
|---|---|---|
| *Payday 2* | Le brouilleur ECM coupe caméras, appels des civils et (avec une compétence) pagers ; durée environ 20 s ; à usage unique | [guide Nintendo Life](https://www.nintendolife.com/news/2018/02/guide_payday_2_equipment_tips_-_ammo_and_doctor_bags_ecm_jammers_sentry_guns_and_trip_mines_explained) · [discussion Steam](https://steamcommunity.com/app/218620/discussions/8/3038228110729692487) |
| *Payday 3* | Quatre gadgets (micro-caméra, mine infrasonique, brouilleur, détecteur de mouvement) ; mode **repérage** ; les gardes enquêtent sur un bruit à environ 13 m | [Dot Esports](https://dotesports.com/payday/news/how-to-use-the-ecm-jammer-in-payday-3) · [wiki Payday](https://payday.fandom.com/wiki/Social_Stealth) · [guide](https://re-actor.net/payday-3-stealth-guide/) |
| *Rainbow Six Siege* | Capteur cardiaque de Pulse : à travers les murs, 9 m, **batterie**, contré par l'IEM et IQ qui le repère | [Ubisoft](https://rainbow6.ubisoft.com/siege/en-us/game-info/operators/pulse/) · [Liquipedia](https://liquipedia.net/rainbowsix/Pulse) |
| *Alien: Isolation* | Le détecteur ne voit que ce qui **bouge** ; son bip peut **attirer** | [PC Gamer](https://www.pcgamer.com/alien-isolation-hands-on-pc-gamer-vs-the-monster) · [discussion Steam](https://steamcommunity.com/app/214490/discussions/0/135512625248609010) |
| *Dead by Daylight* | Rayon de terreur : battement de cœur selon la proximité (environ 32 m) | [wiki](https://deadbydaylight.wiki.gg/wiki/Terror_Radius) |
| *Metal Gear Solid* | Grenade de paillettes : brouille caméras **et** le radar du joueur | [StrategyWiki](https://strategywiki.org/wiki/Metal_Gear_Solid/Rescuing_the_hostages) |
| *Splinter Cell* | Jauge de lumière et jauge de bruit lisibles à l'écran | [Wikipédia](https://www.wikipedia.org/wiki/Tom_Clancy%27s_Splinter_Cell_3D) |
| *GTA 6* | Un crime doit avoir un **chemin** vers la police (témoin, caméra, alarme, traceur) ; la police n'est pas montrée sur la carte | [Red Bull](https://www.redbull.com/gb-en/fahndungssystem-erklaert-gta-6) |
| *GTA 5* | Zone de recherche ; la ligne de vue décide | [allthings.how](https://allthings.how/?p=178612) |
| *Hunt: Showdown*, *Ready or Not*, *L.A. Noire* | déjà cités dans `02` | `02` |

*Ces sources décrivent des **jeux publics** ; je n'ai recopié aucun texte. Les chiffres du jeu sont les **nôtres**.*
