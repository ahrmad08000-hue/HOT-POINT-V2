# Briefs des sessions de système (06/11/2026)

> Écrit par la session d'origine (« Nouvelle map de jeu ») d'après `TASKS/JEU-COMPLET.md` (plan du 06/11) et `TASKS/_CYCLE_COMPLET.md` (règle du créateur). Chaque session de système lit **la partie commune** puis **sa section**. Toute modification de ce fichier passe par la session d'origine.

## Partie commune (pour toutes les sessions)

### Parler peu (règle du créateur, 07/11 au soir)

« Parler uniquement quand c'est nécessaire, ou en mots-clés, pour économiser les tokens. » Messages au créateur et entre sessions : seulement un résultat, un problème ou une décision, en une à trois lignes ou en mots-clés ; aucun récit du travail ; le détail dans la fiche et le journal. Pas de message « rien à faire de mon côté ».

### Décider soi-même (règle du créateur, 07/11 après-midi : remplace « poser les questions au créateur »)

« À l'avenir, pour toute question, prendre les meilleures décisions et imaginer les meilleures solutions aux problèmes de façon révolutionnaire, de façon innovante, à ce que les joueurs aient envie de jouer, qui soit apprécié ; prendre des exemples des vrais jeux existants, des jeux de voleurs, des jeux de tir ; on connaît énormément sur le projet, on peut prendre des choix et des décisions cohérents avec ce qui existe déjà. Je te laisse gérer tout ça. Sauf pour des questions très importantes, tu peux me demander. »

- **Vous tranchez vous-mêmes** vos questions de jeu : chiffres, règles, ordre des lots, choix A/B/C que vous auriez posés au créateur. Méthode : de vrais jeux appréciés comme repères (vol et braquage : *Payday 2*, *GTA Online*, *Hitman*, *Thief* ; zones dangereuses et butin : *The Division* « Dark Zone », *Escape from Tarkov*, *Rust*, *DayZ* ; police et poursuites : *Need for Speed Most Wanted*, *Watch Dogs 2* ; tir : *Counter-Strike*, *Valorant*, *Battlefield*), ce que le projet a déjà décidé (`GAME_DESIGN.md`, vos fiches), et ce qui donnera **envie de jouer** (innovant, lisible, juste pour les deux camps).
- **Dans votre fiche** : la décision, la raison en une phrase, le jeu de référence. Si d'autres sessions sont touchées : prévenez-les, et la coordinatrice tranche entre sessions.
- **On ne demande au créateur que les questions très importantes** : ses garde-fous (`AGENTS.md` §7 : argent, achats, comptes, dépôt public, secrets, fichiers non suivis par Git), ce qui change l'identité du jeu (camps, 14 joueurs, boucle principale, vente), ce qui défait une de ses décisions écrites, et ses essais de sensation (note sur 20). En cas de doute : demandez à la coordinatrice, pas au créateur.
- **Le créateur est informé** : en fin de travail, une ligne par décision prise (« j'ai choisi X, comme dans *tel jeu* »). Les choix qui changent une règle centrale sont écrits dans `GAME_DESIGN.md` et harmonisés dans les fiches.
- Vos questions déjà posées et sans réponse : tranchez-les vous-mêmes avec cette méthode, puis dites-le au créateur.

### Nouveautés du 08/11 (à lire en premier)

**Cinq nouveaux packs, copiés dans `Content/`** (hors Git, comme ceux du 07/11 ; Ibrahim les copie à la main ; source `D:\Hot Point\Assette\DEMANDE\suite demande`). Catalogue de chaque pack (noms exacts, usages) : `Saved/Claude/Ressources/Packs_0811/<dossier>.md`. Mêmes règles des assets du créateur (ni `.rar`, ni provenance, ni texte de pack, ni lien suivi).

| Dossier dans `Content/` | Ce qu'il y a | Sessions |
|---|---|---|
| `Crime_Scenes` (1,5 Go, UE 4.26, tout statique) | ruban de police (`SM_Police_Line_*`), barrière en bois, sacs mortuaires (`SM_Bodybag_1-8`), corps habillés (`SM_Corpse_in_Clothes_1-6`, PEGI 18), douilles par calibre (`SM_Cartridge_Case_*`), cônes et plaquettes de preuve numérotées, repères, règles, boîtes et sachets de scellés (`SM_Evidence_Box_*`, `SM_Evidence_Package_*`), 133 décalques de craie (`M_Chalk_*`) | commerces (scène de crime S9), commissariat (scellés, pièces saisies), piste (indices, douilles), arrestation, casse-objets (barrière) |
| `IRAP` (30 Mo, squelette UE4 : recibler sur Manny avec l'IK Retargeter, `IKRig/Source/IKRig/Public/Retargeter/IKRetargeter.h`) | 19 animations sur le ventre et sur le dos, avec copies `_RM` (mouvement racine) : K.O. (`*_Knocked`), à terre (`*_Injured_Idle`), ramper (`*_Crawl_*`), se relever (`*_Revive`), relever un allié (`Revive_Normal`, `Revive_Injection` = dose de relevage), se soigner (`SelfHeal`, `SelfHeal2`) ; **aucune mort** | arrestation, personnages-joueurs, pnj-civils |
| `Crash_and_Smash-Designed` (432 Mo, Cue faits) | chocs par matière : verre, bois, métal, plastique, pierre (50 variantes chacune) ; effondrements (100) | casse-objets (son par matière), voitures-3d |
| `Interact_Sound_Effects` (306 Mo, 700 Cue) | placards, tiroirs, portes, clés, papier, téléphone, radio, ordinateur, chaises, vaisselle, outils… | fouille, distributeurs, commerces, banque, commissariat, interieurs |
| `YI_Luggage` (327 Mo, UE 5.1) | 2 sacs à dos, 2 sacs de sport (duffle), 1 sac à main ; fermés et ouverts, statiques, squelettiques et Blueprint ; matières propre et abîmée ; sons de fermeture éclair, particules | argent-sac (sac de butin), pnj-civils (sac à main volable), personnages-joueurs (sac porté) |

**Tours d'Unreal en libre-service (08/11 soir)** : la file est dans les notes partagées, `FILE-UNREAL.md`. Tu prends ton tour quand la ligne au-dessus de la tienne dit « fini » et que `lancer_unreal.py` accepte ; tu écris « en cours HH:MM », puis « fini HH:MM » et une ligne de résultat ; au plus ~20 min par tour ; nouveau tour : ajoute ta ligne en bas. Plus besoin d'attendre un message de la coordinatrice (la messagerie est limitée à 10 messages par message du créateur).

Traces sans gravité (avertissement au chargement, à vider au premier enregistrement) : certaines matières de `Crime_Scenes` pointent vers une texture absente (`Morgue_Remastered`) ; `IRAP/Map/SampleMap` et `YI_Luggage/Blueprints/Master/BP_AreaRectLight` pointent vers des fichiers absents (ne pas ouvrir la carte). Mise à jour en 5.8 à l'enregistrement, pendant un tour d'Unreal. Avant toute nouvelle demande d'assets, regardez ces packs.

### Nouveautés du 07/11 (à lire en premier)

**1. Cinq nouveaux packs, déjà copiés dans `Content/`** (hors Git comme les autres packs ; Ibrahim les copie à la main). Le créateur les a déposés dans `D:\Hot Point\Assette\DEMANDE` ; d'autres arrivent le 08/11.

| Dossier dans `Content/` | Ce qu'il y a | Sessions |
|---|---|---|
| `ModularBank` (1,8 Go) | la banque entière : façade et toit (`SM_Ext_*`), hall, guichets (`SM_Large_Table1/2`, `SM_Lobby_Railing`, `SM_Rope_Border`), porte de coffre (`SM_Safe_Doors`, `SM_Safe_Frame`), coffres individuels (`SM_Vault_Box`), lingots (`SM_Gold_Bar`, `SM_Gold_Box1/2`, `SM_Gold_Cart`), liasses (`SM_Money`, `SM_Money_Pack1/2`), distributeur (`SM_Atm`), bureaux, toilettes, tableaux (`SM_Painting1-5`) ; une carte de démonstration dans `Level` | banque, argent-sac, distributeurs, interieurs, fouille |
| `StorePropsCollection` (2 Go) | supérette complète : rayons (`SM_Shelving1-8`), frigos (`SM_StoreFreezer1/2`, `SM_Refrigerator1-3`), caisse (`SM_CashRegister`), comptoirs (`SM_Counter_2-5`), vitrines (`SM_Display1`, `SM_CounterFreezer`), environ 120 produits (pain, baguette, boissons, cigarettes, barres…), réserve, bureau, caméras (`SM_CCTV`), sacs (`SM_Bag1/2`, `SM_PaperBag`, `SM_Backpack`), boîte à outils, glacière | commerces, interieurs, fouille, pnj-civils |
| `Vendors_And_Customers` (67 Mo) | environ 300 animations de caissier, barman, serveur, cuisinier et clients : mains en l'air, se cacher, servir, encaisser, parler, montrer, saluer, manger, boire, s'asseoir ; comptoir de caisse, tabourets, tables, pizza, burger. **Squelette du mannequin UE4** : à recibler sur Manny (outil de reciblage d'Unreal 5, méthode à vérifier dans les en-têtes 5.8 avant d'agir) | commerces, pnj-civils, ia-du-jeu |
| `ATM_Cashmachines` (113 Mo) | distributeurs sur pied (`SM_ATM_machine_01/02`, 5 couleurs), dans une façade (`SM_ATM_window_01-04`), terminaux (`SM_Terminal_01/02`) | distributeurs |
| `BankHeistBundlePack` (48 Mo) | porte de chambre forte (`SM_VaultDoor`, `BP_VaultDoor`), alarme (`BP_Alarm`), caméra de surveillance (`BP_SecurityCamera`), liasses (`BP_Cash`), chariot, gaz | banque, piste |

Les packs viennent d'Unreal 4.18 à 5.4 : Unreal 5.8 les ouvre (mise à jour à l'enregistrement, pendant un tour d'Unreal). Les packs d'hier non encore exploités restent dans `D:\Hot Point\Assette` (inventaire : `Saved/Claude/Ressources/ASSETTE-inventaire.md`) : `MyProject2` (9 véhicules de ville dont un fourgon, feux, rampe lumineuse, couches de salissure `MLI_*`), `Exemples/GameAnimationSample` (animations de déplacement, accroupi, franchissement d'obstacles : utile pour « accroupi, ramper, grimper » ci-dessous), `Vehicles_Vol1`. Les packs qui contiennent des programmes (`Narrative…`, `NeoStack…`, `Ultimate…`) : le créateur les installe lui-même.

**Ressources fournies par le créateur** : elles peuvent être ouvertes, examinées, inventoriées, documentées, testées et intégrées selon les besoins du jeu. Les achats, locations, abonnements, téléchargements payants et création de comptes restent soumis à l'accord écrit du créateur.

**2. Les règles du QG du 07/11 sont dans la branche** (fusion `d7c74dae`, 12 commits de `main`) : relisez dans `GAME_DESIGN.md` ce qui vous touche.
- §3 : **s'accroupir, ramper, grimper** (les policiers IA ne grimpent pas).
- §4 : **discret ou bruyant** (petit lieu crocheté : aucun signalement ; gros lieu : alarme silencieuse, 20 s si crocheté) ; **dispositifs de surveillance** neutralisables (voisin, caméra, alarme, garde, coffre à balise ; `Data/Dispositifs.csv` à créer) ; **menacer l'employé** (8 m, 6 s, clé ou code) ; **la pharmacie, lieu de soins** (nouveau type de lieu, 3 pharmacies) ; **ce qu'on porte** : l'argent, ce sont des **billets**, le sac a **6 emplacements**, **plus de poches**, argent **sans plafond** mais « sale » (plancher de chaleur) ; **dépôt direct au QG** depuis plusieurs points si on n'est pas traqué.
- §5 : délit discret sans signalement ; palier 3 = zone de 100 m toutes les 10 s.
- §6 : **armure** (police +100 ; bandit +30/+50/+70), **soins** (pansement, autoinjecteur, trousse, dose de relevage), munitions (chargeur 12 + 24), touches 1, 2, R, **pas de tir en voiture**, **carte touche M**, **se cacher** (arbre, buisson, conteneur, benne), récompenses visibles, protection du débutant (niveau 3), **jamais d'anti-triche au niveau noyau**.
- §16 : butin chaud et blanchiment, deux carrières (Planque et Commissariat), renforts de police, commissariat, receleur et cote du jour, relais de dépôt tournants.
- Propositions à valider par le créateur : `Docs/Propositions/` (dispositifs, objets du jeu, niveaux et compétences, relais et cachettes) ; analyse `Docs/Recherche/ROB-RUN-analyse.md`.
- **Quand une règle du QG du 07/11 contredit votre fiche, la règle la plus récente gagne** : mettez d'abord votre fiche d'accord (CLAUDE.md, « Priorité »). Exemple : argent-sac (plus de poches, 6 emplacements, argent sans plafond).
- **Tranché par le créateur le 07/11 (« Vrai criminel gagne »)** : un employé (caissier, pharmacien, gérant) est un civil comme les autres : il peut être frappé, blessé ou tué. **Menacer un employé est un braquage, donc une violence** : même chaleur que `BRAQUAGE_GERANT` (et non « +2 sans signalement »), signalée si un témoin la voit ; l'employé tenu en joue n'appuie pas sur l'alarme ; blessé ou tué avant les 6 s, il ne donne ni clé ni code (hypothèse). Détail : `GAME_DESIGN.md` §4, « Menacer l'employé ».

**2 bis. Demandes d'assets pour aller plus loin (créateur, 07/11 au soir)** : « si ils ont besoin des assets pour aller plus loin, le mettre dans le document, je le fournirai demain, comme par exemple sac à dos et les combats FPS, sauf si le système existe déjà dans les assets que j'ai donnés ». Avant demain matin : vérifiez d'abord `Content/`, `D:\Hot Point\Assette` (dont `DEMANDE`) et l'inventaire `Saved/Claude/Ressources/ASSETTE-inventaire.md` ; puis ajoutez ce qui manque à `DEMANDES-ASSETS.txt` (bureau), dans votre partie, une ligne par objet ou système, avec 3 propositions (nom exact, site, prix, licence) ou le gros pack. Sac à dos porté : déjà `SK_Backpack` et `SK_Back_Bag` (Soldier_03), à juger d'abord. Combat (tir, rechargement, coups, réactions, morts) : rien de complet dans les packs fournis (armes sans animations de tir à la 3e personne).

**3. Tours d'Unreal** : demandez votre tour à la session d'origine, comme avant (plus de limite à un seul Unreal, décision du créateur 12/11).

### Ce que veut le créateur (06/11, mot pour mot)

- « Il manque, je pense, énormément de trucs comme banque, comme le poste de police, comme des distributeurs ; faut des PNJ qui gèrent des bars ou des bars-tabacs, afin qu'ils soient cambriolés ; il manque encore énormément de choses ; avec tout ce qu'on sait, créer le jeu complet avec une suite complète avec des mécanismes complets. »
- « La map n'est toujours pas celle que j'attends, il manque énormément de choses encore. Comme il n'y a pas de vrai magasin, on pourrait rentrer et voler ou acheter à manger des vrais ; il n'y a pas de vraie banque, des vrais bâtiments exploitables, ce sont juste des décors. »
- « Pour des tâches en particulier, créer des sous-sessions afin qu'il n'oublie rien et afin qu'ils se concentrent dans le développement de système ; on veut vraiment créer quelque chose de complet ; chaque élément doit avoir un cycle complet, il ne doit pas y avoir d'éléments manquants ou de remarques pour pouvoir le développer. »
- « Ne pas inventer les chiffres au hasard mais analyser les jeux appréciés par les joueurs, afin de prendre une décision. » ; « Trouver la bonne méthode avant ; on se renseigne ; pas d'essais à tâtons. »

### À lire d'abord

- `TASKS/_CYCLE_COMPLET.md` : le cycle de production complet (12 étapes par élément, aucun élément manquant, aucune remarque sans suite, chiffres sourcés, tests de serveur dédié et intégration complète).
- `TASKS/JEU-COMPLET.md` : §1 et §2 (ce qui existe, ce qui manque), §3 « Les lieux du jeu complet », §4 « Les PNJ qui travaillent », §5 « Les mécanismes complets », §6 « La suite complète » (sa « Méthode commune à tous les lots » et **ton lot**, nommé dans ta section), §7 décisions du plan, §8 « Méthodes techniques retenues ».
- `GAME_DESIGN.md` (règles), `STYLE.md` (visuel), `TASKS/TM3-fonctions-elements.md` (carte vivante, validée le 06/11), `TASKS/JEU-argent-sac-rangement.md` (argent, sac, rangement : décisions prises ou tranchées par toi depuis le 07/11), la fiche existante de ton système s'il y en a une.

### Ton travail maintenant (étapes 1 et 2 du cycle, sans Unreal)

1. **Étude** `TASKS/JEU-<système>.md` :
   - tableau comparatif des jeux appréciés par les joueurs (chiffres, sources URL, avis des joueurs : Steam, Reddit, forums, articles) ;
   - méthode technique éprouvée dans UE 5.8, vérifiée dans `C:\Program Files\Epic Games\UE_5.8\Engine\` (chemins des en-têtes cités).
   - Modèle de forme : `TASKS/JEU-argent-sac-rangement.md`. Les sources de la communauté sur GTA V sont permises comme repères  ; pas de juridique.
2. **Fiche** (nom dans ta section) :
   - forme de `TASKS/_MODELE_TACHE.md`, tableau de suivi de `_CYCLE_COMPLET.md` en tête ;
   - **tous** les éléments du système : la liste de départ de ta section, complétée ;
   - pour chaque élément : ce que font le bandit, la police et les PNJ ; ce que voit et entend chaque joueur ; ce qui se passe si ça rate ; ses chiffres (sourcés) ; sa place sur la carte ; ses liens (chaleur, recherché, arrestation et saisie, argent et sac, sauvegarde, recharge, heure du jeu) ; ses essais (solo, réseau à 2 joueurs simulés à 50 ms par sens et 1 % de pertes, serveur dédié simulé, client tricheur refusé, joueur qui arrive en cours de partie, charge au maximum prévu de 14 joueurs, avec marge de sécurité si besoin).
3. **Décisions : tranche toi-même** (« Décider soi-même », ci-dessus) : écris dans ta fiche la décision, la raison et le jeu de référence. Seules les questions très importantes vont au créateur.
   - Les décisions générales du plan (§7) sont prises (06/11 et 07/11, `JEU-COMPLET.md` §7) : ne les rouvre pas, mais écris lesquelles touchent ton système.
4. **Relecture** par un agent neuf (« rien ne manque ») : chaque manque est corrigé, pas noté. Puis enregistrement et une ligne au journal.

**Ensuite**, après l'accord du créateur sur ta fiche, viennent les étapes 3 à 12. Le code attend trois choses :
- (a) l'accord du créateur sur ta fiche ;
- (b) la remise à jour de `main` (plan, lot L0b, décision 3) : fait le 06/11 ;
- (c) ton tour d'Unreal, donné par la session d'origine (« Nouvelle map de jeu ») : demande-le par SendMessage.

Depuis la fusion d194f68f (06/11), le code qui dépend de `Player/`, `Crime/`, `Heat/` ou `Prison/` s'enregistre aussi sur la branche TM3, qui compile seule (« Git et fichiers partagés » ci-dessous).

### Règles

- **Unreal** : plus de limite à un seul Unreal (décision du créateur, 12/11) ; `Tools/ville_neuve/lancer_unreal.py` refuse encore si un Unreal tourne, à adapter. Les études et les fiches se font sans Unreal.
- **Créneau d'essai du créateur** : rien ne tourne pendant ses essais. Ce soir, rien de 18 h 50 jusqu'à sa note (ni Unreal, ni compilation, ni génération, ni rendu lourd).
- **Tes fichiers seulement** (liste dans ta section).
  - Pour un fichier d'une autre session, demande-lui par SendMessage.
  - `Config/DefaultGame.ini`, `Tools/ville_neuve/enregistrer.py` et ce fichier : demande à la session d'origine.
  - Un événement nouveau dans `Source/HotPoint/Core/` se demande à Ibrahim, par le créateur.
- **Enregistrer** : `python -I -B Tools/ville_neuve/enregistrer.py "message" --seulement=<tes chemins> --pousser`. Jamais de `checkout`, `reset` ni `stash` dans ce dossier partagé.
- **Journal** : une ligne par étape dans `TASKS/_JOURNAL_TM3.md`, avec le nom de ta tâche.
- **Règles du jeu** :
  - le serveur décide de tout ;
  - 14 joueurs au maximum (7 policiers et 7 voleurs), selon `GAME_DESIGN.md` ;
  - `GAME_DESIGN.md` §13 (jamais lier origine, couleur de peau ou religion à un camp ou à un crime) ;
  - marques automobiles, logos et emblèmes réels ou fictifs autorisés ;
  - style semi-réaliste stylisé, accordé aux personnages joueurs et aux voitures ;
  - 2 armes au plus, couteau compris ;
  - tout vol remarqué sur un civil rend recherché ; en douce, de dos et sans témoin, il n'est pas remarqué (07/11) ;
  - carte vivante : chaque objet est volable ou utile.
- **Assets fournis par le créateur** : ils peuvent être ouverts, examinés, inventoriés, documentés et intégrés selon les besoins du jeu. Les règles générales d'`AGENTS.md` §7 s'appliquent. Aucun achat, dépense, abonnement, location ou création de compte sans l'accord écrit du créateur.
- **Modèles 3D par IA** : TRELLIS.2 seulement, une génération à la fois sur la carte graphique.
- **Parler au créateur** en français simple, avec des messages courts. Le détail va dans la fiche et le journal.

### Git et fichiers partagés (règle de la session d'origine, 06/11, 17 h)

- **Une seule branche** : la branche TM3 contient tout le jeu (fusion d194f68f : conduite, `main` 6e4146ff et ville neuve) et compile seule. Tout s'y enregistre avec `enregistrer.py --seulement=…`, code compris. La session d'origine donne les créneaux de compilation, puis fusionne dans `main` après `Build.bat` et la suite « HotPoint ».
- **Préférer un fichier à soi** : une table nouvelle a sa propre structure de ligne dans un fichier nouveau (par exemple `Source/HotPoint/Data/HotPointLignesPiste.h`, `HotPointTableSac.h`). On ne modifie pas `HotPointLignesJeu.h/.cpp`.
- **Propriétaires des fichiers communs** (eux seuls les modifient ; les autres leur demandent par SendMessage) :

| Fichier | Propriétaire |
| --- | --- |
| `Source/HotPoint/Player/HotPointPersonnage.h/.cpp` (le personnage, son composant de mouvement, l'arrêt des actions) | arrestation |
| `Source/HotPoint/Player/HotPointJeuGameMode.h/.cpp` (réapparition, points de départ) | commissariat (prévenir personnages-joueurs, qui s'y branche) |
| `Source/HotPoint/Player/HotPointInteractif.h` | fouille |
| `Source/HotPoint/Data/HotPointLigneJoueur.h`, `Data/Joueur.csv`, `Content/Joueur/DT_Joueur.uasset` | argent-sac |
| `Source/HotPoint/Data/HotPointHorloge.h/.cpp` (horloge commune du jeu : ouvert ou fermé, jour ou nuit ; accord de la fouille et de la carte) | commerces |
| `Source/HotPoint/Heat/` ; commande commune `HotPoint.Version FACILE\|MOYEN\|DUR` (un abonnement par système, qui choisit sa ligne de CSV) | piste |
| `Source/HotPoint/Crime/HotPointCrimes.h/.cpp` (crime → chaleur → « recherché » ; confié à la piste le 07/11 pour la colonne `rend_recherche` de `ChaleurActes.csv`) | piste |
| Autres fichiers de `Player/`, `Vehicles/` | branche conduite : demander à la session d'origine |
| `Source/HotPoint/Core/` | Ibrahim, avec l'accord du créateur |

- **Fichiers à tour de rôle** (`Source/HotPoint/Tests/HotPointT03Test.cpp` pour la liste des tables livrées, `Source/HotPoint/Tests/HotPointOutilsEditeur.cpp` pour la création des tables, `Source/HotPoint/Data/HotPointLignesJeu.h/.cpp` et `HotPointTablesJeu.h/.cpp` pour les tables déjà existantes : la piste y modifie seulement ses 3 structures, chaleur, actes et oubli, sans retirer un champ que `Core/` lit) :
  1. demander le tour à la session d'origine ;
  2. faire son ajout de quelques lignes ;
  3. compiler et enregistrer aussitôt ;
  4. annoncer qu'on a fini.
- **Compiler comme le fera une compilation complète** (06/11, collision `EnVecteur` trouvée par la casse) : avant d'enregistrer du code C++, compiler toute la cible avec `-DisableAdaptiveUnity` (UnrealBuildTool, `TargetRules.cs` l.1875). Sans cette option, Unreal compile à part les fichiers modifiés, et une collision de noms entre deux fichiers regroupés (fonctions d'un espace de noms anonyme ou privé) n'apparaît qu'à la compilation complète, chez Ibrahim ou dans `main`. Donnez des noms propres à votre système aux fonctions privées (par exemple `VecteurCasse`, pas `EnVecteur`).
- **Fichiers `.uasset` déjà suivis** (une table livrée, par exemple) : `git lfs lock <chemin>` avant de les modifier, et `git lfs unlock` après l'envoi (`AGENTS.md` §6). Un fichier verrouillé par quelqu'un d'autre ne se touche pas.

### Terminé

- **Cette phase** : l'étude et la fiche sont enregistrées, relues par un agent neuf, et le créateur est informé de tes décisions (une ligne par décision).
- **Le système** : chaque élément a ses 12 cases ✅ dans le tableau de suivi.

---

## 1. fouille — Fouille et lieux (T06a)

- **Lots de production** : T06a (lieux, fouille, butin et interactions), T06b-1 (intégration des intérieurs), T06b (habillage et contenu final) ; tous font partie de la V1 complète.
- **Étude** : `TASKS/JEU-fouille.md`. **Fiche** : `TASKS/T06a-lieux-fouille-butin.md` (fiche existante, à mettre au cycle complet). La partie « sac » de T06a revient à la session **argent-sac**.
- **Éléments de départ** :
  - lieux de la carte finale ;
  - points de fouille ;
  - fouille : crocheter (E 6 s), forcer (Maj + E 2 s) ;
  - alarme ;
  - objectif commun ;
  - recharge du lieu ;
  - état répliqué ;
  - volumes « dedans » ;
  - lieux habillés.
- **Code, plus tard** : `Source/HotPoint/Crime/Lieux/`, `Data/Lieux.csv`, `Data/Butin.csv`, `Source/HotPoint/Tests/HotPointT06aTest.cpp`.
- **Liens** : piste (signalements), argent-sac (butin), interieurs (dedans).

## 2. argent-sac — Argent, sac et rangement (T06s)

- **Lot du plan** : T06a « Lieux, fouille et sac », partie sac ; §5.3 « Argent et économie », §5.5, §5.6.
- **Étude** : déjà faite, `TASKS/JEU-argent-sac-rangement.md` (8 décisions en §5 : prises ou tranchées par toi, « Décider soi-même »). Ne la refais pas ; complète-la s'il manque un point.
- **Fiche** : `TASKS/T06s-argent-sac-rangement.md`.
- **Éléments de départ** :
  - forme et couleur de l'argent ;
  - sac ;
  - emplacements du sac (6 au départ ; plus de poches depuis le 07/11) ;
  - mains (objets lourds, avec carte-vivante) ;
  - coffre de voiture ;
  - réserve de planque ;
  - conversion des objets en argent (des billets, hors emplacements) ;
  - scellés ;
  - déconnexion pendant une fuite ;
  - en V1 : prix, boutique, garage.
- **Code, plus tard** : `Source/HotPoint/Crime/Sac/`, `Data/Sac.csv`, les colonnes `sac_*` de `Data/Joueur.csv`.
- **Liens** : fouille, arrestation (saisie), commerces (acheter).

## 3. piste — La piste et les signalements (T04b)

- **Lot du plan** : T04b « La piste »  ; `GAME_DESIGN.md` §5.
- **Étude** : `TASKS/JEU-piste.md`. **Fiche** : `TASKS/T04b-piste.md` (existante, à mettre au cycle complet).
- **Éléments de départ** :
  - les signalements du système complet ;
  - `TEMOIN`, `CAMERA_LIEU`, `VU_VIGILE`, `TRACEUR_SAC` ;
  - appels radio ;
  - les actes de chaleur nouveaux.
- **Code, plus tard** : `Source/HotPoint/Heat/`, `Data/Signalements.csv`, `Data/Piste.csv`, `Data/Chaleur.csv`, `Data/ChaleurActes.csv`.
- **Liens** : tous les systèmes qui déclenchent un signalement.

## 4. arrestation — Arrestation et prison (T08a)

- **Lot du plan** : T08a « Plaquage, endurance, arrestation, mise à l'abri »  ; §5.6 « Arrestation et prison », §5.7 ; `GAME_DESIGN.md` §8 et §9.
- **Étude** : `TASKS/JEU-arrestation.md`. **Fiche** : `TASKS/T08a-arrestation.md` (écrite, validée par le créateur le 06/11).
- **Éléments de départ** :
  - plaquage ;
  - endurance ;
  - menottes ;
  - saisie ;
  - mise à l'abri ;
  - réapparition du bandit ;
  - mesures de partie (T10a) ;
  - en V1 : prison complète (T08d) et évasion.
- **Code, plus tard** : `Source/HotPoint/Prison/`, `Data/Arrestation.csv` (endurance et plaquage ; aucune colonne dans `Joueur.csv`), `Source/HotPoint/Tests/HotPointT08*Test.cpp`.
- **Liens** : argent-sac (saisie), commissariat (cellules, scellés), police IA (Ibrahim, T07b).

## 5. commissariat — Le commissariat qui fonctionne (T08c)

- **Lot de production** : T08c (commissariat complet : réapparition, équipement, scellés, fourrière et réparation).
- **Étude** : `TASKS/JEU-commissariat.md`. **Fiche** : `TASKS/T08c-commissariat.md`.
- **Éléments de départ** :
  - réapparition de la police ;
  - armoire à armes ;
  - départ des voitures ;
  - accueil ;
  - cellules ;
  - salle des scellés ;
  - cour ;
  - en V1 : fourrière et réparation.
- **Code, plus tard** : `Source/HotPoint/Commissariat/`, `Data/Commissariat.csv`.
- **Liens** : interieurs (l'intérieur), carte-tm3 (position), arrestation.

## 6. commerces — Commerces et commerçants (T06c)

- **Lots de production** : T06c et T06c-2 couvrent ensemble les commerces, employés, clients, horaires, braquages, réactions et intégration sur la carte complète.
- **Étude** : `TASKS/JEU-commerces.md`. **Fiche** : `TASKS/T06c-commerces.md`.
- **Éléments de départ** :
  - les commerces : bars, bars-tabacs, supérettes ouvertes, pharmacies (lieu de soins : `GAME_DESIGN.md` §4, bâtiment à construire), station-service, restaurant rapide, hypermarchés, petits commerces (boulangerie, snack…) ;
  - **acheter à manger** (demande du créateur) : donner à la nourriture une fonction de jeu ;
  - voler (commerce ouvert ou fermé) ;
  - le gérant IA (décision du créateur du 06/11, 21 h 40, « comme un vrai criminel » : il peut être négocié, volé, braqué, frappé ou tué ; il voit le vol tout de suite et peut riposter ; plan §4, décision 4) ;
  - les clients ;
  - les horaires (décision 6) ;
  - la caisse et les rayons.
- **Code, plus tard** : `Source/HotPoint/Ville/Commerces/`, `Data/Commerces.csv`.
- **Liens** :
  - pnj-civils : modèles des gérants, en comptant aussi les femmes ;
  - interieurs ;
  - argent-sac ;
  - piste.

## 7. distributeurs — Distributeurs de billets (T06d)

- **Lots de production** : T06d-1 et T06d-2 couvrent le système complet de distributeurs, du forçage à l'utilisation des cartes volées.
- **Étude** : `TASKS/JEU-distributeurs.md`. **Fiche** : `TASKS/T06d-distributeurs.md`.
- **Éléments de départ** :
  - forcer un distributeur ;
  - carte volée sur un civil ;
  - civils qui retirent de l'argent ;
  - recharge ;
  - signalements ;
  - places sur la carte.
- **Code, plus tard** : `Source/HotPoint/Ville/Distributeurs/`, `Data/Distributeurs.csv`.
- **Liens** : pnj-civils (civils qui retirent), carte-tm3 (places), piste.

## 8. banque — La banque jouable (TB1)

- **Lot de production** : TB1 couvre la banque complète, ses intérieurs, dispositifs, guichetiers, gardes, butin, braquages et intégration réseau.
- **Étude** : `TASKS/JEU-banque.md`. **Fiche** : `TASKS/TB1-banque.md`.
- **Éléments de départ** :
  - la banque ;
  - les guichetiers ;
  - la salle des coffres ;
  - les caméras ;
  - les gardes postés (policiers IA, T07c d'Ibrahim) ;
  - le traceur du sac ;
  - les agences ;
  - en V1 : la banque internationale.
- **Code, plus tard** : `Source/HotPoint/Ville/Banque/`, `Data/Banque.csv`.
- **Liens** : interieurs, piste, argent-sac (sac, argent sans plafond mais sale), arrestation.

## 9. interieurs — Des bâtiments où l'on entre (TM3i)

- **Lot de production** : TM3i couvre les intérieurs de tous les types de lieux, construits et intégrés par vagues pour gérer les dépendances et les performances ; les vagues ne sont pas des versions jouables séparées.
- **Étude** : `TASKS/JEU-interieurs.md`. **Fiche** : `TASKS/TM3i-interieurs.md`.
- **Croquis** : le créateur veut voir **3 ou 4 croquis de styles différents** avant toute construction visuelle.
- **Éléments de départ** :
  - un intérieur par type de lieu :
    - supérette, bar, bar-tabac, pharmacie, boulangerie ou snack, station-service, hypermarché ;
    - banque avec salle des coffres, bijouterie, armurerie, maison, entrepôt ;
    - commissariat : accueil, cellules, salle des scellés, cour ;
    - intérieur du yacht ;
  - portes et entrées ;
  - éclairage intérieur, jour et nuit ;
  - vitrines vues de la rue ;
  - la police voit dedans ;
  - navigation des PNJ et de la police à l'intérieur ;
  - coût en images par seconde (aujourd'hui 93 images/s, 78 au pire 1 %) ;
  - les 4 vagues.
- **Tes dossiers** : `Tools/interieurs/`, `Data/Interieurs/`, `Content/Interieurs/`.
- **Partage du travail** :
  - **carte-tm3** possède `Tools/ville_neuve`, `Data/VilleNeuve` et `Content/VilleNeuve` : elle pose les portes et les emprises. Le format d'échange se convient par SendMessage.
  - **commerces**, **banque**, **commissariat** et **distributeurs** disent ce qu'il faut dedans.
  - **ressources** donne la liste des objets d'intérieur disponibles.

## 10. ia-du-jeu — L'IA du jeu par l'API Claude (TIA)

- **Demande du créateur (06/11, soir, mot pour mot)** : « faut devoir que on va mettre une ia dans le jeux qui poura géré les joeur via l'api claude, l'ia sera la pour tout géré, via l'api claude nous avons 250E l'ia gére les pnj vue que il ya aura la chat vocal meme l'ia poura parlé et communiqué avec les vrais joeur ».
- **Étude** : `TASKS/JEU-ia.md`. **Fiche** : `TASKS/TIA-ia-du-jeu.md`.
- **Éléments de départ** :
  - PNJ qui parlent : civils, gérants, guichetiers, policiers IA, en texte puis en voix ;
  - un « directeur » qui gère la partie (événements, rythme, aide aux joueurs, signalements) ;
  - conversation vocale avec les vrais joueurs : voix vers texte, texte vers voix, chat vocal de `GAME_DESIGN.md` §11 ;
  - garde-fous : ce que l'IA a le droit de dire et de faire ; le serveur décide de tout ; l'IA ne fait que proposer des actions vérifiées par les règles ;
  - coût : jetons par échange, échanges par heure de jeu, 14 joueurs ; combien d'heures tiennent les 250 € ;
  - quand l'API ne répond pas ou que le budget est épuisé : PNJ et partie continuent avec leurs règles écrites.
- **Faits de l'API Claude** (skill `claude-api`, prix au million de jetons, entrée/sortie) :
  - modèles : `claude-opus-5-5` (4 $ / 20 $, modèle par défaut), `claude-sonnet-5-5` (2 $ / 10 $), `claude-haiku-5-5` (0,10 $ / 0,50 $ pour les invites de moins de 100 000 jetons) ;
  - le choix d'un modèle moins cher appartient au créateur : présente-lui le calcul du coût par heure de chaque option, il choisit ;
  - outils utiles : mise en cache des invites (préfixe stable, lectures moins chères), lots à moitié prix (pas pour le temps réel), diffusion en continu, sorties structurées et outils (actions des PNJ en JSON validé par le serveur), effort `low` pour la conversation ;
  - entrée : texte et images. Aucune voix dans l'API : la voix vers texte et le texte vers voix sont deux briques à part, à rechercher, de préférence locales sur le serveur et sans compte nouveau ;
  - limites de débit et prix à jour : documentation officielle (pages de la skill `claude-api`, `shared/live-sources.md`).
- **Unreal** : pas de SDK officiel en C++. Deux façons de faire, à départager dans l'étude : HTTP direct depuis le serveur (`FHttpModule`, en-têtes 5.8 cités), ou un petit service à côté du serveur, écrit avec le SDK officiel en Python ou TypeScript.
- **Garde-fous du créateur (`AGENTS.md` §7)** :
  - la clé de l'API n'entre jamais dans Git ni dans le jeu des joueurs ; elle reste sur le serveur, dans une variable d'environnement ;
  - aucun appel payant sans l'accord du créateur. Les essais automatiques utilisent des réponses enregistrées, sans appel réel ;
  - le plafond de dépense se règle par le créateur lui-même dans la console d'Anthropic ;
  - aucun compte créé, aucun achat.
- **Contenu** : `GAME_DESIGN.md` §13 (jamais lier origine, couleur de peau ou religion à un camp ou à un crime), jeu « comme un vrai criminel ». Ce que l'IA dit aux joueurs est filtré par des règles écrites.
- **Liens** : pnj-civils (gestes et voix des PNJ), commerces et banque (gérants et guichetiers qui parlent), piste (l'IA peut créer des signalements, jamais des informations magiques), arrestation, Ibrahim (police IA, chat vocal, réseau : par le créateur).
- **Tes dossiers** : `TASKS/JEU-ia.md`, `TASKS/TIA-ia-du-jeu.md`. Le dossier de code et les données viendront après l'étude : demande-les à la session d'origine.

## 11. voitures-3d — Les voitures du dossier MODELES_3D (TC1)

- **Demandes du créateur (06/11 au soir, mot pour mot)** :
  - « C:\Users\Ahramd\Desktop\MODELES_3D ici aussi nous avons énormément de voitures qui peuvent être utilisées par une session à part qui a les mêmes ordres et règles que les assets » ;
  - à son essai de la ville neuve : « la carrosserie des voitures sont trop moches, pas assez détaillées (en tout cas celle que j'ai conduite) ».
- **Ressources fournies par le créateur** : les packs peuvent être ouverts, examinés, inventoriés, documentés, testés et intégrés selon les besoins du jeu. Les garde-fous généraux d'`AGENTS.md` §7 s'appliquent : achats, abonnements, locations et comptes nécessitent l'accord écrit du créateur.
- **Le dossier** (liste du 06/11) :
  - `Vehicules/` : 79 voitures en .glb ;
  - `Police/` : la voiture de police, dont une version à gyrophare ;
  - `Pieces/` : 3 470 pièces en .glb ;
  - `Peintures/`, `Echappements/` ;
  - `TEXTURES/` : 1 636 images ;
  - `SONS_VEHICULE/` : 7 584 sons .wav, 1 Go.
- **Ce qu'il faut** :
  - des carrosseries belles et détaillées, à la place de celles jugées « trop moches » ;
  - les voitures de police : jouables, et les 10 voitures garées dans la cour du commissariat ;
  - les voitures civiles : garées, et pour la circulation ;
  - les sons des moteurs, si la conduite les prend ;
  - marques, logos et noms réels ou fictifs autorisés (`GAME_DESIGN.md` §13).
- **Règles du jeu à garder** :
  - conduite commune ou comportements distincts par modèle : choisir le système adapté à chaque catégorie de véhicule ;
  - le serveur décide ;
  - règle « moteur cassé » (fiche T02h) ;
  - images par seconde à 14 joueurs plus la circulation.
- **Méthode** :
  - inventaire d'abord ;
  - étude `TASKS/JEU-voitures-3d.md` : comment les jeux appréciés habillent leurs voitures (détail, niveaux de détail, roues et portes séparées, dégâts visibles) et méthode UE 5.8 (en-têtes cités) ;
  - fiche `TASKS/TC1-voitures-3d.md` avec son tableau de suivi ;
  - 3 ou 4 choix montrés au créateur avant d'intégrer en série (sa règle des croquis) ; le reste, tranché toi-même.
- **Partage** :
  - la session des carrosseries (dossier `D:\Maestro`) refuse les messages : passe par le créateur ;
  - la conduite (branche du dossier) garde la physique ;
  - commissariat (voitures de police garées), carte-tm3 (places des voitures garées : la carte ne fait aucune carrosserie), casse-objets (vitres, portes, moteur cassé), pnj-civils (circulation), ressources (sons).
- **Tes dossiers** : `TASKS/JEU-voitures-3d.md`, `TASKS/TC1-voitures-3d.md`, `Tools/voitures_3d/`, `Data/Voitures3D/`, `Content/Vehicules/Modeles3D/`. Pour un dossier lourd (sons, textures brutes), propose au créateur : dans Git LFS, ou hors Git comme les autres packs.

