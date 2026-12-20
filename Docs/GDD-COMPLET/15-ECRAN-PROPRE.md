# 15 — L'ÉCRAN PROPRE : LE MONDE D'ABORD, L'INFORMATION DANS LA MAIN (20/12/2026)

> **Demande d'Ahrmad (20/12)** : « Le champ de vision du joueur ne doit pas être robotique : il doit être **graphiquement beau** et **pas chargé** de diverses informations. »
> **Statut** : **validé par délégation d'Ahrmad le 20/12** ; **gagne sur `11`, `12`, `13`** pour tout ce qui s'affiche (voir §6). Les chiffres sont des **hypothèses** à mesurer.
> **Légende** : ✅ existe dans le dépôt · 🟡 écrit dans une fiche · 🆕 proposé ici.
> **Une franchise d'abord** : mes documents `11`, `12`, `13` **ajoutaient** des choses à l'écran (5 barres du spectre, pouls du lieu visible, « 3 icônes de détection »). **C'était trop.** Ce document les **retire de l'écran** et les met **dans le monde** ou **dans la main**.

## 0. En 6 lignes

| Question | Réponse |
|---|---|
| Que reste-t-il **toujours** à l'écran ? | **Vie, bouclier, endurance, munitions** (dessin noir et or ✅), le **viseur**, la **jauge de chaleur à 4 paliers** ✅, la **boussole** et la **mini-carte ronde** ✅ des images d'Ahrmad. **Rien d'autre.** |
| Et tout le reste ? | **Dans le monde** (sons, lumières, gestes) ou **dans la main** (téléphone, poignet, carte, jumelles). **À la demande**, jamais en permanence. |
| Comment je le **mesure** ? | **Couverture d'écran** : part de l'image prise par l'interface, **testée par un essai automatique** (§5). |
| Le « beau » ? | Pas de grille, de lignes de balayage, de cadres colorés ni de contours à travers les murs (§4). |
| Et les détecteurs ? | Chacun est **un objet en main** avec un **petit écran** peint comme le jeu, qui **se range** (§3). |
| Qu'est-ce que je touche aux décisions d'Ahrmad ? | **Rien.** Le dessin noir et or, la chaleur à 4 paliers, la boussole et la mini-carte (STYLE.md §6) **restent**. Je les rends **plus discrets**. |

## 1. Ce que disent les jeux (et une étude)

| Source | Ce que j'en retiens | Lien |
|---|---|---|
| *Dead Space* | **aucune barre** : la vie est **sur le dos** du héros, l'inventaire **flotte devant lui** | [Giant Bomb](https://www.giantbomb.com/profile/gamer_152/blog/markers-i-a-deep-dive-into-dead-spaces-ui/249377/) |
| *Metro* | **aucune interface** à l'écran ; montre, boussole et briquet **dans la main** | [Game Developer](https://gamedeveloper.com/design/user-interface-design-in-video-games) |
| Étude (Université York, tir à la première personne) | pour les **munitions**, le **spatial ou dans le monde** est le meilleur ; pour la **vie**, une **interface** est meilleure ; pour une arme, **les deux** ; pour se repérer, une **ligne dans le monde**, la mini-carte reste **correcte** | [York](https://www.yorku.ca/mack/ec2018.html) |
| *Alien: Isolation* | le détecteur est un **objet en main** : on **baisse** l'arme pour le lire (déjà cité `11` §9) | `11` |
| Article sur la mode de l'écran épuré (2026) | de plus en plus de jeux **masquent** l'interface quand elle ne sert pas | [Gfinity](https://www.gfinityesports.com/article/the-less-things-you-see-in-a-video-games-ui-the-better) |

**Ce que j'en tire** : **ne pas être dogmatique**. La **vie** reste une **vraie jauge** (c'est mieux lu) ; les **munitions** aussi (sur l'arme **et** au coin). **Tout ce qui est neuf** (détection, sortie, quartier) va **dans le monde ou dans la main**.

## 2. Les cinq règles de l'écran

1. **Le monde d'abord.** En jeu normal, **90 % de l'image au moins** est le **monde** (§5).
2. **Pas de minuterie permanente.** Un temps se **lit** : au **téléphone** en main, à un **panneau** (quai), au **moteur** qui approche. Jamais une **barre** collée à l'écran.
3. **Un seul message à la fois** : une ligne courte, **4 s**, en haut au centre (le « flash info » texte ✅). Pas de pile de bandeaux. Le message déjà construit « **REPÉRÉ : ce qui t'a trahi** » ✅ (17/12) **reste** : c'est un message d'**événement**, pas un affichage permanent.
4. **L'interface se tait quand elle ne sert pas** : la vie et le bouclier **s'effacent** quand tout va bien (§3.1).
5. **L'information se lit dans la main** : pour savoir, **le joueur sort un objet** (c'est un **geste**, donc un **choix** et un **risque** : il baisse l'arme, il est 👁 visible).

## 3. Ce qui reste, ce qui passe dans la main

### 3.1 Ce qui reste à l'écran (✅ décidé, rendu discret 🆕)

| Élément | Règle d'affichage 🆕 |
|---|---|
| **Vie, bouclier, endurance** (noir et or ✅) | **pleins et au repos : 35 % d'opacité** ; **ils s'allument** 4 s quand la valeur **change**, en **combat**, ou **sous 50 %** |
| **Munitions** | visibles **arme en main** seulement ; **sur l'arme** (écran du pistolet, quand le modèle le permet) **et** au coin |
| **Viseur** | seulement **visée** ou **arme sortie** |
| **Chaleur à 4 paliers** ✅ + **icône de posture** ✅ | **visible seulement quand elle n'est pas à 0** ; **s'éteint à 0** |
| **Boussole** et **mini-carte ronde** ✅ (images d'Ahrmad, STYLE.md §6) | **50 % d'opacité**, **s'estompent à l'arrêt**, **jamais** de couche de détection dessus **sauf** le radar 20 s ✅ |
| **Message de la touche E** ✅ | au centre-bas, **uniquement** quand on peut agir |

### 3.2 Ce qui passe **dans la main** (🆕)

| Information | **Où elle se lit** | Comment | Elle disparaît |
|---|---|---|---|
| **Spectre des 5 canaux** (`12` §3) | **le poignet** | **regarder le poignet** (maintenir une touche à fixer) : **5 petits segments** peints sur la montre du personnage (un par canal) | en **relâchant** |
| **Fourgon, appel, temps d'attente** (`14`) | **le téléphone** | « Fourgon dans 0:42 » **sur l'écran du téléphone** en main | **rangé** ou **monté** |
| **Horaire de la navette** (`14`) | **le panneau du quai** | un **objet du monde** qu'on **lit** | en s'éloignant |
| **Carte** | **la carte papier** (touche M ✅) | le personnage la **déplie** (**sans pause** ✅) | **rangée** |
| **Détecteur d'ondes, goniomètre, sonde** (`11`) | **l'appareil en main** | **petit écran peint**, **son** (le **côté** d'où vient le signal se **panote** à l'oreille) | **rangé** |
| **Jumelles, repérer** (`12` §8) | **la lunette** | au bout d'une **seconde**, l'objet repéré est **entouré d'une lueur douce** 3 s ; **ensuite il n'existe que sur la carte** | 3 s |
| **Pouls du lieu** (`12` §9) | **le monde** | **gardes plus nerveux**, **lumières**, **battement sourd** (bruit naturel ✅) ; **au poignet** pour le chiffre | — |
| **Ce que la police sait** | **fin de partie** (Récit, `13` §6) | pas **pendant** | — |

### 3.3 Les appareils sont **beaux**

Chaque appareil a **un modèle 3D** (🎨, 3 choix notés sur 20 avant de créer) dans le **style du jeu** (dessin animé stylisé et mûr, `STYLE.md` §1). Ses **écrans** sont **petits**, **peints** (pas de vert « scanner », pas de lignes de balayage), **à la lumière du jeu**. **Aucun appareil ne colle un rectangle à l'écran.**

## 4. Le « beau » : ce qu'on ne fait jamais

| On ne fait pas | On fait à la place |
|---|---|
| **Contours à travers les murs** (« vision de robot ») | un **bruit** qui **panote**, une **lueur douce** 3 s sur ce que les jumelles ont **vu** |
| **Cadres colorés**, **carrés** autour des cibles | une **silhouette** habillée ; l'étiquette rouge d'un recherché ✅ **à moins de 50 m**, **petite**, **qui s'efface** |
| **Lignes de balayage**, **grille**, **vert fluo** | des écrans **peints** à la **lumière chaude** du jeu |
| **Vignette rouge clignotante** | **désaturation** douce et **souffle** quand la vie est basse |
| **Noms au-dessus des têtes** de tout le monde | **alliés** seulement, **à moins de 20 m**, **s'estompant** |
| **Texte long** | **une ligne**, **4 s** |
| **Compteur** du temps de la partie en gros | **horloge de la carte** (✅ déjà prévue) ; **sirène** à 35:00 ✅ |

**Champ de vision** : **90°** par défaut, réglable de **70° à 110°** ✅ (`GAME_DESIGN.md`), **jamais** de bande noire ni de déformation. **Caméra** : légère respiration à la marche (`game-feel`), **jamais** de secousse forte hors tir ou choc. **Nuit** : lampadaires et fenêtres ✅ : **le monde se lit tout seul**.

## 5. La mesure : « couverture d'écran » (🆕, testable)

| Cas | Couverture maximale de l'interface (hypothèse) |
|---|---|
| Jeu normal (marche, voiture) | **10 %** de l'image |
| Combat, appel d'extraction, alarme | **18 %** |
| Salon (menus) | non mesuré : le salon est **un écran d'interface** par nature |

**Essai automatique** (`T86`) : rendre la **couche d'interface seule**, compter les pixels **non transparents** / tous les pixels, **en 16:9 et 21:9** ✅ ; **échec** au-delà de la limite. **Essai à l'œil** (règle d'Ahrmad) : **3 captures** par scénario (calme, combat, fuite), **regardées** avant « fait ».

**Test des 5 secondes** : montrer **5 secondes** une capture à quelqu'un ; il doit dire **où il est**, **ce qu'il porte** et **s'il est en danger**, **sans** lire un chiffre.

## 6. Ce que ça change dans mes autres documents (ce document gagne)

| Où | Avant | Maintenant |
|---|---|---|
| `12` §3 « Le spectre personnel » | cinq segments **sous l'icône** à l'écran | **au poignet**, à la demande (§3.2) ; **la table reste** |
| `12` §9 « Pouls du lieu » | « petit pouls discret » visible | **sons, lumières, gardes** ; le chiffre **au poignet** |
| `13` §4 n° 23 « 3 icônes de détection au plus » | 3 icônes | **aucune icône de détection permanente** (§3.2) |
| `11` §4.2 marche 2 « Voir ce qui me trahit (écran) » ✅ | icônes à l'écran | **le poignet** (§3.2) ; la **jauge de chaleur** et l'**icône de posture** ✅ restent (§3.1) |
| `07` T66, T78 | spectre à l'écran, 3 icônes | **T87** (poignet), **T86** (couverture) |
| Radar du voleur 🟡 | « mini-carte du porteur 20 s » | **inchangé** : c'est la **seule** couche de détection sur la mini-carte |

## 7. Les 3 questions

| Idée | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| **Information dans la main** | Lire le poignet **en permanence** | Il **baisse l'arme**, il est **vu** : la lecture a un **prix** | Oui : un criminel **vérifie** avant d'agir |
| **Interface qui s'efface** | Ne jamais regarder sa vie | Elle **s'allume sous 50 %** : on ne **rate** pas | Oui : on regarde le **monde** |
| **Pas de contours à travers les murs** | — | Le **bruit** et les **appareils** remplacent la vision | Oui : « être logique » (Ahrmad) |
| **Couverture mesurée** | — | Chaque nouvel élément **doit se justifier** : le budget est **compté** | Oui |

## 8. Pour Claude Code

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| **T86** | **Règle d'écran** : opacité au repos, effacement, message unique, **essai de couverture** 16:9 et 21:9 | `15` §2, §3.1, §5 | — |
| **T87** | **Poignet** (spectre, pouls en chiffre) ; remplace T66 | `15` §3.2, `12` §3 | T65, T86 |
| **T88** | **Téléphone** (appel, minuterie du fourgon) | `15` §3.2, `14` §3 | T80, T86 |
| **T89** | **Carte papier**, **boussole et mini-carte** qui s'estompent | `15` §3.1-3.2 | T86 |
| **T90** | **Appareils en main** (modèles, petits écrans peints) | `15` §3.3, `11` §3-4 | T61, T62 |

**Skills à ouvrir par Claude Code** : `ue-ui-umg-slate` · `game-feel` · `ue-materials-rendering` (écrans peints, désaturation) · `ue-gameplay-cameras`. **Essais** : couverture ≤ 10 % / 18 % ; **le spectre n'est jamais répliqué à l'autre camp** (`COND_OwnerOnly` ✅) ; captures 16:9 et 21:9 **regardées**.

**Assets 🎨** (3 choix notés sur 20 avant de créer) : 6 modèles d'appareils (téléphone, montre, détecteur, goniomètre, sonde, jumelles) · carte papier · panneau d'horaires.
