# 10 — LES USAGES DE CHAQUE OBJET : « LES 7 VIES D'UN OBJET » (19/12/2026)

> **Demande d'Ahrmad (19/12)** : « chaque objet doit aussi avoir des utilités […] des fonctions réfléchies et révolutionnaires ».
> **Statut** : propositions (`00` §3 : ✅ existant · 🟡 écrit · 🆕 nouveau · 🎨 asset). **Aucun mur** : un détournement est **toujours en plus** de l'usage prévu, jamais à la place. Tous les chiffres sont des **hypothèses** à régler dans `Data/`.
> **Lecture des ✅ dans la matrice (§5)** : un ✅ renvoie à **ce que dit déjà `03`, `Data/` ou `GAME_DESIGN.md`** pour le **geste** cité (coffret, accroupi, étourdissement, perceuse 160 s…). L'**état de l'objet** lui-même (✅ / 🟡 / 🆕) est celui de **`03`**.
> **Lien** : `03` (la liste des objets, avec leur usage de base), `09` (clés, serrures, traces), `08` (règles reconstruites).
> **Méthode** : 10 jeux regardés avant de créer (`09` §2). Ici on prend surtout **Prey** (tout objet se démonte en matières), **Hitman** (l'objet banal sert à autre chose), **Resident Evil** (l'objet-clé), **Tarkov** (l'objet a une valeur d'échange), **Deus Ex** (un objet = plusieurs entrées).

## 1. L'idée : un objet n'a pas un sens, il en a sept

Dans la vraie vie, **un tournevis sert à visser, à forcer, à percer, à se défendre**. Un objet de jeu qui ne sert qu'à une chose est **un bouton**, pas un objet. Chaque objet du catalogue (`03`) a donc **jusqu'à sept vies** :

| # | Vie | Question | Exemple |
|---|---|---|---|
| 1 | **Usage** | Pour quoi est-il fait ? | Le pied-de-biche **force** |
| 2 | **Détournement** | À quoi d'**autre** sert-il, avec du bon sens ? | Le pied-de-biche **soulève une plaque d'égout** (sortie), **ouvre une caisse scellée** |
| 3 | **Valeur** | Combien vaut-il, et à qui ? | Cote du jour ×0,8 à ×1,3 ✅ ; **objet chaud** (§4) |
| 4 | **Matière** | De quoi est-il fait ? Peut-on le **démonter** ? | Un téléphone → ÉLECTRONIQUE (§2) |
| 5 | **Échange** | Que **veulent** les contacts du salon ? | Un bijou **plaît** au Receleur ; un café **adoucit** un vigile |
| 6 | **Trace** | Qu'est-ce qu'il **laisse** ? | Rayures, journal d'accès, odeur, témoin (`09` §3, §9) |
| 7 | **Accès** | Ouvre-t-il quelque chose ? | Une clé, un badge, un code, un diamant qui coupe le verre |

**La règle qui tient tout** : un détournement est **toujours une conséquence**, jamais un mur. Si un détournement est **trop fort**, on l'équilibre par **un coût** (bruit, temps, usure, trace), jamais par une interdiction.

## 2. Matières, démontage et Établi (d'après Prey)

### 2.1 Les 5 matières

| Matière | Ce que c'est | Vient surtout de |
|---|---|---|
| **MÉTAL** | ferraille, bois, plastique dur | armes, outils, voitures, mods |
| **ÉLECTRONIQUE** | circuits, piles, écrans | téléphone, ordinateur, drone, brouilleur |
| **ÉTOFFE** | tissu, cuir, fibres | tenues, sacs, pansements |
| **PAPIER** | papiers, cartons, notes | documents, enveloppes, plans, post-it |
| **PRÉCIEUX** | or, pierres, argent | bijoux, montres, lingots, trophées |

### 2.2 L'Établi (au **salon**, planque `05` P6)

- On **démonte** un objet : il donne des **unités** de sa matière (**1** si l'objet vaut < 100 · **2** de 100 à 500 · **4** de 500 à 2 000 · **6** au-delà). Le **butin** peut être démonté (**le butin comme matériau**, ✅ déjà par défaut) : **un trophée ⭐ ne se démonte jamais** (il ne se vend ni ne se démonte, `03` §K).
- On **fabrique** une **recette** (§3) avec des unités et parfois des objets.
- **Au salon seulement** (`00` décision n° 3 ; module **Établi** de la planque, `05` P6). **Jamais pendant la partie** (✅ « rien ne s'achète en partie »). Un **plan** d'objet rare s'obtient par un contact (**Faussaire**, **Armurier**).
- **Savoir-faire** (`08` R2) : l'Établi reste ouvert à tous ; le Savoir-faire **raccourcit** le temps de fabrication (−5 / −10 / −15 %).

## 3. Les recettes (🆕, 14 pour commencer)

| # | Résultat | Ingrédients | Ce que ça change |
|---|---|---|---|
| 1 | **Maquillage de voiture** | `PEINTURE_VOITURE` + `FAUSSES_PLAQUES` | Description **et** plaques d'un coup, 15 min (au lieu de 10) |
| 2 | **Piège à cloche** | `FIL_PIEGE` + `ALARME_PORTATIVE` | Un fil qui fait **sonner l'alarme à 40 m**, que toi seul entends bien |
| 3 | **Brouilleur de poche** | `BROUILLEUR` + `TELEPHONE_JETABLE` | Portée **5 m**, **30 s**, 3 usages ; silencieux |
| 4 | **Piège sonore** | `VERRE_BRISE` + `FIL_PIEGE` | Bruit **fort** (40 m) sur un seuil |
| 5 | **Micro-espion** | `TELEPHONE` (butin) + `ECOUTEURS` | Écoute une pièce **60 s** depuis ton téléphone |
| 6 | **Kit d'effacement** | `CLE_USB_CRYPTEE` + `TABLETTE` | **Efface le journal d'accès** d'un lieu (12 s) depuis le coffret, sans aller à l'ordinateur (`09` §9) |
| 7 | **Sac noir** | `SAC_BASE` + 2 ÉTOFFE | Devient `SAC_DISCRET` (même effet) sans payer 300 S |
| 8 | **Trousse de fortune** | 3 `SOIN_PANSEMENT` + 1 ÉTOFFE | Devient `SOIN_TROUSSE` **à +40** (au lieu de +60) |
| 9 | **Fumée de secours** | `GRENADE_FUMEE` + `MUN_FUSEE` | `GRENADE_FUMEE_COULEUR` (signal d'extraction) |
| 10 | **Double de clé** | `PATE_EMPREINTE` (avec empreinte) + 1 MÉTAL | `DOUBLE_CLE` (10 usages, 3 parties) ; **le Faussaire le fait gratuitement à confiance 2** (`09` §12) |
| 11 | **Faux badge** | `BADGE` + `CLONEUR_BADGE` + 1 ÉLECTRONIQUE | Badge falsifié **niveau 1**, 1 partie |
| 12 | **Clé de fortune** | 2 MÉTAL + `CLE_PORTE` (empreinte) | Une clé **à usage unique** (1) pour une serrure à clé simple |
| 13 | **Plaque de rechange** | `GILET_*` (démonté) | `PLAQUE_RECHANGE` (+25 en 3 s ✅) |
| 14 | **Caisse piégée** | `CAISSE_MUNITIONS` + `FIL_PIEGE` | Une **caisse leurre** : bruit quand on la touche, **sans dégâts** |

**Aucun mur** : chaque recette a **un équivalent à l'achat** (marché noir, `05` P8). L'Établi sert à **transformer** ce qu'on **a déjà**, pas à interdire d'acheter.

## 4. Les règles de famille (les usages communs, valables pour tous les objets de la famille)

| Famille | Règle commune (détournements, valeur, matière, échange) |
|---|---|
| **A. Mêlée** | **Silencieuse** (8 m). Frappe : **vitre fine** (1 coup, bruit 30 m), **caméra à portée** (3 coups), **cadenas fin** (4 coups). Matière MÉTAL. **Échange** : plaît à l'Armurier. |
| **B. Armes à feu** | **Arme sortie = menace locale** 🆕 (validée par Ahrmad le 19/12, modifiée : **sa position n'est pas dévoilée** tant qu'il n'a pas tiré, `11` §2) : les civils **qui la voient** **lèvent les mains** ou fuient ; l'**employé donne la clé ou le code** (✅ « menacer l'employé » 6 s, arme à moins de 8 m). Le statut « recherché » ✅ (`GAME_DESIGN.md` §8) existe déjà ; **aucune chaleur, aucun signalement, aucun point sur la carte** avant le premier tir. **Tir sur un objet** : cadenas (1 balle, bruit 60 m), vitrine, serrure à clé (1 balle, **80 m**), disjoncteur (courant coupé **20 s** en 1 rafale), caméra, lampe, pneu d'une voiture garée. **Tir en l'air** : diversion (civils fuient). Matière MÉTAL. **Échange** : Armurier. *Ces gestes laissent une trace de bruit (jamais un mur) : voir `09` §3.* |
| **C. Non létal** | **Ne tue pas** : un porteur **touché** ne s'aperçoit de rien 60 s (`09` §5.2) → la clé garde sa vie. **Court-circuit** : taser, bâton, flash sur un **lecteur de badge** = lecteur **mort 20 s** (trace « grillé »). **Chien** : gaz et décharge **arrêtent le chien** 6 s. |
| **D. Mods d'armes** | **Démontables** : MÉTAL (ou ÉLECTRONIQUE pour les viseurs). **Échange** : plaît à l'Armurier (confiance +1 si cadeau). Un mod **posé sur une autre arme** reste utilisable (`03` §D). |
| **E. Munitions et grenades** | **Matière** MÉTAL (munitions), ÉLECTRONIQUE (mine). **Détournement** : une grenade **lancée** sur une serrure/grille agit comme sa propre voie (voir lignes). **Échange** : plaît à l'Armurier. |
| **F. Soins** | Un soin **donné à un civil blessé** 🆕 le rend **reconnaissant** : il **ne te décrit pas** 30 s (témoin muet). Matière ÉTOFFE/PAPIER. **Échange** : plaît au Médecin clandestin. |
| **G. Protection** | **Démontable** : plaques → MÉTAL, tissu → ÉTOFFE. Un gilet/casque **de police** porté par un voleur est un **déguisement partiel** (`09` §9). |
| **H. Outils** | Chaque outil a **une voie propre** (`09` §3) + **un détournement** (lignes). Matière MÉTAL/ÉLECTRONIQUE. |
| **I. Information** | Un objet d'information **lit** une trace ou un code (`09` §8) ; une **radio volée** donne le **canal**. Matière ÉLECTRONIQUE. |
| **J. Véhicules** | **Ta voiture est ta cache** : le **coffre** garde **un sac** (SAC_SPORT ✅) jusqu'à la fin de la partie (`08` R6). **Démontage** : pièces → MÉTAL, ÉLECTRONIQUE. |
| **K. Butin** | **Objet chaud** : un butin **vient d'être volé** ; vendu **tout de suite** au Receleur : **×0,8** ; gardé **1 partie** au **casier de refroidissement** du Receleur (`05` P8) : **×1,0**. Le butin peut être **offert** (Échange), **démonté** (Matière), ou **trophée** ⭐. |
| **L. Sacs** | Un sac **posé au sol** est une **cache de fortune** (4 min ✅) ; **jeté** à un équipier (6 m) 🆕 ; **lourd** = bruit de pas. |
| **M. Tenues** | **Déguisement = voie de ruse** (`09` §9) ; **fouillable** (poches : une **clé** ou un **badge** peut s'y trouver) ; **offerte** au Faussaire. |
| **N. Pièges** | Se posent aussi **sur ta propre planque** 🆕 (alarme de planque). Matière ÉLECTRONIQUE/MÉTAL. |
| **O. Police** | Un objet **volé à un policier à terre** (E maintenu 4 s) **reste utilisable** (`00` §2). |
| **P. Décor** | Le **décor interactif** (§7) est un **objet** comme un autre : il a des détournements. |

**Les 3 questions** : voir §8.

## 5. La matrice : chaque objet, ses détournements, sa trace ou sa clé

> Lecture : « **Détournements propres** » s'ajoutent aux règles de famille (§4). **Trace/clé** dit ce que l'objet **laisse** ou **ouvre**.

### A. Armes de mêlée (`03` §A)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| COUTEAU | Couper une **corde, un filet, une sangle de sac** (3 s) ; **crever un pneu** de voiture garée (**silencieux**) ; **fendre un scellé** de caisse | pneu crevé (indice « voiture visée ») |
| MATRAQUE | **Assommer** un porteur **sans le tuer** : sa clé garde **60 s** de vie (`09` §5.2) ; casser une vitrine fine (1 coup) | porteur « assommé » (un civil le trouve en 60 s) |
| BATTE | **Casser une vitre de voiture** (alternative au crochet) ; **fracasser une caméra** à portée ; **repousser** | vitre brisée (bruit 30 m) |
| MACHETTE | **Couper un cadenas fin** (4 s) ; **couper le câble d'une caméra** (4 s, alternative au coffret ✅) ; trancher une **bâche** de camion | câble coupé → `COUPURE` (signalement 20 s) |
| POING_AMERICAIN | **Défoncer une boîte aux lettres / tiroir** (cachette, 2 s) ; **casser une vitrine fine** (silencieux relatif) | boîte forcée (indice 5 min) |
| HACHE_POMPIER | Ouvre une porte 6 coups (`03` §A) ; **casser un boîtier d'alarme incendie** = **évacuation** : les **civils sortent** (**plus de témoins**), diversion **40 s** | porte forcée ; **alarme incendie** (signalement 20 s) |
| BOUCLIER_ANTIEMEUTE | **Couvrir un équipier** qui crochète (120°) ; **planté au sol** (E) : **mur de tir** 60 s ; **pousser** une barricade | aucune ; la police le **reconnaît** |

### B. Armes à feu (`03` §B)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| PISTOLET | **Cadenas** (1 balle) ; **pneu** d'une voiture garée ; menace crédible | bruit 60 m ✅ (portée d'écoute) |
| PISTOLET_LOURD (« Taureau ») | **Faire sauter une serrure à clé** (1 balle, 80 m) ; menace : l'employé donne la clé en **4 s** (au lieu de 6) 🆕 | bruit 80 m |
| MITRAILLETTE | **Rafale sur le disjoncteur** : courant coupé **20 s** (au lieu de 6 s à la main) ; **tir de couverture** | bruit ; `COUPURE_COURANT` |
| FUSIL_POMPE (« Bélier ») | **Enfoncer une porte aux gonds** (1 cartouche) ; **briser** une vitrine blindée fine | bruit **100 m** ; porte forcée |
| FUSIL_ASSAUT (« Corsaire ») | **Éteindre des caméras** à 40 m ; **tirer les lampes** d'une rue (nuit locale 30 s) | bruit ; caméras HS |
| FUSIL_PRECISION (« Faucon ») | **Lire un code** sur un clavier ou un **post-it** à travers la lunette (`09` §8.1) ; caméra à 100 m ; cadenas de loin | peu de bruit si silencieux |
| MITRAILLEUSE | **Couvrir un barrage** ; **arrêter un fourgon** (pneus) | bruit maximal |
| PISTOLET_SILENCIEUX | **Crever un pneu** et **éteindre une caméra** sans alerte | bruit 15 m |
| REVOLVER | **Serrure** et **cadenas** (6 balles = 6 essais) ; menace | bruit 60 m |
| PISTOLET_MITRAILLEUR_COMPACT | **Caché sous un manteau** (`TENUE_*`) : **menace discrète** (les civils ne se méfient pas avant 3 s) | aucune avant d'être sorti |
| FUSIL_A_LEVIER | **Casser une vitre** à 15 m ; **cadenas** et **lampe** de précision | bruit 60 m |
| CARABINE_URBAINE | **Éteindre une caméra** à 60 m ; **faire taire une sirène** | bruit 60 m |
| PISTOLET_SIGNAL | **Marqueur d'extraction** (fusée visible de loin : le passeur te voit) ; **leurre lumineux** (la police court vers la lumière) ; éclairer un entrepôt sombre 20 s | fusée visible **de loin** ✅ |
| LANCE_GRENADE | **Thermite** sur un portail à 40 m ; **fumée** pour couvrir ; **choc** sur une pièce | bruit ; fumée |
| FUSIL_PRECISION_LOURD (« Autruche ») | **Arrêter un fourgon blindé** (moteur, 150 m) ; **lire une plaque** à 150 m | bruit **très fort** |

### C. Armes non létales (`03` §C)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| TASER | **Griller un lecteur de badge** (mort 20 s) ; **stopper un chien** 6 s | bruit 25 m ; « lecteur grillé » |
| SPRAY_POIVRE | **Faire fuir un chien** (piste coupée 60 s) ; **dissuader** un civil de te suivre | peu |
| FUSIL_BEANBAG | **Briser une vitrine à 15 m** sans balle létale ; **assommer un porteur à distance** : sa clé garde 60 s | bruit 40 m |
| BATON_ELECTRIQUE | **Griller un lecteur de badge** ; met la cible à l'état « **immobilisé** » (menottes **4 s**, `08` R5) | « lecteur grillé » |
| GRENADE_AVEUGLANTE | **Aveugler les caméras** d'une pièce 6 s ; **ouvrir** une pièce (le bang étourdit les gardes) | flash visible |
| LACRYMO | **Vider un commerce** de ses civils (plus de témoins) ; **piste du chien** perturbée | nuage 8 s |

### D. Mods d'armes (`03` §D) : règle de famille + un détour propre

| ID | Détournement propre | Trace ou clé |
|---|---|---|
| MOD_SILENCIEUX | **Tir sur serrure silencieux** (bruit 15 m au lieu de 80) | trace faible |
| MOD_COMPENSATEUR | Matière **MÉTAL** ×2 au démontage | — |
| MOD_FREIN_BOUCHE | **Leurre sonore** : une arme avec frein **s'entend** de loin | bruit |
| MOD_CACHE_FLAMME | **Pas de lueur** : le tir sur une **lampe** ne révèle pas ta position | peu |
| MOD_POINT_ROUGE | **Cadenas** à 30 m : visée sûre | — |
| MOD_HOLOGRAPHIQUE | **Lire** un panneau lointain (champ plus large) | — |
| MOD_LUNETTE_4X | **Lire un post-it/clavier** à 25 m (`09` §8.1) | — |
| MOD_LUNETTE_8X | **Lire une plaque** ou un code à 80 m ; **repérer** un porteur | — |
| MOD_LASER | **Marquer** une cible pour un équipier ; **se faire voir** (points rouges) | visible de loin |
| MOD_LAMPE | **Éclairer** les recoins sombres d'une cachette (`09` §7.2) | te rend visible |
| MOD_POIGNEE | **Prendre appui** sur un mur : stabilité d'un tir de précision | — |
| MOD_CROSSE_STABLE | **Tir de précision** en appui : plus long, plus sûr | — |
| MOD_CROSSE_LEGERE | **Sortie rapide** : l'arme apparaît **sans bruit** de sortie | — |
| MOD_CHARGEUR_ETENDU | **Tenir** un long siège ; matière MÉTAL | — |
| MOD_CHARGEUR_RAPIDE | **Rechargement rapide** sous le feu | — |
| MOD_CROSSE_PLIANTE | **Tient dans le sac** ✅ ; **cache** l'arme sous un manteau | aucune |

### E. Munitions et grenades (`03` §E)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| MUN_LEGER | **Cadenas** ; matière MÉTAL ; **échange** Armurier | — |
| MUN_LOURD | **Serrure à clé** : fait sauter ; matière MÉTAL | bruit 80 m |
| MUN_PERFORANTE | **Perce** une plaque de serrure fine (le coffre à molette **ne cède pas**) ; ignore le gilet | bruit |
| MUN_TRACANTE | **Marquer** une cible ou **un chemin** pour une équipe de nuit ; traînée **visible** | traînée visible de loin |
| MUN_SOUS_SONIQUE | **Tir sur serrure/caméra** discret (−60 % d'écoute) | peu de bruit |
| MUN_FUSEE | Pour `PISTOLET_SIGNAL` ✅ ; **signal d'extraction** | visible de loin |
| MUN_BEANBAG | **Briser** une vitrine fine à 15 m ; **assommer** un porteur à distance | bruit 40 m |
| GRENADE_FRAG | **Faire sauter** un conteneur léger ; **dégager** un barrage | bruit **fort** ✅ |
| GRENADE_FUMEE | **Cacher** une extraction ✅ ; **masquer** une équipe qui force un coffre ; couper la **vue** d'une caméra | fumée ✅ |
| GRENADE_CHOC | **Ouvrir** une pièce (étourdit les gardes) ; **aveugler** les caméras 3 s | flash |
| GRENADE_ECLAIRANTE | **Éclairer** un entrepôt 20 s ; **leurre lumineux** | lumière visible |
| GRENADE_FUMEE_COULEUR | **Marqueur** d'extraction ; **signal d'équipe** (couleur = rôle) | visible de loin |
| GRENADE_THERMITE | **Perce** une porte/un coffre en 6 s (`03` §E) ; **découper un cadenas** de conteneur ; **fait fondre** un lecteur de badge | **odeur** (le chien 🆕 suit, `02` §2.6) ; lueur |
| MINE_PROXIMITE | **Alerte** ✅ ; **poser sur la porte de ta planque** 🆕 ; piéger **un coffre** (alerte si un autre l'ouvre) | peu |

### F. Soins (`03` §F)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| SOIN_PANSEMENT | **Civil blessé** → témoin muet 30 s ; matière ÉTOFFE (recette 8) | — |
| SOIN_AUTOINJECTEUR | **Échange** : au Médecin clandestin contre un soin **gratuit** à confiance 2 | — |
| SOIN_TROUSSE | **Poste de soins** : posée au sol, **3 équipiers** se soignent en 20 s | — |
| SOIN_DOSE_RELEVAGE | **Relève un étourdi** (taser, bean-bag) ; **relève un allié** ✅ | — |
| SOIN_PERFUSION | **Pied de perfusion** : un allié se soigne 12 s ; **dans une voiture arrêtée** : planque mobile | — |
| SOIN_ADRENALINE | **Dose partagée** : 2 équipiers × 8 s ; **fuite** à pied 15 s | — |
| SOIN_ANTIDOULEUR | **Tenir** une charge de porte à bout portant (souffle ignoré) ; ignorer l'étourdissement ✅ | — |
| SOIN_ANTI_ETOURDISSEMENT | **Réveille** un allié paralysé (taser) ; annule un étourdissement ✅ | — |
| SOIN_CAFE | **Offrir un café** à un vigile : il baisse la garde **20 s** (ruse) ; endurance +20 % ✅ | l'employé se **souvient** de toi |

### G. Protection (`03` §G)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| GILET_SERVICE | **Déguisement partiel** (on te prend pour un policier de loin) ; matière ÉTOFFE/MÉTAL | tenue police (`09` §9) |
| GILET_CIVIL_1/2/3 | **Porté sous la veste** : invisible ; plaque démontable (recette 13) | — |
| PLAQUE_RENFORCEE | **Matière** MÉTAL ; **bouclier de poitrine** (+10 ✅) | — |
| PLAQUE_RECHANGE | **Poser en 3 s** sur un équipier ✅ ; **échange** Armurier | — |
| GILET_LOURD_POLICE | **Déguisement** (reconnu par la police IA) ; matière MÉTAL ×2 | — |
| GILET_INTERVENTION | **Bouclier d'épaule** ; **couvre** un équipier qui force | — |
| CASQUE_LEGER | **Cogner une vitre** (casque) ; matière ÉTOFFE | — |
| CASQUE_BALISTIQUE | **Protège** d'un tir lointain ; matière MÉTAL | — |
| CASQUE_INTERVENTION | **Visière** : lit un **clavier** de loin (viseur de visière) | — |
| PROTEGE_COU | **Col relevé** : description −5 % (le visage mal vu) | — |
| GENOUILLERES | **Ramper sous un faisceau/détecteur** en silence ✅ (accroupi ✅) ; slide ✅ | — |

### H. Effraction et outils (`03` §H)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| OUTIL_PIED_DE_BICHE | Forcer ✅ ; **soulever une plaque d'égout / une grille** (sortie) ; **ouvrir une caisse scellée** | porte forcée |
| OUTIL_CROCHETS_1/2/3 | Crocheter ✅ ; **écouter** avec `ECOUTEURS` (molette) ; **défaire des menottes** en 4 s (niveau 2 et 3) | rayures (aucune avec Savoir-faire 3) |
| OUTIL_DISQUEUSE | Grille ✅ ; **cadenas** ; **barrière** d'un chantier ; **couper des menottes** (3 s, bruit) | étincelles ; bruit |
| PERCEUSE | Coffre 160 s ✅ ; **percer un trou-espion** dans une porte (voir 10 s) ; **percer un cadenas** 8 s | bruit ; trou |
| PERCEUSE_SILENCIEUSE | Vibrations ✅ ; **percer la serrure d'une porte à badge** (silence) ; ouvrir le **tableau électrique** | peu de bruit |
| BROUILLEUR | Caméras/alarmes 60 s ✅ ; **simule la 2e clé** d'une serrure à deux clés 60 s (`09` §8.4) ; **masque la BALISE** ✅ | brouillage (signalement ✅ ?) |
| VENTOUSE | Vitrine ✅ ; **soulever un couvercle de verre** ; **porter un tableau** sans bruit | — |
| MASQUE_VOLEUR | Caméras ne te voient pas ✅ ; **description −30 %** ; **prêter** à un équipier = le « faux voleur » du témoin | aucun visage |
| GANTS | Pas d'empreinte ✅ ; **ne laisse aucune touche grasse** sur un clavier (`09` §8.2) ; tenir un objet **chaud** (thermite) | aucune empreinte |
| CROCHET_VOITURE | Voiture 4 s (`03` §H) ; **ouvrir un casier/une boîte à gants** 5 s ; ouvrir la **voiture d'un équipier** dont la clé est perdue | rayures |
| PINCE_COUPANTE | Grille ✅ / cadenas ✅ ; **couper un `FIL_PIEGE`** ; **couper une sangle** de sac | — |
| LAMPE_FRONTALE | **Lire** un cadran, une molette dans le noir ; **laisser allumée** sur un objet : **leurre** pour les gardes | te rend visible |
| BROUILLEUR_ODEUR | **Chien** ✅ ; **masque l'odeur** de thermite/brûlure (`09` §3) | — |
| CHARGE_PORTE | Porte renforcée ✅ ; **ouvrir un portail d'entrepôt / fourgon** ; **le trou reste ouvert** (raccourci pour tous) ; **étourdit** ceux derrière la porte | bruit **150 m** |
| SCANNER_ALARME | Dispositifs ✅ ; **montre les serrures et leurs voies** (15 m) ; **détecte une `CLE_BALISEE`** (`09` §11) | — |

### I. Information, radio, téléphone (`03` §I)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| RADIO_POLICE | **Faux appel** (une radio volée appelle une fausse alerte : diversion 30 s) ; **écouter** le canal | — |
| SCANNER_RADIO | **Capter `DEMANDE_MANDAT`** : tu sais qu'un mandat va tomber ✅ (`09` §11) ; capter les appels (30 s de retard) | — |
| TELEPHONE_JETABLE | **Faux appel** : attirer un gardien ailleurs 30 s ; appel passeur/fixeur ✅ | — |
| CARTE_VILLE | **Annoter** : marquer lieux et cachettes pour l'équipe ; points d'extraction | — |
| JUMELLES | **Lire un code** en regardant l'employé taper (jusqu'à 30 m, `09` §8.1) ; voir les dispositifs ✅ | — |
| DRONE_MINI | **Lire un post-it/clavier** par une fenêtre ; **marquer les porteurs de clé** (§ `09` §7) 20 s | audible 25 m |
| CAMERA_PORTABLE | **Filmer** un porteur taper son code : image **figée 10 s** à rejouer ; preuve (police) | preuve |
| LECTEUR_PLAQUES | Plaques ✅ ; **scanner une voiture garée** : trouve **son propriétaire** (porteur de la clé de contact) | — |
| BALISE_COLLANTE | Piste 2 min ✅ ; **coller sur un fourgon/conteneur** pour suivre le butin ; **retirée et recollée** par un voleur ailleurs | — |
| MEGAPHONE | Sommation ✅ ; **évacuer** un lieu ; **regrouper** les témoins pour un seul interrogatoire | — |
| LAMPE_TACTIQUE | Éclaire ✅ ; **fouiller les recoins sombres** d'une cachette ; **éblouir** 1 s | te rend visible |
| KIT_RELEVE | Relever/effacer ✅ ; **relever les touches grasses** d'un clavier (sans lampe UV, 10 s, `09` §8.2) | — |
| KIT_ROBOT | **Passer sous une porte** ; **voir** une pièce fermée ; fragile | — |

### J. Véhicules et plaques (`03` §J)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| FAUSSES_PLAQUES | Lecteur ✅ ; **plaques sur la voiture d'un équipier** (couvre sa fuite) ; recette 1 | — |
| PEINTURE_VOITURE | Description ✅ ; **masquer une plaque** (10 min) ; **marquer** un lieu par un graffiti de repérage | — |
| DESOSSAGE | Pièces ✅ → **matières** (MÉTAL, ÉLECTRONIQUE) | trace de la voiture volée |
| RESERVOIR_PLEIN | Départ plein ; **offert** au Mécano (confiance +) | — |
| KIT_ROUE | **Réparer** un pneu d'équipier (3 s) ; matière MÉTAL | — |
| SIRENE_PORTATIVE | Sirène ✅ ; **faire place** : les civils s'écartent 10 s | te rend visible |
| HERSE | Pneus ✅ ; **arrêter un fourgon** | — |
| BARRAGE | Route ✅ ; **barrer un fourgon**, couper un accès | — |
| VOITURE_REMORQUAGE | Épave ✅ ; **dégager** une sortie bloquée ; **effacer une piste** (voiture abandonnée) | — |
| MOTO | Rapide ✅ ; **ruelle étroite** (voie de contournement `09` §3) | — |
| VELO | Silencieux ✅ ; **garé sous une fenêtre** : accès au **toit** (contournement) | — |
| VOITURE_BLINDEE | Lente ✅ ; **mur roulant** : couvre une équipe qui force ; **bloque** un fourgon | — |

### K. Butin (`03` §K et `SacObjets.csv` ✅) : chaque butin a un usage

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| TELEPHONE | **Empêche** l'appel du témoin ✅ ; **faux appel** ; sonnerie = **leurre sonore** | — |
| SACOCHE | **Fouille** : peut contenir une **clé** ou un **badge** 🆕 | clé possible |
| ECOUTEURS | **Écouter la molette** 30 s ✅ (`09` §8.3) ; écouter une porte ; recette 5 | — |
| RADIO | **Canal** de la police ; revente | — |
| APPAREIL_PHOTO | **Photographier un post-it/un code** → ajouté au **carnet des codes** ; photographier un lieu = **plan** | — |
| MALLETTE | **Porter discret** (2 places) ; peut contenir un **badge** | — |
| MONTRE | **Donne l'heure exacte** pour un coffre à minuterie (« attendre l'heure ») ; **cadeau** | — |
| ORDINATEUR | **Journal d'accès** du lieu en main (**lire ou effacer** sans y aller) ; **codes** dans les fichiers | journal |
| MONTRE_OR | **Cadeau** Parrain ; ostentation (notoriété) | — |
| BIJOUX | **Cadeau** Receleur ; **diamant** coupe le verre (§ BAGUE) | — |
| LINGOT | **Contrepoids** sur une dalle à poids ✅ (`POIDS`) ; **cale-porte** | — |
| SAC_BILLETS | **Pot-de-vin** : un vigile **laisse passer 20 s** (sans menace) ; échange | l'employé se **souvient** |
| CARTOUCHES | Matière ; échange Armurier | — |
| PORTEFEUILLE | ✅ donne une **carte bancaire** (40 %) ; **papiers** : un **faux** pour le Faussaire | papiers |
| SACOCHE_OUTILS | ✅ donne un **pied-de-biche** ; **outils** en vrac (matière MÉTAL ×2) | — |
| CARTE_BANCAIRE | **Ouvre une porte à pêne** 5 s, **sans rayure** 🆕 ; équipement ✅ | **aucune trace** |
| BADGE | **Badge** niveau 1-3 ✅ ; **cloné** | **journal d'accès** |
| MANIFESTE | **Clé du manifeste** ✅ : le bon conteneur ; **plan** du port | — |
| PIED_DE_BICHE | Voir `OUTIL_PIED_DE_BICHE` | porte forcée |
| TABLEAU_PETIT | **Cacher** un coffre mural (décroché) ; trophée ⭐ | — |
| TABLEAU_GRAND | **Derrière** : coffre mural à code ; **lourd** (ralentit) | — |
| SCULPTURE | **Cale-porte** ; **casse** une vitrine (lourde) | bruit |
| VASE_ANCIEN | **Lancé** : leurre sonore (cassé) | bruit |
| COLLIER_DIAMANT | **Diamant coupe le verre** : découpe fine d'une vitrine, **8 s, silencieux** 🆕 | — |
| BAGUE_ORNEE | **Diamant** (idem) ; **cadeau** Faussaire | — |
| COLLIER_PERLES | **Cadeau** Receleur ; ostentation | — |
| STYLO_OR | **Écrire un faux** (Faussaire) ; cadeau | — |
| TABLETTE | **Plan du lieu** + **journal** du gérant ; recette 6 | — |
| CONSOLE_JEUX | Matière ÉLECTRONIQUE ; **revente** | — |
| DISQUE_DUR | **Journal d'accès** à la source ; revente (preuve) | journal |
| CLE_USB_CRYPTEE | **Kit d'effacement** ; échange Fixeur (recette 6) | — |
| ENVELOPPE_BANQUE | **Pot-de-vin** ; peut contenir un **code** | — |
| CONTRAT | **Chantage** : échange Parrain ; **plan** de lieu | — |
| REGISTRE | **Liste des porteurs de clés** d'un lieu (indique qui porte quoi) | — |
| PILE_LINGOTS | **Contrepoids lourd** ✅ ; *vendre ou garder* | charge 18 |
| MONTRE_COLLECTION | **Cadeau** Parrain ; trophée ⭐ | — |
| PLAQUE_ARCHIVE | **Matière** PRÉCIEUX ; échange | — |
| TROPHEE_PLAQUE | Trophée ⭐ (ne se vend ni ne se démonte) | — |
| CAISSE_ARMES | **Armes à prendre sur place** ; matière MÉTAL | bruit à l'ouverture |
| CAISSE_MUNITIONS | **Munitions** ; recette 14 | — |
| COLIS_SCELLE | **Odeur** : le chien 🆕 le suit (`02` §2.6) ; échange Receleur ; **jeter** pour tromper la police | **odeur** |
| TROUSSE_VOLEE | **Soins** ; matière ÉTOFFE | — |
| CONTENEUR_PETIT | **Clé du manifeste** ✅ ; **non portable** : on le **vide sur place** | manifeste |

### L. Sacs et rangement (`03` §L)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| SAC_BASE | **Posé au sol** : cache de fortune 4 min ✅ ; recette 7 | — |
| SAC_RENFORCE | **Passé à un équipier** (6 m) par une fenêtre 🆕 ; porte une charge | — |
| SAC_VOYAGE | **Cacher** une charge lourde dans le coffre d'une voiture ; bruit de pas ↑ | — |
| SAC_DISCRET | **Invisible** sur le dos ; dissimule un `MALLETTE` | — |
| SAC_SPORT | **Tient dans le coffre** de ta voiture (cache) ; tenue sport | — |
| POCHE_SURE | ✅ **Jamais perdue** : y garder **une clé** (`09` §6) | — |
| POCHE_SURE_2 | **Deux clés** protégées ; une **plaque rare** | — |
| CONTENEUR_DE_RESERVE | **Tableau à clés** : +2 places de Trousseau (`09` §6) ; garder **doubles** | — |

### M. Tenues et déguisements (`03` §M)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| TENUE_CIVILE_1…10 | **Changer de tenue** : la description change ✅ ; **échange** Faussaire | — |
| TENUE_VOLEUR_SPORT | **Coureur** : passe un **cordon** ; vitesse +3 % ✅ | — |
| TENUE_CHANTIER | **Chantier** : passe 10 s ✅ ; **badge de chantier** (poches) ; **cônes** (§7) | un témoin se souvient |
| TENUE_LIVREUR | **Arrières** ✅ ; **carton** vide = **cache** d'objet chaud | idem |
| TENUE_SECURITE | Alarmes −30 % ✅ ; **fouiller** les poches : **passe-partout** possible | idem |
| TENUE_POLICE_VOLEE | Voir `00` §7 C ; **entrer** dans un périmètre de scène ; **réquisitionner** | **contrôle de près** (rayon ×2) |
| TENUE_LUXE | **Passe sans alerte** ✅ ; **cadeau** aux gardes de salon | — |
| TENUE_NUIT | Vue IA −15 % ✅ ; **agent de nettoyage** de nuit (badge) | — |
| TENUE_PLUIE | **Pas de bruit de flaques** ✅ ; **cache** un sac | — |
| ACCESSOIRES_PRESTIGE | Notoriété ✅ ; **cible** ; **cadeaux** au Parrain | — |

### N. Pièges et détecteurs (`03` §N)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| ALARME_PORTATIVE | **Planque** : alerte si on y entre ✅ ; **recette 2** | — |
| FIL_PIEGE | **Seuil** d'une porte : alerte ; **recette 4** ; **couper** par pince | — |
| VERRE_BRISE | **Sous une fenêtre** : alerte sonore ; recette 4 | bruit |
| LEURRE_SONORE | **Tir lointain** ✅ ; **fausse alarme** (diversion 30 s) | — |
| LEURRE_ROUTE | **Feu bleu** (faux contrôle) ; faire **dévier** une voiture | — |
| POSE_PNEU_ROUTE | Herse ✅ ; **fourgon** ; **cheminement** | — |
| CAMERA_PETITE | **Surveiller** une cachette ou **un porteur** ✅ ; voir **qui prend la clé** | — |
| DETECTEUR_MOUVEMENT | **Mouvements** dans un lieu ✅ ; **détecter** un policier qui fouille | — |

### O. Objets de police (`03` §O)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| MENOTTES | Menotter ✅ ; **attacher à un objet fixe** 🆕 ; **clé de menottes** `CLE_MENOTTES` | — |
| BARRIERE_SCENE | Protège les indices ✅ ; **canaliser** la foule | — |
| TROUSSE_RELEVE | Relever ✅ ; **empreintes** d'un clavier | — |
| SCELLE_PREUVE | Preuve 10 min ✅ ; **garder une clé saisie** en preuve | scellés |
| PANNEAU_PERIMETRE | Scène ✅ ; **fermer** un accès | — |
| LAMPE_UV | **Touches grasses** (`09` §8.2) ; empreintes ✅ | — |
| KIT_CHIEN | Chien ✅ ; **suivre l'odeur d'un `COLIS_SCELLE`** | — |
| CAMERA_THERMIQUE | Chaleurs ✅ ; **touches chaudes** 45 s (`09` §8.2) | — |
| TABLEAU_ENQUETE | Indices ✅ ; **relier** journal d'accès, témoins, clés saisies | — |
| ARMOIRE_AU_COMMISSARIAT | Armes ✅ ; **passe du commissariat** ouvre la salle des scellés | — |
| VEHICULE_ETAT_MAJOR | Radio longue ✅ ; **`DEMANDE_MANDAT`** : délai **10 s** au lieu de 20 | — |
| INSIGNES | Grade ✅ ; **cadeau** de reconnaissance | — |

### P. Décor et objets de la ville (🆕, hypothèses : une famille entière)

| Décor | Détournements | Trace |
|---|---|---|
| **Extincteur** | Nuage blanc **8 s** : cache la vue ; **alarme incendie** si on l'ouvre | fumée |
| **Cônes de chantier** | Poser : fermer **1 voie** ; **tenue de chantier** crédible | — |
| **Poubelle / benne** | **Cache** un objet chaud 5 min ; **se cacher** 10 s | — |
| **Boîte aux lettres, paillasson, pot de fleurs** | **Cachettes de clés** (`09` §7.2) | — |
| **Borne d'incendie** | **Jet d'eau** : couvre un bruit 6 s | — |
| **Téléphone public** | **Appeler** sans traces (le jetable laisse un signalement) | — |
| **Boîtier de feux** | Tous les feux **rouges** 10 s : **embouteillage** | — |
| **Panneau électrique / disjoncteur** | **Couper le courant** (`09` §10) | `COUPURE_COURANT` |
| **Distributeur de billets** | **Braquer** (violence ✅) ou **crocheter** ; bruit | — |
| **Échelle, escabeau** | **Toit** (contournement) ; se **hisser** | — |

### Q. Clés, badges, codes et papiers (`03` §Q, `09` §5.3)

| ID | Détournements propres | Trace ou clé |
|---|---|---|
| CLE_PORTE | **Lire l'empreinte** (`PATE_EMPREINTE`) ; **offrir** un double ; **jeter** (ne plus être accusé) | **journal d'accès** |
| CLE_COFFRE | **Ouvre un coffre** (10 usages) ; **la moitié** d'une serrure à deux clés | journal |
| CLE_VITRINE | **Vitrines** sans alarme ✅ (clé du vendeur) ; **40 usages** | journal |
| CLE_VOITURE | **Ouvre sans alarme ni chaleur** ✅ ; **ta voiture est ta cache** | — |
| PASSE_PARTOUT | **Toutes les portes de service** ; **change** de lieu | journal (identifiant) |
| BADGE_NUIT | **Niveau 1, la nuit** ; **cloné** | journal |
| CLE_MENOTTES | **Défaire des menottes** 2 s ; prise sur un policier à terre | — |
| DOUBLE_CLE | **10 usages, 3 parties** ; **offert** à un contact | **moins de trace** |
| PATE_EMPREINTE | **Prendre** l'empreinte (3 s, porteur distrait ou à terre) | — |
| CLONEUR_BADGE | **Copier** un badge (8 s à 1 m, 3 usages) ; recette 11 | **journal accuse le porteur** |
| POSTIT_CODE | **Lire un code** ; **photographier** (APPAREIL_PHOTO) ; carnet des codes | — |
| PLAN_LIEU | **Serrures, dispositifs, cachettes** du lieu ; **commande** du Fixeur | — |
| CLE_BALISEE | **Appât** de police : la clé trahit son porteur 2 min | trace **tracée** |
| CARNET_CODES | **Mémorise** les codes **trouvés** (carnet du voleur, `09` §6) | — |
| MANDAT | **Entrée légale** de la police (`09` §11) ; **bavure** évitée | **Mérite +** |

## 6. Les objets de la planque et de la boutique (🆕, un seul usage de plus)

Chaque **objet du salon** ou de la **boutique** (`05`) a **un usage de plus** : un **mur d'honneur** montre **les trophées** (notoriété), une **vitrine** garde **les doubles** de clés, un **casier de refroidissement** (`05` P8) garde le **butin chaud** une partie (§4 K), une **table de planification** (P7/P9) affiche **les cachettes** d'un lieu (celles que tu as **vues**). Rien n'est interdit : tout est **valeur ajoutée**.

## 7. Le décor interactif (§5 P) : le même contrat que les objets

Un décor interactif a **un usage**, **un détournement**, **une trace** (comme un objet), et se **place par un artiste** (🎨 assets déjà importés d'abord, sinon 3 choix notés sur 20). Il **ne remplace jamais** un lieu : il **s'y ajoute** (les 13 grands lieux ✅, `08` R11).

## 8. Les 3 questions

| Idée | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| **Arme sortie = menace locale** (`11` §2) | Menacer sans jamais tirer, pour dominer une zone | Les **témoins qui la voient** réagissent ; le statut « recherché » ✅ ; **aucune chaleur ni position** avant le premier tir ; la police n'arrive que par un **chemin** (policier qui voit, caméra, témoin, tir) | Oui : un vrai criminel braque, et reste **logique** |
| **Tir sur serrure** | Tout ouvrir au pistolet | **Bruit 80 m** : la police vient | Oui : la voie « Force » a un prix |
| **Objet chaud** | Vendre à la seconde | **×0,8** ; il faut **attendre** pour ×1,0 | Oui : la valeur vient du temps |
| **Démontage** | Tout démonter | Un objet démonté **est perdu** ; **trophée** ⭐ intact | Oui : « tout est matière » |
| **Recettes** | Fabriquer sans cesse | **Matières limitées** ; **Savoir-faire** réduit le temps | Oui : un vrai criminel bricole |
| **Café, pot-de-vin** | Corrompre tout le monde | L'employé **se souvient** (trace) | Oui : la ruse laisse un témoin |
| **Soigner un civil** | Soigner pour se faire une bonne image | **30 s** de silence **seulement** | Oui : la logique humaine |
| **Décor** | Tout détourner | Chaque usage **laisse une trace** | Oui : la ville est un outil |

## 9. Pour Claude Code

- **Données** : `Usages.csv` 🆕 (id, usage, détournements, matière, trace) · `Matieres.csv` 🆕 (5) · `Demontage.csv` 🆕 (id, matière, unités) · `Recettes.csv` 🆕 (14 lignes) · `SavoirFaire.csv` 🆕 (`08` R2) · `Decor.csv` 🆕 (extincteur, cônes, poubelle, boîtier de feux, téléphone public, échelle…).
- **Le serveur décide** de tout (démontage, recette, détournement, trace). **Aucun détournement n'est codé en dur** : ce sont des **lignes de données**.
- **Essai** : un script vérifie que **chaque ID de `03`** (tableaux des §A à §Q) **apparaît** dans la matrice (§5) ; il échoue s'il en manque un.
- **Réseau** (100 ms / 1 %) : démonter, fabriquer, **jeter un sac à un équipier**, **offrir un cadeau**, **griller un lecteur** : aucune duplication, aucune perte.
