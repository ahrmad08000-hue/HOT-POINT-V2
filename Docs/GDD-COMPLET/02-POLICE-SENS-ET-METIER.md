# 02 — LE JEU POLICIER : LES SENS ET LE MÉTIER (19/12/2026)

> Demande d'Ahrmad : « les sens du policier, être aussi logique, le rôle d'un policier comme dans la vraie vie. »
> Jeux regardés : Hunt: Showdown (le son et les pièges sonores), Rainbow Six Siege (l'information gagne : caméras, drones, son), L.A. Noire (scène de crime, carnet, interrogatoire, intuition), Ready or Not (sommation, arrêter vivant, preuves, force non autorisée = points perdus), The Division 2 (prime et traque).
> Règle de base d'Ahrmad ✅ : **la police n'apprend rien par magie.** Tout passe par un signalement (`Data/Signalements.csv`). Les sens ci-dessous **créent des signalements** ou **les rendent plus précis**. Aucun sens ne donne une position exacte de tous.
> Aucun mur ajouté (`00` §2).

## 1. Le policier en une page

Un policier de la vraie vie : il **écoute, observe, relève, recoupe, informe, puis interpelle** — **vivant**, avec **procédure**. Dans POINT CHAUD :

1. **Il reçoit** un ordre de mission au commissariat (§6).
2. **Il patrouille** : il écoute, il observe.
3. **Un signalement arrive** (alarme, tir, témoin, caméra) : le **carnet** le range, la **radio** le partage.
4. **Il enquête** : il relève les indices, interroge les témoins, recoupe.
5. **Il poursuit** (à pied, en voiture, avec le chien).
6. **Il interpelle** : sommation, plaquage, menottes.
7. **Il rend compte** : le **rapport de fin de service** (affaires résolues, mérite, bavures).

## 2. Les six sens du policier

| # | Sens | Ce qu'il fait | Base dans le dépôt |
|---|---|---|---|
| 1 | **La vue** | Observer : reconnaître tenue, voiture, sac | ✅ `VU_POLICIER_HUMAIN`, étiquette rouge à 50 m |
| 2 | **L'ouïe** | Entendre tirs, alarmes, vitres, moteurs ; direction approximative | ✅ `COUP_DE_FEU` (précision 60 m), `RAFALE` (précision 40 m) dans `Signalements.csv` |
| 3 | **Le toucher** | Relever des indices sur la scène | ✅ douilles, `lecture_police_s`, scène relevée |
| 4 | **La mémoire** | Le carnet et le dossier des recherchés | ✅ `AHotPointIndicesCarnet` ; caractéristiques de profil ✅ (Intégrité, Flair…, `GAME_DESIGN.md` §7) |
| 5 | **La radio** | Partager, demander, répondre | ✅ fil « CENTRAL » ; 🆕 appels du policier |
| 6 | **Le flair** | Chien pisteur ; recoupement (l'intuition) | 🆕 |

### 2.1 La vue (👁)

- ✅ **Étiquette rouge** à 50 m sur un recherché. Vu par un policier humain : signalement toutes les 5 s, précision 10 m.
- 🆕 **Observer** : maintenir 1,5 s sur un voleur, une voiture ou un sac à moins de 60 m, avec la ligne de vue. Crée un **constat** : tenue, carrure, voiture, plaque (fictive), taille du sac, arme visible. Le constat va au **dossier** (§2.4) et rend la **description** plus précise (la jauge de « description changée » ✅ reste).
- 🆕 **Jumelles** 🟡 : zoom ×4 / ×8 ; montrent les dispositifs d'un lieu à 60 m.
- 🆕 **Vision de nuit / lampe** : la lampe tactique éclaire à 25 m (et te rend visible).
- ✅ S'accroupir et ramper **réduisent** le repérage par les IA (valeurs dans `GAME_DESIGN.md` ; compétence « Profil bas » `06`).

### 2.2 L'ouïe (👂) — d'après Hunt: Showdown et R6 Siege

Le **son** est une source de signalement. Chaque son a une **portée**, et le policier perçoit **une direction approximative** (flèche discrète, ±20°, qui pâlit en 10 s). **Jamais la position exacte.**

| Son | Signalement ✅ (précision du point chaud) | **Portée d'écoute 🆕** | Ce qu'on apprend | Qui l'entend |
|---|---|---|---|---|
| Coup de feu pistolet ✅ | `COUP_DE_FEU` : précision 60 m | 60 m | direction, calibre léger | tous |
| Rafale ✅ | `RAFALE` : précision 40 m | 80 m | direction, rafale | tous |
| Tir de fusil / pompe 🆕 | à créer (précision 60 m) | 90 m | direction, calibre lourd | tous |
| Alarme de lieu ✅ | `ALARME_LIEU` : lieu exact, sans délai | 150 m | lieu exact | tous |
| Vitre brisée 🆕 | à créer (précision 30 m) | 80 m | direction | tous |
| Porte forcée 🆕 | à créer (précision 30 m) | 40 m | direction, « forcée » | tous |
| Moteur emballé / dérapage 🆕 | à créer (précision 50 m) | 120 m | direction, vitesse | tous |
| Collision de voiture 🆕 | à créer (précision 40 m) | 100 m | direction | tous |
| Explosion / feu de voiture 🆕 | à créer (précision 80 m) | 300 m | direction | tous |
| Cri « À terre ! » ✅ (décision du créateur du 06/11, touche F, `GAME_DESIGN.md` §banque) | — | 30 m | direction, civils en danger | tous |
| Pas en courant 🆕 | pas de signalement (ambiance seule) | 15 m | direction | tous |
| Radio d'un policier 🆕 | pas de signalement | 20 m | « police proche » | voleurs |
| Menottes / plaquage 🆕 | à créer (précision 20 m) | 40 m | arrestation en cours | tous |

> Les **précisions** viennent de `Signalements.csv` ✅ (pour les 2 lignes existantes) ; les autres sont des **propositions** à régler à l'essai. Les **portées d'écoute** sont **toutes des propositions 🆕** : le dépôt n'a pas encore de notion de portée d'écoute séparée de la précision.

- 🆕 **Écoute attentive** (maintenir la touche d'écoute) : la portée **+50 %**, l'**arrière-plan baisse** (la ville s'étouffe), mais le policier **ne peut ni courir ni tirer** pendant ce temps. Un coût de vulnérabilité, pas un mur.
- 🆕 **Pièges sonores de la ville** (d'après Hunt) : **corbeaux** qui s'envolent, **volière**, **chiens** derrière un portail, **verre brisé** au sol, **canettes** : quiconque passe vite les déclenche. **Le voleur les entend aussi** : un policier qui court les réveille. Direction et distance seulement.
- ✅ **La faune se tait après un tir** (ambiance) : l'**oiseau qui s'arrête** est un indice. 🆕 un policier à moins de 120 m **entend le silence** (petit signal « calme suspect », direction).
- **Symétrie** : le voleur entend la police (radio, sirène ✅, pas) selon la même règle (portées à régler).

### 2.3 Le toucher (✋) — la scène, d'après L.A. Noire

✅ Base : les **douilles** (`Indices.csv` : durée 600 s, 120 s pour la police ; tas de 40 ; lecture 2 s ; scène « grave » à 12 douilles). Le policier **relève** : calibre, nombre, âge, tireur s'il est recherché.

🆕 **Autres indices** (aucun sang : règle d'Ahrmad ✅) :

| Indice | Laissé par | Durée | Ce qu'il apprend | Relevé |
|---|---|---|---|---|
| Traces de pneus | dérapage, freinage | 90 s | direction, vitesse, type de voiture | 3 s |
| Empreintes de pas | pas sur sol mou (pluie, sable, boue) ; **base ✅** : clés `empreintes_*` de `Indices.csv` (4 empreintes, suivi 3 s) à relire avant de coder (T29) | 60 s | direction, 1 ou plusieurs | 3 s |
| Éclats de vitre | vitre brisée | 120 s | lieu exact, « cambriolé » | 2 s |
| Porte forcée / crochetée | fouille | 300 s | **méthode** (modus operandi) | 4 s |
| Sac vidé | civil volé | 120 s | direction de fuite, objet pris | 2 s |
| Carte de signature | signature `01` §7 | 600 s | **méthode** + notoriété du voleur | 2 s |
| Fumée de pneus | virage serré | 20 s | direction | 1 s |

- **Relever** = maintenir E sur l'indice. Un policier qui relève devient visible et immobile (le voleur peut le **voir** de loin : coût).
- 🆕 **Périmètre** : poser des **barrières de scène** ✅ (assets `Crime_Scenes/Barriers` déjà importés). Les indices dans le périmètre **durent 2× plus longtemps** (la scène est protégée). Un voleur peut les **effacer** (✅ `effacer_bandit_s` : 1 s par indice) : il y gagne du temps et laisse une trace de passage (+ chaleur).

### 2.4 La mémoire (🧠) — le carnet et le dossier

- ✅ **Carnet** : lignes courtes en haut à droite (indices relevés, appels du central). Le voleur voit ce qui le trahit ✅.
- 🆕 **Dossier du recherché** : pour chaque recherché, le dossier **s'agrège** : description (tenue, carrure, voiture, plaque), méthode (forcer, crocheter, braquer), dernier lieu connu + heure, indices liés, prime. Partagé avec les 4 de l'équipe. Ouvrir : touche **Carnet** (affichage en jeu, petit) ou le **tableau d'enquête** du commissariat (grand).
- 🆕 **Rapprochement** : si le dossier a **2 indices ou plus** sur la même personne (même tenue, même méthode), le dossier passe à **« identifié »** : l'étiquette rouge est visible à 70 m (au lieu de 50). Une enquête qui avance rend le policier plus efficace.
- 🆕 **Planche** : photo-robot des recherchés du moment (3 noms ✅ du commissariat, plus les autres) en lecture seule. Sert de repère de description.
- 🆕 **Journal d'accès** (`09` §9) : à l'ordinateur d'un lieu cambriolé, **E 6 s** lit **quelle porte, à quelle heure, quel badge**. Le **propriétaire du badge** devient un **témoin à interroger** (§4.3) et le **dossier** gagne une ligne. Un journal **effacé** est lui-même un **indice** (« journal effacé »), plus gros que le journal.
- 🆕 **Codes et touches** (`09` §8.2) : la **lampe UV** révèle les touches grasses d'un clavier (toute la partie), la **caméra thermique** les touches chaudes (45 s) : le policier **sait quels chiffres** ont été tapés, pas l'ordre.
- 🆕 **Mandat** (`09` §11.1) : dossier **« identifié »** (2 indices ou plus) → l'appel radio **« Demande de mandat »** (§2.5) donne, après **20 s**, un **mandat valable 10 min** autour du dernier lieu connu. Entrer ou fouiller **avec** mandat : **Mérite +** (« procédure respectée »). **Sans mandat** (hors **flagrant délit** : le voleur est entré **il y a moins de 30 s**) : **bavure légère** (§4.2), **jamais un blocage**.

### 2.5 La radio (📻)

- 🟡 Fil écrit « CENTRAL » (écran fait le 17/12 ; table `Data/Interface/FilCentral.csv` écrite au plan) : le central envoie chaque IA sur le point chaud le plus chaud et le plus frais ✅.
- 🆕 **Appels du policier** (roue d'appels, **sans voix** : le jeu n'a aucune voix humaine ✅) :

| Appel | Effet | Reprise |
|---|---|---|
| **« Vu »** | Marque le voleur pour l'équipe 5 s ; crée un **signalement** avec ta description | 4 s |
| **« Je poursuis »** | Les coéquipiers voient ta flèche | 6 s |
| **« Renfort »** | Le central appelle les policiers joueurs au point (aucune IA en vraie partie, créateur 02/01) | 60 s |
| **« Barrage ici »** | Marque un point ; l'équipe voit | 20 s |
| **« Zone sûre »** | Libère un point chaud vérifié (réduit le rayon d'1 palier de précision) | 30 s |
| **« Civil en danger »** | Appelle un coéquipier ; XP « civil secouru » possible ✅ | 20 s |
| **« Demande de mandat »** 🆕 | Après **20 s** (10 s depuis le véhicule d'état-major), un **mandat** de 10 min couvre le lieu du dossier « identifié » (§2.4) | 60 s |

- Chaque appel est **audible** à 20 m (crachotement radio) : le voleur proche **entend** qu'un policier est tout près.
- 🟡 **Scanner radio** du voleur : lit les appels avec 30 s de retard.

### 2.6 Le flair (🐕 + 💡)

**Le chien pisteur** (🆕, d'après les unités cynophiles réelles ; à valider `00` §7 C) :

- **Unité cynophile** : un **chien IA** accompagne un policier (ou le chef d'équipe) à partir du grade **Capitaine** (ou compétence **Maître-chien** `06`). Un chien par équipe de 4 au plus.
- **Piste d'odeur** : un lieu cambriolé, un sac volé, une voiture quittée créent une **piste** de 90 s (« fraîche ») puis 3 min (« froide »). Le chien suit à **6 m/s** et **montre la direction**. La piste ne donne **jamais** la position du voleur : elle donne **le chemin pris**.
- **Elle est coupée** par : une voiture, l'eau profonde, un fumigène ✅, un **brouilleur d'odeur** 🆕 (objet du voleur), la pluie forte (pistes plus courtes).
- **Mordre** : le chien **retient** un voleur à moins de 3 m : vitesse du voleur **−60 % pendant 4 s** (ça aide le plaquage ; pas de dégâts de santé).
- **Fragile** : un chien « mis à terre » revient au chenil **3 min**. Aucune règle n'empêche de s'en prendre à lui : la **conséquence** est une notoriété de « cruel » chez les civils.
- 🎨 Asset à demander : modèle chien + animations (3 choix notés sur 20 d'abord).

**L'intuition = le recoupement** (🆕, d'après les points d'intuition de L.A. Noire) : pas de magie, de la **logique**.

- **Corroboration** : 2 signalements à moins de **60 s** et **150 m** sont **fusionnés** : rayon du point chaud **−35 %**. 3 signalements : **−50 %**.
- **Points d'intuition** : 1 par partie (Lieutenant), 2 (Capitaine), 3 (Commandant). **Dépenser 1 point** : le prochain signalement arrive **avec un rayon ÷2** (✅ idée de « Profileur »). Pas de position exacte.

## 3. Les 3 questions sur les sens

| Sens | Comment un malin en abuse | Ce que vit le voleur | Sert l'identité ? |
|---|---|---|---|
| Écoute attentive | Écouter tout le temps | Il est immobile et visible : on peut le braquer | Oui : le point chaud se mérite |
| Chien | Chien partout, piste infinie | Il coupe la piste (voiture, eau, brouilleur) | Oui : traque logique |
| Observer | Observer tout le monde | Il se fait voir et reste immobile 1,5 s | Oui : « la police n'a rien par magie » |
| Pièges sonores | Les déclencher exprès | Le voleur aussi les entend | Oui : symétrie |
| Recoupement | Spammer des signalements | 2 signalements proches ou rien | Oui : la piste vient des actes |

## 4. Le métier : la procédure (🆕, d'après Ready or Not)

### 4.1 L'interpellation en 6 étapes

1. **Sommation** : « Police ! Ne bougez plus ! » (geste + son d'alerte, **sans voix humaine** ✅). À moins de 15 m. Le recherché est **sommé** 3 s.
2. **Plaquage** ✅ (E, moins de 1,5 m). Aucun dégât.
3. **Menottes** ✅ (E maintenu). 🆕 **La durée dépend de l'état de la cible** (`08` R5) : **rendu** (agenouillé, 3 s ✅) **2 s** · **immobilisé** (taser, bean-bag) **4 s** · **plaqué au sol** **4 s** · **à terre** (santé 0) **8 s** ✅ (CSV) · un **coéquipier qui le tient** : **−2 s**. Un coup ou une balle sur le policier **annule** ✅. Un voleur **debout et libre** ne se menotte pas : il faut d'abord l'**immobiliser**.
4. 🆕 **Fouille** (E maintenu 2 s sur le menotté) : révèle son sac à l'équipe (information) et récupère les objets illégaux visibles.
5. **Menotté 90 s** ✅ (`Menottes.csv` : `menotte_delai_s` 90) ; un voleur peut le **libérer** ✅ (5 s). Durées de menottage : voir l'étape 3 (**8 s** reste la valeur du CSV pour un voleur à terre ; les autres états sont plus courts, `08` R5, **à régler à l'essai** avec une note sur 20 d'Ahrmad). 🆕 **Clé de menottes** `CLE_MENOTTES` (`03` §Q) : un voleur libère un menotté en **2 s** (au lieu de 5 s ✅) s'il a pris la clé sur un policier à terre.
6. **Confirmation** ✅ : perte de tout sauf la poche sûre ; prime et XP ✅.

### 4.2 La sommation et la force : bavure, pas interdiction

La police **peut tirer quand elle veut**. Mais comme dans la vraie vie, **la force non justifiée se paie** (Ready or Not : la force non autorisée fait perdre des points).

| Acte du policier | Justifié si… | Sinon : conséquence |
|---|---|---|
| Tirer sur un recherché **armé** (posture « violence ») ✅ | toujours | — |
| Tirer sur un recherché **« à interpeller »** (posture délit ✅) | **sommation faite** + il a tiré ou fui | **Bavure** : −points de service, −mérite |
| Tirer sur un **non-recherché** | jamais | **Bavure grave** : −mérite, −intégrité, civils filment (témoins plus lents à aider) |
| Tirer sur un **civil** | jamais | **Bavure grave** ×2 |
| Frapper un menotté | jamais | **Bavure grave** |
| Plaquer un recherché sans sommation | — | Rien (le plaquage est déjà doux ✅) |
| 🆕 **Entrer dans un bâtiment fermé** ou **fouiller un non-recherché** | **mandat** (§2.4) ou **flagrant délit** (voleur entré il y a moins de 30 s) ou **scène de crime** | **Bavure légère** : −20 points de service, −5 % du mérite. **Le policier entre quand même.** |

- **Bavure** : −50 points de service (✅ `points_service`), −10 % du mérite de la partie, et l'**intégrité** du profil baisse (✅ caractéristique F2). **Deux bavures en 20 min** : un **rapport de bavure** s'affiche (5 s) et le mérite de la partie perd **−25 %** de plus. **Coût de procédure, aucun accès coupé.** (Base ✅ : `GAME_DESIGN.md` §7, « tirer sur un à interpeller coûte de l'Intégrité » ; un policier humain **reste libre** de tirer ✅.)
- La police IA ✅ ne tire pas en posture « délit » ; elle crie une **sommation** puis poursuit. En posture « armé » : sommation 1,5 s puis tir 🟡 (à valider).

### 4.3 La scène de crime

1. **Arriver** au lieu d'une alarme.
2. **Sécuriser** : barrières de scène (§2.3).
3. **Relever** les indices (§2.3).
4. **Interroger** les témoins civils : E maintenu 3 s ✅ (« Interrogatoire ») → tenue et direction exactes.
5. **Consulter les caméras** (§4.5).
6. **Recouper** : le dossier se complète.
7. **Poursuivre** ou **barrer**.

XP ✅ « Scène relevée » 50 ; 🆕 **Affaire résolue** 200 (scène relevée **puis** arrestation du même recherché dans les 10 min).

### 4.4 Le contrôle routier (🆕)

Une voiture de police **à l'arrêt devant** une voiture, sirène ✅ allumée, + **geste** (stop) → le conducteur est **sommé** 3 s. Le **lecteur de plaques** 🟡 dit si la voiture correspond à la description. Un voleur peut forcer le passage (percuter ✅, coût : dégâts ✅ moteur cassé).

### 4.5 Les caméras de la ville (🆕, d'après les caméras de R6 Siege)

- **40 caméras fixes** au carrefours et lieux (`CAMERA_CARREFOUR` ✅ source existante : 10 m, toutes les 15 s).
- 🆕 **Salle des caméras** (commissariat, `05` P7) : un policier **regarde** en direct **une caméra à la fois** ; il voit ce que la caméra voit (champ limité, **angles morts**). S'il y voit un recherché : **constat** (§2.1).
- Le voleur **voit** les caméras (petit voyant), les **brouille** (🟡 brouilleur 60 s) ou les **casse** (elle revient après 15 min ✅).
- **Pas de magie** : un policier ne voit que **ce qu'une caméra montre**.

### 4.6 Reddition et négociation (🆕)

- **Se rendre** ✅ (X tenu 3 s) : arrestation sans coups.
- 🆕 **Appel à se rendre** (mégaphone 🆕 : l'objet ou le geste) à un voleur qui tient un **otage civil** : une **fenêtre de 20 s** s'ouvre. Si le voleur **libère l'otage** : il garde sa poche sûre et **20 %** de son butin à l'arrestation (conséquence adoucie). S'il **refuse** : rien de plus.
- La police gagne ✅ « civil secouru » 50 XP si l'otage s'en sort.

### 4.7 Protéger les civils et les lieux

- **Civil secouru** ✅ 50 XP : relever un civil, éloigner un otage, calmer.
- 🆕 **Protéger un lieu** : un **ordre de mission** (§6) peut demander de garder la banque pendant 3 min ; chaque minute sans cambriolage = mérite.

## 5. Les grades (🆕)

Les **niveaux 1 à 30** ✅ du policier correspondent à des **grades**. Un grade ouvre des **objets**, des **emplacements d'armoire** et des **outils d'enquête**.

| Grade | Niveaux | Ouvre (objets et pouvoirs) |
|---|---|---|
| **Gardien** | 1-4 | Kit de base ✅, radio, menottes ✅, barrière de scène |
| **Brigadier** | 5-9 | **Observer** ✅🆕, **fouille**, herse ✅, barrage ✅, trousse de relevé |
| **Lieutenant** | 10-14 | **Lecteur de plaques** 🟡, **jumelles**, 1 point d'intuition, taser 🆕 |
| **Capitaine** | 15-19 | **Chien pisteur**, **caméra portable** 🟡, balise collante 🟡, 2 points d'intuition |
| **Commandant** | 20-24 | **Salle des caméras**, ordres d'équipe (chef), 3 points d'intuition |
| **Commissaire** | 25-29 | **Ordres de mission** choisis, véhicule d'état-major 🆕 |
| **Divisionnaire** | 30 | Tous les accès ; titre ; **Mérite** compte pour l'insigne |
| **Médaille d'honneur I, II…** | après 30 | Insigne visible ; +1 point de compétence |

- Le grade **monte avec le niveau** (✅ XP) **et** s'**affaiblit** avec les bavures (mérite).
- ✅ **Héritage** (idée du QG, `GAME_DESIGN.md` §7) : « il faut un voleur pour attraper un voleur » — le policier reçoit un petit bonus de départ selon la spécialité de son voleur.
- Les **insignes** sont **inventés** (aucun vrai insigne ni logo ✅).

## 6. Les ordres de mission (🆕)

Le commissariat donne **un ordre** à l'équipe avant la partie (le chef choisit, ou le central tire au sort selon l'état de la ville). **Facultatif** : un policier peut jouer librement.

| Ordre | But | Récompense |
|---|---|---|
| **Garder la banque** | Aucun cambriolage de la banque pendant 5 min | mérite, XP |
| **Retrouver le sac** | Reprendre un sac tombé | butin repris ✅ XP |
| **Le numéro un** | Arrêter le n° 1 des plus recherchés ✅ | prime ✅ |
| **Barrer l'extraction nord** | Tenir un point d'extraction | mérite |
| **Protéger les civils** | 3 civils secourus | mérite |
| **Patrouille** | Passer par 4 points de la carte | XP de temps |
| **Enquête** | Relever 3 scènes | « affaire résolue » possible |
| **Traque** | Palier 3 ou 4 : arrêter 1 voleur recherché | prime ✅ |

Le **rapport de fin de service** (écran de fin police) dit : affaires résolues, arrestations vivantes, civils secourus, butin rendu, bavures, mérite gagné.

## 7. La police IA : comportements logiques (🆕, bases ✅)

| Comportement | Règle |
|---|---|
| **Écoute** | Un policier IA entend tirs, alarmes, vitres (portées du §2.2) et **rejoint** la direction |
| **Observation** | Il compare **description** et ce qu'il voit (✅ jauge de repérage) |
| **Sommation** | Posture « délit » : il **crie** puis poursuit ✅ ; posture « armé » 🟡 : sommation 1,5 s puis tir |
| **Recoupement** | Le central fusionne 2 signalements proches (§2.6) |
| **Chien** | Une équipe IA de palier 3 ou 4 peut avoir un chien |
| **Radio** | Il demande **renfort** quand 2 voleurs l'attaquent |
| **Civils** | Il **secourt** les civils tombés avant de poursuivre (priorité) |
| **Procédure** | Il **ne tire pas** sur un non-recherché ✅ |

Les IA **ne rampent ni ne grimpent** ✅. Une IA « novice » (🆕, à régler : joueurs de bas niveau) peut avoir des sens plus faibles : portée d'écoute −30 %.

## 8. Données à créer (`Data/`) — voir `07`

`Sens.csv` (6 sens) · `SonsIndices.csv` (§2.2) · `IndicesScene.csv` (§2.3) · `Dossier.csv` (champs, seuil « identifié ») · `AppelsPolice.csv` (appels **écrits et gestes**, sans voix ; ne reprend pas la table `AppelsRadio.csv` du plan, retirée) · `Chien.csv` · `Recoupement.csv` · `Bavures.csv` · `Sommation.csv` · `Grades.csv` · `OrdresMission.csv` · `Cameras.csv` (40 emplacements) · `Mandats.csv` 🆕 (délai 20 s, durée 10 min, rayon, flagrant délit 30 s) · `Menottes.csv` (+ `menottes_rendu_s` 2, `menottes_immobilise_s` 4, `menottes_plaque_s` 4, `menottes_assiste_bonus_s` 2, `08` R5) · `Journal.csv` 🆕 (`09` §15).

Tout est **décidé par le serveur** : signalements, dossier, bavures, mérite, chien. Le client affiche. Essai réseau (100 ms / 1 %) à chaque changement : sommation, bavure, chien, appel radio.
