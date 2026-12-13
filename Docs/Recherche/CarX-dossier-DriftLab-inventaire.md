# Le dossier `DriftLab_Donnees_CarX` : ce qui sert au projet (QG, 22/10/2026)

> Demandé par Ahrmad le 22/10 : « analyse l'ensemble des données de ce dossier qui peuvent aider le projet et Claude Code ».
> Dossier lu sur son PC : `C:\Users\Ahramd\Desktop\DriftLab_Donnees_CarX\` (4,9 Go, 18 739 fichiers : 13 902 JSON, 2 994 images, 1 336 sons, 328 modèles 3D, 169 tableaux, 8 documents). Constitué le 20/10 par une analyse en lecture seule de CarX Street 1.15.1 (PC) ; complété le 21/10.
> Le dossier `Fable_Conduite_OpenWorld` (fiche 10) est un **résumé** de celui-ci, traduit dans le format de nos tableaux. Celui-ci est la **source brute** : on y revient quand un chiffre de Fable fait douter.

## 1. En bref

1. **Les formules de la physique de CarX sont déjà là.** Le cœur de simulation (`NativeCarX.dll`, 224 fonctions) a été lu de bout en bout : pneus (formule de Pacejka avec ses coefficients), les 7 modes d'aide à la direction avec leurs 137 réglages (dont la colonne **Clavier**), turbo, boîte, différentiels, surfaces. Il n'y a **rien à aller chercher** dans `global-metadata.dat` pour la conduite.
2. **Ce qui manque est de la « colle »** (comment le jeu combine les réglages, le score, l'IA) et l'auteur du dossier écrit lui-même que ces points **se règlent à l'essai**. C'est exactement notre méthode.
3. **Quatre trésors pour POINT CHAUD** : les réglages de direction au clavier ; les 126 voitures à l'échelle 1:1 avec roues, portes, capot et coffre séparés ; **2 voitures de police** (Mustang S650, BMW M4 G82) ; et les règles du mode **police contre pilotes** de CarX (Battle Royale), qui est notre jeu en miniature.
4. **Beaucoup de choses ne servent pas** (courses, clubs, économie, 12 382 kits de carrosserie) : on ne les regarde pas.

## 2. Ce qu'il y a dedans

| Dossier | Contenu | Pour nous |
| --- | --- | --- |
| `A_Inspiration_DriftLab/` | 6 documents : le système de voiture expliqué, un guide Unreal 5.8, le rapport d'analyse complet (222 Ko, méthode et preuves), les modes de jeu, ce qui manque, la reconstruction des sons moteur | **À lire d'abord** : `01` (15 min) et `05` (10 min) |
| `B_Reference_CarX/Physique_conduite/` | Aides à la direction (`steering_assistants_table.md`), pneus par type, 7 surfaces, commandes clavier et manette, nitro, usure, score de dérapage | **Conduite (T02x)**, surfaces (T02j) |
| `B_Reference_CarX/Voitures/` | 126 dossiers (modèle `model.glb`, kits, son moteur, `fiche.json`) + tableaux : `chaos_vehicle_reference.csv` (réglages traduits pour le véhicule Chaos d'Unreal), `courbes_couple.csv`, `builds_reglages.csv` (704 configurations), `modeles_3d_resume.csv` | **Voitures des joueurs**, police, circulation |
| `B_Reference_CarX/Cameras/` | 7 vues de course, points de caméra par voiture (1 261) | Caméra libre, T02j |
| `B_Reference_CarX/Sons/` | 123 montées en régime, 47 autres sons, 13 sons de dérapage, réglages FMOD (régime, charge) | Son (T02f, T02i) |
| `B_Reference_CarX/Effets/` | Flammes d'échappement, fumée des pneus (réglages des particules, textures) | Turbo, dérapage |
| `B_Reference_CarX/Gameplay/` | Battle Royale police contre pilotes, profils de l'IA, 1 341 courses, clubs, économie | **Police** (règles), IA de circulation (TM2) ; le reste non |
| `B_Reference_CarX/Personnalisation/`, `Couleurs/` | 413 jantes, 2 644 vinyles, plaques, néons, 12 382 kits (1,8 Go), teintes d'origine | Boutique de skins (version 1) ; pas maintenant |
| `B_Reference_CarX/Donnees_brutes_jeu/` | Les 13 715 fichiers de configuration du jeu | Déjà digérés dans les tableaux ; ne pas relire |

## 3. Ce qui sert, tâche par tâche

### T02x : la conduite (session conduite d'Ahrmad)

| Donnée | Fichier | Ce qu'on en fait |
| --- | --- | --- |
| **Aide à la direction, colonne Clavier** : fenêtre de braquage, stabilisation (`SteerStabK` 0,17, `SteerStab_w1` 1,5, `SteerStabK_range` 10), vitesse de transfert (`SteerTransferSpeedK1` 1,3, `K2` 0,42), limite de glisse avant 150 %, `ArcadeTurn` 1 | `Physique_conduite/direction_aides/steering_assistants_table.md` | C'est **la source** de notre `HotPointAideDirection` et des colonnes `fenetre_*`, `stabilite_*`, `rotation_max_*` de `Data/ConduitePoursuite.csv`. Vérifier que nos valeurs de départ sont bien celles de la colonne **Keyboard**, pas Gamepad |
| **Pneus** : Pacejka « Sport » (`a0` 1,73, `b0` 1,62, adhérence asphalte 1,0, gravier 0,8, herbe 0,6, sable 0,6, terre 0,7, neige 0,25) | `pneus_par_type.csv`, paramètres `Pacejka_*` | Courbe d'adhérence latérale du pneu (montée, pic, légère baisse) : à dessiner dans `LateralSlipGraph` des roues Chaos quand on fera « les pneus de CarX » (fiche T02x, reste à faire) |
| **Turbo** : consigne proportionnelle à la puissance, retard 0,6/s en montée et 0,4/s en descente, plage 1 125 – 3 150 – 5 400 tr/min ; nitro = couple × 1,2, régime limite × 1,13, embrayage × 1,4 ; **nitro de police** = couple × 2, régime × 0,5, embrayage × 5 | rapport §15 ; `nitro_carburant_usure_collisions.json` ; `Gameplay/battle_royale_police.json` | Notre turbo pousse par une force (+30 % de vitesse). La règle de CarX est un **couple en plus** : à essayer si la poussée paraît « artificielle » |
| **Boîte** : automatique qui choisit le rapport de puissance maximale ; coup de gaz au rétrogradage ; **débrayage au frein à main** | rapport §16 | Le débrayage au frein à main est la colonne `frein_main_debraye` (à 0 pour l'instant) |
| **Commandes clavier de CarX** | `conduite/commandes/commandes.csv` | Comparer avec nos touches (Z Q S D, Espace, Maj, 1 et 2) |
| **Pas de « mode dérapage » scripté** : le dérapage naît du pneu, des aides et de la boîte | rapport §12 | Confirme la règle du QG : pas d'aide qui tient l'angle à la place du joueur |

### Les voitures des joueurs (décision du 22/10 : celles de CarX)

- `Voitures/<id>/model.glb` : modèle à l'échelle 1:1 (longueur à ±3 % du constructeur), textures et teinte d'origine, **roues sur pivots**, habitacle, freins. Importable dans Unreal 5.8 tel quel.
- **Portes, capot, coffre : séparés.** Les emplacements de kit sont `Doors`, `Bonnet`, `Trunk`, `BumperFront`, `BumperRear`, `Spoiler`, `Exhaust`, `Mirrors`, `Roof`, `Skirts`, `LightsFront`, `LightsRear`, `Chassis`, `Engine`, `Cage` (`kits.csv`). C'est ce qu'il faut pour les portes et les dégâts par pièce du pack Drivable Cars.
- `chaos_vehicle_reference.csv` : **ne pas l'utiliser** (constat de Fable, `00_LISEZ-MOI.md`) : ce vieux tableau contient des erreurs (pneus ajoutés au lieu de remplacés, boîte de base mélangée au pont, coefficient moteur oublié). La ligne à poser sur une coque du pack est celle de **`Fable_Conduite_OpenWorld\donnees\voitures_carx_physique.csv`** (212 configurations, masse, centre de gravité, couple, rapports, pont, roues, braquage, ressorts, freins ; contrôlée contre le wiki de CarX par `validation_carx_wiki.csv`).
- `builds_reglages.csv` : 704 configurations, dont `<id>_build_traffic_N` (les **adversaires IA** des courses de CarX, pas la circulation civile) et `_battle_royal_cp_0` (police). Notre circulation (TM2) utilise les 9 voitures civiles du pack Drivable Cars.
- `modeles_3d_resume.csv` : dimensions, nombre de triangles (59 000 à 90 000 par voiture : lourd pour 15 joueurs + circulation, à mesurer en T11).
- **Ordre** (fiche 10 de Fable, confirmé) : une seule voiture d'abord, sur une coque du pack, essai du créateur, puis les autres par script.

### La police

- **2 voitures de police prêtes** : `Voitures/mustang650_police/` et `bmwm4g82_police/` (modèle avec gyrophares, 23 autocollants, `version_police.json`), plus `Personnalisation/vinyles/planche_vinyles_police.png` et 32 vinyles « mode poursuite ». Rappel de `GAME_DESIGN.md` §13 : décoration **inventée**, aucun marquage officiel réel : à vérifier sur ces autocollants.
- **Le mode police contre pilotes de CarX** (`Gameplay/battle_royale_police.json`, résumé dans `04_Modes_de_jeu_et_regles.md` §3.10) : 3 policiers contre 3 pilotes ; la police voit les pilotes à **350 m** ; un pilote à moins de 20 m d'un policier et à moins de 20 km/h prend 10 dégâts par seconde (**c'est leur « arrestation »**) ; **herse** : 3 par voiture, dure 20 s ; **boost de police** : 3 utilisations, 3 s, recharge 10 s ; **réparation** : 1 utilisation ; bombe EMP des pilotes : police neutralisée 3 s ; dégâts entre joueurs × 2 ; stations-service : 30 points de vie toutes les 60 s ; **courbes dégâts et étourdissement selon la vitesse du choc** (jusqu'à 30 de dégâts et 7 s d'étourdissement).
- Pour nous : `GAME_DESIGN.md` §6 prévoit déjà la herse en version 1 (2 par voiture, 20 s : CarX dit 3 et 20 s). Les courbes de dégâts selon la vitesse du choc sont un bon point de départ pour **T02h** (« moteur cassé »). L'étourdissement après un choc, le boost de police et la réparation à la station sont des idées pour « À décider ».

### La circulation et l'IA (TM2, plus tard la police en voiture)

- `Gameplay/ia_profils.csv` : profils de rattrapage de l'IA (facteurs d'accélération, distance cible, agressivité en virage, adhérence de l'IA), 6 paliers de progression. Le trafic de CarX est « un modèle simplifié en un passage » (rapport §13) : léger, c'est ce qu'il nous faut pour 15 joueurs.
- Les configurations `_traffic_N` de `builds_reglages.csv` : les adversaires IA de CarX (réglages bridés par palier) ; utiles pour la **police en voiture** (§16 de `GAME_DESIGN.md`, plus tard), pas pour la circulation civile (voitures du pack).

### La caméra (caméra libre, T02j)

- 7 vues de course, **FOV de base 45°** ; poursuite proche à **3,55 m** du pare-chocs, qui vise 1,7 m devant ; FOV +12° à 250 km/h, jusqu'à +19° selon l'accélération, **+20° pendant la nitro** ; horizon stabilisé ; tremblement Perlin (amplitude 0,5 au ralenti, 1 en course, ×6 en nitro) ; **secousse aux chocs : amplitude 5, fréquence 10**.
- Notre caméra libre (17/20) et le +8° du turbo sont dans cet esprit. Les chiffres de secousse servent à T02j.

### Le son (T02f, T02i)

- Paramètres FMOD du moteur : `RPM`, `Load` (accélérateur), distance, `Turbo`, vue caméra ; exemple de courbe de niveau (−35 dB à 1 500 tr/min → −20 dB à 7 000, −11 dB pied levé). Sons de dérapage pilotés par glissement, dérive, charge, vitesse, essieu, route mouillée.
- Les fichiers `.wav` sont **des sons du jeu** : on lit leurs réglages, on ne les copie pas dans le projet (voir §5).
- **Fable, `07_Son_moteur.md` (22/10)** : le plan du son moteur de POINT CHAUD (réglages par voiture dans un nouveau `Data/SonsVehicules.csv` : gabarit passe-bas, creux de régime, bosse de présence, écart de charge, pas du rupteur, régime limite, pression turbo, volumes turbine / soupape / nitro / transmission, style de retour de flamme). **Décision du 22/10 : le jeu suit le moteur de chaque voiture** ; `donnees/turbo_carx.csv` dit pour les 126 voitures si elle a un turbo (62 en ont, dont la R8 et la Mustang S650 ; la Civic Type R 2020 non) et sa pression, `turbo_carx_arbitrage.csv` en est la preuve voiture par voiture. À lire en T02i (sons) ; en T02x, seul le son du pack reste.

### Ce qui ne sert pas maintenant

Courses, clubs, quêtes, drag, économie, duels, classements ; 12 382 kits de carrosserie (1,8 Go) ; 413 jantes ; vinyles et néons ; le mode photo et les 33 vues d'atelier ; les 13 715 JSON bruts. À garder pour la boutique de la version 1, sans plus.

## 4. La question de `global-metadata.dat`

L'auteur du dossier l'écrit en toutes lettres (`05_Ce_qui_manque_pour_reproduire.md` §3) : « ce code est chiffré et n'a pas été lu : je ne contourne pas cette protection ». Ce qui y reste est de la colle : l'ordre de combinaison des pièces de tuning, la zone morte des commandes, l'addition du score, l'IA. Pour chaque point, il donne la parade : **régler à l'essai**.

Avis du QG : **on laisse ce fichier**. Trois raisons.
1. La physique est déjà décodée depuis la bibliothèque native : les formules et les coefficients sont dans le dossier.
2. Ce qui manque ne se transpose pas tel quel dans Unreal de toute façon ; notre méthode (un changement par essai, ta note) le règle.
3. Lire ce fichier demande de contourner une protection du jeu ; je n'aide pas à le faire, et le temps passé là retarderait l'essai de la base T02x, qui n'a toujours pas eu lieu.

La ligne « métadonnées IL2CPP » ajoutée hier dans `ARCHITECTURE.md` §9 est retirée.

## 5. Règle d'usage (rappel de `ARCHITECTURE.md` §9)

- **Chiffres, courbes, principes** : repris librement, source notée dans `Docs/Licences/LISTE.md`.
- **Modèles 3D et sons de CarX** : ce sont des fichiers du jeu. Le créateur a décidé (21 et 22/10) que **les modèles de voitures entrent dans le projet** comme voitures des joueurs ; c'est sa décision et sa responsabilité (le juridique est son affaire, 18/10). Les sons restent des références (réglages lus, fichiers non copiés), sauf décision contraire du créateur.
- **Aucune ligne de code transcrite**, nos noms en français.

## 6. Pour Claude Code (session conduite), dans l'ordre

Le dossier `Fable_Conduite_OpenWorld` (10 documents, 28 tableaux) est le **plan de travail** ; ce document ne fait que le ranger dans nos règles. Lire d'abord `00_LISEZ-MOI.md` (5 constats), puis `10_Toutes_les_voitures_CarX.md` §4 (ordre), puis les documents de l'étape en cours. Chaque document donne : ce que fait CarX, notre version, où ça se branche (en-têtes 5.8 cités), l'essai qui le vérifie, et les réglages à toucher si l'écart est grand (« un seul réglage à la fois »).

Déjà fait en T02x (ne pas refaire) : le repli « sol sans matériau = asphalte 5,0 » (`03` §3.3 point 4), la fenêtre de braquage de CarX (`02` §2.4, préréglage NORMAL, version 2 / F8), le turbo de Maj gauche (`GAME_DESIGN.md` §6), les rapports sur 1 et 2, le serveur qui décide. Les classes existantes (`UHotPointMouvementPoursuite`, `FHotPointSimulationPoursuite`, `HotPointAideDirection`, `UHotPointTurbo`) sont celles que Fable appelle `UHotPointMouvementCarX` / `UHotPointSimulationCarX` : **on continue dedans, on n'en crée pas de deuxièmes**.

1. **Avant l'essai du créateur** (petit) : la caméra libre 17/20 sur les voitures du pack, par un modificateur de caméra C++ sans toucher aux Blueprints du pack (`06` §3.2 ; champ 72° → 80° à 150 km/h, plafond 86°, +8° du turbo gardé) ; (`Data/ConduitePoursuite.csv` reprend déjà la colonne **Keyboard** de CarX : 21,6 km/h, 1,2 × pic, 0,17 / 0,07, 1,5 rad/s, 10°, 1,3 / 0,42 ; vérifié par le QG le 22/10) ; préparer l'A/B de la coupure au passage de rapport (0,12 s / 0,3 s, une touche, `07` §2.3). Le pack a l'ABS et l'antipatinage **éteints** sur ses 4 roues et un frein à main de 7 000 N·m : ne pas allumer l'ABS arrière pendant le frein à main (`02` §2.7, sinon il ne bloque plus les roues).
2. **Essai du créateur sur la berline du pack** (`Tools\Essayer_pack_voitures.bat`, F8 versions 1 et 2, turbo Maj gauche) : note en 3 morceaux. C'est la référence de départ.
3. **Une voiture de CarX à propulsion** sur une coque du pack, dans l'ordre de `01` §3.3, chaque étape vérifiée par les mesures automatiques de `01` §4.2 (affaissement, fréquence de caisse, couple au banc, vitesse de pointe, 0-100, 100-0, virage à 50 m, glisse au frein à main) contre les colonnes de `voitures_carx_physique.csv` :
   1. masse, centre de gravité, inertie, aéro (`01` §2.2, 2.3, 2.15) ;
   2. moteur sans turbo, boîte, rendement (§2.4, 2.7, 2.8) ; mesurer vitesse de pointe et 0-100 ;
   3. **correction d'inertie du moteur** (§2.9 : sans elle, Chaos fait un 0-100 trop rapide de 16 %) ; re-mesurer ;
   4. turbo mécanique et limiteur (§2.5, 2.6) ;
   5. pneus (§2.14 : `FrictionForceMultiplier` = μ / 5,0, `LateralSlipGraph` depuis `pneus_carx_glisse.csv`, `SideSlipModifier` 0,72 arrière / 0,94 avant), puis suspensions (§2.13 : **`SpringRate` = N/m ÷ 100**, ζ, barres) ; mesurer le virage ;
   6. différentiel et frein à main (§2.10, 2.11 ; débrayé, boîte figée, antipatinage coupé : `02` §2.8) → **essai du créateur**.
   Pièges de Chaos (`00` constat 4) : pas de turbo, d'embrayage, d'autobloquant ni de roulement ; `SpringRate` ÷ 100 ; deux modes de suspension (`p.Vehicle.DisableConstraintSuspension`).
4. **Les aides, une par essai du créateur** (`02`) : antipatinage en virage (ellipse d'adhérence, §2.6), glisse voulue (fondu 8° → 16°), préréglages `DEBUTANT` / `NORMAL` / `EXPERT` / `DERAPAGE` de `aides_direction.csv` dans `Data/AidesConduite.csv` (A/B par une touche, jamais de menu). Au plus 3 aides sur la rotation (`CLAUDE.md`). Si l'écart est grand : tableau `02` §4.3.
5. **Toutes les voitures par script** depuis `voitures_carx_physique.csv` (mêmes clés `Name`), puis **contrôle automatique** de chacune (0-100, vitesse de pointe, 100-0) contre `validation_carx_wiki.csv` ; marquer celles à plus de 5 % ; commencer par les 46 dont le 0-100 est déjà hors tolérance (`10` §1). Skyline 2000GT-X : son d'un 6 cylindres en ligne voisin.
6. **Plus tard, par les fiches concernées** : sols de Paris (`03`, fiche T02j avec la session carte), son moteur (`07`, fiche T02i), dégâts et chocs (`08` §2.5, `ia_police_courbes_choc.csv`, fiche T02h), circulation (`08` §2.1, fiche TM2). Score de dérapage (`05`), police au volant (`08` §2.4) et modes (`09`) attendent une décision (`GAME_DESIGN.md` §16).

Rappels : `global-metadata.dat` ne se lit pas ; aucun nom de classe CarX ni ligne de code transcrite ; les modèles entrent par décision du créateur, les sons de CarX restent des références ; chaque chiffre repris cite sa colonne et son document.

## 7. Décisions que le créateur doit encore prendre (relevées par Fable, `00_LISEZ-MOI.md`)

Tant qu'il n'a pas répondu, Claude Code garde la valeur « par défaut » et le note dans la fiche.

| Question | Par défaut |
| --- | --- |
| Coupure de couple au passage de vitesse : 0,12 s (CarX) ou 0,3 s (plus lisible) | Essai A/B pendant l'essai de la berline, le créateur choisit |
| Conflits de touches (Maj gauche = turbo et sprint à pied ; Ctrl) | Turbo sur Maj gauche en voiture seulement ; à pied, Maj = sprint |
| Police en voiture (IA sur rails) | Après J2 (`GAME_DESIGN.md` §16) |
| Courses de rue entre joueurs (`09`), score de dérapage (`05`), « Coup de filet » | Pas au prototype ; relus après l'ARRÊT J2 (`GAME_DESIGN.md` §16) |
| Police du Battle Royale qui freine le pilote (10 dégâts/s à moins de 20 m et 20 km/h) | Chiffres de départ pour T02h, à essayer en J2 |

