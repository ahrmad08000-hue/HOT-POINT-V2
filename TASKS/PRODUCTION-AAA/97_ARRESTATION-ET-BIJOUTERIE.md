# 97 — Gestes de l'arrestation et bijouterie

> Session Production, 16/11/2026. Le créateur a refusé « Arrest & Restrain » (« mauvais ») et trouve « Jewelry Store - Vol.1 » mitigé (« ne semble pas respecter son dessin »). Cette page propose d'autres voies.
> **Rien acheté, rien téléchargé.** Prix lus le 16/11 sur les pages publiques de Fab, hors taxes. Packs du créateur : noms de fichiers seulement. « Non vérifié » = personne ne l'a regardé.

## Partie 1 — Les gestes de l'arrestation (ligne J1-1)

Les 5 gestes : (1) **plaquer** (le voleur reste 10 s au sol) ; (2) **menotter**, un genou à terre, 8 s ; (3) **menotté à genoux**, 90 s ; (4) **délivrer**, 5 s ; (5) **se rendre**, 3 s. Le menotté qui se rend a déjà les mains dans le dos : son geste est « tête basse, assis sur les talons », pas « mains en l'air ».

### Ce qui est déjà dans le projet

- **Plaquages filmés par Epic** (Game Animation Sample) : `Content/Characters/UEFN_Mannequin/Animations/Interactions/` (187 fichiers). `Tackle/` : 16 paires « attaquant A / victime V » (course, 4 directions, pied gauche ou droit). `Takedowns/` : debout, marche, course, 4 directions. 12 sont déjà reciblés dans `Content/Animations/Reciblees/GameAnimationSample_Police/` (par exemple `M_relaxed_ragdoll_tackle_run_F_Lfoot_A` et `_V`, `M_relaxed_takedown_stand_B_A_`).
- **Se relever** : `.../UEFN_Mannequin/Animations/GetUp/M_Neutral_GetUp_Front` et `_Back` ; `.../Ragdoll/M_ragdoll_getup_stand_F` (4 directions).
- **Blessés** (`Reciblees/IRAP`, 39 fichiers) : `Front_Knocked`, `Front_Injured_Idle`, `Back_Revive`, `Front_Revive`, `Revive_Normal`. `Revive_Normal` est joué aujourd'hui pour menotter : c'est un geste de relève, d'où le défaut (lot 02, risque 7).
- **Mains en l'air, debout** (`Reciblees/Vendors_And_Customers`) : `Cashier_Scared_HandsUp_Start`, `_Loop`, `_End`. Accroupi : `Reciblees/GameAnimationSample/M_Neutral_Crouch_Idle_Loop`. Ramasser : `Reciblees/Motifect/pick_up_object_floor_Anim`.
- **Trois gestes faits par code** (poses clés, pas une vraie capture) : `Content/Police/Animations/AS_Police_Menotter_AuSol` (4 s, à genoux, mains sur les poignets ; `Tools/police/gestes_police.py`), `AS_SeRendre_AGenoux` (mains sur la tête), `Content/Prison/Animations/AS_Menotte_AGenoux` (S5, `Tools/arrestation/pose_menotte.py`, déjà joué par `Source/HotPoint/Prison/HotPointBlessure.cpp`). Leurs contrôles sont verts (`Saved/Claude/S10/gestes_police.json`) ; leur naturel : non vérifié par le créateur.
- **Outils** : `Tools/pnj/recibler*.py` (IK Rig et reciblage en lot) ; recibleurs `RTG_GAS_Police_vers_Manny` et `RTG_UE4_IRAP_vers_Manny` (`Content/PNJ/Animations/Reciblage`).
- **Squelette du joueur** : le pack RPG_Engine contient un mannequin UEFN (`Content/RPG_Engine/Character/Mannequins/UEFN_Mannequin`), le même que Game Animation Sample. Les plaquages pourraient donc se jouer sans reciblage (**non vérifié**).
- **Rien** sur genoux, menottes ou reddition dans les packs de `Assette/nouve` ni dans `Reciblees/TPSFPS` (noms lus).
- **Mixamo** : la recherche du site demande d'être connecté. **Aucun nom vérifié.** Mots à taper : kneel, kneeling, surrender, arrest, pick up.

### Geste par geste

| Geste | Ce qui le couvre | À ajuster au Control Rig | Couvert |
| --- | --- | --- | --- |
| Plaquer | `Tackle` et `Takedowns` (paires A/V), puis `Front_Knocked`, `Front_Injured_Idle` (10 s), `M_Neutral_GetUp_Front` | presque rien : les deux corps sont alignés par le Motion Warping, déjà dans le projet | oui |
| Menotter, 8 s | `AS_Police_Menotter_AuSol` (4 s), sur la base de `Front_Revive` | durée 8 s (2 tractions de plus) ; un seul genou à terre ; mains collées aux poignets du voleur ; gestes plus souples | à moitié |
| Menotté, 90 s | `AS_Menotte_AGenoux` | une boucle vivante de 5 s (souffle, tête qui tourne, appuis) ; mains tenues dans le dos | aux deux tiers |
| Délivrer, 5 s | `Back_Revive` ou `Revive_Normal` (accroupi derrière lui) | mains sur les menottes du dos ; 2 petits coups secs | à moitié |
| Se rendre, 3 s | `AS_Menotte_AGenoux` | buste qui s'affaisse, tête basse, assis sur les talons | à moitié |

### Les trois voies

| Voie | Prix | Couvre | Manque | Travail | Risque | Note |
| --- | --- | --- | --- | --- | --- | --- |
| **(a) Un autre pack** : « Modular Hostage and Captor Animations » (ByteSumPi, 105 gestes), [lien](https://www.fab.com/listings/99cd751c-2c14-4c76-a0e4-e4adaaad1be4) | 11,33 € | menotté (otage aux mains liées dans le dos : attentes, transitions) ; menotter (« binding » du ravisseur) | plaquer, délivrer, se rendre ; « à genoux » non dit ; squelette non dit ; aucun avis d'acheteur | 14 h (ses 2 gestes) | fort : contenu pas montré en détail, comme « Arrest & Restrain » | **11/20** |
| **(b) Reciblage seul**, plus Control Rig | 0 € | plaquer en entier (vraie capture) ; les 4 autres à moitié | des mains justes et souples pour menotter et délivrer | 22 h | moyen : gestes de mains faits à la main, peut-être raides (le créateur juge au naturel) | **14/20** |
| **(c) Mixte** : plaquer = Game Animation Sample ; menotté et se rendre = `AS_Menotte_AGenoux` retouché ; menotter et délivrer = mains prises d'une vraie capture (Mixamo d'abord, sinon le pack de la voie a), collées aux poignets au Control Rig | 0 € (11,33 € si Mixamo n'a rien) | les 5 gestes | rien, si Mixamo ou le pack donne un vrai geste de menottage | 20 h | faible à moyen | **16/20** |

Détail de (b) : plaquer 4 h, menotter 6 h, menotté 3 h, délivrer 4 h, se rendre 2 h, essais réseau et photos 3 h.
Détail de (c) : plaquer 4 h, Mixamo (import et reciblage) 2 h, menotter 4 h, menotté 2 h, délivrer 3 h, se rendre 2 h, essais réseau et photos 3 h.

Les autres packs regardés (pages lues le 16/11) :

| Pack (vendeur) | Prix | Ce qu'il a | Verdict |
| --- | --- | --- | --- |
| Silent Grab & Hostage Animation Pack (Raise Creation), [lien](https://www.fab.com/listings/396d0492-06c0-459c-9cc0-8228dea2a7a2) | 17,22 € | plaquage (`Tackle` : Catch, Run, Knockout, avec la réaction du plaqué), maintien au sol ; animé à la main | plaquer seulement : Game Animation Sample le fait déjà, gratuit |
| Superhero Interaction Villain Animation (Raise Creation), [lien](https://www.fab.com/listings/d364fe76-7ea1-4e26-b977-1ddc8d945060) | 11,78 € | `Hands_Up`, `Surrender`, `Surrender_Idle`, `Ground_Struggle_Free` | se rendre debout ; style super-héros |
| Scared - MoCap Animation Pack (MoCap Online), [lien](https://www.fab.com/listings/740052ca-99f9-42c9-9f78-d20c800ace49) | 45,34 € | 60 gestes de peur, dont « à genoux » et « supplier » | cher pour un seul geste |
| Prisoner Animation Pack (Animaster Studio), [lien](https://www.fab.com/listings/85c88c60-a676-463b-9fc6-fa2016c731c2) | 22,66 € | prisonnier menotté debout ou assis ; menottes en accessoire | ni genoux ni geste de menotter : l'ancien choix 2 (16/20) tombe à **10/20** |
| Hostage Interaction Animation (Gamma Studio), [lien](https://www.fab.com/listings/dd4a3c21-cf37-4d3d-9405-07bbc1d82807) | 90,69 € | prise d'otage au couteau, exécution | hors sujet |
| Arrest & Restrain (animo-mocap), [lien](https://www.fab.com/listings/b06ad1a7-f819-4719-b8d3-0aaf4bbde49d) | 13,59 € | 100 boucles nommées « Type01 » à « Type33 » | avis 2,5/5 (4 avis) : le refus du créateur se confirme |

### Une règle nouvelle, et ses trois questions

**Pendant le plaquage (geste à deux, environ 1 à 2 s, non vérifié), le policier est lui aussi pris dans le geste : il ne tire pas.** Le serveur décide du plaquage ; puis toutes les machines jouent le même geste.
- Abus : un policier ne peut pas plaquer et tirer en même temps ; un voleur ne peut pas annuler un plaquage en s'éloignant après coup (le serveur a déjà décidé).
- Vécu du plaqué : il voit le policier arriver (pas de saut de position), reste 10 s au sol avec le compteur à l'écran, puis se relève. Un allié peut tirer sur le policier pendant le geste.
- Identité : oui. La police traque au contact ; le voleur s'enfuit ou se fait aider. Repères : les prises à deux de *Game Animation Sample* (Epic) et le menottage de *Ready or Not*.

### Ma recommandation

**La voie (c), mixte.** Le plaquage d'Epic est déjà là, gratuit, et c'est une vraie capture. Le seul geste difficile est celui des mains (menotter, délivrer) : il doit venir d'une vraie capture, puis être collé aux poignets au Control Rig. On essaie d'abord Mixamo (gratuit, ton compte) ; le pack de la voie (a) seulement si Mixamo n'a rien. Comme tout pack, cela entre dans le projet après le 21/11.

**Question au créateur** : « J1-1 : d'accord pour la voie mixte, et pour que je télécharge sur ton compte Mixamo 3 à 5 gestes (à genoux, se rendre, menotter) que je te montre d'abord ? »

## Partie 2 — La bijouterie (ligne J2-2)

### Son dessin

Aucun plan de la bijouterie dessiné par le créateur (recherche par nom : bijou, bijouterie, jewel, dans `Docs`, `Saved/Claude`, `TASKS`, `Data`). Mais son **image cible** existe : `Saved/Claude/Style/references_createur_1311/cible_6_planche_12_scenes_braquages.png`, **2e rangée, 1re image**. On y voit :
- une salle de luxe sombre : murs noirs, moulures et appliques dorées ;
- un **lustre de cristal** ;
- des **vitrines de verre à cadre doré**, pleines de colliers, et des **bustes** ;
- un **sol clair qui brille** (marbre) ;
- le vendeur en chemise blanche, mains en l'air, et un complice qui tient la salle.

La liste ci-dessous suit cette image, en style dessin animé. Fiches lues : lot 04 (`BIJOUTERIE_1`, niveau N2 : caméra tournante, vitrines sous alarme, grille de fer, alarme silencieuse, balise, vendeur, 1 vigile ; caisse + 3 vitrines + coffre = 1 200 à 1 800 $), `TASKS/TBE-batiments-exploitables.md` (S13 : 18 bijoux importés, comptoirs vitrés de Gun_Shop, bijoux grossis 3 fois) et `TASKS/TM3-fonctions-elements.md` (vitrine sur la rue, coup éclair de 30 s).

### Le choix 2 en liste de pièces (« la monter avec tes packs déjà là », 0 €)

« Notre kit » = les façades de `Content/VilleNeuve/Facades/Pieces` (S19). Rien n'a été ouvert : noms de fichiers seulement (`find` dans `Content`).

| Partie | Pièce prise (pack : fichier) | Heures |
| --- | --- | --- |
| Façade et vitrine sur rue | notre kit : `SM_FAC_Pierre_Devanture`, `SM_FAC_RDC_Vitrine`, `SM_FAC_Vitre`, `SM_FAC_Store` (auvent), `SM_FAC_Lanterne_Mur` ; enseigne « BIJOUTERIE » : **manque**, faite par notre kit comme `SM_FAC_Enseigne_Armurerie` | 2,5 |
| Porte et carillon | notre kit : `SM_FAC_Pierre_Devanture_Porte`, `SM_FAC_Porte_Vitree` ; son du carillon : **manque**, ligne J2-4 (décidé le 16/11) | 1 |
| Grille ou rideau de fer | CityStreets : `SM_Commercial_Shutters_4m` (porte) et `SM_Commercial_Shutters_3m` (vitrine), rideaux roulants d'après le nom (non vérifié) ; sinon notre `SM_FAC_Grille_Vitrine` (barreaux fixes). La descente en 8 s est faite par le code (lot 04) | 3 |
| Sol | notre `SM_FAC_Int_Sol` avec la matière ModularBank `MI_MarbleFloor1` à `4` ; tapis : ModularBank `SM_Carpet` | 1 |
| Murs et plafond | notre kit : `SM_FAC_Int_Mur`, `SM_FAC_Int_Plafond` ; habillage ModularBank : `SM_Wall_Panel1` et `2`, `SM_Ornament1` à `4`, `SM_Column`, matière `MI_Gold` ; plafond `SM_WoodCeiling1` | 2,5 |
| Éclairage | ModularBank : `SM_Lamp_Wall` et `BP_Wall_Lamp` (appliques), `SM_Ceiling_Lamp`, `SM_Lamp_Large` ; une lampe par vitrine (déjà dans `Data/Commerces_Kit.csv`) ; **lustre de cristal : manque** (plus bas) | 1,5 |
| Comptoir | notre `SM_FAC_Comptoir` (avec sa caisse) ; sinon Gun_Shop `SM_table_3` et `SM_cash_machine` | 1 |
| 3 vitrines intérieures | Gun_Shop `SM_table_2` et `SM_table_2_box` (comptoir vitré de 210 × 80 × 110 cm, posé 4 fois aujourd'hui : passer à 3, règle L27), cadre repeint en `MI_Gold` ; vitrine murale à porte vitrée et serrure (la « clé du vendeur ») : Gun_Shop `SM_stand_5`, `_glass`, `_glass_door`, `_lock` ; liseré argenté de l'alarme : **manque**, petite pièce de notre kit | 1,5 |
| Présentoirs et bustes | nos bijoux (déjà dans `/Game/Commerces/Bijouterie/Bijoux`) : `SM_Bijou_Buste`, `SM_Bijou_CoussinBague`, `SM_Bijou_PlateauMontres` | 0,5 |
| Bijoux (18 FBX de `Saved/Claude/Bijoux/fbx/`) | `SM_Bijou_Alliance`, `_BagueEmeraude`, `_BagueRubis`, `_Boucles`, `_Buste`, `_ChainePendentif`, `_ColPerles`, `_CoussinBague`, `_Diademe`, `_GrosDiamant`, `_Jonc`, `_MontreAcier`, `_MontreOr`, `_MontreSport`, `_PlateauMontres`, `_Riviere`, `_Solitaire`, `_Tennis` | 0 (faits) |
| Coffre de l'arrière-boutique | Gun_Shop `BP_Safe_deposit` (`SM_safe_deposit`, 2 portes) ; sinon HQ_ResidentialHouse `BP_Safe` ; pastille du capteur de vibrations : **manque**, petite pièce de notre kit | 1 |
| Caméra (tournante) | RPG_Engine `SpyCameras/Meshes/SM_Camera` et `SM_CameraPlatform` (notre code la fait tourner de 90° en 8 s) ; sinon BankHeistBundlePack `BP_SecurityCamera` | 1 |
| Alarme | sonnerie : StorePropsCollection `SM_FireAlarm1` ou `2` (d'après le nom : non vérifié) ; boîtier de ligne gris à antenne : **manque**, notre kit (0,5 h) ; son : ligne J2-3 | 1 |
| Bouton d'alarme (sous le comptoir) | ModularBank `SM_fire_ex_button` (couleur non vérifiée) ; sinon un bouton rouge de notre kit | 0,5 |
| Arrière-boutique | porte : `Content/Interieurs` `SM_Int_Battant_Plein_110` ; StorePropsCollection `OfficeFurniture` : `SM_OfficeTable`, `SM_OfficeChair`, `SM_Locker` ; ModularBank `SM_File_Cabinet`, `SM_Monitor` (écran des caméras), `SM_shelves` | 2 |
| Sortie de secours | notre kit : `SM_FAC_RDC_Service_Etroite`, `SM_FAC_Porte_Acier` (2 vantaux) ; StorePropsCollection `SM_ExitSign1` ; extincteur ModularBank `SM_fire_ex` | 1 |
| Décor chic (seulement s'il est presque gratuit) | ModularBank : `SM_Rope_Border` et `SM_Rope_Border_Post` (cordon), `SM_Plant1`, `SM_Vase1`, `SM_Painting1` ; StorePropsCollection `SM_Mirror` | 0,5 |
| Style dessin animé, collisions, images/s au lanceur, photos | toutes les matières des packs remplacées par des matières simples, comme les bijoux (`M_Bijou_*`) | 4 |
| **Total** | | **26 h** |

La coque seule (façade, porte, rideau, sol, murs, plafond, éclairage, arrière-boutique, sortie de secours) fait 14,5 h. Le lot 08 comptait 10 h pour les deux coques, supérette comprise : **à revoir**.
Note du choix 2 refait avec ce détail : **15/20** (13/20 estimé avant). Pourquoi : tout existe sauf le lustre ; le marbre, l'or et les moulures de ModularBank suivent son image. Le risque : six packs de styles différents ; l'avant-dernière ligne du tableau sert à les accorder.

### Ce qui manque vraiment

**Aucun manque bloquant** : la boutique se monte avec ce qui est là. Les petites pièces (enseigne, boîtier de ligne, liseré de vitrine, pastille du coffre) sont faites par notre kit, comptées plus haut. Les sons du carillon et de l'alarme sont les lignes J2-3 et J2-4 (décidé le 16/11).
Le seul manque visible de son image est le **lustre de cristal** (décor, non bloquant). Trois choix :
1. ModularBank `SM_Lamp_Large`, si c'est bien un lustre (**non vérifié**) — 0 € — **9/20** ;
2. « Chandeliers 1 » (Deco Viz), [lien](https://www.fab.com/listings/79ae599e-8a12-448f-86e0-66b1932c5ea3) — 27,20 € — **10/20** (trop réaliste pour le dessin animé) ;
3. le faire nous-mêmes dans Blender (verre et or, style dessin animé, 2 h) — 0 € — **14/20**.

Ce que vous devez faire : répondre à deux questions, dans le chat ou dans `TASKS/ASSETS-A-FOURNIR.md` : « J1-1 : voie mixte et Mixamo, oui ou non » ; « J2-2 : choix 2 détaillé à 0 €, oui ou non, et lustre 1, 2 ou 3 ».
