# 12 — LA SIGNATURE : LE SYSTÈME QUI RELIE TOUT (19/12/2026)

> **Demande d'Ahrmad (19/12, 21:44)** : « S'inspirer de Payday, des célèbres jeux de braquage. **Créer un système innovant qui n'a jamais été proposé.** »
> **Statut** : **décidé par Claude en autonomie** (Ahrmad : « je te laisse prendre les décisions »). À relire. Les chiffres sont des **hypothèses à mesurer**.
> **Honnêteté** : je ne peux **pas prouver** qu'aucun jeu ne l'a fait. §10 dit **ce qui existe ailleurs** et **ce qui semble nouveau**. Si tu connais un jeu qui le fait déjà, dis-le : on change.
> **Légende** : ✅ existe dans le dépôt · 🟡 écrit dans une fiche · 🆕 proposé ici. **Aucun mur** (`00` §2).
> **Lien** : `11` (les détecteurs), `13` (objets construits, armes équipées), `02` (les sens), `09` (clés et voies).

## 1. L'idée en 8 lignes

1. **Tout ce que tu fais rayonne** sur cinq **canaux** : 🔊 **Bruit**, 👁 **Vue**, 〰 **Mouvement**, 🔥 **Chaleur**, 📡 **Ondes**.
2. **Chaque action** a une **intensité de 0 à 3** sur chaque canal. Une seule **table** (`Emissions.csv`) pour **tout le jeu**.
3. **Chaque détecteur lit un canal** (un policier, un garde, une caméra, un radar, un chien, un drone…).
4. **Chaque contre-mesure coupe un canal** (silencieux, immobilité, couverture thermique, brouilleur…).
5. **Un détecteur ne donne jamais la position** : il crée un **signalement** approximatif ✅ (la police n'apprend rien par magie).
6. **Deux canaux différents qui confirment la même chose** resserrent la zone **plus** que deux lectures du même canal (**recoupement croisé**, §7).
7. **Le voleur peut lire son propre « spectre »** (au poignet, à la demande) : cinq barres qui disent **ce qu'il émet en ce moment** (§3). On **apprend** à se faire discret.
8. **Les deux camps** émettent et détectent : **même table, même logique**. C'est la **symétrie** que tu as voulue (« le voleur voit la même image que la police » ✅).

> **Pourquoi** : tu veux un jeu **logique**, « comme dans la vraie vie ». Dans la vraie vie, un criminel est repéré par un **bruit**, une **silhouette**, un **mouvement**, une **chaleur**, une **émission radio**. Le jeu le dit **en clair**.

## 2. Les cinq canaux

| Canal | Ce qui le fait monter | Qui le lit (police) | Qui le lit (voleur) | Ce qui le coupe | Lien |
|---|---|---|---|---|---|
| 🔊 **Bruit** | tirs, vitres, moteurs, course, outils, alarmes | **ouïe** ✅, capteurs du quartier 🆕, écoute attentive 🆕 | ouïe, écoute attentive 🆕, scanner radio (appels) | silencieux 🆕, marcher, foule, pluie | `02` §2.2 |
| 👁 **Vue** | tenue, **arme sortie**, lampe, laser, voiture, sac de butin | **œil** ✅, jumelles 🟡, caméras ✅, drone 🆕 | œil, jumelles 🟡, mini-drone 🆕 | **accroupi, ramper** ✅, ombre, couvert, fumée ✅, tenue | `02` §2.1 |
| 〰 **Mouvement** | déplacement, saut, crochetage, forcer | **sonde** 🆕, détecteur de mouvement 🆕 | détecteur de mouvement 🆕 | **immobilité**, accroupi lent, ramper | `11` §3 |
| 🔥 **Chaleur** | corps (léger), moteur, tir récent | **caméra thermique** 🆕 | — | murs épais, eau, couverture thermique 🆕, planque | `03` §O |
| 📡 **Ondes** | radio en appel ✅, radar 🟡, brouilleur ✅, drone, sonde | **goniomètre** 🆕 | **détecteur d'ondes** 🆕, scanner radio 🟡 | **couper l'appareil**, leurre 🆕, pochette blindée 🆕 | `11` §3, §4 |

**Et la trace ?** Les **indices** (douilles ✅, empreintes ✅, pneus, éclats) et l'**odeur** (chien) restent le système du **toucher** (`02` §2.3, §2.6) : ils **durent** ; les canaux, eux, sont **en direct**. Un canal est un **battement** ; une trace est un **souvenir**.

## 3. Le spectre personnel (ce que le joueur voit)

**Au poignet, à la demande** (`15` §3.2 : **rien en permanence à l'écran**) : en **regardant sa montre** (touche à fixer, `ue-input-system`), **cinq petits segments** peints : 🔊 👁 〰 🔥 📡, chacun de **0 à 3 barres**. Ils montrent **ce que tu émets maintenant** (pas si quelqu'un te lit). Regarder la montre **baisse l'arme** et **se voit** (👁) : la lecture a un **prix**.

| Ce que tu fais | Ce que tu vois |
|---|---|
| Tu marches accroupi | 👁 1 barre, 〰 1 barre ; le reste vide |
| Tu cours | 🔊 1, 👁 2, 〰 3 |
| Tu sors ton arme | **👁 2 seulement** : c'est ta **menace locale** ; **pas** de 🔊 ni de 📡 (`11` §2) |
| Tu allumes ton radar | **📡 3** pendant 20 s : tu **sais** que la police a reçu « Brouillage détecté » ✅ |
| Tu tires au pistolet | 🔊 2, 👁 2, 〰 2, 🔥 2 |

*Repère : les jauges de lumière et de bruit de* Splinter Cell *(§10)*. **Choix** : le spectre est **visible par son propriétaire seulement** (jamais par l'autre camp). **Accessibilité** : chaque canal a une **icône ET une couleur ET un son discret** (pas de couleur seule).

## 4. La table des émissions (le cœur des données)

**Échelle du canal 🔊 Bruit**, tirée de la **portée d'écoute** (`02` §2.2 🆕) : **0** < 10 m · **1** 10 à 30 m · **2** 31 à 80 m · **3** > 80 m. Les autres canaux : **0** rien · **1** faible · **2** net · **3** fort.

| Action | 🔊 | 👁 | 〰 | 🔥 | 📡 | Durée du signal | Note |
|---|---|---|---|---|---|---|---|
| Immobile debout | 0 | 2 | 0 | 1 | 0 | tant que | |
| Immobile accroupi | 0 | 1 | 0 | 1 | 0 | tant que | ✅ accroupi −30 % de vue |
| Marcher | 0 | 2 | 1 | 1 | 0 | tant que | |
| Marcher accroupi | 0 | 1 | 1 | 1 | 0 | tant que | |
| Ramper | 0 | 0 | 1 | 1 | 0 | tant que | ✅ ramper −60 % |
| Courir | 1 | 2 | 3 | 1 | 0 | tant que + 1 s | « pas en courant » 15 m |
| Sauter, grimper | 1 | 2 | 3 | 1 | 0 | 2 s | |
| Ouvrir une porte | 1 | 1 | 1 | 0 | 0 | 1 s | |
| **Crocheter** | 1 | 1 | 1 | 1 | 0 | tant que | ✅ délit discret : **pas** de signalement seul |
| Forcer (pied-de-biche) | 2 | 2 | 2 | 1 | 0 | tant que | porte forcée 40 m |
| Perceuse silencieuse 🟡 | 1 | 1 | 1 | 1 | 0 | tant que | |
| Perceuse | 3 | 1 | 2 | 1 | 0 | tant que | |
| Briser une vitre | 2 | 1 | 2 | 0 | 0 | 2 s | vitre 80 m |
| **Arme sortie** | **0** | **2** | 0 | 0 | **0** | tant que | **menace locale, position cachée** (`11` §2) |
| Arme pointée | 0 | 3 | 0 | 0 | 0 | tant que | réaction immédiate des civils |
| Tir au pistolet | 2 | 2 | 2 | 2 | 0 | 2 s | ✅ `COUP_DE_FEU` 60 m |
| Tir silencieux | 1 | 1 | 2 | 1 | 0 | 2 s | silencieux 🆕 (`03` §D) portée ÷4 |
| Rafale | 2 | 3 | 3 | 2 | 0 | 3 s | ✅ `RAFALE` 40 m |
| Fusil à pompe | 3 | 3 | 3 | 2 | 0 | 3 s | bruit 100 m |
| Lampe d'arme 🆕 / laser 🆕 | 0 | 3 | 0 | 0 | 0 | tant que | « te rend visible » / « visible de loin » |
| Moteur de voiture | 2 | 3 | 3 | 3 | 0 | tant que | |
| Dérapage, moteur emballé | 3 | 3 | 3 | 3 | 0 | 3 s | 120 m |
| Voiture éteinte (refroidit) | 0 | 2 | 0 | 2 | 0 | **45 s** | thermique |
| Sirène de police ✅ | 3 | 3 | 0 | 0 | 0 | tant que | |
| **Appel radio** d'un policier | 1 | 0 | 0 | 0 | **2** | 2 s | ✅ audible 20 m |
| **Radar du voleur** 🟡 | 0 | 0 | 0 | 0 | **3** | 20 s | + « Brouillage détecté » ✅ |
| **Brouilleur** ✅ | 0 | 1 | 0 | 0 | **3** | 60 s | 🆕 aveugle sonde et drone |
| Drone (police ou voleur) | 1 | 1 | 1 | 0 | 2 | tant que | audible 25 à 30 m |
| Sonde de police 🆕 | 1 | 0 | 0 | 0 | 1 | 6 s | « tic » audible 12 m |
| Alarme de lieu déclenchée ✅ | 3 | 0 | 0 | 0 | 1 | tant que | 150 m |
| Détecteur d'ondes, goniomètre, scanner radio | 0 | 0 | 0 | 0 | **0** | — | **passifs** : ils **écoutent**, ils n'émettent **pas** |

**Lecture d'une ligne** : « Arme sortie » n'a **aucune** colonne 🔊 ni 📡 : aucun détecteur sonore ni radio ne la lit. **C'est pour cela que la position n'est pas dévoilée** (`11` §2) : seuls les **yeux** (👁) la voient. Ta règle est **dans la table**.

## 5. De l'émission au signalement (la règle de lecture)

1. Un détecteur **lit** un canal à **une portée** et pendant **une durée** (`Detecteurs.csv`).
2. **Intensité efficace** = intensité de l'action − **masque de zone** (§6) − **écran** (mur, coffre : voir `Masques.csv`).
3. Si l'intensité efficace est **≤ 0** : **rien n'est lu**.
4. Sinon, le détecteur crée un **signalement** (`Signalements.csv` ✅) dont la **précision** = **précision de base du détecteur** × **×2** (intensité 1) · **×1** (2) · **×0,5** (3).
5. Le **central** applique ensuite le **palier** ✅ (délai et précision `GAME_DESIGN.md` §5) : les alertes deviennent de plus en plus précises, comme avant.
6. **Le serveur décide de tout** (règle absolue) ; le client **affiche**.

> **Rien ne change pour ce qui existe** : `ALARME_LIEU`, `COUP_DE_FEU`, `TEMOIN`… restent des signalements ✅. La Signature **ajoute** la **couche en dessous** : *pourquoi* ce son, cette silhouette, cette émission a été lue.

## 6. Le bruit de fond de la ville (masques) : la météo et l'heure comptent enfin

> `GAME_DESIGN.md` §16 ✅ le dit : *« pour l'instant, ni l'heure ni la météo ne changent le jeu »*. Les cinq météos ✅ (`Meteo.csv` : soleil, nuageux, pluie, orage, brouillard) et l'heure ✅ existent **déjà**. Ici, elles **changent l'intensité efficace**.

| Lieu ou temps | 🔊 | 👁 | 〰 | 🔥 | 📡 | Pourquoi |
|---|---|---|---|---|---|---|
| **Centre-ville, marché** (foule) | −1 | −1 | −1 | 0 | 0 | on se fond dans la foule |
| **Grand axe, autoroute** | −2 | 0 | 0 | 0 | 0 | le trafic couvre les bruits |
| **Port, entrepôts** (métal) | −1 | 0 | 0 | 0 | −1 | ondes brouillées par le métal |
| **Quartier calme, nuit** | **+1** | 0 | 0 | 0 | 0 | tout s'entend |
| **Parc** (feuillage) | 0 | −1 | 0 | 0 | 0 | on se cache |
| **Intérieur en béton** | −2 | 0 | −1 | −2 | −2 | « dedans, la ville s'étouffe » ✅ |
| **Chambre forte, coffre** | −3 | −3 | −3 | −3 | −3 | blindage (lieux N3) |
| **Pluie** | −1 | 0 | 0 | 0 | 0 | ✅ pistes plus courtes (`02` §2.6) |
| **Orage** | −2 | 0 | 0 | 0 | −1 | tonnerre, parasites |
| **Brouillard** | 0 | **−2** | 0 | 0 | 0 | la vue s'arrête |
| **Nuit** (hors lumière) | 0 | −1 | 0 | 0 | 0 | 🆕 lampes et lampadaires **annulent** ce −1 |
| **Soleil, nuageux** | 0 | 0 | 0 | 0 | 0 | référence |

**Conséquences voulues** : un voleur **intelligent** choisit **où** et **quand** voler (brouillard + port + nuit = discret) ; un policier **intelligent** sait **où** ses détecteurs servent (quartier calme, nuit) et où ils **mentent** (centre-ville, orage). **Aucun mur** : tout reste **possible**, mais **lisible**.

## 7. Le recoupement croisé (le jeu d'équipe de la police)

Aujourd'hui ✅ (`02` §2.6) : **2 signalements** à moins de **60 s** et **150 m** sont **fusionnés** (rayon **−35 %**) ; **3** : **−50 %**.

| Cas | Effet 🆕 |
|---|---|
| 2 lectures du **même canal** (comme aujourd'hui) | rayon **−35 %** |
| 2 lectures de **deux canaux différents** (ex. 🔊 + 📡) | rayon **−50 %** |
| 3 canaux différents | rayon **−65 %** |
| 2 policiers lisent le **même canal** au goniomètre en 8 s | **25 m** (`11` §3) |
| **Jamais** | la **position exacte** ✅ (sauf traque du palier 4 ✅) |

**Pour la police** : il faut **choisir ses détecteurs** et se **coordonner** (« moi l'oreille, toi les ondes ») : un jeu d'équipe. **Pour le voleur** : le but n'est pas d'être **invisible**, c'est de ne **pas se faire lire sur deux canaux à la fois**. Un voleur silencieux qui **court** (〰) et **allume son radar** (📡) se fait croiser.

## 8. Repérer : lire les seuils d'un lieu (d'après le mode « repérage » de *Payday 3*)

Les **dispositifs d'un lieu** se **voient** déjà ✅ (`Dispositifs.csv` : colonne `vue_m`). **Repérer** (🆕) :

1. **Maintenir E 1,5 s** sur un garde, une caméra, un détecteur, une alarme (symétrique de **Observer** du policier, `02` §2.1).
2. Le dispositif est **marqué pour toute ton équipe** pour la partie.
3. Il montre ses **seuils** : portée de vue, **cône**, **portée d'écoute** (un garde de *Payday 3* enquête sur un bruit à environ **13 m** ; ici **chaque garde a la sienne**), canaux lus (une caméra lit 👁 ; un détecteur lit 〰 ; un garde lit 👁 et 🔊).
4. **Coût** : 1,5 s **immobile** (👁 2 pour qui te voit) ; **un repéreur** (rôle **Éclaireur**, `04`) le fait en **1 s** et voit les seuils **sans** s'approcher à moins de 6 m aux **jumelles** 🟡.

**Effet** : le plan d'un coup ne se fait plus **à l'instinct** : on **lit** le lieu comme un vrai criminel qui **fait le tour avant**.

## 9. Le pouls du lieu : de CALME à VERROUILLÉ (d'après le passage furtif → bruyant de *Payday*)

Chaque **lieu** (les 13 grands ✅ et les lieux N2 et N3 ✅) a une jauge **Éveil** (0 à 100), le **pouls** du lieu. Elle **monte** quand une **émission** (§4) est **lue par un garde, une caméra ou un employé** du lieu ; elle **redescend** de **1 point par seconde** quand tout est calme. **Il se lit dans le monde** (`15` §3.2) : gardes plus nerveux, lumières, battement sourd ; le **chiffre exact** est **au poignet** ; **jamais** montré à la police.

| État | Éveil | Ce que fait le lieu | Lien |
|---|---|---|---|
| **CALME** | 0–24 | tout est normal | |
| **ÉVEILLÉ** | 25–54 | rondes des gardes **+30 %** ; employés nerveux : **menacer l'employé +2 s** ✅ (6 s → 8 s) ; des civils partent | `09` §7.1 |
| **ALERTE** | 55–84 | l'**alarme silencieuse** ✅ se déclenche (signalement) **si elle n'est pas coupée** ; les employés cherchent le bouton ✅ | `Dispositifs.csv` |
| **VERROUILLÉ** | 85–100 | **grands lieux seulement** : sas et rideaux **se ferment** ✅ (`SAS`) ; **alerte** `ALARME_GRAND_COUP` ✅ +20 de chaleur ; la police a le **lieu exact** ✅ | `09` §10 |

**Jamais un mur** : un lieu **verrouillé** garde **au moins 3 voies** (`09` §1 : au moins 4 voies par serrure) : sortie de service ✅, badge niveau 3, disjoncteur, thermite. Le **prix** est le **temps** et le **bruit**.
**Pourquoi** : *Payday* a son **passage du calme au chaos** ; ici il est **continu**, **lisible** (le pouls), et **chaque émission compte** : le voleur **choisit** de monter ou de descendre.
**⚠️ À relier avant de coder** : `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md` (états des lieux N1, N2, N3 ✅ déjà écrits) : Claude Code **lit** cette fiche **d'abord** ; la jauge **Éveil** doit **s'y brancher**, pas la doubler.

## 10. Pourquoi c'est nouveau (et ce que j'ai vérifié)

| Ce que font d'autres jeux (liens `11` §9) | Ce que Point Chaud **prend** |
|---|---|
| *Rainbow Six Siege* : capteur cardiaque, à travers les murs, **batterie**, contré par une gadget | un détecteur **limité** (batterie, portée) et **contrable** |
| *Alien: Isolation* : le détecteur ne voit **que le mouvement** ; son bip **attire** | la **sonde** : lit 〰 seulement, **tic** audible |
| *Dead by Daylight* : la **proximité** s'entend (≈ 32 m) | le **détecteur d'ondes** en 3 bandes de distance |
| *Splinter Cell* : jauge de **lumière** et de **bruit** lisibles | le **spectre personnel** (§3) |
| *Metal Gear Solid* : brouillage du **radar** et des caméras | le **brouilleur** + le **leurre** |
| *Payday 2 / 3* : brouilleur ; **repérage** ; passage furtif → bruyant | §8 et §9 |
| *GTA 6* : un crime doit **atteindre** la police par un **chemin** | les **signalements** ✅ (déjà notre règle) |

**Ce qui semble nouveau** (à ma connaissance, non prouvé) :

1. **Une seule table « action × canal »** pour **tout** le jeu, **partagée** par les deux camps (§4) : les autres jeux ont **un** détecteur ou **un** compteur ; ici **tout** est dans la même grammaire.
2. **Le spectre lisible** par le joueur **dans un jeu de braquage 7 contre 7** (§3).
3. **Le recoupement croisé** (§7) : **deux canaux** valent mieux qu'un.
4. **La météo et l'heure** qui **masquent** les canaux (§6), sur une ville **vivante** ✅.
5. **« Arme sortie » devenue une ligne de table** (§4) : une règle de **discours** devient une **donnée**.

> **Limite** : j'ai regardé **11 jeux** (liste et liens : `11` §9 ; *Hunt: Showdown* et *Ready or Not* sont cités dans `02`). **Je ne dis pas « personne ne l'a fait »**. Je dis : « je ne l'ai **pas trouvé** ».

## 11. Les 3 questions

| Idée | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| **Spectre lisible** | Optimiser « tout à 0 » et ne rien faire | **Rien ne se vole sans émettre** (crocheter = 1 sur 4 canaux) : zéro n'existe pas | Oui : être **logique**, un criminel **apprend** |
| **Table unique** | Connaître la table par cœur | Elle est **visible en jeu** (§3) : la connaître **est** le jeu | Oui |
| **Masques de zone** | Ne jouer que dans le brouillard | Brouillard = **−2 vue**, mais le **bruit** reste ; la police a la **sonde** et les **ondes** | Oui |
| **Pouls du lieu** | Rester juste sous 25 | Il **faut** monter pour piller ; le **calme** est une **ressource** | Oui (*Payday*) |
| **Recoupement croisé** | La police croise tout | **Chaque détecteur est un choix** (1 place d'outil, `11` §3) | Oui : jeu d'équipe |

## 12. Données à créer (`Data/`)

| Fichier | Colonnes | Remarque |
|---|---|---|
| `Canaux.csv` | `canal, icone, couleur, son, description` | 5 lignes |
| `Emissions.csv` | `action, bruit, vue, mouvement, chaleur, ondes, duree_s, note` | ≈ 35 lignes (§4) ; **une valeur par action**, jamais en dur dans le code |
| `Detecteurs.csv` | `id, canal, portee_m, duree_s, reprise_s, emet, precision_base_m, signalement, grade, niveau, prix, contre` | voir `11` §8 |
| `Masques.csv` | `zone_ou_temps, bruit, vue, mouvement, chaleur, ondes` | 12 lignes (§6) ; météos de `VilleNeuve/Meteo.csv` ✅ |
| `Eveil.csv` | `etat, eveil_min, eveil_max, effet, lieu_types` | 4 lignes (§9) |

## 13. Pour Claude Code

| Étape | Quoi | Essai |
|---|---|---|
| 1 | `Canaux.csv`, `Emissions.csv`, `Masques.csv` ; un composant **serveur** `USignatureComponent` qui **calcule** l'émission du pion **à la demande** (quand un détecteur lit), **jamais à chaque image** | essai automatique : la table donne les mêmes chiffres que le CSV |
| 2 | **Spectre** au poignet (`15`, `T87`) : **propriétaire seulement** (`COND_OwnerOnly`) | essai réseau 100 ms / 1 % |
| 3 | Détecteurs **un par un** (`11` §3, §4) : chacun crée un signalement existant ou un nouveau | un essai par détecteur ; « arme sortie » : **aucun** signalement (`11` §2.4) |
| 4 | **Recoupement croisé** dans le central (§7) | essai : 2 canaux → −50 % |
| 5 | **Masques** : météo et heure | essai : brouillard −2 vue |
| 6 | **Pouls du lieu** (§9) **branché** sur les états des lieux existants | essai : un lieu verrouillé garde 3 voies |

**Skills à ouvrir par Claude Code avant de coder** (règle du dépôt, `CLAUDE.md`) : `ue-networking` (+ `ue-networking-replication`) ; `ue-gameplay-framework` ; `ue-data-assets-tables` ; `balance-check`. *Je n'en annonce aucun comme utilisé ici : seul `balance-check` l'a été (`11` §6).*

**Tâches** (`07` §3, vague G) : `T65` données et composant (étape 1) · `T87` spectre au poignet (étape 2, remplace `T66` : `15`) · `T61` détecteurs de la police et `T62` échelle du voleur (étape 3, voir `11` §8) · `T67` recoupement (étape 4) · `T68` masques (étape 5) · `T69` pouls du lieu (étape 6) · `T70` essai global.
