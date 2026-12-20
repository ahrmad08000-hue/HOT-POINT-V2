# 13 — FABRIQUER, ÉQUIPER, ET ENCORE PLUS DE PLAISIR (19/12/2026)

> **Demande d'Ahrmad (19/12, 21:44)** : « Est-ce que certains objets peuvent être **construits** ou les armes **équipées** ? Comment le jeu peut être **plus amusant, plus fun, plus complexe** ? Se poser constamment des questions sur quel autre élément peut être approfondi. »
> **Statut** : **décidé par Claude en autonomie** (« je te laisse prendre les décisions »). À relire ; modifiable. **Rien n'est interdit** (`00` §2) : chaque idée a un **prix**, un **bruit** ou un **contre**.
> **Légende** : ✅ existe dans le dépôt · 🟡 écrit dans une fiche · 🆕 proposé ici.
> **Inspirations** : celles de `03` et `10` (*Prey*, *Tarkov*, *GTA Online*, *Payday*), de `11` (liens vérifiés) et de `12`. **Je n'ai pas fait de nouvelle recherche web pour ce document** ; ce que je cite de *Resident Evil 2* (combiner deux objets) et de *Tarkov* (changer un mod) vient de **ma mémoire, non revérifié ici**.

## 0. Tes questions, en 6 lignes

| Question | Réponse |
|---|---|
| Des objets peuvent-ils être **construits** ? | **Oui, à trois étages** : l'**Établi** du salon (🆕 `10` §3 : 14 recettes) + **8 recettes de plus** (§2.3) + **4 combinaisons de terrain** sans outil, toujours **moins bonnes** que l'Établi (§2.2). |
| Les armes peuvent-elles être **équipées** ? | **Oui** : 3 emplacements ✅, **16 mods** (`03` §D), et une nouveauté : des mods **vissables en partie** en 4 s (§1). |
| Plus **fun** ? | Un **récit de fin de partie** (§6), des **événements de ville** (§7), des **commandes du Receleur** (§5). |
| Plus **complexe** ? | La **Signature** (`12`), le **pouls du lieu**, les **masques de météo**, le **recoupement croisé**. |
| Quelles questions me suis-je posées ? | **30** (§4), chacune avec une **décision** ou un « **non** » **justifié**. |
| Qu'est-ce que je te demande ? | **3 questions**, pas plus (§9). |

## 1. Les armes équipées

### 1.1 Ce qui existe (`GAME_DESIGN.md` §6, `03` §D)

- **2 armes portées au plus, couteau compris** ✅ (ton interdit du 06/11 : **je n'y touche pas**).
- **3 emplacements** par arme : **bouche**, **optique**, **crosse/poignée** ✅. **16 mods** 🆕 (`03` §D) achetés au salon, **installés à l'atelier d'armes** (`05` P3), **toujours retirables**.

### 1.2 Nouveauté : **fixé** ou **vissable** 🆕

| Type | Quels mods | Où on les change | Temps |
|---|---|---|---|
| **Fixé** | viseurs (point rouge, holographique, lunettes ×4 et ×8), crosses, poignée, **chargeurs** | **salon seulement** (atelier P3) | selon le chantier (`05` §2) |
| **Vissable** | les **4 mods de bouche** : **silencieux, compensateur, frein de bouche, cache-flamme** | **salon ou en partie** | **4 s** en partie, **arme baissée** |

**Règles du vissable** :
1. En partie, on ne visse que **ce qu'on porte** : **1 mod de rechange = 1 place du sac** (sac de 6 emplacements au départ ✅ `03` §L). Le **choix** est donc réel : un silencieux de rechange prend la place de **butin**.
2. **4 s** : arme baissée (👁 1), 🔊 0, 〰 1 (`12` §4). On ne le fait pas **sous le feu** par réflexe : c'est un **pari**.
3. **Pourquoi** : *plan A / plan B*. Le silencieux sert à l'**approche** (portée d'écoute ÷4 (`03` §D) : 🔊 2 → 1) ; quand « ça tourne mal », on le retire pour récupérer les **10 % de dégâts** (`03` §D). Le **laser** et la **lampe** occupent l'emplacement **optique** (à la place du viseur) : ils restent **fixés** (salon) ; ils **trahissent aux yeux** (👁 +1) mais **pas aux oreilles**.
4. **Aucun mur** : on peut **toujours** tout faire au salon ; le vissable **ajoute** seulement un choix **en partie**.

### 1.3 Les mods dans la Signature (`12`)

| Mod (`03` §D 🆕) | Effet existant | **Effet sur les canaux** 🆕 |
|---|---|---|
| Silencieux | portée d'écoute ÷4 ; −10 % dégâts ; plus de flash | 🔊 −1 ; 👁 −1 |
| Cache-flamme | moins de flash ; précision +3 % | 👁 −1 |
| Frein de bouche | recul −30 %, plus bruyant | 🔊 +1 |
| Compensateur | recul −20 % | aucun |
| Laser | précision hanche +25 %, visible de loin | 👁 +1 (jusqu'à 3) |
| Lampe d'arme | éclaire 25 m ; te rend visible | 👁 → 3 |
| Lunette ×8 | zoom ×8 | **coût** : vision réduite (`03` §D) ; aucun canal |
| Chargeur étendu | +50 % de balles ; recharge +20 % | aucun |

**Munitions** (`03` §E) : **sous-sonique** (portée −60 % `03` §E → 🔊 −1), **traçante** (traînée visible → 👁 +1), **perforante** (50 % du gilet ignoré). **Un mod + une munition = un style** (silencieux + sous-sonique = très discret **et** −20 % de dégâts : le **prix**).

### 1.4 Ce que je **n'ajoute pas** : l'usure des armes

*Question* : une arme doit-elle **s'user, s'enrayer** (comme *Tarkov*) ? **Décision : non.** *Raison* : un jeu de 40 minutes, **7 contre 7**, avec **butin perdu à l'arrestation** (`GAME_DESIGN.md` §9) : l'usure ajouterait de la **frustration** sans **choix**. Ton interdit « aucun tir honnête perdu » (`CLAUDE.md`) va dans le même sens. **Ce n'est pas un mur** : si tu veux l'usure, on l'ajoute avec un **coût** (entretien au salon), sans enrayement en partie.

## 2. Les objets construits

### 2.1 Trois étages (du plus riche au plus rapide)

| Étage | Où | Outil | Résultat | Qui |
|---|---|---|---|---|
| **Établi** 🆕 (`10` §2) | **salon** | matières + recette | **version soignée** | tous |
| **Combinaison de terrain** 🆕 | **en partie** | **aucun** | **version de fortune** (toujours plus faible) | tous |
| **Échange avec un contact** 🆕 (`09` §12) | salon ou en partie | confiance | objet **rare** (plan, copie) | tous |

### 2.2 Les 4 combinaisons de terrain (🆕, d'après *Resident Evil 2* : combiner deux objets, **de mémoire**)

Règles : **6 s**, 🔊 1, 〰 1 ; **aucun outil** ; résultat **plus faible** que la recette de l'Établi **correspondante** (`10` §3) ; le **Savoir-faire** (`06` §6 bis) ne les touche pas : il ne raccourcit que l'Établi (`10` §2.2).

| # | Combinaison | Résultat **de fortune** | La version **soignée** (Établi) |
|---|---|---|---|
| T1 | `FIL_PIEGE` + `ALARME_PORTATIVE` | **piège à cloche** qui sonne à **25 m** | 40 m (recette n° 2, `10` §3) |
| T2 | `VERRE_BRISE` + `FIL_PIEGE` | **piège sonore** à **25 m** | 40 m (recette n° 4) |
| T3 | `GRENADE_FUMEE` + `MUN_FUSEE` | **fumée de secours** plus courte (hypothèse : **12 s**) | `GRENADE_FUMEE_COULEUR`, signal d'extraction (n° 9) |
| T4 | un gilet **démonté** (E maintenu 4 s) | **plaque de rechange** **+15** | +25 en 3 s (n° 13) |

> **Aucun mur** : **chaque** objet de fortune a **son équivalent à l'achat** (règle de `10` §3). La combinaison **sauve une partie**, elle ne **remplace** pas l'Établi.

### 2.3 Les 8 recettes de l'Établi en plus (🆕, n° 15 à 22)

Pour **brancher** la Signature (`12`) et les détecteurs (`11`). Même règle (`10` §3) : **chaque recette a un équivalent à l'achat** ; l'Établi **transforme** ce qu'on a, il n'**interdit** rien. Un **plan** rare s'obtient par un contact (`10` §2.2).

| # | Résultat | Ingrédients | Ce que ça change | Canal |
|---|---|---|---|---|
| 15 | **Pochette blindée** | `SAC_BASE` + 2 ÉTOFFE + 1 MÉTAL | un objet à l'intérieur **émet moins** ; le **traceur du sac** ✅ passe de **30 m à 120 m** de précision (**pas** supprimé) | 📡 −2 |
| 16 | **Couverture thermique** | 2 ÉTOFFE + 1 PRÉCIEUX | **20 s**, usage unique : 🔥 **−2** | 🔥 |
| 17 | **Leurre d'ondes** | `TELEPHONE_JETABLE` + 2 ÉLECTRONIQUE | fausse émission **60 s** (`11` §4.2, marche 8) ; **niveau 16** à l'achat | 📡 |
| 18 | **Détecteur d'ondes** | `RADIO` + `ECOUTEURS` + 1 ÉLECTRONIQUE | `11` §4.2, marche 5 | 📡 |
| 19 | **Brouilleur d'odeur** | 2 ÉTOFFE + 1 MÉTAL | coupe la piste du chien **90 s** (`03` §H, objet 🆕 à 300 S ; ici sa version fabriquée) | odeur |
| 20 | **Sonde portée** (police, **Établi du policier**, `05` §8 P7) | `DETECTEUR_MOUVEMENT` + 1 ÉLECTRONIQUE | `POLICE_SONDE` (`11` §3) **1 usage** | 〰 |
| 21 | **Kit de relevé renforcé** (police) | `TROUSSE_RELEVE` + 1 ÉTOFFE | relevé d'indice **−1 s** (`02` §2.3) | trace |
| 22 | **Antenne de goniomètre** (police) | `RADIO` + 2 ÉLECTRONIQUE | **+100 m** de portée au goniomètre (`11` §3) | 📡 |

### 2.4 La boucle de la matière (`10` §2.2, rappel)

Le **butin** peut être **démonté** en matière (**le butin comme matériau**, `10` §2.2) ; un **trophée ⭐** ne se démonte **jamais**. La matière se **gagne** en démontant, se **dépense** à l'Établi. **Faucets et sinks** : démonter est **gratuit** ; fabriquer coûte des **unités** et du **temps en parties** (`05` §2). Ni l'un ni l'autre n'est un **puits d'argent** : l'équilibrage reste à **mesurer** (`NOT ASSESSED` : pas de données, `balance-check`).

## 3. Équiper le corps : un kit par rôle (🆕, lien `04`)

Chaque rôle d'équipe (`04` §1.4) reçoit **trois idées de kit**, **jamais obligatoires** (aucun mur : on peut tout prendre).

| Rôle | Détecteurs et outils (`11`, `12`) | Pourquoi |
|---|---|---|
| **Cerveau** | scanner radio, détecteur d'ondes | lit **où va la police** |
| **Chauffeur** | écoute attentive, couverture thermique, fumée de secours | repart **sans être lu** |
| **Muscle** | silencieux **vissable** de rechange, plaque de fortune | porte la **menace locale** (`11` §2) |
| **Crocheteur** | scanner d'alarme, perceuse silencieuse ✅ | crochète **sans émettre** |
| **Éclaireur** | jumelles, **repérer** (`12` §8), détecteur de mouvement | **lit les seuils** du lieu |
| **Médecin** | trousse, pochette blindée | garde son équipe **en vie** et **discrète** |

## 4. Les 30 questions que je me suis posées

> Règle du dépôt : *décider soi-même* les questions de jeu, **écrire la décision et sa raison**, n'en poser à Ahrmad que **trois** (§9). **« Non » est une décision** : elle est écrite avec sa raison.

| # | Question | Décision | Raison | Où |
|---|---|---|---|---|
| 1 | Le policier s'ennuie-t-il entre deux alertes ? | **Oui, avant** (manque M1) → **5 détecteurs** par grade | un métier avec des **outils** | `11` §3 |
| 2 | Le voleur est-il aveugle avant le niveau 15 ? | **Oui, avant** (M2) → **échelle de 8 marches** | chaque niveau enseigne **un** outil | `11` §4.2 |
| 3 | Les radars ruinent-ils la surprise ? | **Non** : radar **1 / groupe / 2 min** 🟡 ; détecteur d'ondes **passif** | un instant de vue, **cher** | `11` §6 |
| 4 | Une arme sortie dévoile-t-elle la position ? | **Non** (ta règle) : **👁 seulement** | être **logique** | `11` §2, `12` §4 |
| 5 | Comment éviter 3 systèmes de détection séparés ? | **Une table unique** « action × canal » | une seule **grammaire** | `12` |
| 6 | Le joueur comprend-il ce qui le trahit ? | **Spectre à 5 barres** | jauges de *Splinter Cell* | `12` §3 |
| 7 | La météo et l'heure changent-elles le jeu ? | **Oui** (`GAME_DESIGN.md` §16 le laissait ouvert) → **masques** | une ville **vivante** ✅ | `12` §6 |
| 8 | Une équipe de police peut-elle **jouer ensemble** ? | **Recoupement croisé** : 2 canaux > 1 | jeu d'équipe | `12` §7 |
| 9 | Un braquage reste-t-il un **plan** ou devient un tir ? | **Repérer** les seuils d'un lieu | repérage de *Payday 3* | `12` §8 |
| 10 | Le lieu **réagit-il** progressivement ? | **Pouls** CALME → VERROUILLÉ | passage furtif → bruyant | `12` §9 |
| 11 | Les armes s'usent-elles ? | **Non** | frustration sans choix | §1.4 |
| 12 | Peut-on changer de mod en partie ? | **Oui, vissable seulement**, 4 s, 1 place de sac | un **pari** | §1.2 |
| 13 | Fabriquer sur le terrain ? | **Oui, de fortune**, toujours plus faible | pas de **mur**, pas de **remplacement** | §2.2 |
| 14 | Acheter en partie ? | **Non** (règle du créateur, `10` §2.2) | le salon prépare, la ville est le terrain | `00` §2 |
| 15 | Balancer un allié arrêté contre une remise de peine ? | **Non pour l'instant** | trahison **toxique** entre équipiers (`04` §3.3 : la confiance se gagne) ; **Négocier** existe (`02` §4.6) | §9 Q21 |
| 16 | Le voleur spectateur (`GAME_DESIGN.md` §9 bis ✅) voit-il le jeu **en direct** ? | **Non : image retardée de 10 s, sans le son des alliés** | éviter le *ghosting* (souffler la position de la police), garder l'**attente** utile | `T77` |
| 17 | Le lieu pillé s'en souvient-il ? | **Oui : Vigilance du quartier** : 3 braquages en 10 min → les témoins appellent **×2 plus vite** (délai 15 s → 8 s) | « un quartier pillé se méfie » ; **temporaire** | `T76` |
| 18 | Y a-t-il des **commandes** de butin ? | **Oui** : le Receleur **demande** 2 objets précis par partie (**×1,3**), visibles **au salon** | objectif clair (*GTA Online* : voitures sur commande, **de mémoire**) | §5 |
| 19 | Y a-t-il des **événements de ville** ? | **Oui, 3 par partie** (§7) | de la **variété** sans règle nouvelle | §7 |
| 20 | Des **mutateurs** de partie (nuit noire…) ? | **À te demander** (identité du jeu) | change la **promesse** | §9 Q20 |
| 21 | Y a-t-il un **récit** de fin de partie ? | **Oui : « Le Récit du coup »** | on **apprend** le système ; on **raconte** | §6 |
| 22 | Les **rivalités** (même policier) ? | **Oui, dans le Récit seulement** : « Némésis » | pas d'effet de jeu : **mémoire** | §6 |
| 23 | Trop de détecteurs = écran illisible ? | **aucune icône de détection permanente** : le spectre est **au poignet**, les appareils **en main** (`15`) | écran propre (demande d'Ahrmad 20/12) | `T86` |
| 24 | Les nouveaux détecteurs coûtent-ils cher en calcul ? | **Événementiel** : on calcule **quand on lit** | 14 joueurs + IA + circulation | `12` §13 |
| 25 | Les détecteurs permettent-ils la **triche** ? | **Non** : le **serveur décide** ; le client **ne reçoit** que le **signalement** (zone approximative), jamais une position exacte | règle absolue du dépôt | `12` §5 |
| 26 | Les nouveaux **sons** ? | **12 sons** (tic de sonde, bip de radar, drone, capteur…) ; **aucune voix** ✅ | 3 choix notés sur 20 avant de créer | §8 |
| 27 | **Accessibilité** | **Icône + couleur + son** pour chaque canal | pas de couleur seule | `12` §3 |
| 28 | Le **débutant** (≤ niveau 3) est-il écrasé ? | **Non** : écoute attentive **gratuite** 🆕 ; sac du débutant **protégé** ✅ | `08` R12 | `11` §4.2 |
| 29 | Un détecteur **domine-t-il** ? | **Non** (7 cas testés) | `balance-check` | `11` §6 |
| 30 | Qu'est-ce que je **ne sais pas** ? | **Les chiffres** : portées, durées, prix = **hypothèses** | `no stated range — not judged` | `11` §6.2 |

## 5. Les commandes du Receleur (🆕, question 18)

Au **salon** (`05` P8), le **Receleur** affiche **2 commandes** pour la prochaine partie : « **une montre précise** », « **un objet d'art d'un musée** ». Si tu **rapportes** l'objet **et** que tu **sors** (extraction ✅), il est payé **×1,3**. **Aucun mur** : tu peux **ignorer** les commandes. **Objet chaud** (`10` §4 K, validé par Ahrmad le 19/12) : il reste ×0,8 vendu tout de suite ; **×1,0** après la partie au **casier de refroidissement** ; la **commande** s'**ajoute** (×1,3 sur la valeur normale).

## 6. Le Récit du coup (🆕, la fin de partie qui apprend)

À la fin de **chaque** partie, **un écran en deux colonnes**, lu **avec le temps** :

| Colonne gauche : **ce que la police savait** | Colonne droite : **ce que tu faisais** |
|---|---|
| 14:02 *Témoin, 50 m, 15 s de retard* | tu courais vers le port |
| 14:09 `GONIO` *60 m* (radar détecté) | tu étais à 52 m de ce point |
| 14:20 *Point chaud effacé (90 s sans signalement)* | tu étais en planque |

**Ce que ça donne** :
1. On **comprend** pourquoi on a été pris (ou pas) **sans** « tutoriel ».
2. **Meilleurs moments** : « La police t'a cherché **3 min à 400 m** de toi » ; « **0** signalement pendant tout le coup du port ».
3. **Némésis** : « Tu as été arrêté **2 fois** par le même policier » (aucun effet de jeu).
4. **Les deux camps** voient **les deux colonnes** (le policier aussi **apprend** ce que le voleur faisait).

**Données** : le serveur **garde déjà** les signalements ✅ ; il y ajoute un **journal de position à 1 Hz** (anneau de 45 min) pour **chaque** joueur ; l'écran n'affiche que **la partie finie** (pas de fuite en direct). `RecapPartie.csv` (textes). **Essai réseau** : le récit est **calculé par le serveur**, envoyé **une fois** à la fin.

## 7. Les événements de ville (🆕, question 19)

**3 par partie** (toutes les **12 min**, tirage au sort), annoncés à **tous** par un **flash info** texte ✅ (court signal, **aucune voix** ✅). Chaque événement **modifie des canaux** (`12`), **jamais une règle**.

| Événement | Durée | Où | Effet sur la Signature | Effet de jeu |
|---|---|---|---|---|
| **Panne de courant du quartier** | 90 s | 1 quartier | 👁 −1 la nuit ; **caméras ✅ coupées** ; 📡 −1 | alarmes **à batterie** seulement (`09` §10) |
| **Fête de quartier** | 5 min | centre-ville | 🔊 −2, 👁 −2, 〰 −2 | **foule** : témoins **×2** (plus de monde) |
| **Travaux de nuit** | 3 min | 1 rue | 🔊 −3 | **forcer sans bruit** ; un policier **n'entend plus** |
| **Brouillard** (extension de la météo ✅) | 4 min | toute la ville | 👁 −2 | les yeux **mentent** ; la sonde gagne en valeur |
| **Opération de police** | 3 min | 1 carrefour | 👁 +1 pour la police ; **contrôle routier** 🆕 (`02` §4.4) | un **barrage** à **contourner** |

**Les 3 questions** : *abus* : attendre l'événement qui m'arrange → **tirage au hasard**, **annoncé** à tous. *Perdant* : le camp **défavorisé** a une **contre-idée** (la sonde sous le brouillard). *Identité* : oui, une ville **vivante** ✅.

## 8. Les sons, les images (assets à demander)

**Règle du créateur** (`CLAUDE.md`) : avant de **créer** un asset, **proposer 3 choix notés sur 20** ; créer **seulement** s'il ne peut pas fournir. **Aucune voix humaine** ✅.

| Sons 🎨 | Pour | |
|---|---|---|
| tic de sonde ; bip de radar ; bourdon de drone ; crachotement radio ✅ ; clic de visser un mod ; bruit de combinaison (6 s) ; flash info ✅ ; bip de goniomètre ; battement de pouls du lieu ; 3 sons d'événements | `11`, `12`, §1, §6 | **12 sons** |
| Icônes 🎨 | 5 canaux ; pouls du lieu ; 8 détecteurs | **≈ 20** |

## 9. Les 3 questions que je te pose (les seules)

| # | Question | Pourquoi je te la pose | Ma recommandation |
|---|---|---|---|
| **Q20** | **Mutateurs de partie** (nuit noire, brouillard permanent, heure de pointe) : oui ou non ? | Ils changent la **promesse** du jeu (« une partie = une ville vivante ») : c'est ton **identité** | **Oui, plus tard** : après que la Signature marche |
| **Q21** | **Balancer** (un voleur arrêté livre un allié contre une remise de peine) : oui ou non ? | **Trahison** entre joueurs : c'est ton **identité** (et un risque de toxicité) | **Non pour l'instant** ; le **négocier** de `02` §4.6 suffit |
| **Q22** | **Écrire le radar du voleur dans `GAME_DESIGN.md`** (c'est ton idée du 15/11, chiffrée par le plan) | La règle est **écrite ailleurs** que dans la source de vérité | **Oui** (`T63`) |

## 10. Données et tâches pour Claude Code

| Fichier `Data/` | Contenu | Tâche |
|---|---|---|
| `Combinaisons.csv` 🆕 | 4 lignes (§2.2) | `T71` |
| `Recettes.csv` (+8 lignes n° 15–22) 🆕 | §2.3 | `T72` |
| `Armes_Mods.csv` (+ colonne `type` fixé/vissable, + colonnes canaux) 🆕 | §1.2, §1.3 | `T73` |
| `RecapPartie.csv` + journal de position 1 Hz 🆕 | §6 | `T74` |
| `Evenements.csv` 🆕 | §7 | `T75` |
| `Vigilance.csv`, `Commandes.csv` 🆕 | §4 n° 17, 18, §5 | `T76` |
| Spectateur retardé 🆕 | §4 n° 16 | `T77` |
| Aucune icône de détection permanente (`15`) 🆕 | §4 n° 23 | `T86` |

**Essai réseau** (100 ms / 1 %) à **chacun** : serveur décide, client affiche. Détail des tâches : `07` §3 (vague G).
