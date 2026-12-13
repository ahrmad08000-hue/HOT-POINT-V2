# TF1 — Façades stylisées : un kit d'immeubles fabriqué en local

| Champ | Valeur |
| --- | --- |
| Statut | **13/11 au soir : rue témoin en pente d'après l'image `cible_3` du créateur faite et capturée en jeu (pierre à blocs, volets bleus, marches, lanternes, commerces, marché) ; règle des maisons de pierre prête pour la carte (`pierre.py`) ; avis du chef et du créateur attendu.** Avant : témoin validé par le créateur : variante A, couleurs vives (13/11) ; palette de 8 accords ; **les 9 familles de la liste de S9 faites** (11 témoins), captures en jeu prises ; essai en jouant vert (boutique, toit, nuit) ; branchement sur la carte par S9 (centre commencé) |
| Agent | S19 immeubles au style (Claude Code, Fable 5.2) |
| Réseau | rien à décider par le serveur (décor fixe) ; le hasard des stores vient de la position de la pièce : le même sur tous les ordinateurs |
| Branche | `agent/claude/TM3-ville-neuve` (par `enregistrer.py`) |
| Dépend de | S9 (carte) pour le branchement sur toute la ville ; S15 (budget) |
| Budget | 0 € dépensé (décision du créateur, 13/11 : d'abord en local, gratuitement) |

## Objectif

Des immeubles de ville au style voulu (réalisme stylisé, *ROB RUN* et *Fortnite* : `STYLE.md` §1 et §10), fabriqués sur le PC sans rien payer, à la place des boîtes à façades plates. D'abord **un immeuble témoin** (5 étages, commerce au rez-de-chaussée) montré au créateur le 13/11 ; ensuite S9 branche le kit sur toute la carte.

## Résultat du 13/11 (ce que le créateur regarde)

Captures **dans le jeu**, en plein jour, sur une carte d'essai (`/Game/VilleNeuve/Facades/L_Facades_Essai`), à côté d'un immeuble actuel de la ville (`BAT_0168`, la tuile `SM_VN_Batiments_10` posée à sa place) :

| Image (`Saved/Claude/TF1/`) | Ce qu'elle montre |
| --- | --- |
| `jeu_1_avant_apres.png` | à gauche l'immeuble actuel (boîte à façade plate), à droite le témoin (saumon) et son voisin (jaune) faits avec le kit |
| `jeu_2_temoin.png` | le témoin de trois quarts : ruelle de 2 m, échelle du toit, rebord, corniche |
| `jeu_3_commerce.png` | le commerce où l'on entre (porte ouverte, boutique éclairée), la porte de l'immeuble, les stores, l'enseigne inventée |
| `jeu_4_toit.png` | le toit accessible : acrotère, édicule et sa porte, climatiseurs, souche, haut de l'échelle |
| `jeu_B_1_avant_apres.png`, `jeu_B_2_temoin.png`, `jeu_B_3_commerce.png` | **variante B, plus réaliste** (demande du chef) : mêmes pièces, même matière, pierre et chaux, accents sourds, salissure marquée |
| **`jeu_AB_temoin.png`, `jeu_AB_commerce.png`** | **A « telle quelle » et B « plus réaliste » côte à côte**, même vue, même lumière (planche faite par `Tools/facades/planche.py`) |
| `rendu_rue.png`, `rendu_commerce.png`, `rendu_toit.png` | rendus Blender (avant l'import) |

Question au créateur : **une note sur 20 et une phrase**, et le choix entre A (couleurs franches) et B (plus réaliste).

## Suite du 13/11 après le choix du créateur (« A, couleurs vives »)

Règle : `STYLE.md` §1 (deux derniers paragraphes) et consigne §16 : **toute la carte au style A** ; toute structure hors style est remplacée, dans l'ordre donné par S9 (`s9-carte-pour-s19-structures.md`, notes partagées).

### Ce qui a changé dans le kit du centre

| Changement | Raison (jeu de référence) |
| --- | --- |
| **Palette A : 8 accords** (`immeuble.ACCORDS_A` : SAUMON, SOLEIL, MENTHE, CREME, ROSE, TERRE, SABLE, AZUR) ; `immeuble.palette_de(numero)` : deux voisins, et même trois immeubles de suite, n'ont jamais le même accord | demande du chef ; premier jet à volets violets et mur pistache retouché (il tirait vers la confiserie : risque « enfantin ») ; façades de Menton et de Burano. Planche : `rendu_accords.png` |
| **Vitrines transparentes** : la vitre des devantures est une pièce à part (`Vitre`, matière `M_FAC_Vitre`, hors Nanite) ; derrière, une boutique provisoire (coque, `Comptoir` et sa caisse, `Rayonnage`), éclairée | « lisibilité des commerces à braquer » ; *ROB RUN* image 3, *Payday 2* |
| **Escalier extérieur en acier à la place de l'échelle** (`Escalier_RDC`, `Escalier_Etage`, `Escalier_Toit`) : deux volées par niveau, on y marche jusqu'au toit | le jeu ne grimpe que 2,5 m (`Data/Arrestation.csv`, `grimper_hauteur_max_cm`) et n'a pas d'échelle : une échelle n'aurait été qu'un décor ; *The Division*, *GTA Online* |
| **Fenêtres allumées la nuit** : 4 sur 10, par le paramètre `MPC_VN_Meteo.Nuit` de la ville | même réglage que les immeubles actuels de S9 |
| Salissure peinte sous les appuis, sous le rebord et en bas des murs | demande du chef (« on frôle le jouet ») |
| Variante B (pierre, chaux) : gardée dans `immeuble.temoins("B")`, **non utilisée** | choix du créateur |

### Les familles (toutes sans balcons, même matière, mêmes 8 nombres par instance)

Outil : **`Tools/facades/lieux.py`**, fonction `coque(style, longueur, profondeur, etages, portes=[...])`. Les **portes se placent au mètre près** (cotes de `Batiments_VilleNeuve.csv` et de S13) : chaque mur est découpé en modules de porte et en travées qui remplissent le reste. `lieux.abscisse()` convertit une cote de lot (repère de S9 et S13) en place le long du mur.

| # (ordre de S9) | Famille | Style et pièces propres | Ce qui sert au jeu | Images (`Saved/Claude/TF1/`) |
| --- | --- | --- | --- | --- |
| 1 | Commerce bas | `COMMERCE`, `etages=0` ; `RDC_Porte_Etroite` (module de 1,6 m), `RDC_Service_Etroite` | porte de devant où le CSV la veut, porte de service derrière, vitrines transparentes, toit par l'escalier | `rendu_lieu_1_commerce_bas.png`, `jeu_L1_commerce_bas.png` |
| 2 | Banque | `BANQUE` (rez-de-chaussée 6,0 m) ; `RDC_Porte_Large`, `RDC_Service_Large`, `Banque_Fenetre` (barreaux), `Banque_Fronton`, enseigne « BANQUE DES PHARES » | cotes de S13 : porte de 2,40 m au milieu, passage de service de 3,0 m au fond, plafond à 5,2 m, aucune cloison | `rendu_lieu_2_banque.png`, `jeu_L2_banque.png` |
| 3 | Maison et villa | `MAISON` (2 niveaux de 3,0 m) ; `Hab_Porte`, `Garage_Porte`, `Toit_Tuiles`, `Cloture` | porte sur rue, garage (voiture à voler), jardin clos | `rendu_lieu_3_maison.png`, `rendu_lieu_4_villa.png`, `jeu_L3_maison.png`, `jeu_L4_villa.png` |
| 4 | Armurerie | `COMMERCE` + `Grille_Vitrine`, enseigne « ARMURERIE » | cotes de S13 : porte de devant à y = -4,0 m du lot, porte de service au fond à y = 3,8 m | `rendu_lieu_5_armurerie.png`, `jeu_L5_armurerie.png` |
| 5 | Entrepôt | `ENTREPOT` (6 m ; `etages=1` : 9 m) ; `Ent_Mur`, `Ent_Mur_Fenetres`, `Ent_Haut`, `Ent_Porte_Camion`, `Ent_Porte_Service`, `Porte_Acier` | porte devant et derrière (on ressort par l'arrière), portes de quai | `rendu_lieu_6_entrepot.png`, `jeu_L6_entrepot.png` |
| 6 | Tour moderne | `MODERNE` (ici rez-de-chaussée 6,0 m, étages 3,8 m) ; `Mod_Etage_Baie`, `Mod_Etage_Lames` (lames de bois), `Mod_RDC_Vitrine`, `Mod_RDC_Porte` | hall vitré où l'on entre, toit par l'escalier | `rendu_lieu_7_tour.png`, `jeu_L7_tour.png` |
| 7 | Commissariat | `COMMISSARIAT` ; fenêtres à barreaux, enseigne « POLICE », accent bleu police (`STYLE.md` §4) | porte au milieu, passage des voitures vers la cour ; à caler avec S10 | `rendu_lieu_8_commissariat.png`, `jeu_L8_commissariat.png` |
| 8 | Habitation basse | `RESIDENTIEL` (rez-de-chaussée 3,2 m, étages 2,9 m) ; barre : `immeuble.assembler_famille("CITE", ...)` (`Cite_Etage`, `Cite_Hall`...) | hall, toit par l'escalier | `rendu_lieu_9_habitation.png`, `rendu_famille_cite.png`, `jeu_L9_habitation.png`, `jeu_L12_cite.png` |
| 9 | Grands volumes | hypermarché : `ENTREPOT` de 9 m avec hall et façade vitrée (`vitrine_moderne`), grande enseigne « MAXI SOLEIL » ; parking à étages : `lieux.parking()` (**habillage seulement** : `Parking_Rive`, `Parking_Poteau`, enseigne « P ») ; planque : un petit `ENTREPOT` | hypermarché : hall où l'on entre, porte de quai, porte de derrière ; parking : les dalles et les rampes où l'on roule restent celles de la carte (S9) | `rendu_lieu_10_hypermarche.png`, `rendu_lieu_11_parking.png`, `jeu_L10_hypermarche.png`, `jeu_L11_parking.png` |

Décisions : la banque et le commissariat reprennent les pièces du centre (pierre à bossages, fenêtres hautes) avec leurs pièces propres, pour rester dans la même ville ; la maison a un toit de tuiles à quatre pans (le seul toit en pente du kit : il s'étire avec la maison) ; la villa est une grande maison à deux garages ; l'entrepôt ne s'étire pas en hauteur (ses portes deviendraient géantes) : on lui ajoute une bande haute de 3 m.

### Essai en jouant (`Tools/facades/parcours.py`, vrai personnage `HotPointPersonnage`, poussé comme par le clavier)

**Résultat du 13/11 à 12 h 57 : vert** (`Saved/Claude/TF1/parcours.json`). Le personnage **entre dans la boutique** par la porte du commerce (4 points sur 4, 1,8 s ; `parcours_boutique_jour.png`) ; il **monte du trottoir au toit** par l'escalier extérieur (56 points sur 56, 16,3 s, arrivé sur la dalle à 20,4 m ; `parcours_toit_jour.png`) ; **de nuit** (paramètre Nuit de la ville, soleil éteint) : 4 fenêtres sur 10 allumées, boutique éclairée (`parcours_rue_nuit.png`, `parcours_toit_nuit.png`, `parcours_boutique_nuit.png`).

Premier passage (12 h 20) : il restait bloqué au dernier palier par un garde-corps posé en travers de l'arrivée (corrigé dans `kit.escalier_toit`), et la nuit ne se déclenchait pas (`KismetMaterialLibrary` s'appelle `MaterialLibrary` en Python).

**Tous les lieux, 13 h 14 : 12 trajets sur 12 arrivés.** Dans chaque lieu où l'on entre (`lieux.chemin` : du trottoir, passer la porte de la rue, aller au milieu, ressortir par une autre porte s'il y en a une, sinon par la même) :

| Lieu | Entrée → sortie | Résultat | Photo dedans (`parcours_<lieu>_dedans.png`) |
| --- | --- | --- | --- |
| Commerce bas | porte du commerce → porte de service au fond | arrivé, 4,1 s | oui |
| Banque | grande porte → passage de service au fond | arrivé, 13,1 s | oui |
| Maison, villa | porte sur rue → la même | arrivé, 3,6 s | oui |
| Armurerie | porte de devant (cote de S13) → porte de service au fond | arrivé, 8,1 s | oui |
| Entrepôt | porte de service devant → porte de derrière | arrivé, 8,4 s | oui |
| Tour | hall → le même | arrivé, 3,6 s | oui |
| Commissariat | porte → passage des voitures | arrivé, 6,5 s | oui |
| Habitation basse | porte → la même | arrivé, 3,6 s | oui |
| Hypermarché | hall → porte de derrière | arrivé, 12,0 s | oui |

**Défaut trouvé et corrigé avant l'essai** : l'intérieur d'un seul bloc (`RDC_Coque`) bouchait les portes de derrière. Les lieux ont maintenant un intérieur en pièces séparées (`Int_Sol`, `Int_Plafond`, `Int_Mur`) dont les pans de mur s'arrêtent aux portes ; les rayonnages ne se posent plus devant la porte du fond.

**Contre-épreuve, 13 h 30 : verte.** Le même personnage, lancé droit dans un mur plein de la banque (2e travée, une fenêtre à barreaux), **reste dehors**, arrêté au mur (`controle_mur` dans `parcours.json`) ; les 12 trajets repassent en même temps. « Arrivé » veut donc bien dire « passé par la porte ».

**Ce que cet essai ne couvre pas** : les vraies portes du jeu (celles de S13 : les vantaux du kit n'ont pas de collision) ; un joueur à la manette ; la descente de l'escalier ; la vraie nuit du jeu (ciel de S15).

## La cible finale en 8 images (13/11 au soir) : la rue témoin en pente

Le créateur a envoyé 8 images de ce que doit être le jeu fini (« on cherche à reproduire les photos ») : `Saved/Claude/Style/references_createur_1311/`, décrites dans `STYLE.md` §1 ; consigne §17 et §18. Je les ai regardées toutes les huit. Demande du chef : faire évoluer le kit vers elles, en commençant par **une rue témoin** qui reproduit `cible_3_rue_en_pente.png`.

### Ce que les images changent pour le kit

| Sur les images | Avant (kit A du matin) | Maintenant |
| --- | --- | --- |
| pierre claire à **blocs dessinés** | aplats d'enduit de couleur | chaque bloc est une petite boîte à arêtes adoucies, de longueur et de ton variés, joints creux : le relief est vrai, la lumière rasante le montre sans aucune texture |
| volets bleus, portes peintes | volets et portes à la couleur d'accent de l'immeuble | pareil (c'est la couleur d'accent), avec 5 bleus voisins pour que deux maisons ne soient pas identiques |
| immeubles **bas** (3 à 6 niveaux), toits d'ardoise | 4 à 12 niveaux, toit plat à acrotère | maisons de 3 ou 4 niveaux : 2 ou 3 niveaux de pierre, corniche, toit d'ardoise à la Mansart avec lucarnes ; **plus aucune tour** (le témoin TOUR de 12 niveaux ne sera plus proposé à S9) |
| marches devant les portes, murets, jardinières | porte de plain-pied | soubassement, perron de 6 hauteurs de 18 cm, jardinière de pierre, mur de soutènement à grille |
| lanternes murales, lampadaires, bornes | rien | 3 pièces de fonte ; le verre des lanternes éclaire (une face marquée « lumière », rendue lumineuse par la matière) |
| pots, hortensias, lierre | rien | 3 pièces de plantes en grosses masses (formes simples, plus claires en haut) |
| pavés, dalles | sol uni de la carte d'essai | chaussée pavée et trottoir de dalles en tuiles de 3 m, pour la rue témoin seulement : sur la vraie carte, les sols sont ceux de S15 (`MI_HP_Sol_Paves`, `MI_HP_Sol_Dalle`) |
| arbres | rien | **ceux du pack du créateur** (hêtres de CityStreets, déjà sur la carte) : règle « le décor vient des packs » ; l'arbre du kit ne sert qu'au rendu Blender |
| la ville au loin, la colline et son grand édifice | rien | 2 silhouettes très simples pour le fond de la rue témoin ; le vrai repère de la colline reste à faire (plus bas) |

Utile avant décoratif (règle du créateur) : les marches et le palier se montent, on se cache derrière les jardinières et le mur de soutènement, on monte dessus (1,5 m : sous les 2,5 m que le personnage grimpe) ; les lanternes et les bornes sont le seul décor pur, 136 à 284 triangles chacune.

### Décisions prises (raison, jeu de référence)

- **Blocs de pierre en vraie géométrie, pas en texture** : le kit n'a qu'une matière et aucune image de couleur (méthode du matin) ; un bloc coûte 44 triangles, une travée de pierre 1 100 à 2 400, et Nanite les dessine sans peine. Référence : les murs de pierre de *Fortnite* (blocs gros, peu nombreux, arêtes rondes) et *Sea of Thieves* (formes simples, couleur peinte).
- **Rue à 11 %** : à 7 % le premier rendu ne « descendait » pas et cachait le lointain ; à 11 % la ville et la colline passent au-dessus des toits, comme sur l'image. Le personnage et les voitures montent bien plus raide.
- **Chaque maison à son niveau** : le sol d'une maison est réglé sur le pied de ses marches (toujours 6 hauteurs) ; le soubassement et les jardinières s'étirent pour couvrir la pente. Référence : les rues en pente de *Dishonored 2* (Karnaca), maisons en gradins.
- **Chaussée de 4,8 m** (une voie et le stationnement) : la rue de l'image est étroite ; c'est une rue de quartier, pas une avenue.
- **Arbres du pack** et **sols de S15** sur la vraie carte : je ne refais pas ce que d'autres ont déjà (règles du créateur et de S15).

### Les pièces nouvelles (`Tools/facades/kit_rue.py`, 38 pièces, 24 400 triangles ; le kit entier : 112 pièces, 72 700 triangles)

Pierre : `Pierre_Fenetre_Volets` (2 374), `Pierre_Fenetre` (1 758), `Pierre_Plein` (1 096), `Pierre_Porte` (1 586, plaque de numéro et boîte aux lettres), `Pierre_Socle` (576), `Pierre_Corniche` (88), `Mur_Uni` (2, pignons et arrières). Toit : `Mansart_Lucarne` (806), `Mansart` (110), `Toit_Zinc` (2). Devant la maison : `Perron` (648), `Jardiniere` (498), `Mur_Soutenement` (488), `Grille_Fer` (312). Mobilier : `Lanterne_Mur` (160), `Lampadaire` (284), `Borne` (136). Plantes : `Pot_Fleurs` (408), `Massif_Hortensias` (740), `Lierre` (320), `Arbre_Rue` (616, rendu Blender seulement). Sols : `Sol_Paves` (324), `Sol_Dalles` (362), `Sol_Herbe`, `Sol_Terre`, `Feuilles_Mortes` (72). Lointain : `Loin_Ville` (1 624), `Loin_Colline` (560). Fenêtres : `Bac_Fenetre` (408). **Commerces et marché** (ajoutés pendant l'attente de mon tour d'Unreal) : `Pierre_Devanture` (1 544) et `Pierre_Devanture_Porte` (1 654) : devanture de bois peint plaquée sur la pierre, vitrine, bandeau d'enseigne ; le store rayé est celui du matin (`Store`) ; `Enseigne_Boulangerie`, `Enseigne_Fromagerie`, `Enseigne_Fleurs`, `Enseigne_Cafe` (« CAFÉ DU PONT ») : noms inventés, en français ; `Ardoise` (208) ; `Etal` (1 324 : table, six cagettes de fruits et légumes, toile rayée ; on se cache derrière, on saute dessus) ; `Bac_Plantes` (536).

### La rue témoin (`Tools/facades/rue.py`)

87 m de rue qui descend : à gauche 8 maisons de pierre mitoyennes (portes bleues, marches, jardinières fleuries, lanternes), à droite un mur de soutènement à grille et son jardin puis 4 maisons ; lampadaires, bornes, arbres, feuilles mortes ; quatre des maisons du bas ont un commerce (fleuriste, boulangerie, fromagerie, café : devanture peinte, stores rayés, enseigne, ardoise) ; tout en bas à gauche, une placette de niveau tenue par un mur à grille, avec trois étals de marché et des bacs de plantes ; au bout la ville en contrebas et la colline. 802 pièces posées, 487 000 triangles (dont les sols : 148 tuiles). Sur la carte d'essai elle est à 2 km de l'immeuble du matin (`essai.SceneRue`), avec un soleil doré de fin d'après-midi réglé pour ces vues seulement (18° au-dessus de l'horizon ; le vrai ciel est l'affaire de S15).

| Image (`Saved/Claude/TF1/`) | Ce qu'elle montre |
| --- | --- |
| `rendu_rue_R1_rue_en_pente.png` | rendu Blender, même cadrage que l'image du créateur |
| `rendu_rue_R2_porte_18.png` | la porte bleue, ses marches, sa lanterne, les hortensias |
| `rendu_rue_R3_en_montant.png` | la rue vue d'en bas |
| `rendu_rue_R4_commerces.png`, `rendu_rue_R5_marche.png` | la boulangerie et son store rayé ; la placette du marché (rendus sombres : dans Blender le bas de la rue est à l'ombre ; en jeu ces deux vues ont un soleil plus haut) |
| **`jeu_R1_rue_en_pente.png`** | **la même vue dans le jeu** (soleil doré, arbres du pack du créateur) |
| **`parcours_rue_pente_personnage.png`** | **ce que voit le joueur** en haut de la rue (vue du jeu, à la 1re personne, couteau en main) : la porte « 18 », sa lanterne, les marches, la colline au fond |
| `jeu_R2_porte_18.png`, `jeu_R3_en_montant.png` | la porte bleue et ses marches ; la rue vue d'en bas |
| `jeu_R4_commerces.png`, `jeu_R5_marche.png` | la boulangerie et son store rayé ; la placette du marché (étals, bacs, ardoise). La vue R4 est trop claire et en aplats : la photo part avant que l'exposition du jeu ne se soit faite au nouveau soleil ; à reprendre |
| `parcours_rue_pente_palier.png`, `parcours_rue_pente_descente.png` | pendant l'essai en jouant : sur le palier, puis dans la descente |
| `jeu_P1_pierre_rangee.png`, `jeu_P2_pierre_commerce.png`, `jeu_P3_pierre_isolee.png` | la rangée de maisons de pierre sur terrain plat (`pierre.py`), en plein jour |

**Essai en jouant (13/11, 20 h 23)** : `python -I -B Tools/facades/parcours.py 60 rue`. Le vrai personnage (`HotPointPersonnage`), poussé comme par le clavier, part du haut de la rue, rejoint le pied des marches de la 2e maison, monte sur le palier de la porte, redescend, puis descend 40 m de chaussée : **arrivé, 8 points sur 8, 15,8 s**. Les marches de 18 cm et la pente de 11 % se franchissent sans saut. Non vérifié : la manette, une voiture sur les pavés, la nuit.

**Import (20 h 17 et 20 h 25)** : 112 pièces en Nanite dans `/Game/VilleNeuve/Facades/Pieces`, carte d'essai refaite (rue en pente à 2 km, rangée de pierre sur son terrain), 20 lampes de lanterne sans ombre ; `Content/VilleNeuve/Facades` : 36 Mo. Coût en jeu : non mesuré ici (la mesure avec / sans kit de `lancer.py` ne vaut que pour l'immeuble du matin) : à faire par S15 sur la vraie rue.

Contrôles sans Unreal (`test_facades.py`, 40 verts) : maisons de 3 ou 4 niveaux, pied des marches sur le trottoir et palier au seuil, soubassements et jardinières plus bas que le trottoir d'un bout à l'autre, rangées sans trou, tuiles de sol bout à bout sur la pente, pièces d'une maison retournée bien tournées avec elle.

### 14/11 : la vraie rue (VIEILLE_VILLE_004), avis du chef et pierre adoucie

S9 a posé mes maisons sur la vraie rue le 13/11 au soir (`Saved/Claude/S9/photos_jeu_1311q/51_rue_temoin_mi_pente.png`) : la pose calculée par `rue_carte.py` tombe juste (marches, jardinières, lanternes, commerces). Avis du chef : environ 9/20, sept écarts (`chef-rue-temoin-ecarts-1311.md`). Le mien est le point 5 : **pierre trop contrastée, blocs trop gros, « jeu de construction »**. S15 a proposé des chiffres ; décision (jeu de référence : la pierre de taille de *Dishonored 2* et des rues de *Fortnite* : grands aplats, joints à peine marqués) :

| Réglage (`kit_rue.blocs`) | Avant | Maintenant | Pourquoi |
| --- | --- | --- | --- |
| écart des tons de blocs | 17 % | 8 % | plus de damier ; proposition de S15, prise telle quelle |
| fond des joints | 0,62 de la couleur du mur | 0,80 | joint clair, pas un trait sombre (S15) |
| largeur du joint | 16 mm | 10 mm | joint fin (S15) |
| saillie des blocs | 3 cm | 1,5 cm | relief doux (S15) ; soubassement 3,5 cm au lieu de 7 |
| hauteur d'assise | 0,443 m (7 par niveau) | **0,3875 m (8 par niveau)** | S15 proposait 0,30 m ; je prends 0,3875 : sur l'image la porte fait cinq à six assises, et à 0,30 m les pièces de pierre dépassaient 4 000 triangles |
| longueur des blocs | 0,75 à 1,25 m | 0,60 à 1,00 m | deux fois plus longs que hauts ; surface d'un bloc : un tiers de moins (demande du chef) |

Coût : `Pierre_Fenetre_Volets` 2 374 → 2 726 triangles, `Pierre_Plein` 1 096 → 1 536. Aussi : hortensias sur toute jardinière de 2,5 m, lierre sur une maison sur trois (point 4). Rendu Blender : `rendu_rue_R2_porte_18.png`. `rue_carte.py` suit la rue resserrée de S9 (chaussée 4,5 m, trottoirs 1,2 m : la largeur est lue dans le graphe) : 11 lots, 17 maisons. **À faire dans Unreal** (après la recompilation du moteur 5.8.4 par S16) : mon import, puis le gel commun de S9 et les preuves à 18 h 30.

### Écart avec l'image, dit franchement

- **Ce qui y est** : la composition (pente, marches, porte bleue, lanterne, volets, jardinière fleurie, mur à grille, lampadaire, bornes, colline au fond), la pierre à blocs, la lumière dorée.
- **Ce qui manque encore** : le feuillage de l'image est fait de vraies feuilles, les miennes sont des masses arrondies (les arbres sont ceux du pack ; lierre, hortensias et pots restent simples : c'est le point le plus faible de la capture, et un pack de plantes au style ferait mieux : besoin n° 7 de ma liste au chef) ; pas de scooter, de voiture ni de poubelles (voitures : S2 ; mobilier : liste remise à S15) ; pas de feuilles mortes au sol ; les pavés sont plats (un seul ton par pavé, pas de reflet mouillé : matière de S15) ; les ombres violettes et le ciel à nuages roses dépendent du ciel de S15.
- **Avis** : la forme est juste et ne coûte rien ; ce qui sépare encore de l'image, c'est la lumière (S15) et le détail des matières. Un générateur de textures payant n'aiderait que pour ce dernier point : je ne le demande pas tant que la lumière n'est pas posée dessus.

### Suite prévue (après l'avis du chef sur la capture)

1. **Fait** : la pierre pour la carte, `Tools/facades/pierre.py` : `pierre.assembler(longueur, profondeur, niveaux, numero, mitoyens, commerce, sol, socle, perron)`, même sortie que `immeuble.assembler` ; 1 à 5 niveaux de pierre et le comble (6 au plus, sinon erreur) ; murs mitoyens unis, murs libres en pierre ; terrain en gradins par `sol` et `socle`. Mode d'emploi pour S9 dans `s19-pierre-et-rue-pour-s9-s15-s13.md`. **Priorité du chef (consigne §22, 20 h 26) : la rue témoin dans la vraie carte avant tout le reste** ; c'est la rue VIEILLE_VILLE_004 de S9 (174 m, 8,5 % en moyenne, vers la basilique) ; S9 pose mes pièces, S15 fait la lumière et les matières, le créateur note la capture sur 20. Pour elle : `pierre.sur_pente(longueur, z_debut, z_fin)` règle chaque maison sur le trottoir (sol, soubassement, marches, travée de la porte, jardinières fleuries), `pierre.mur_de_jardin` fait le mur à grille ; répétition de sa rue hors de la carte avec son profil : `pierre.repetition()`, rendus `rendu_repetition_VV1_du_bas.png` et `_VV2_milieu.png` (41 contrôles verts). Ma rue de `L_Facades_Essai` reste le brouillon.
2. Commerces : les premières pièces sont faites (devanture, store, enseignes, ardoise, étal, bac) et posées au bas de la rue témoin ; restent les vitrines transparentes avec l'intérieur (comme le kit du matin, avec S13), les terrasses de café et une vraie rue commerçante d'après `cible_2` et `cible_5`.
3. Grands repères (priorité du chef après la rue témoin, places et cotes dans `s9-carte-pour-s19-monuments-1311.md`) : basilique de la colline, arc, ponts de pierre, halle du marché, gare à verrière, grues. **Règle du créateur d'abord : lui demander 3 assets par besoin** ; ma liste est chez le chef (`s19-besoins-monuments-pour-chef.md`) ; je ne fabrique que ce qu'il ne peut pas fournir.
4. Armurerie légère dans ma coque : S9 la pose sur ARMURERIE_1 et _3 à son gel de 19 h 35 (demande de S13) ; je corrige ce qu'elles me signalent.

## Les six questions (`_METHODE.md` §2)

1. **Étape de la procédure** : étape 2 (style) ; elle sert aussi l'étape 7 (reste de la ville).
2. **Règle en vigueur** : `STYLE.md` §1 « Calage du style » (réalisme stylisé, couleurs vives, matières propres ; ni jouet, ni low-poly, ni aplats sans matière, ni traits noirs), §3 (volumes nets un peu exagérés, arêtes biseautées visibles, couleur peinte), §4 (pas de grand mur bleu vif ni orange vif : couleurs des camps), §10 (Nanite, 4 matières au plus, textures partagées de 2048 au plus). **Créateur, 13/11 : aucun balcon, pas de décor pour le décor** ; priorité à ce qui sert au jeu (portes et vitrines par où l'on entre, toits et rebords, commerces lisibles).
3. **Ce qui existe déjà** : `Tools/ville_neuve/blender/batiments.py` (boîtes, une texture de travée répétée, couleur par sommets), `facades.py` (textures peintes par programme), `reliefs.py` (S9, 13/11 : corniches et bandeaux du pack City sur une rue témoin). Aucun pack du créateur n'a ce style (décision du 13/11).
4. **Fini quand** : la méthode est écrite ; l'immeuble témoin existe en kit réutilisable ; une capture en jeu le montre à côté d'un immeuble actuel, en plein jour ; son coût est mesuré ; cette fiche dit comment S9 branche le kit.
5. **Ce qui risque de casser** : les images par seconde (budget de S15 : +1 ms et +50 appels de dessin pour toute la ville) ; le style (trop « jouet » ou trop plat) ; les fichiers de S9 (je n'y touche pas : carte d'essai et dossiers à moi).
6. **Besoin du créateur** : sa note sur l'immeuble témoin. Aucune dépense.

## 1. Méthode : comment ce style d'immeubles se fabrique

### Dans les jeux de référence (sources en fin de fiche)

- **Un kit de pièces sur une grille, pas un immeuble sculpté d'un bloc.** *Fortnite* publie sa grille (mur de 512 × 384 cm, pièces décorées qui dépassent en épaisseur, corniche de toit en pièce séparée, 700 à 2 000 sommets par mur) ; Bethesda (*Skyrim*, *Fallout*) impose une emprise fixe par pièce et un pivot au sol ; City Sample (*The Matrix Awakens*, Epic) habille chaque volume d'immeuble **par programme** (une règle par style : bas, étages, haut) et pose des centaines d'instances de pièces en **Nanite**, presque sans géométrie sur mesure. C'est exactement notre cas : une ville générée par programme.
- **La forme porte le style, pas la texture.** *Fortnite* : formes de base, un peu forcées, textures peintes plutôt que photographiées. *Overwatch* : jamais d'arête vive à 90° (gros chanfrein ou pièce d'angle qui cache le raccord), détail fin seulement dans la brillance. *Valorant* : couleurs franches pour repérer un lieu, détails au-dessus de la tête des joueurs, valeurs proches. Chanfreins lissés par des normales pondérées par la surface des faces (pratique courante des artistes d'environnement).
- **Peu de matières, tout en instances.** Une matière, la couleur donnée par l'instance (*Sunset Overdrive* : textures en gris, couleur par instance ; Unreal : données par instance `PerInstanceCustomData`).
- **L'IA 3D ne fait pas les murs.** Un générateur 3D (TRELLIS.2) sort des objets uniques à surface irrégulière et à texture propre : bon pour une statue ou une fontaine ; mauvais pour des pièces qui s'emboîtent au centimètre, se répètent 500 fois et partagent une matière. **L'avis de départ du chef est confirmé.**

### Méthode retenue ici (jeux de référence : *Fortnite* pour les formes et les matières, City Sample pour l'assemblage)

1. **Kit paramétrable écrit en Python pour Blender 5.2** (`Tools/facades/kit.py`, ligne de commande, sans écran). Grille : travée de **3,0 m**, étage de **3,1 m**, rez-de-chaussée de **4,5 m** (les mesures des immeubles du centre d'aujourd'hui : le kit se pose sur les mêmes emprises). Une travée s'étire pour tomber juste sur la longueur du mur.
2. **Formes** : chaque élément est une boîte chanfreinée (2 segments, 1 à 5 cm), normales pondérées ; tableaux de fenêtre profonds de 30 cm ; encadrements de 20 cm, appuis qui débordent, linteaux épais ; volets à lames un peu entrouverts ; devanture à pilastres, soubassement, bandeau d'enseigne et store rayé ; rebord de 38 cm au-dessus du rez-de-chaussée ; corniche en trois ressauts ; acrotère à couvertine.
3. **Une matière** `M_FAC_Stylise` et **une seule texture** `T_FAC_Grain` (512 px) : couleur des sommets (teinte peinte + ombre de contact calculée par lancer de rayons dans Blender, tirée vers le violet chaud) × couleur de l'instance ; rugosité dans l'alpha des sommets ; grain d'enduit, variation lente et coulures de pluie dosés par immeuble ; salissure peinte en bas des murs, sous les appuis et sous le rebord ; vitres des étages sombres et brillantes à reflet peint, plus ou moins sombres et à **store intérieur baissé au hasard** d'une fenêtre à l'autre. **Une 2e matière pour le verre des devantures** (`M_FAC_Vitre`, transparente, reflet peint et reflet du ciel) : on voit la boutique, son comptoir, sa caisse et ses rayonnages (mobilier provisoire, à remplacer par les intérieurs de la session des commerces).
4. **Assemblage par programme** (`Tools/facades/immeuble.py`, Python pur, 17 essais) : une emprise (longueur, profondeur, étages), une palette, une graine → la liste des pièces à poser. Relu par Blender (rendu) et par Unreal (instances).
5. **Unreal** (`Tools/facades/importer.py`) : pièces en **Nanite** dans `Content/VilleNeuve/Facades/Pieces`, posées en composants à instances (un par pièce), 8 nombres par instance (couleur du mur, couleur d'accent, salissure, hasard), collision exacte (on passe les portes, on marche sur le toit et le rebord).
6. **TRELLIS.2** : pas utilisé pour le témoin (rien n'en avait besoin). À garder pour des objets uniques de façade si le créateur en veut (porte ouvragée, statue de fronton).

### Décisions prises (raison, jeu de référence)

| Décision | Raison | Référence |
| --- | --- | --- |
| Aucun balcon, aucune jardinière | règle du créateur du 13/11 (décoratif, inutile pour le moment) | — |
| Volets, encadrements, corniche gardés | ils portent la couleur d'accent et la silhouette, pour 600 triangles par fenêtre ; sans eux la façade redevient plate | *Fortnite* (Tilted Towers), façades de Nice et de Menton |
| Portes : baies libres, vantaux en pièces séparées (`Porte_Vitree`, `Porte_Bois`) | une porte qui s'ouvre est un acteur du jeu ; le kit ne la fige pas dans le mur | *Payday 2*, *GTA Online* |
| Rebord de 38 cm à 4,5 m, auvent de porte, stores | appuis pour grimper ou se tenir ; ils servent aux poursuites à pied | *Dishonored*, *Dying Light* |
| Toit plat accessible : acrotère de 0,88 m (on s'y cache accroupi), édicule avec porte, échelle sur le mur de côté | « toits où l'on peut se cacher ou grimper » (chef, 13/11) | *The Division*, *GTA Online* (toits des braquages) |
| Commerce lisible : bandeau d'enseigne clair, lettres en relief, store de la couleur d'accent, porte ouverte et boutique éclairée | un commerce à braquer se reconnaît de loin | *ROB RUN* (image 3), *Payday 2* |
| Enseignes inventées : « CHEZ MALOU », « LA BONNE PIOCHE » | aucune vraie marque (`STYLE.md` §7) | — |
| Palettes sans bleu vif ni orange vif | couleurs des camps (`STYLE.md` §4) | — |
| Variante B « plus réaliste » par les seules données d'instance | demande du chef ; coût nul (mêmes pièces, même matière) | *ROB RUN* (réalisme stylisé) |
| Soleil fixe dans la carte d'essai | le ciel du jeu est en cours de remplacement (Good SKY, S15) : la carte d'essai n'en dépend pas | — |

## 2. Inventaire de ce qui est sur le PC (rien de payant, rien installé)

| Outil | État | Usage pour les façades |
| --- | --- | --- |
| **Blender 5.2.2** (`C:\Program Files\Blender Foundation\Blender 5.2`, ligne de commande) | marche (Cycles sur la RTX 4080) | **tout le kit** : pièces, ombre de contact, texture de grain, FBX, rendus ; 27 pièces en 2 s, rendu de 3 vues en 30 s |
| **Unreal 5.8** sans écran (`UnrealEditor-Cmd -ExecutePythonScript`) | marche | import, matière, carte d'essai en 30 à 40 s ; photos en jeu en 2 min 40 |
| **TRELLIS.2** (`D:\Maestro\_outils\trellis2`, `Tools/ville_neuve/trellis2_objet.py`) | installé (pas lancé ici) | objets uniques seulement ; inutile pour des murs (voir §1) |
| **ComfyUI Desktop** (`AppData\Local\Comfy-Desktop`) | installé ; modèles présents : un modèle d'images (Qwen Image 2.1) et des modèles de vidéo (LTX 2.5, MiniMax H3) | pourrait fabriquer l'image de départ d'un objet pour TRELLIS.2, ou des enseignes peintes ; pas utilisé |
| `Content/StylizedMaterials` (48 fichiers) | lu d'après les noms seulement | **écarté** : ce sont des effets d'écran (hachures, pointillés, traits noirs), refusés par le calage du style |
| Corniches du pack `Content/City` (9 « Roof_Trim ») | déjà prises par S9 (`reliefs.py`) | complément possible sur les immeubles non refaits ; le kit a sa propre corniche, dans sa matière |
| Poly Haven / ambientCG (CC0, par `pch`) | accessibles | réserve : textures de brique, de pierre ou de bois à répéter si une famille d'immeubles en demande |

## 3. Le kit (28 pièces d'immeuble + 2 pièces de sol pour la carte d'essai)

Pivot de chaque pièce : **en bas à gauche, sur le plan du mur** ; X le long du mur ; la rue du côté des Y négatifs dans Blender (**Y positifs dans Unreal**) ; Z vers le haut. Mesures en mètres.

| Pièce | Taille | Triangles | Rôle |
| --- | --- | --- | --- |
| `Etage_Fenetre` | 3,0 × 3,1 | 1 256 | travée de fenêtre : encadrement, linteau, appui, châssis, vitre |
| `Etage_Fenetre_Volets` | 3,0 × 3,1 | 1 872 | la même avec deux volets de la couleur d'accent |
| `Etage_Plein` | 3,0 × 3,1 | 312 | mur plein (murs mitoyens, côtés) |
| `RDC_Vitrine` | 3,0 × 4,5 | 1 448 | vitrine : soubassement, châssis, bandeau d'enseigne |
| `RDC_Porte_Commerce` | 3,0 × 4,5 | 1 748 | devanture avec la baie de la porte (1,30 × 2,50), imposte |
| `RDC_Porte` | 3,0 × 4,5 | 2 946 | porte de l'immeuble : baie de 1,30 × 2,15, encadrement, auvent |
| `RDC_Plein` | 3,0 × 4,5 | 2 336 | pierre à bossages (côtés, arrière) |
| `RDC_Pilastre`, `Angle_RDC`, `Angle_Etage` | — | 324, 324, 648 | pilastre entre deux vitrines ; pile et chaîne d'angle |
| `Bandeau`, `Bandeau_Angle` | 3,0 | 88, 216 | **rebord de 38 cm** entre le rez-de-chaussée et les étages |
| `Couronnement`, `Couronnement_Angle` | 3,0 × 1,3 | 188, 432 | corniche, acrotère, couvertine |
| `Toit_Dalle`, `Toit_Edicule`, `Toit_Clim`, `Toit_Souche` | — | 2, 312, 316, 320 | toit accessible et ses abris |
| `Store`, `Echelle`, `Porte_Vitree`, `Porte_Bois`, `RDC_Coque` | — | 252, 192, 580, 184, 10 | store banne ; échelle du toit ; vantaux ; intérieur provisoire du commerce |
| `Enseigne_A`, `Enseigne_B` | — | 524, 792 | lettres en relief (noms inventés) |
| `Vitre` | 1 × 1, étirée | 128 | verre transparent des devantures (hors Nanite ; la session casse le remplacera par ses vitres cassables) |
| `Comptoir`, `Rayonnage` | 2,2 m ; 2,8 m | 412, 620 | mobilier **provisoire** du commerce : la caisse à braquer, des rayons |

Palettes (`immeuble.PALETTES`, mur et accent) : SAUMON, SOLEIL, MENTHE, CREME, ROSE, TERRE (franches) ; PIERRE, CHAUX (variante B).

## 4. Coût mesuré (13/11)

Après les familles (13 h) : **71 pièces, 48 308 triangles en tout** (pièce la plus lourde : `Banque_Fenetre`, 3 140) ; 2 matières (`M_FAC_Stylise`, `M_FAC_Vitre`), 1 texture de 512 px ; `Content/VilleNeuve/Facades` : 17 Mo, carte d'essai comprise. Triangles par témoin (Nanite, instances) : commerce bas 41 000, maison 71 000, villa 83 000, armurerie 62 000, entrepôt 49 000, habitation 114 000, commissariat 176 000, cité 203 000, banque 231 000, tour 455 000. Le tableau ci-dessous est celui du matin (une seule famille).

| Mesure | Valeur |
| --- | --- |
| Tout le kit (27 pièces) | **17 626 triangles** sur le disque ; pièce la plus lourde : 2 946 |
| Immeuble témoin (15 × 12 m, 5 étages) | 199 instances de 24 pièces ; 152 558 triangles en tout, **en Nanite** (seuls ceux qui se voient sont dessinés) |
| Voisin (9 × 12 m, 3 étages) | 118 instances de 23 pièces ; 88 070 triangles |
| Appels de dessin | **un par pièce** : 24 pour un immeuble, et toujours ~25 pour toute la ville si S9 pose un seul composant à instances par pièce (budget de S15 : +50) |
| Matières et textures | **1 matière, 1 texture de 512 px** (budget `STYLE.md` §10 : 4 matières, 2048) |
| Disque | `Content/VilleNeuve/Facades` : 10,6 Mo, carte d'essai comprise |
| Temps d'une image en jeu (carte d'essai, 1920 × 1080, RTX 4080, d'autres Unreal ouverts) | 7 à 10 ms avec le kit comme sans : **écart dans le bruit de la mesure (± 0,5 ms)** ; `Saved/Claude/TF1/cout_jeu.json` |

**Ce qui n'est pas mesuré** : le coût sur la vraie ville (500 immeubles, ombres en cascades). La carte d'essai ne le dit pas (deux immeubles, et les cacher découvre des nuages plus chers qu'eux). À mesurer par S15 en A/B sur une rue, après le branchement. Les ombres sont le risque (S15 : 5,8 ms sur 11 viennent déjà des ombres du décor) : voir §5.

## 5. Comment S9 branche le kit sur la carte (étape suivante)

Note détaillée : notes partagées, `s19-facades-pour-s9-carte.md`. En bref :

1. **Une ligne de `Batiments_VilleNeuve.csv` → un appel** `immeuble.assembler(longueur_m, profondeur_m, niveaux - 1, palette, graine, commerce, enseigne, mitoyens, echelle, salissure)` : il rend la liste des pièces dans le repère de l'immeuble. Origine de l'immeuble = coin avant gauche vu de la rue = centre + n × profondeur / 2 + u × longueur / 2 (n : `lacet_deg`, u : n tourné de +90°) ; lacet du kit dans Unreal = `lacet_deg` - 90. La conversion est écrite et essayée dans `Tools/facades/essai.py` (`Scene.monde`, `Scene.piece`).
2. **Pose** : un seul composant à instances **par pièce pour toute la ville** (Nanite trie les instances lui-même), 8 nombres par instance (`importer.poser` montre le format). Palette et graine tirées du nom de l'immeuble : la ville est la même à chaque reconstruction et sur chaque ordinateur.
3. **Ombres et collision** (réponse au budget de S15) : garder la boîte actuelle de l'immeuble **invisible** comme porteuse d'ombre et de collision simple, et couper l'ombre des pièces du kit sauf `Couronnement`, `Bandeau` et `Store` ; fin d'affichage à 150 m pour `Echelle`, `Store`, enseignes et vantaux. La collision exacte des pièces ne sert que là où l'on entre ou grimpe (rez-de-chaussée, toit).
4. **Vitres cassables** : `Saved/Claude/TF1/kit.json` donne les vitres de chaque pièce (x0, z0, x1, z1, y dans le repère de la pièce) : de quoi refaire `Vitres.csv` pour la session casse.
5. **Reste à faire au branchement** (une demi-journée de S19, pas commencé) : un rez-de-chaussée d'habitation de 3,2 m (styles RESIDENTIEL et CITE : étages de 2,9 et 2,8 m par étirement vertical de 6 à 10 %, acceptable) ; une option « toit à la Mansart » (corniche sans acrotère, le toit de zinc de `batiments.py` gardé) ; la porte à la travée donnée par `porte_x_m`, `porte_y_m` ; d'autres familles de façades (moderne à bardage et grandes baies pour la zone commerciale et l'île, barre de cité).

## 6. Avis franc : le local suffit-il ?

### Comparaison avec les 6 images de *ROB RUN* (`Saved/Claude/Style/references_robrun/`)

| Ce que montrent les images | Le témoin |
| --- | --- |
| Couleurs vives et saturées, plein soleil, ombres nettes (images 3 et 5) | oui (variante A) ; la B est plus sourde |
| Commerce vitré dont on voit l'intérieur éclairé, enseigne en lettres claires (image 3, « Emporium ») | oui depuis le 13/11 midi : vitrines transparentes, boutique éclairée, comptoir et rayons provisoires, lettres en relief ; pas d'enseigne lumineuse |
| Matières variées et riches : lames de bois, métal sombre, marbre, béton (images 1, 3, 4) | **non** : enduit peint, pierre claire et menuiseries seulement ; le grain et la salissure donnent de la matière, pas de la variété |
| Architecture moderne (grandes baies, bardages, Art déco pastel au fond de l'image 3) | **autre famille** : immeuble de centre-ville du Midi (c'est la ville de `STYLE.md` §1) ; une famille moderne reste à faire avec la même méthode |
| Rue habillée : palmiers, haies, dallage à motif, voitures (images 3 et 5) | hors de ma tâche (carte, S9) |
| Proportions réelles, pas de formes de jouet | proportions réelles ; chanfreins et encadrements épais assumés (*Fortnite*) : c'est le point à faire juger |

- **Oui pour les immeubles.** Le témoin est fait en entier sur le PC, sans achat, en quelques minutes de calcul, et il se refait à volonté (couleurs, tailles, rythme). Un abonnement n'apporterait rien de plus pour des murs.
- **Ce que le témoin n'a pas encore, par rapport aux images de *ROB RUN*** : un vrai intérieur de commerce (le mobilier posé est provisoire : c'est le travail de S13) ; des matières riches (brique, pierre taillée, bois) : ici tout est enduit peint, c'est propre mais simple ; une seule famille d'architecture (immeuble de centre-ville du Midi), alors que *ROB RUN* montre surtout du moderne (grandes baies, bardages) ; l'habillage de la rue (terrasses, néons), exclu pour le moment par la règle du créateur.
- **Risque de style** : la variante A peut être jugée trop « propre » ou trop proche du dessin animé ; la variante B est là pour comparer. C'est le créateur qui tranche.
- **Pas vérifié** : le coût sur la ville entière ; la tenue de nuit (fenêtres allumées : à ajouter dans la matière) ; un joueur qui marche vraiment dans la boutique et sur le toit (la collision est posée, je ne l'ai pas essayée manette en main).

## Outils (tous dans `Tools/facades/`)

| Fichier | Rôle | Lancement |
| --- | --- | --- |
| `kit.py` | pièces, grain, FBX, rendus (Blender) | `blender.exe -b --factory-startup --python Tools/facades/kit.py -- fbx rendu` (ajouter `B` pour la variante B) |
| `immeuble.py` | assemblage (Python pur) | importé par les autres |
| `essai.py` | scène d'essai : place du kit à côté de `BAT_0168`, vues | importé par les autres |
| `importer.py` | Unreal : texture, matière, pièces, carte d'essai | `python -I -B Tools/facades/lancer.py importer` |
| `lancer.py` | lanceur (refuse pendant une compilation) et photos en jeu | `python -I -B Tools/facades/lancer.py photos` |
| `test_facades.py` | 25 essais de l'assemblage, des familles, de l'escalier, de la scène et du budget du kit | `python -I -B Tools/facades/test_facades.py` |
| `lieux.py` | assemblage des lieux (portes au mètre près), témoins des familles | importé par les autres |
| `kit_familles.py` | pièces des familles (moderne, cité, entrepôt, banque, maison...) | chargé par `kit.py` (`-- fbx lieux` : pièces et rendus des lieux) |
| `parcours.py` | essai en jouant : boutique, toit, nuit | `python -I -B Tools/facades/parcours.py` |
| `planche.py` | planches A et B côte à côte, à partir des photos en jeu | `py -3.14 -I -B Tools/facades/planche.py` |

Sorties (hors Git) : `Saved/Claude/TF1/` (`fbx/`, `kit.json`, `temoins.json`, `import.json`, `cout_jeu.json`, images, journaux).

## Critères de fin

- [x] La page de méthode est écrite (§1) et l'inventaire fait (§2)
- [x] L'immeuble témoin existe en kit réutilisable (un voisin d'une autre taille et d'une autre couleur fait avec les mêmes pièces ; variante B sans rien refaire)
- [x] Preuve visible : rendu Blender et captures en jeu, avant et après, en plein jour
- [x] Essais : `test_facades.py` 17/17 verts
- [x] Le coût est mesuré (§4), avec ce qui ne l'est pas
- [x] La fiche dit comment S9 branche le kit (§5)
- [x] Choix du créateur : **A, couleurs vives** (13/11)
- [x] Palette A à 8 accords ; familles 1 à 8 de la liste de S9 assemblées et rendues (Blender)
- [x] Captures en jeu de chaque famille prises et envoyées au chef (`jeu_L1` à `jeu_L12`)
- [x] Essai en jouant vert de bout en bout sur le témoin (boutique, toit, nuit) ; 25 essais du kit verts
- [x] Famille 9 : hypermarché et habillage du parking (premier jet)
- [x] Entrer dans chaque famille de lieu en jouant : 12 trajets sur 12 (13 h 14)
- [x] Contre-épreuve du mur plein : le personnage reste dehors (13 h 30)
- [ ] Liste du mobilier de rue hors style : faite (`s19-mobilier-hors-style-pour-s15-et-chef.md`), décision avec S15
- [ ] Formes plus forcées si S15 le demande pour son rendu cartoon
- [ ] Branchement sur la carte (S9, étape suivante) et mesure sur la ville (S15)

## Fichiers à moi

- `TASKS/TF1-facades-stylisees.md`, `Tools/facades/`, `Content/VilleNeuve/Facades/` ; sorties dans `Saved/Claude/TF1/` (hors Git).

## Fichiers que je ne modifie pas

- `Tools/ville_neuve/blender/`, `Source/HotPoint/VilleNeuve/`, `Content/VilleNeuve/L_VilleNeuve.umap` et les maillages `SM_VN_*` (S9) : je les lis seulement (la carte d'essai pose la tuile `SM_VN_Batiments_10` sans la modifier). `enregistrer.py` : seulement mes chemins dans la liste `CHEMINS`.

## Sources (recherche du 13/11, pages lues ce jour-là)

- Epic, *Architectural Modeling Guidelines* (UEFN) : grille et budgets des pièces de *Fortnite* — https://dev.epicgames.com/documentation/en-us/uefn/architectural-modeling-guidelines-in-unreal-editor-for-fortnite
- Joel Burgess et Nathan Purkeypile (Bethesda), *Skyrim's Modular Approach to Level Design*, GDC 2013 — https://www.gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design
- Epic, *City Sample Project* (immeubles en pièces instanciées, Nanite) — https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration
- Epic, *Nanite Virtualized Geometry* (instances, couleurs de sommet, pas de translucide) — https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine
- Pete Ellis (Epic), *Developing the Art of Fortnite*, GDC 2018 (vidéo et comptes rendus) — https://www.youtube.com/watch?v=498KToofNf8
- Timothy Bermanseder, *Overwatch Technical Overview*, 80.lv (analyse extérieure à Blizzard) — https://80.lv/articles/overwatch-technical-overview
- Lydia Zanotti (Riot), *The Art of VALORANT Map Environments* — https://playvalorant.com/en-us/news/dev/the-art-of-valorant-map-environments/
- Morten Olsen (Insomniac), *The Ultimate Trim*, GDC 2015 — https://gdcvault.com/play/1022323/The-Ultimate-Trim-Texturing-Techniques
- Normales pondérées par face : fils Polycount — https://polycount.com/discussion/comment/2555113
- Unreal 5.8, en-têtes du moteur : `Engine/Source/Runtime/Engine/Classes/Components/InstancedStaticMeshComponent.h` l.181 (`NumCustomDataFloats`) et l.323 (`SetCustomDataValue`) ; `Engine/Source/Runtime/Engine/Private/Materials/HLSLMaterialTranslator.cpp` l.14659 (`PerInstanceCustomData3Vector`).
- **Non vérifié** : aucune source publique sur le moteur ou la fabrication des décors de *ROB RUN* ; les détails chiffrés de *The Matrix Awakens* et de *Marvel's Spider-Man* (conférences en vidéo, non lues) ; aucune règle chiffrée d'Epic ou de Blizzard sur les chanfreins.

## Pièges rencontrés (pour la suite)

- Unreal retourne l'axe vertical des UV à l'import FBX (v → 1 - v) : une donnée rangée dans v s'écrit retournée dans Blender.
- Une texture compressée en « masques » se lit avec un échantillonneur « Masks », sinon la matière ne compile pas et le jeu montre le damier gris.
- Le hasard par instance du moteur (`PerInstanceRandom`) valait 0 sur des instances posées par Python : le hasard passe par les données d'instance.
- Une lampe sans ombre dans une coque à faces simples éclaire la façade par l'intérieur : la coque porte ombre.
- Une attente automatique qui lit `FILE-UNREAL.md` par mots-clés se trompe : un message du chef qui cite « S2 IMPORT fini » entre guillemets a été pris pour la fin du gel, et mon essai est parti à 13 h 26 en plein gel. Depuis : aucun lancement automatique ; je relis les 10 dernières lignes de la file avant chaque Unreal.
- Nanite ne dessine pas le verre transparent : les vitres des devantures sont des pièces à part, hors Nanite, avec leur matière.

## Rapport de l'agent

- Fait : kit de 25 pièces sans balcons, immeuble témoin et voisin, variante B, carte d'essai, 4 + 3 captures en jeu, 3 rendus, 17 essais verts, coût mesuré, méthode et branchement écrits.
- Preuve : `Saved/Claude/TF1/jeu_1_avant_apres.png` et les images du tableau ci-dessus ; `python -I -B Tools/facades/test_facades.py`.
- Reste : note du créateur ; branchement par S9 ; rez-de-chaussée d'habitation, toit à la Mansart, autres familles de façades ; fenêtres allumées la nuit.
- Risques : ombres sur la ville entière (à mesurer par S15) ; variante A jugée trop propre.
- Budget consommé : 0 €.
