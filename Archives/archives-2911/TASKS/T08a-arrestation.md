# T08a — Plaquage, endurance, menottes, saisie, mise à l'abri, réapparition (et T10a, mesures de partie)

> **Résumé pour le créateur**
> - **11/11 (S5 blessés-menottes)** : la fiche suit tes règles du 08/11 (GAME_DESIGN §8 et §9) : **ni fourgon ni prison** ; l'arrêté reste **menotté sur place 2 min 30**, à genoux, intouchable ; un voleur le **libère** (E 5 s) ; sinon il **succombe** (poupée de chiffon) et choisit de regarder ses alliés ou de retourner au QG. **Tout le pack IRAP** sert : touché, à terre, ramper (lentement), se soigner, se relever, relever un allié, dose de relevage, menotter, libérer, pour les joueurs, les policiers IA et les civils. Détail : partie « S5 » ci-dessous.
> - Ce lot fait : la **barre d'endurance** (25 s de course), le **plaquage** (1,5 m), les **menottes** (4 s), la **saisie** du butin, la **mise à l'abri** en planque (10 s), la **réapparition** du bandit arrêté, et les **mesures de partie** (qui gagne, combien de temps durent les poursuites). La prison complète (fourgon, cellule, évasion) est décrite ici et se code en version 1.
> - Les chiffres viennent des jeux que les joueurs aiment (Payday 2, scripts de plaquage du jeu de rôle GTA, Jailbreak, Dead by Daylight, Evolve) : étude `TASKS/JEU-arrestation.md`.
> - Un défaut lu dans le code : la course ne marche sans doute pas en réseau aujourd'hui. Ce lot le corrige.
> - Les sessions piste, fouille, argent-sac et commissariat ont accepté leur part le 06/11.
> - **Tes réponses (06/11 au soir)** : « Oui, je valide tout » : chaleur à 0 après l'arrestation, planque au hasard loin des policiers, déconnexion d'un bandit tenu = arrestation, victoires par poursuite avec le butin à côté, et oui aux trois petites règles. Détail en bas de la fiche.
> - **« Comme un vrai criminel »** (ta décision du 06/11 au soir) : vérifiée pour l'arrestation ; aucun chiffre ne change ; question 6 répondue : le butin d'un bandit mis à terre par un PNJ, sans policier, qui se déconnecte tombe au sol, y reste 5 min, puis disparaît (5 min depuis le 07/11 (le créateur à argent-sac : « on redescend à 5 min », fiche T06s S2, commit 7ef9d92 ; remplace les 20 min du 06/11)).

| Champ | Valeur |
| --- | --- |
| Statut | **S5 (11/11)** : mise d'accord avec GAME_DESIGN §8-9 et blessés IRAP codés (partie « S5 ») ; avant : prête pour le code : étapes 1 et 2 faites ; le créateur a validé les 5 recommandations le 06/11 au soir (1 A, 2 A, 3 A, 4 C, 5 A) ; question 6 (bandit mis à terre par un PNJ) répondue le 06/11 au soir (A ; butin au sol 5 min depuis le 07/11) ; étapes 3 à 12 au tour d'Unreal donné par la session d'origine |
| Agent | Claude Code, session **arrestation** (ordinateur d'Ahrmad) |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout ; le joueur ne fait que demander. La course et l'endurance passent par le déplacement d'Unreal, qui laisse le joueur bouger tout de suite chez lui et que le serveur corrige s'il triche ou s'il y a un écart (étude 7.1). Essais : seul ; 2 joueurs simulés (50 ms par sens, 1 % de paquets perdus) ; serveur dédié simulé ; joueur tricheur ; joueur qui arrive en cours de partie ; 15 joueurs (endurance). |
| Branche | tout (code, données, essais, fiche, étude) sur `agent/claude/TM3-ville-neuve` par `enregistrer.py --seulement=… --pousser` (règle de la session d'origine du 06/11 : la branche TM3 contient la conduite, `main` et la ville neuve depuis la fusion d194f68f, et compile seule) ; la session d'origine fusionne dans `main` après compilation et essais |
| Dépend de | T05a (fait), T05b (fait : historique des positions), T04 (fait : chaleur, recherché), T06a et T06s (lieux, planques, sac : sessions fouille et argent-sac) ; réponses du créateur (reçues le 06/11, bas de la fiche) ; tour d'Unreal donné par la session d'origine. **T10a** dépend aussi de T09a pour les parties à plusieurs, conformément au plan de `TASKS/JEU-COMPLET.md` ; le journal et le résumé s'essaient sans T09a. |
| Débloque | T07b (police IA qui poursuit et arrête, Ibrahim, en attente depuis le 22/10), T09a (affichage), T08b (voiture saisie), T08c (commissariat), TA1 (animations), T06e, T06f |
| Budget prévu | taille M estimée pour T08a et S pour T10a, selon leur périmètre actuel. En dollars : aucune estimation fiable (le projet n'a pas de barème qui convertit une taille en dollars). |
| Étude | `TASKS/JEU-arrestation.md` (étape 1) |

## S5 blessés-menottes (11/11) : mise d'accord avec les règles du 08/11, et tout le pack IRAP

Sous-session S5 lancée par la coordinatrice (`TASKS/SOUS-SESSIONS-ASSETS-1111.md`). Deux choses : (1) la fiche et le code suivent **GAME_DESIGN §8 et §9** (décision du créateur du 08/11 : ni fourgon ni prison ; menotté sur place 2 min 30 ; un voleur libère ; sinon il succombe) ; (2) **les 39 gestes du pack IRAP** (reciblés sur Manny par pnj-civils le 08/11, `Content/Animations/Reciblees/IRAP`) servent aux joueurs, aux policiers IA et aux civils. Règle des assets du créateur respectée : rien ouvert d'autre que les animations reciblées, aucune recherche de provenance.

### Se renseigner (étape 1, 11/11)

- **Le pack, mesuré** (`Tools/arrestation/irap_releve.py`, sans écran, 27 s ; `Saved/Claude/S5/irap_releve.json`) : pour chaque geste, la durée et la place des os à 9 instants. On en tire qui fait quoi (« à vérifier à l'œil » dans le catalogue) : `Revive_Normal` et `Revive_Injection` sont **celui qui relève** (accroupi, bassin à 77 cm, mains devant) ; `SelfHeal` et `SelfHeal2` se jouent **couché sur le dos** (bassin à 10 cm, la main droite monte sur le ventre) ; `Back_*` = sur le dos (la tête derrière, les pieds devant), `Front_*` = sur le ventre. Vitesses propres (racine des copies `_RM`) : ventre en avant 22,75 cm/s, ventre de côté 21,9, dos en arrière 74,7 (`Backward2`) et 12,1 (`Backward`), dos de côté 27. Se relever : le corps ne quitte le sol qu'après 0,9 s (ventre) et 1,3 s (dos). Les copies sans `_RM` de `Back_Crawl_Backward`, `Front_Crawl_*` et `Front_Knocked` gardent pourtant le déplacement de la racine : on joue donc les copies `_RM`, racine bloquée.
- **Les jeux** (10 regardés ; règle « Décider soi-même ») : à terre, on **rampe lentement** sans pouvoir fuir dans *Apex Legends*, *PUBG* (DBNO), *Fortnite*, *Rainbow Six Siege*, *Call of Duty Warzone*, *The Division 2* ; *Arc Raiders* va jusqu'à punir qui rampe trop (PC Gamer, 2025) ; on ne bouge plus quand un allié relève (Apex, PUBG : le relevant est immobile, accroupi) ; *Payday 2/3* : le menotté attend d'être échangé, ses alliés le libèrent ; *Ready or Not* : le suspect se rend **à genoux**, puis on le menotte ; *GTA V* : la mort en poupée de chiffon. Sources : https://www.dexerto.com/apex-legends/apex-legends-knockdown-shield-feature-is-frustrating-players-beyond-belief-1295165 , https://gamertagmythras.com/blog/pubg-battlegrounds/pubg-reviving-dbno-guide , https://www.pcgamer.com/games/third-person-shooter/please-stop-scooting-around-while-youre-downed-in-arc-raiders-its-making-you-die-faster , https://gamezo.gg/ready-or-not-how-to-arrest-suspects/ ; étude `TASKS/JEU-arrestation.md` pour le reste.
- **La méthode Unreal, vérifiée dans les en-têtes 5.8** : montages dynamiques sur le créneau `DefaultSlot` de l'animation du personnage (ABP_Unarmed en a un : lu dans le fichier) : `UAnimInstance::PlaySlotAnimationAsDynamicMontage` (`Engine/Source/Runtime/Engine/Classes/Animation/AnimInstance.h` l.591), `Montage_SetPlayRate` (l.683), `Montage_SetPosition` (l.704), `SetRootMotionMode` (l.1066) ; le ramper par le composant de mouvement, prédit et corrigé : `ConstrainInputAcceleration` (`GameFramework/CharacterMovementComponent.h` l.2234, appliquée chez le joueur `.cpp` l.6451 et sur le serveur l.10680), `UpdateCharacterStateBeforeMovement` (l.1638), `CanAttemptJump` (l.1473), `GetMaxSpeed` (l.1324) ; le corps qui ne tourne plus : `APawn::FaceRotation` (`GameFramework/Pawn.h` l.465) ; la poupée de chiffon Chaos : `USkeletalMeshComponent::SetSimulatePhysics` (`Components/SkeletalMeshComponent.h` l.2107), `SetPhysicsAsset` (l.2197), `SetAllBodiesSimulatePhysics` (l.2344) ; la pose fabriquée : `UAnimPoseExtensions::GetReferencePose`, `SetBonePose` (`Editor/AnimationBlueprintLibrary/Public/AnimPose.h` l.329 et l.204), `IAnimationDataController::SetBoneTrackKeys` (`Animation/AnimData/IAnimationDataController.h` l.253).

### Décisions (règle « Décider soi-même » ; le créateur en est informé)

| Question | Décision | Raison | Référence |
|---|---|---|---|
| Le joueur à terre bouge-t-il ? | Il **rampe lentement** : ventre en avant 0,3 m/s, dos en reculant 0,45 m/s (face à la menace), côté 0,25 m/s ; ni en arrière sur le ventre, ni en avant sur le dos ; plus lent que ramper exprès (0,9 m/s) | Se traîner derrière un mur rend la mise à terre vivante et lisible, sans permettre de fuir ; le dos qui recule fait face au tireur, comme le geste du pack | Apex, PUBG, Fortnite, R6 Siege, Warzone, The Division 2 ; vitesses propres d'IRAP (×1,3 à ×0,6) |
| Sur le dos ou sur le ventre ? | Touché **de face** : sur le dos ; **de dos** ou sans auteur (chute, saut de voiture) : sur le ventre ; plaqué : pareil selon où est le policier | Le corps part dans le sens du coup ; tous les écrans voient la même chute (choisie par le serveur, avec une variante tirée au hasard parmi les 3 chutes sur le ventre) | GTA V, The Division 2 |
| Tenu : peut-il ramper ? | Non : dès que quelqu'un maintient E sur lui (relever, menotter, libérer), il ne rampe plus | Sinon il sortirait de la portée des menottes ou du relevé | PUBG, Apex |
| Le relevant bouge-t-il ? | Non, il est accroupi (geste `Revive_Normal`), immobile ; un coup reçu interrompt (relever, libérer, comme les menottes) | GD §6 « Soins » : tout soin est interrompu si on est touché ; le geste du pack est accroupi | Apex, PUBG |
| Se relever | Un geste de **2 s**, immobile, après chaque relevé (seul, par un allié, fin de plaquage, libéré) ; le geste du pack est joué à partir du moment où le corps quitte le sol | Lisible pour les autres, court pour le joueur | Apex (environ 1 s), PUBG |
| Les deux soins couchés du pack | `SelfHeal` : il presse sa blessure dans les 2,5 s avant de **se relever seul** (bandit, après 30 s) ; `SelfHeal2` : au repos sur le dos, toutes les 9 s | Un blessé immobile qui ne bouge pas paraît mort ; le soin annonce le relevé | The Division 2, Payday |
| La pose « menotté à genoux » | Absente du pack et du projet : **fabriquée** sur le squelette de Manny (genoux au sol, mains croisées dans le dos, tête baissée, souffle lent de 4 s) ; on y entre en se redressant (début du geste de se relever, 1,2 s) | Vue de tous pendant 2 min 30 : elle doit se lire de loin ; en attendant le « Free Animation Pack » demandé (DEMANDES-ASSETS.txt) | Ready or Not, Payday 3 |
| Le policier qui menotte, le voleur qui libère | `Revive_Normal` (accroupi, les mains sur l'autre) | Un seul geste du pack, juste pour les trois actions à deux ; les vrais gestes de menottage sont demandés (DEMANDES-ASSETS.txt) | — |
| La vue du menotté | **Troisième personne** autour de lui pendant 2 min 30 (et après avoir succombé) | Il se voit à genoux, voit venir les sauveteurs et la police : 2 min 30 à la première personne, à genoux, seraient vides | Apex (bannière), PUBG (vue du blessé), GTA Online (caméra « Wasted ») |
| Après avoir succombé | Le corps tombe (poupée de chiffon) et reste **60 s** ; le joueur lit « E : retourner au QG · Espace : suivre un allié » ; aucun retour forcé | GD §9 : il choisit ; la scène de crime (S4) peut lire le corps | Hunt: Showdown (regarder ses alliés), Apex |
| La prime et les points | Aux policiers qui l'ont **plaqué ou menotté** et à ceux à moins de **20 m** au moment où il succombe (« gardé ») | GD §8 : « partagés entre ceux qui l'ont menotté ou gardé » | Mad City, Jailbreak (étude) |
| Arrestation confirmée : 90 % saisis, 10 % et armes gardés (proposition du créateur, 11/11 : « mes décisions sont des suggestions ») | **Gardée telle quelle** ; le taux est dans `Arrestation.csv` (`saisie_arrestation_pct`) pour le régler après les essais | Une perte presque totale garde l'enjeu de la cavale et donne tout son prix à la libération par un voleur ; les 10 % et les armes évitent la spirale du joueur qui repart de rien après chaque arrestation (le défaut que les joueurs reprochent à Hunt) ; une perte partielle, déjà codée chez S6 (poche sûre), ne demande aucun changement ailleurs | *Escape from Tarkov* (conteneur sûr gardé), *Hunt: Showdown* (tout perdu), *GTA Online* (on garde son argent en banque) |
| FACILE / MOYEN / DUR | Menotté 180 / 150 / 120 s ; libérer 4 / 5 / 6 s | « Facile » = pour le bandit : plus de temps pour le sauver | GD §8 (MOYEN) |
| Policier IA et civils | Policier IA : les mêmes gestes, mais il **ne rampe pas** (GD §3) ; civils : le même composant, piloté par pnj-civils (touché, à terre, relevé, tué) | Un seul composant pour tous les corps du jeu | GD §3, TM2 (mort en poupée de chiffon, comme GTA V) |

### Les 39 gestes du pack : où chacun sert

On joue les copies `_RM` (racine bloquée, mode « IgnoreRootMotion ») ; chaque copie sans `_RM` est le même mouvement (elle a servi au relevé des rôles et des vitesses). `Front_Knocked_Adj_RM1` est la copie renommée de la chute « Gjm » (deux animations du pack portaient le même nom).

| Gestes | Usage dans le jeu |
|---|---|
| `Front_Knocked(_RM)`, `Front_Knocked_Adj(_RM)`, `Front_Knocked_Adj_RM1` | Chute sur le ventre (touché de dos, plaqué par-derrière), une des trois au hasard |
| `Back_Knocked(_RM)` | Chute sur le dos (touché de face, plaqué de face) |
| `Front_Injured_Idle(_RM)`, `Back_Injured_Idle(_RM)` | À terre, au repos ; aussi le bandit plaqué (5 s) |
| `Front_Crawl_Forward/Left/Right(_RM)` | Ramper à terre sur le ventre (avant, gauche, droite) |
| `Back_Crawl_Backward2(_RM)` | Se tirer en arrière sur le dos, à la vitesse normale |
| `Back_Crawl_Backward(_RM)` | La même chose, au pas (manette : stick à peine poussé) |
| `Back_Crawl_Left/Right(_RM)` | Ramper sur le dos, de côté |
| `Front_Revive(_RM)` | Se relever depuis le ventre ; et se redresser à genoux quand on est menotté au sol |
| `Back_Revive(_RM)`, `Back_Revive_Adj(_RM)` | Se relever depuis le dos (l'un ou l'autre au hasard) ; `Back_Revive_Adj` sert aussi au libéré qui se relève depuis les genoux et au redressement sur le dos |
| `Revive_Normal(_RM)` | Relever un allié (5 s), menotter (4 s), libérer (5 s) ; repli de la pose menottée si elle manque |
| `Revive_Injection(_RM)` | Relever avec une dose de relevage (2 s, GD §6) |
| `SelfHeal(_RM)` | Juste avant de se relever seul (bandit, 30 s) |
| `SelfHeal2(_RM)` | Au repos sur le dos, toutes les 9 s |
| `EpicContent` (mannequin d'Unreal 4 du pack), `Map/SampleMap` | Non utilisés : le mannequin est la source du reciblage ; la carte pointe vers une carte absente (catalogue) |

### Les éléments du 11/11

**L1. Menotté sur place, 2 min 30** — Règle : à la fin des menottes (4 s), le bandit passe **à genoux** (redressé s'il était au sol), immobile, **intouchable** (aucun dégât ne compte), vu de tous, pour `arrete_sur_place_s` (150 s en MOYEN). Bandit : vue à la troisième personne, lit « Menotté — 2:13 — un voleur peut te libérer ». Police : le garder (appât) ou repartir. PNJ : aucun. Si ça rate : déconnexion = L5 tout de suite. Code : `UHotPointArrestation::ServeurMenotter` ; essais `Arrestation`, `ArrestationReseau`, `Succombe`.

**L2. Libération par un voleur** — Règle (GD §9) : n'importe quel voleur, allié ou inconnu, à pied, debout, à **2 m** au plus, maintient **E 5 s** (« E — Libérer (5 s) ») ; un coup reçu ou E lâché annule ; jamais un policier ; jamais un arrêté des militaires. Libéré : l'arrestation est annulée, il se relève (depuis les genoux) avec **50**, garde ce qu'il porte, **reste recherché**, ne peut pas être plaqué **10 s**. Événements : `OnLiberation` (Core) et `OnLiberationArrete(Arrete, Voleur)` (Prison : mesures, Loyauté). Essais `Liberation`, `LiberationReseau`.

**L3. Succomber** — Règle : pas libéré à temps, il succombe : poupée de chiffon sur chaque écran, capsule sans collision, corps 60 s au sol après son départ (`corps_s`). Code : `ServeurSuccomber`. Essais `Arrestation`, `Succombe`, `ArrestationReseau`.

**L4. Regarder ou retourner au QG** — Règle (GD §9) : E = retour au QG (planque au hasard sans policier à 50 m, kit de base : règle A12) ; Espace = suivre l'allié suivant (le serveur fixe la vue, donc ce que le client reçoit). Pas de retour forcé. Essais `Succombe`, `ArrestationReseau`.

**L5. La confirmation** — Règle (GD §1, §8 point 4, §9 ; **décision du créateur du 11/11**) : quand il succombe (ou part pendant les 2 min 30), la police **saisit 90 % de son butin** (`saisie_arrestation_pct` d'`Arrestation.csv`, par `UHotPointPrison::SaisirButin`, branché par S6 sacs) ; il **garde 10 % et les armes qu'il avait équipées** ; **rien ne tombe au sol** (plus d'« équipement qui tombe »). Puis `OnArrestationConfirmee(Bandit, Policiers, ValeurSaisie)` (Prison, en attendant Core) : la piste remet sa chaleur à 0 et partage la prime, les points de service vont aux policiers de la liste (plaqueur, menotteur, ceux à moins de 20 m), la valeur saisie va aux scellés et aux mesures. S'il retourne au QG, ce qu'il a gardé passe de l'ancien corps au nouveau personnage (`UHotPointPrison::TransferAuQG`, branché par S6 pour le sac et par Weapons pour les armes). **Changement** : la chaleur ne retombe plus à l'arrestation (un libéré reste recherché, GD §9) mais à la confirmation. Essais `Arrestation`, `Succombe`. **Preuves** (S4 scène de crime, tranché le 11/11 d'après *Ready or Not* et *SWAT 4*) : +10 % de prime et de points de service par preuve relevée contre lui (`UHotPointIndices::NbPreuves`), 5 au plus (+50 %), calculé par la piste à la confirmation. **Corps** : S5 appelle `UHotPointIndices::SignalerMort` quand il succombe et cache la poupée de chiffon à `OnCorpsCouvert` (drap de S4), dès que le code de S4 compile.

**L6. Arrêté par les militaires (44:00)** — `ServeurMenotter(Policier, false)` : aucune libération possible (GD §9). Essai `Liberation`. **12/11 (note de S10)** : les militaires arrêtent aussi les policiers, sans plaquage : la prison écoute `UHotPointForces::OnArreteParMilitaires` (S10) et pose `ServeurMenotterParMilitaires` : à genoux, menotté, intouchable, **sans compte à rebours, sans libération, sans saisie ni confirmation** (il est hors de la partie ; les sacs écoutent le même événement). L'intouchable de la santé a maintenant **des raisons** (`ServeurDefinirIntouchable(bOui, Raison)` : « MENOTTE » pour l'arrestation, « AUTRE » par défaut) : la fin de la protection du commissariat ne rend plus touchable un menotté. Santé : `ServeurSoigner(Points, Source)` (demande de S13 : le repas mangé sur place). Essai `Militaires`.

**B1. Touché, la chute** — sur le dos ou le ventre (décision plus haut), figé 0,8 s (`blesse_chute_s`). Essais `Blesses`, `BlessesReseau`.
**B2. À terre** — repos (`*_Injured_Idle`), main sur la blessure toutes les 9 s (`SelfHeal2`), capsule couchée, yeux à 30 cm, « À terre — tu te relèves dans 0:21 » (policier : « réapparition dans »). Essai `Blesses`.
**B3. Ramper à terre** — vitesses et directions plus haut, prédites et corrigées ; la cadence du geste suit la vitesse (sans pied qui glisse) ; pas de saut ; tenu = immobile ; policier IA : ne rampe pas. Essais `Blesses`, `BlessesReseau`.
**B4. Se soigner avant de se relever seul** — `SelfHeal` dans les 2,5 s avant les 30 s. Essai `Blesses`.
**B5. Se relever** — 2 s, immobile, geste choisi par la posture. Essais `Blesses`, `BlessesReseau`, `Liberation`.
**B6. Relever un allié** — E 5 s, accroupi (`Revive_Normal`), immobile, interrompu si touché ; l'allié est tenu. Essais `Blesses`, `BlessesReseau`.
**B7. Dose de relevage** — E 2 s (`releve_dose_s`, GD §6), geste d'injection ; la dose est retirée du sac par `UHotPointPrison::ConsommerDose` (branché par la session sacs) ; en attendant, `HotPoint.Blesses.DosesEssai 1` donne une dose sans fin aux voleurs (essai du créateur). Essai `Blesses`.
**B8. Menotter, libérer, menotté à genoux** — gestes plus haut. Essais `Liberation`, `Photos`.
**B9. La mort, les PNJ** — poupée de chiffon (matière physique de Manny donnée aux civils qui n'en ont pas) ; civils : `ServeurPnjATerre`, `ServeurPnjRelever`, `ServeurMourir` du composant `UHotPointBlessure` (pnj-civils l'ajoute à sa classe de civil). Essai `Blesses` (civil n°1).

### Les soins du sac avec le pack `First_Aid_Health_Kit` (12/11, troisième vague ; GD §6 « Soins »)

**Les six questions de `TASKS/_METHODE.md` §2 (12/11)** : 1) étape 4 de `PROCEDURE.md` (lieux à braquer et leurs systèmes : les soins sont ce qu'on trouve à la pharmacie) ; 2) règle : `GAME_DESIGN.md` §6 « Soins », mise d'accord le 12/11 ; 3) existant : `Content/First_Aid_Health_Kit`, sac de S6, blessés d'IRAP, rien à construire de neuf côté 3D ; 4) fini = « il appuie sur H, marche lentement (ou s'agenouille devant la trousse), récupère +15/+35/+60, l'objet quitte le sac, vu pareil par 2 joueurs » : essais `Soins`, `SoinsReseau` ; 5) risques : réseau (le soin voyage avec chaque mouvement, serveur décide), images/s (un composant et une instance de maillage par personnage), style (objets réalistes du pack : à vérifier par le créateur, signalé), autres sessions (Personnage/Santé partagés : changements additifs) ; 6) rien à demander au créateur sauf son essai (note sur 20).

Consigne : `TASKS/SOUS-SESSIONS-ASSETS-1111.md` « Troisième vague ». Pack du créateur intégré d'après ses noms, sans essai ni photo du pack (règle du 11/11). Il est copié dans `Content/` hors Git : sur un ordinateur sans le pack, les objets ne se montrent pas, le soin marche quand même.

| Décision (12/11) | Raison | Jeu de référence |
|---|---|---|
| Une seule touche **H** : le serveur choisit le soin du sac **qui ne gaspille rien** (le plus fort dont les points ne dépassent pas ce qui manque ; sinon le plus petit qu'on a) | Pas de roue d'objets à ouvrir en pleine poursuite ; un seul geste à apprendre ; les trousses ne partent pas pour 5 points | *Apex Legends* (soin automatique selon ce qui manque), *The Division 2* (une touche de soin) |
| L'objet ne quitte le sac **qu'à la fin réussie** ; un coup reçu (GD §6) ou H de nouveau l'arrête **sans rien perdre** | Se faire tirer dessus en se soignant est une punition suffisante ; perdre l'objet en plus serait injuste | *Apex Legends*, *PUBG* (soin annulé, objet gardé) |
| Pansement et auto-injecteur : **on marche à 60 %**, ni course ni saut ; trousse : **immobile, à genoux** devant la trousse ouverte (GD : « immobile ») | Se soigner en fuyant reste possible mais lent ; la trousse (+60) se paie d'une vraie exposition | *PUBG* (marche lente en se soignant), *Apex Legends* (60 % environ), *Hunt: Showdown* |
| Le ralentissement est **prévu chez le joueur** dès H (le soin voyage avec chaque mouvement, deux drapeaux, comme la course) ; le serveur prend le plus lent du sien et de celui du joueur | Aucune secousse au début ni à la fin d'un soin, même à 100 ms ; un tricheur qui efface son soin est corrigé | méthode d'Epic (« Extending Saved Move Data ») déjà utilisée pour la course (A2) |
| Pendant un soin, **E est bloqué** (les mains sont prises) ; à terre, plaqué, menotté, en voiture, en train de relever : **pas de soin** | Une action à la fois ; à terre on se fait relever (GD §6) | *Apex Legends*, *Fortnite* |

**B10. Le choix du soin** — `UHotPointSoins::ChoisirSoin` (serveur ; le joueur fait le même choix pour sa prévision, d'après son sac et sa santé répliqués). Essai `Soins` (8 cas).
**B11. Pansement et auto-injecteur** — +15 en 2 s, +35 en 3 s (`Data/Soins.csv`), marche à 60 % (`vitesse_pct`), barre et message « Pansement — +15 — H : arrêter » ; l'objet du pack dans la main (bandage `SM_GauzeBandage1_01` main gauche, auto-injecteur `SM_HealthSyringe1_01` main droite), vu de tous sauf du joueur lui-même (première personne). Pas encore de geste des bras : l'animation du personnage (`ABP_Unarmed`) n'a qu'un créneau du corps entier ; un créneau « haut du corps » (mélange par os depuis `spine_01`) permettra de jouer, en marchant, un geste de bandage ou d'injection (gestes déjà fournis : boire de Vendors_And_Customers, `SelfHeal` d'IRAP) : demandé plus bas (S16, qui reprend les déplacements et les animations). Essais `Soins`, `SoinsReseau`.
**B12. La trousse** — +60 en 8 s, immobile, à genoux (`Revive_Normal` d'IRAP en boucle), la trousse ouverte du pack (`SM_FirstAidKit1_01`) posée au sol à 60 cm devant lui, le corps ne tourne pas. Essais `Soins`, `SoinsReseau`.
**B13. Coupé, refusé** — coup reçu, H, à terre, en voiture : arrêt, objet gardé ; refus écrits au journal ; un soin prévu par le joueur que le serveur refuse (objet parti entre-temps) est oublié chez lui (`ClientSoinRefuse`). Relever un allié : le bandage roulé `SM_PackedBandage1_01` dans la main ; dose de relevage : la seringue `SM_EnergySyringe1_01`. Essais `Soins`, `SoinsReseau`.

Ce qui sert ailleurs dans le pack (noms seulement ; à prendre par ces sessions) :

| Objets du pack | Où | Session |
|---|---|---|
| `SM_GauzeBandage1_01`, `SM_HealthSyringe1_01`, `SM_FirstAidKit1_01`, `SM_PackedBandage1_01`, `SM_EnergySyringe1_01` | Tenus pendant les soins et le relevé (S5) | S5 (fait) |
| `SM_FirstAidKit1_02/03`, `SM_FirstAidKit2_04`, `SM_AidKit1_01/02/03` | Objets de la réserve de la pharmacie et de l'armoire du commissariat ; trousses posées dans les maisons | S13 commerces, commissariat, carte |
| `SM_PainkillerBox1_01`, `SM_PainkillerBox2_02`, `SM_Pills_*`, `SM_AidPot1_01`, `SM_AidPot2_02`, `SM_AidPackage_01` | Rayons de la pharmacie (décor volable) | S13 commerces, carte |
| `SM_GauzeBandage2_02` | Pansements posés dans les maisons (fouille) | S6 sacs / fouille |
| `SM_EnergyDrinkMid1_01`, `SM_EnergyPot_01` | Nourriture des commerces (GD §6 : soigne moins) | S13 commerces |
| `Blueprints`, `Maps` du pack | Non utilisés (nos objets sont les nôtres, répliqués) | — |

### Code (S5)

- `Prison/HotPointBlessure.h/.cpp` (nouveau) : l'état répliqué des blessés et les gestes joués sur chaque machine qui affiche (pas sur un serveur dédié).
- `Prison/HotPointArrestation.*` : 2 min 30 sur place, intouchable, libération, succomber, gardiens, militaires ; plus de mannequin pivoté de 90°.
- `Prison/HotPointPrison.*` : `OnLiberationArrete`, `OnArrestationConfirmee`, doses de relevage, retour au QG en laissant le corps, départ d'un menotté = confirmation.
- `Prison/HotPointMouvement.*` : le ramper à terre (vitesses, directions, capsule couchée, figé, pas de saut).
- `Weapons/HotPointSante.*` (repris pour cette vague, Ibrahim indisponible) : plus de corps figé ni pivoté à terre ; `GetFinATerre`, intouchable, `ServeurRemettreDebout`.
- `Player/HotPointPersonnage.*` : le composant des blessés, « Libérer », « Dose de relevage », gestes des mains pendant un maintien, coup reçu = maintien annulé, vue à la troisième personne, message de son état, E = QG et Espace = suivre un allié après avoir succombé, corps qui ne tourne pas quand il est figé.
- `Data/Arrestation.csv` : 12 colonnes de plus (`liberation_*`, `corps_s`, `releve_dose_s`, `blesse_*`) ; `arrete_sur_place_s` 180 / 150 / 120.
- `Tools/arrestation/` : `irap_releve.py` (relevé du pack), `pose_menotte.py` (la pose fabriquée), `unreal.py` (lanceur, même file que les autres).
- `Content/Prison/Animations/AS_Menotte_AGenoux` (pose fabriquée).
- `Player/HotPointPersonnage.cpp`, choix de la cible de E : une chose qui ne propose rien à ce joueur (le sac porté par un autre, S6) ne cache plus celle qui propose quelque chose ; un blessé ou un menotté passe avant l'objet tombé à ses pieds (relever, libérer avant ramasser, comme Apex et PUBG). Trouvé par les essais : le sac de S6 masquait « Plaquer » et « Relever ».
- Accroupi forcé à terre : « à terre » s'ajoute au calcul d'Unreal sans écrire l'envie du joueur (un rejeu des mouvements au moment du relevé le laissait accroupi : trouvé par `BlessesReseau`).
- 12/11, soins : `Prison/HotPointSoins.h/.cpp` (nouveau : soin répliqué, choix, chronométré par le serveur, objet du pack tenu) ; `Data/Soins.csv` (nouveau ; table livrée `/Game/Prison/Donnees/DT_Soins` par `Atelier.CreerTableSoins`) ; `Weapons/HotPointSante` : `ServeurSoigner` ; `Prison/HotPointMouvement` : le soin dans chaque mouvement (drapeaux 2 et 3), marche à 60 %, immobile, ni course ni saut ; `Prison/HotPointBlessure` : à genoux devant la trousse ; `Player/HotPointPersonnage` : touche H, message et barre du soin, E bloqué pendant un soin, corps qui ne tourne pas à genoux ; le survol d'essai passe de V à **F7** (demande de S8 : V est la vue 1re/3e personne, GD §3).
- Essais (`Tests/HotPointT08aTest.cpp`) : `Soins`, `SoinsReseau` (12/11) ; `Blesses`, `BlessesReseau`, `BlessesServeurDedie`, `Liberation`, `LiberationReseau`, `Rattrapage`, `Succombe`, `BlessesCharge14`, `Photos` (nouveaux) ; `Tables`, `Arrestation`, `ArrestationReseau`, `Endurance` mis d'accord ; `Tests/HotPointT05aTest.cpp` : 4 lignes mises d'accord (à terre, on ne marche plus mais on rampe).

### Essais (11/11, tour d'Unreal n°17 ; preuve `Saved/Claude/S5/essais_final/tests.log`)

- Compilation entière `Build.bat -DisableAdaptiveUnity` : code 0.
- **`HotPoint.T08a.*` : 23/23 verts**, dont : `Blesses` (chute dos/ventre, ramper 45/30/25 cm/s, directions interdites, cadence des gestes, tenu, se relever, relever 5 s, dose 2 s, coup reçu, soins couchés, policier IA, civil n°1 : touché, relevé, poupée de chiffon ; 21 gestes chargés), `BlessesReseau` (50 ms, 1 % de pertes : **0 correction** en 8 s de ramper, relevé par l'hôte vu des deux côtés), `BlessesServeurDedie` (serveur dédié : aucun geste joué sur le serveur, **0 correction**), `Liberation`, `LiberationReseau` (5 s comptées par le serveur ; **tricheur** : libération demandée à 5 m refusée et écrite au journal), `Rattrapage` (arrivée en cours : l'invité revient de 400 m, voit l'hôte menotté avec la même fin de compte à rebours), `Succombe` (vue extérieure, confirmation, poupée, suivre un allié, retour au QG, corps 60 s), `Arrestation` et `ArrestationReseau` (2 min 30, intouchable, succomber, QG), `BlessesCharge14` (14 personnages : **+0,20 ms par image**, 1,24 → 1,44 ms), et tous les anciens (endurance, plaquage, menottes, déplacements, versions).
- Non-régression : `HotPoint.T05a.*` 4/4 ; `HotPoint.T05b.*` 3/4 (`Pistolet` rouge : erreurs écrites par `Data/Indices_Assets.csv` l.381-382 de S4, signalé) ; `HotPoint.T02c.*` : les 2 rouges connus seulement (`MonterDescendre`, `PanneauAPied`).
- Défauts trouvés par les essais et corrigés : fichiers copiés avec leur ancienne date (compilation partielle, champs décalés) ; sac de S6 qui prenait la touche E ; accroupi resté après un relevé en réseau ; policier posé vu comme « joueur » par Unreal (il a un état de joueur) ; caméra extérieure arrêtée par le policier posé ; essai d'endurance qui mesurait pendant le geste de se relever.
- `Photos` : passe sans écran (photos demandées seulement avec `HOTPOINT_CAPTURES`) ; non lancé avec écran (règle du créateur de 16 h : pas de photos de ses packs). La pose fabriquée a été photographiée avant (`Saved/Claude/S5/photos/`).

### Ce qu'on demande aux autres (S5, 11/11)

| À qui | Quoi |
|---|---|
| piste (`Heat/`) | Écouter `UHotPointPrison::OnArrestationConfirmee` (et non plus `OnArrestation`) pour la chaleur à 0, le point chaud retiré et la prime partagée entre les policiers de la liste ; un libéré reste recherché |
| S6 sacs (argent-sac) | Sur `OnArrestation`, ne plus rien saisir : le sac de l'arrêté reste sur lui, « Maj + E — Prendre son sac » pour un voleur pendant les 2 min 30 (à convenir avec S5 : le personnage transmet déjà Maj avec E) ; brancher **`UHotPointPrison::SaisirButin(Bandit, 0,9)`** (saisir 90 % du butin, garder 10 % et l'équipement, renvoyer la valeur saisie ; rien au sol) et **`TransferAuQG`** (le contenu gardé passe au nouveau personnage) ; mis à terre : il garde son sac ; tué : sac au sol 4 min ; brancher `CompterDoses` et `ConsommerDose` (dose de relevage du sac) |
| Weapons | Arrestation confirmée : il **garde ses armes équipées** (rien ne tombe) ; brancher `UHotPointPrison::TransferAuQG` pour les passer au nouveau personnage quand il retourne au QG ; plus rien à faire pour « ne plus frapper un menotté » (intouchable dans la santé) |
| pnj-civils | Ajouter `UHotPointBlessure` à la classe du civil ; `ServeurPnjATerre(Auteur)` quand il est touché, `ServeurPnjRelever()` avant de fuir, `ServeurMourir()` quand il est tué (matière physique de Manny donnée d'office) |
| S7 sons-interaction | Sons à jouer sur les gestes : chute du corps, menottes (début et fin), dose (injection), souffle du blessé, relevé |
| S4 scène de crime | Le corps de l'arrêté qui a succombé reste 60 s (`corps_s`) : craie, ruban |
| UI (T09a) | Compte à rebours au-dessus du menotté pour tous, appel de détresse (position aux alliés) ; en attendant, le message de l'écran du joueur |
| S16 pion du pack (12/11, b028e438) | `AHotPointPersonnage` hérite d'`ANarrativePlayerCharacter` (mes 39 essais restent verts). **À faire quand le pion du pack devient le pion par défaut** : 1) sa course doit appeler `UHotPointMouvement::DefinirVeutCourir` (sinon le serveur ne la voit pas) ; 2) un nœud « Slot DefaultSlot » dans son graphe d'animation (sinon aucun geste IRAP : à terre, ramper, menotté, trousse) ; puis relancer `Blesses` avec ce pion (`SurLeCreneau`) |
| S16 systèmes complets (12/11) | Un créneau « haut du corps » dans l'animation du personnage (`ABP_Unarmed` ou celle qui la remplace), pour les gestes de soin en marchant (S5 les branchera : `UHotPointSoins`) |
| S8 armes-tir (12/11) | Fait sans toi : la prison écoute le crime « Tir » (chaque tir accepté par le serveur) et coupe le soin du tireur ; rien à brancher |
| S13 commerces (12/11) | La nourriture (GD §6 : 1,6 s, sans courir, coupée par un coup) peut être des lignes de plus de `Data/Soins.csv` (`nom`, `soin_pv`, `duree_s`, `vitesse_pct`, `modele` : `SM_EnergyDrinkMid1_01`…) et de `UHotPointSoins::SoinsDuSac` : à convenir avec S5 ; objets du pack pour la pharmacie (tableau plus haut) |
| S7 sons-interaction (12/11) | Sons sur `UHotPointSoins::OnSoin` (fin réussie ou coupée) et au début (`GetSoinEnCours` change) : déchirer un pansement, piqûre, ouvrir la trousse |
| S14 interface (12/11) | La barre du soin : `AHotPointPersonnage::GetProgressionMaintien` la donne déjà pendant un soin ; touche H dans l'aide des touches |
| coordinatrice | Cuire le pack : ajouter `/Game/First_Aid_Health_Kit/Meshes` à `DirectoriesToAlwaysCook` (`Config/DefaultGame.ini`) : nos objets sont chargés par leur chemin (12/11) ; déplacer `OnLiberationArrete` et `OnArrestationConfirmee` dans Core quand elle le décide ; `Weapons/HotPointSante.*` et `Tests/HotPointT05aTest.cpp` repris par S5 pour cette vague (ajoutés aux chemins d'`enregistrer.py`) |

## Tableau de suivi (règle `TASKS/_CYCLE_COMPLET.md`)

Légende : ✅ fait (preuve) ; ⏳ en cours ou demandé à une autre session ; ❓ question posée au créateur (date) ; · pas commencé. Étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture.

Preuves : « étude §n » = partie n de `TASKS/JEU-arrestation.md` ; « fiche » = l'élément ci-dessous ; Q1 à Q5 = questions au créateur (bas de la fiche) ; « déc. 1 », « déc. 2 » = décisions du plan (`TASKS/JEU-COMPLET.md` §7) ; « ASR » = décisions attendues par la session argent-sac.

| Élément | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A1 Endurance | ✅ étude §3, §7.1 | ✅ fiche | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Endurance, EnduranceCalcul, EnduranceReseau, EnduranceTricheur | · | · | · |
| A2 Course décidée par le serveur | ✅ étude §1, §7.1 | ✅ fiche | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ EnduranceReseau, EnduranceTricheur | · | · | · |
| A3 Plaquer (policier humain) | ✅ étude §2, §4, §7.2 | ✅ fiche | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Plaquage, ArrestationReseau | · | · | · |
| A4 Plaquer et menotter (police IA, pour T07b) | ✅ étude §2, §7.2 | ❓ déc. 2 (06/11) | · | · | · | · | · | · | · | · | · | · |
| A5 Menotter | ✅ étude §2, §7.3 | ✅ fiche, Q5 A (06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Menottes, ArrestationReseau | · | · | · |
| A6 Protection après un plaquage | ✅ étude §4 | ✅ fiche | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Plaquage | · | · | · |
| A7 L'arrestation (le moment) | ✅ étude §2, §5 | ✅ fiche, Q5 A (06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Arrestation, ArrestationReseau | · | · | · |
| A8 Saisie du butin porté | ✅ étude §2, §7.4 | ❓ ASR 5.8 (06/11) | · | · | · | · | · | · | · | · | · | · |
| A9 Saisie d'un butin au sol | ✅ étude §1, §5 | ❓ ASR 5.8 (06/11) | · | · | · | · | · | · | · | · | · | · |
| A10 Armes et munitions | ✅ étude §2, §7.4 | ✅ fiche | · | · | · | · | · | · | · | · | · | · |
| A11 Mise à l'abri | ✅ étude §6, §7.5 | ❓ déc. 1, ASR armes (Q5 A reçue le 06/11) | · | · | · | · | · | · | · | · | · | · |
| A12 Réapparition : le lieu | ✅ étude §5, §8.2 | ❓ déc. 1 (Q2 A reçue le 06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Reapparition, ArrestationReseau | · | · | · |
| A13 Réapparition : la chaleur | ✅ étude §5, §8.1 | ✅ fiche, Q1 A (06/11) | · | · | · | · | · | · | · | · | · | · |
| A14 Réapparition : la protection | ✅ étude §5, §8.1 | ✅ fiche, Q1 A : aucune protection (06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Reapparition (aucune protection) | · | · | · |
| A15 Déconnexion pendant l'arrestation | ✅ étude §5, §8.3 | ✅ fiche, Q3 A et Q6 A (06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Deconnexion | · | · | · |
| A16 Trois versions (ARRÊT J1) | ✅ étude §3, §4 | ✅ fiche (commande écrite par la piste, décision du 06/11) | ✅ Arrestation.csv | ✅ lot 1-2 (27c4f505 et suivant) | · | · | · | · | ✅ Tables, Versions | · | · | · |
| A17 Mesures : journal (T10a) | ✅ étude §6, §7.6 | ✅ fiche | · | · | · | · | · | · | · | · | · | · |
| A18 Mesures : résumé et victoires (T10a) | ✅ étude §6, §8.4 | ✅ fiche, Q4 C (06/11) | · | · | · | · | · | · | · | · | · | · |
| A20 Accroupi, ramper, grimper (prédits ; confié à T08a le 07/11) | ✅ fiche (méthode A20) | ✅ fiche | ✅ Arrestation.csv | ✅ lot 3 | · | · | · | · | ✅ Deplacements (réseau à écrire) | · | · | · |
| L1 Menotté sur place 2 min 30 (S5) | ✅ GD §8, S5 | ✅ fiche S5 | ✅ Arrestation.csv | ✅ S5 | ✅ pose AS_Menotte_AGenoux | ⏳ T09a (message en attendant) | ✅ | ✅ | ✅ 11/11 | · | · | · |
| L2 Libération par un voleur (S5) | ✅ GD §9, S5 | ✅ fiche S5 | ✅ | ✅ S5 | ✅ Revive_Normal, Back_Revive_Adj | ⏳ T09a | ✅ | ✅ | ✅ 11/11 | · | · | · |
| L3 Succomber (S5) | ✅ GD §9 | ✅ | ✅ corps_s | ✅ S5 | ✅ poupée de chiffon | · | ✅ | ✅ | ✅ 11/11 | · | · | · |
| L4 Regarder ou QG (S5) | ✅ GD §9 | ✅ | — | ✅ S5 | — | ✅ message | ✅ | ✅ | ✅ 11/11 | · | · | · |
| L5 Confirmation (S5) | ✅ GD §8 | ✅ | — | ✅ S5 | — | — | ✅ | ⏳ piste, sacs, Weapons | ✅ 11/11 | · | · | · |
| B10 Choix du soin (S5, 12/11) | ✅ GD §6, Apex | ✅ fiche S5 | ✅ Soins.csv | ✅ S5 | — | ✅ message, barre | ✅ deux camps | ⏳ S6 (objets du sac) | ⏳ Soins | · | · | · |
| B11 Pansement, auto-injecteur (S5, 12/11) | ✅ GD §6 | ✅ | ✅ Soins.csv | ✅ S5 | ✅ pack First_Aid | ✅ | ✅ | ⏳ S7 sons, S8 tir | ⏳ Soins, SoinsReseau | · | · | · |
| B12 Trousse (S5, 12/11) | ✅ GD §6 | ✅ | ✅ Soins.csv | ✅ S5 | ✅ pack, Revive_Normal | ✅ | ✅ | ⏳ S7 sons | ⏳ Soins, SoinsReseau | · | · | · |
| B13 Coupé, refusé (S5, 12/11) | ✅ GD §6 | ✅ | — | ✅ S5 | ✅ objets tenus (relever, dose) | ✅ | ✅ | — | ⏳ Soins, SoinsReseau | · | · | · |
| L6 Militaires : pas de libération (S5) | ✅ GD §9 | ✅ | — | ✅ S5 | — | — | — | — | ✅ 11/11 | · | · | · |
| B1-B9 Blessés, gestes IRAP (S5) | ✅ relevé IRAP, 10 jeux | ✅ fiche S5 | ✅ blesse_* | ✅ S5 | ✅ 39 gestes | ✅ message, vue | ✅ joueurs, IA, civils | ⏳ pnj-civils, sons | ✅ 11/11 | · | · | · |
| A19 Voiture saisie (lot T08b, session conduite) | ✅ étude §1 | ✅ fiche (part de T08a) | · | · | · | · | · | · | · | · | · | · |

## Objectif

À la fin, sur le quartier gris (puis sur la ville neuve si le créateur la choisit, décision 1) :
- un policier, humain ou IA, rattrape à pied un bandit recherché grâce à l'**endurance**, le **plaque**, le **menotte**, et le butin porté est **saisi** ;
- un bandit qui s'échappe **met son butin à l'abri** en planque ;
- un bandit arrêté **réapparaît** à une planque, loin des policiers ;
- chaque partie écrit ses **mesures** (victoires par camp, poursuites, gains par minute) dans un fichier, pour régler l'équilibre (environ 50 % par camp, GD §10).

## Les éléments, un par un

Pour chacun : la règle ; ce que font le bandit, la police et les PNJ ; ce que voit et entend chaque joueur ; ce qui se passe si ça rate ; les chiffres (sourcés : numéros de la partie 9 de `TASKS/JEU-arrestation.md`) ; la place sur la carte ; les liens ; les essais. « MOYEN » = la version par défaut ; FACILE et DUR : élément A16. Les essais d'un élément sont dans `Source/HotPoint/Tests/HotPointT08aTest.cpp` (A1 à A19) et `HotPointT08aMesuresTest.cpp` (A17, A18).

### A1. Endurance (les deux camps)

- **Règle** (modèle de Payday 2 [52][53]) : une réserve de **50** unités. Courir (Maj gauche) en retire **2 par seconde** ; un **saut** en retire **2**. À zéro, on marche ; la course ne reprend qu'au-dessus de **4**. Après **1 s** sans courir, la réserve remonte de **3 par seconde**. Elle remonte dans toutes les situations où l'on ne court pas : marche, arrêt, en voiture, au sol (plaqué ou à terre). Pleine à chaque réapparition.
- **Ce qui change la vitesse**, appliqué par le même composant de mouvement (sinon le serveur et le joueur ne seraient pas d'accord) :
  - un **objet lourd** à deux mains : ni course ni saut, marche réglée selon l'objet (caisse et carton 75 %, tableau 100 %, colonne `vitesse_porteur_pct` de `Data/Sac.csv`, ASR 5.5) ; argent-sac diffuse `OnObjetLourd(Joueur, bPorte, FacteurVitesse)` (accord du 06/11) ;
  - la **mitrailleuse** en main : vitesse × 0,70 (GD §6 ; `Data/Armes.csv`, colonne `vitesse_porteur_pct` = 70) ; aucun code ne l'applique aujourd'hui ; `Weapons/` diffuse `OnArmeEnMain(Joueur, FacteurVitesse)` (demandé à Ibrahim) ;
  - le sac ne ralentit pas (ASR 5.3).
- **Bandit et police** : la même règle ; seule la réserve change selon la version (A16). **Policier IA** : le même composant et la même réserve ; il court à **6 m/s** comme un joueur (c'est le même personnage, fiche T07a l.80 ; `Joueur.csv`) ; son contrôleur (T07b) décide quand courir. **PNJ** : aucun effet.
- **Ce que voit et entend le joueur** : sa barre d'endurance, sous la santé (T09a) ; elle clignote sous le seuil de reprise ; un souffle court quand elle est vide (TS3). Les autres ne voient pas sa barre ; ils voient qu'il marche.
- **Si ça rate** (barre vide en pleine fuite) : on marche à 3,5 m/s ; le poursuivant qui court encore gagne 2,5 m chaque seconde (calcul, étude §3).
- **Chiffres** : MOYEN, 50 unités = **25 s** de course, recharge complète en **16,7 s**, reprise à 8 % ; réserve réduite (FACILE pour la police, DUR pour le bandit) = 35 unités (× 0,70, l'armure la plus lourde de Payday 2 [54]) = 17,5 s de course, recharge en 11,7 s, reprise à 11 % (les vitesses de baisse et de recharge de Payday restent les mêmes ; c'est la réserve qui change). Marche 3,5 m/s et course 6 m/s inchangées (`Joueur.csv`, proches de Payday 2 : 3,50 et 5,75 m/s).
- **Carte** : partout.
- **Liens** : T09a (barre à l'écran) ; T07b (l'IA court selon sa barre) ; argent-sac (`OnObjetLourd`) ; armes (`OnArmeEnMain`) ; sauvegarde : rien (la barre repart pleine).
- **Essais** :
  - `HotPoint.T08a.Endurance` : 25 s de course vident la réserve ; marche à vide ; reprise au-dessus de 4 ; recharge après 1 s ; un saut retire 2 ; recharge en voiture et au sol ; objet lourd : ni course ni saut, marche à 75 % ; mitrailleuse : 70 % ; Maj tenue sans bouger (forcer, Maj + E) : rien ne baisse ;
  - `HotPoint.T08a.EnduranceReseau` : 2 joueurs simulés, 50 ms, 1 % ; l'invité court 25 s puis marche ; aucune correction de position au-delà de la tolérance d'Unreal (`AGameNetworkManager::MAXPOSITIONERRORSQUARED`, `Source/Runtime/Engine/Classes/GameFramework/GameNetworkManager.h` l.117) ; le nombre de corrections est écrit ;
  - `HotPoint.T08a.EnduranceTricheur` : un client qui annonce une réserve pleine ou court à vide est ramené à la marche par le serveur, et c'est écrit au journal ;
  - `HotPoint.T08a.EnduranceCharge` : 15 personnages qui courent ; au plus **0,5 %** d'images par seconde en moins qu'avec la course actuelle (le coût de l'habillage complet mesuré par TP1, même méthode : `TASKS/_JOURNAL_TM3.md`, « TP1 vérification 6 »).

### A2. La course décidée par le serveur

- **Règle** : la course et l'endurance passent par le déplacement d'Unreal (étude 7.1) : le joueur court tout de suite chez lui, le serveur refait le même calcul et corrige s'il y a un écart. Aujourd'hui, d'après le code, la course n'est appliquée que chez le joueur (`HotPointPersonnage.cpp` l.261 et l.290) : en réseau, le serveur ferait marcher l'invité qui court. Ce défaut est corrigé ici, pour tout le monde. `EnduranceReseau` le constate d'abord sur le code actuel.
- **Bandit, police, IA** : aucune touche ne change (Maj gauche). **PNJ** : aucun.
- **Ce que voit le joueur** : un invité court sans saccade, comme l'hôte.
- **Si ça rate** (paquet perdu, écart) : le serveur renvoie la bonne position et la bonne réserve ; le jeu du joueur se recale tout seul (étude 7.1).
- **Chiffres** : écart toléré sur la réserve avant correction : 1 unité (2 %). Hypothèse sans source (PredictedMovement corrige au-delà de 2 unités par défaut d'après un extrait de recherche, mais sa page ne donne pas la valeur) ; c'est une tolérance technique, réglée par le nombre de corrections que compte `EnduranceReseau`.
- **Carte** : partout.
- **Liens** : le personnage (`Player/HotPointPersonnage.h/.cpp`, à nous depuis le 06/11) utilise notre composant de mouvement ; conduite : aucun (en voiture, la course ne compte pas).
- **Essais** : `EnduranceReseau` (A1) et `HotPoint.T08a.ServeurDedie` (critères de fin : course et endurance comprises).

### A3. Plaquer (policier humain)

- **Règle** : un policier humain **à pied** appuie sur E en regardant un **recherché** à pied, debout, non protégé, à **1,5 m** au plus (GD §8). Le bandit tombe et reste au sol **5 s**. Aucun dégât. Pas de hasard, pas d'élan : un appui hors de portée ne fait rien. Le **policier reste debout** : sans élan, il n'y a pas de chute du plaqueur (QBCore le fait tomber 0,15 s et vzn-tackle 1,5 à 2 s une fois sur trois, pour compenser leur élan à distance [64][67] : pas retenu).
- **Bandit** : au sol, il ne peut ni bouger, ni frapper, ni tirer, ni monter en voiture. Toute action maintenue en cours (fouille, ramasser, voler une voiture) s'arrête et ne rapporte rien (accord avec la session fouille ; l'arrêt existant ne teste que « à terre », `HotPointPersonnage.cpp` l.244 : il testera aussi « plaqué » et « menotté »). Il garde son sac sur le dos (seule la mise à terre fait tomber le sac, GD §4). Il **lâche l'objet lourd** qu'il porte à deux mains (`TASKS/TM3-fonctions-elements.md` l.223) : la police peut le saisir (A9), un bandit le reprendre.
- **Police** : « E — Plaquer » apparaît quand la cible est à portée. Un deuxième policier qui appuie en même temps : rien (déjà plaqué). **PNJ** : un civil témoin ne réagit pas (ce n'est pas un délit).
- **Ce que voit et entend chaque joueur** :
  - le bandit : la vue tombe au sol, un compte à rebours « Plaqué — 5 s » ;
  - le policier : « Bandit plaqué — E maintenu : Menotter » ;
  - les autres : le bandit couché (posture existante de mise à terre en J1 ; animation finale à intégrer en TA1 avant la V1) ;
  - tous : un bruit de chute et un souffle (TS3).
- **Si ça rate** : cible hors de portée, non recherchée, en voiture, à terre ou protégée : rien ne se passe, sans message d'erreur. Une demande impossible venue d'un client (trop loin, cible protégée, heure trop ancienne) est **refusée** et écrite au journal.
- **Chiffres** (MOYEN) : 1,5 m ; 5 s. Identiques à TAM_Tackle [66] (vérifié le 06/11 dans son fichier de réglages : `distance = 1.5`, `ragdollDuration = 5000`, `cooldown = 5000`). Plaquages des autres scripts : 2 à 4 m [64][65][67]. La distance se mesure sur la position de la cible à l'instant où le policier la voyait, rejouée sur 0,3 s au plus (étude 7.2 ; `Data/Tir.csv`), avec la lecture seule de l'historique de T05b (demandée à Ibrahim).
- **Carte** : partout où l'on est à pied, dedans comme dehors.
- **Liens** : chaleur et recherché (état Core) ; argent-sac (objet lourd lâché sur `OnPlaque`) ; fouille (action perdue) ; T07b (A4) ; mesures (A17) ; TA1, TS3, T09a.
- **Essais** :
  - `HotPoint.T08a.Plaquage` : à 1,4 m, plaqué 5 s, ne bouge plus, ne tire plus, sa fouille s'arrête, l'objet lourd tombe, le sac reste ; à 1,6 m : rien ; non recherché, en voiture, à terre, protégé : rien ; un policier ne plaque ni un policier ni un civil ; deux policiers en même temps : un seul plaquage ; le policier reste debout ;
  - `HotPoint.T08a.PlaquageReseau` : l'invité policier plaque l'hôte qui court ; accepté quand il le voyait à 1,4 m malgré 50 ms ; les deux écrans montrent le même compte à rebours ;
  - `HotPoint.T08a.PlaquageTricheur` : demande à 5 m, demande avec une heure vieille de 2 s : refusées et écrites au journal ;
  - `HotPoint.T08a.Rattrapage` (pour tous les états) : un joueur qui arrive en cours de partie voit le bandit plaqué et le bon compte à rebours, la barre des menottes en cours, l'icône de protection, le bandit à genoux menotté, et plus de point chaud après une arrestation.

### A4. Plaquer et menotter (police IA, pour T07b)

- **Règle** : la police IA plaque et menotte avec **les mêmes fonctions du serveur** et les mêmes chiffres que les humains (GD §8 : « un policier (humain ou IA) »). Elle ne tire jamais sur un « à interpeller » (GD §5). Sur un « armé » (par exemple un bandit qui a frappé ou tué un civil, GD §5 l.98), elle tire (T07b), puis menotte le bandit à terre avec les mêmes fonctions (A5).
- **Ce que T08a fournit à T07b** : « peut-il plaquer cette cible ? », « plaquer », « commencer à menotter », « est plaqué », « est protégé », « demander à courir ». Le délai de réaction de l'IA, sa poursuite et ses chiffres FACILE, MOYEN, DUR (vitesse, vue) restent à T07b (`Police.csv`).
- **Bandit** : comme A3 et A5. **PNJ** : aucun.
- **Ce que voient et entendent les joueurs** : comme A3 et A5.
- **Si ça rate** : comme A3 et A5 ; une IA qui perd sa cible reprend la recherche (T07a).
- **Chiffres** : ceux de A1, A3, A5 (`Data/Arrestation.csv`) ; course à 6 m/s (A1).
- **Carte** : partout où la police IA marche (maillage de navigation : T07n sur le quartier, TM3f sur la ville neuve).
- **Liens** : T07b (Ibrahim) ; Police.csv ; mesures (`ia` = 1 dans le journal) ; gardes postés (TMF décision 2) : mêmes fonctions.
- **Essais** : `HotPoint.T08a.PolicierIA` (un policier IA posé à côté d'un recherché le plaque et le menotte par ces fonctions ; ne plaque pas un non-recherché ; court à 6 m/s et s'épuise comme un joueur).
- **Bloqué par** : la décision 2 du plan (qui code T07b : ordinateur d'Ibrahim ou ce PC).

### A5. Menotter

- **Règle** : un policier (humain ou IA) maintient E **4 s** sur un recherché **plaqué** ou **à terre** (GD §6 et §8), quel que soit l'auteur de la mise à terre : police, autre bandit ou **PNJ qui riposte** (décision « comme un vrai criminel », 06/11 au soir) ; seul compte qu'il soit recherché au moment des menottes. L'action est chronométrée par le serveur. Elle s'annule si :
  - le bandit se relève (fin des 5 s du plaquage, ou relevé par un allié s'il était à terre) ;
  - le policier s'éloigne au-delà de la portée (+ 80 cm de marge, mécanisme existant), monte en voiture ou tombe à terre ;
  - le policier **reçoit un coup ou une balle** (question 5 b, validée par le créateur le 06/11 ; qui que soit le tireur : allié du bandit, PNJ, balle perdue) : un allié du bandit peut donc le sauver ; c'est une violence, qui rend l'allié « armé » (GD §5). Repères : des complices libèrent un menotté dans Jailbreak [1] et Mad City [9] ; dans DbD, le tueur peut être forcé à lâcher le survivant [41].
- **Bandit** : il voit la barre des menottes se remplir ; il ne peut rien faire seul. **Ses alliés** peuvent frapper ou tirer sur le policier. **PNJ** : aucun.
- **Ce que voit et entend chaque joueur** : le policier et le bandit voient la même barre de 4 s (« Menottes… ») ; tous entendent le cliquetis des menottes (TS3) ; les autres voient le policier penché sur le bandit (TA1).
- **Si ça rate** :
  - sur un bandit **plaqué** : il se relève et ne peut plus être plaqué pendant 5 s (A6) ;
  - sur un bandit **à terre** : il reste à terre (30 s ou relevé par un allié, GD §6) ; le policier peut recommencer tout de suite (pas de protection : la protection de GD §8 ne vise que le plaquage).
- **Chiffres** (MOYEN) : 4 s (GD §8) ; repères : animation d'environ 3,5 s de QBCore [16], 10 s de fenêtre dans Jailbreak [1].
- **Carte** : partout.
- **Liens** : arrestation (A7) ; mesures (`MENOTTES_ANNULEES`) ; chaleur (l'allié qui frappe devient « armé », piste).
- **Essais** :
  - `HotPoint.T08a.Menottes` : 4 s, arrestation ; relâcher E à 3 s : rien ; bandit relevé : annulé ; policier frappé : annulé ; policier qui s'éloigne : annulé ; bandit à terre : menotté, et après un échec on peut recommencer ; non-recherché : impossible ; bandit mis à terre par un PNJ (dégâts venus d'un civil simulé) et recherché : menotté ; mis à terre par un PNJ sans être recherché : impossible ;
  - `HotPoint.T08a.MenottesReseau` : l'invité menotte l'hôte ; 4 s mesurées par le serveur ; 10 demandes = une seule action ; un client qui annonce « fini » tout de suite : refusé.
- **Décidé** : question 5 b validée par le créateur (06/11).

### A6. Protection après un plaquage sans arrestation

- **Règle** : un bandit qui se relève d'un plaquage sans avoir été menotté ne peut plus être plaqué pendant **5 s** (GD §8). Il peut être mis à terre par une arme (GD §8 l.324).
- **Bandit** : il repart en courant (avec la réserve qui lui reste). **Police** : elle attend la fin de la protection ou le met à terre. **PNJ** : aucun.
- **Ce que voient les joueurs** : le bandit voit « Protégé — 5 s » ; les policiers voient une petite icône de protection au-dessus de sa tête (T09a), et « E — Plaquer » n'apparaît pas.
- **Si ça rate** : à la fin des 5 s, il peut de nouveau être plaqué.
- **Chiffres** : MOYEN et DUR 5 s (GD §8, TAM_Tackle [66]) ; FACILE 10 s (DbD 10.1.0 [85]).
- **Carte** : partout.
- **Liens** : T09a (icône) ; mesures (`PLAQUAGE_SANS_ARRESTATION`).
- **Essais** : dans `Plaquage` (replaquer pendant les 5 s : rien ; après : oui), `PlaquageReseau` (l'icône apparaît chez le policier invité), `PlaquageTricheur` (demande pendant la protection : refusée) et `Rattrapage`.

### A7. L'arrestation (le moment)

> **11/11 (S5)** : les « 5 s sur place » sont remplacées par **2 min 30 menotté sur place, à genoux, intouchable** (L1), la libération par un voleur (L2) et, sinon, succomber (L3) puis le choix regarder ou QG (L4). La chaleur, la prime et l'équipement attendent la confirmation (L5). Le reste de A7 (diffusion d'`OnArrestation`, policier crédité) ne change pas.

- **Règle** : les menottes finies, le serveur diffuse `OnArrestation(Policier, Bandit)` (il existe déjà). Le bandit reste **menotté sur place 5 s**, à genoux, visible de tous (question 5 a, validée par le créateur le 06/11 ; GD §8, « Déroulé », points 2 à 4, mis d'accord par la session documents le 07/11). Ensuite la saisie (A8 à A10), puis la réapparition (A12 à A14). Pendant ces 5 s d'immobilisation sur place, aucune libération n'est possible ; le sauvetage P3 ne s'applique qu'après le transfert en cellule.
- **Bandit** : il ne peut plus rien faire. **Police** : le policier qui menotte est crédité de l'arrestation (mesures ; profil et prime en version 1). **PNJ** : aucun.
- **Ce que voit et entend chaque joueur** :
  - le bandit : « ARRÊTÉ — butin saisi : N pièces » (N vient de `OnButinSaisi`, diffusé par argent-sac), puis le fondu vers la planque ;
  - le policier : « Arrestation ! Butin récupéré : N pièces » ;
  - les policiers humains : l'appel radio « [Arrestation] <bandit> arrêté par <policier>, <lieu> » (piste, accord du 06/11) ;
  - tous : le déclic des menottes (TS3) ; le bandit à genoux, mains dans le dos (TA1 ; menottes en 3D demandées à la session ressources).
- **Si ça rate** : le policier se déconnecte pendant les 5 s : l'arrestation reste acquise ; le bandit se déconnecte : A15.
- **Chiffres** : 5 s (Prison Life : l'arrêté réapparaît 5 s plus tard [14] ; Jailbreak : 10 s menotté sur place [1]) : ce délai couvre l'immobilisation avant transfert ; le sauvetage P3 intervient ensuite en cellule.
- **Carte** : là où il a été menotté.
- **Liens** : chaleur et piste (A13) ; argent-sac (A8, A9) ; armes (A10) ; mesures (A17) ; version 1 : fourgon (P1), profil « Casier » et « États de service » (GD §7, session progression, à partir de `OnArrestation`), prime (P6).
- **Essais** : `HotPoint.T08a.Arrestation` (après 4 s : événement diffusé une seule fois, bandit immobile 5 s, puis réapparition ; policier crédité) ; `HotPoint.T08a.ArrestationReseau` (vu de l'invité, bandit ou policier : les mêmes 5 s, l'appel radio, la valeur saisie, la saisie des armes, le fondu et le nom de la planque, la chaleur à 0 et le point chaud retiré ; couvre A7 à A13).
- **Décidé** : question 5 a validée par le créateur (06/11).

### A8. Saisie du butin porté

> **11/11 (S5, GAME_DESIGN §1, §4, §8 ; décision du créateur du 11/11)** : plus de saisie au moment des menottes. **Mis à terre, il garde son sac** ; menotté, le sac reste sur lui pendant les 2 min 30 (un voleur peut le lui prendre : à convenir avec S6) ; à la confirmation (L5), **90 % du butin est saisi**, il garde 10 % ; **tué**, son sac se détache et reste 4 min là où il est mort (règle du sac, S6).

- **Règle** : à l'arrestation, tout ce que le bandit porte est saisi : le sac entier (6 emplacements et ce qu'ils contiennent ; plus de poches depuis le 07/11, GD §4), l'objet lourd. Pendant les essais J1/J2, le butin saisi est retiré du monde et comptabilisé pour les mesures ; en V1, il est versé automatiquement au registre des scellés du commissariat. Aucun objet saisi n'est détruit par la règle de jeu. Ce qui est à l'abri n'est jamais touché (GD §8).
- **Qui code** : **argent-sac** vide le sac et les mains sur `OnArrestation` et diffuse `OnButinSaisi(Policier, Bandit, Valeur)` (accord du 06/11, fiche T06s) ; T08a garantit l'ordre : l'événement part **avant** la destruction du personnage.
- **Bandit** : il perd ce qu'il porte, garde sa réserve. **Police** : la valeur saisie lui est annoncée. **PNJ** : aucun.
- **Ce que voient les joueurs** : la valeur dans les messages de A7 ; le sac disparaît du dos du bandit.
- **Si ça rate** :
  - l'événement partirait après la destruction : impossible par l'ordre écrit ci-dessus, vérifié par l'essai ;
  - le bandit se déconnecte avant : A15 ;
  - si la réponse ASR 5.8 change la règle, cet élément la suit.
- **Chiffres** : aucun nouveau.
- **Carte** : là où il est arrêté.
- **Liens** : argent-sac ; commissariat (scellés, version 1) ; mesures (butin saisi).
- **Essais** : `HotPoint.T08a.Saisie` (bandit avec un sac plein et une caisse : après l'arrestation, plus rien ; la réserve intacte ; `OnButinSaisi` reçu avant la destruction, avec la bonne valeur).

### A9. Saisie d'un butin au sol

- **Règle** : un policier saisit un sac ou un objet lourd tombé au sol (« E — Saisir », maintenu **1 s** pour un sac, **2 s** pour un objet lourd : les mêmes durées que pour le ramasser, GD §4 et TMF l.223). La police ne ramasse jamais pour elle : elle saisit (accord avec argent-sac, 06/11).
- **Qui code** : **argent-sac**, sur ses objets au sol ; la règle et l'essai sont ici.
- **Bandit** : il peut le ramasser avant. **Police** : elle saisit. **PNJ** : aucun.
- **Ce que voient les joueurs** : le policier voit « E — Saisir (1 s) » ; l'objet disparaît pour tous ; « Butin récupéré : N pièces ».
- **Si ça rate** : un bandit et un policier en même temps : le premier qui finit gagne, le serveur tranche.
- **Chiffres** : 1 s et 2 s (GD §4, TMF l.223 ; dans le fichier d'argent-sac).
- **Carte** : là où l'objet est tombé.
- **Liens** : argent-sac ; mesures (`SAISIE_SOL`) ; profil « Butin récupéré » (version 1).
- **Essais** : `HotPoint.T08a.SaisieSol` (un policier saisit un sac en 1 s, une caisse en 2 s ; un bandit ne peut pas « saisir », un policier ne peut pas « ramasser » ; un bandit et un policier en même temps : le premier fini gagne ; une saisie demandée à 5 m : refusée et écrite au journal ; vu de l'invité : l'objet disparaît).

### A10. Armes et munitions à l'arrestation

> **11/11 (S5 ; décision du créateur du 11/11)** : il **garde les armes qu'il avait équipées** ; rien ne tombe (L5). Au QG, elles passent au nouveau personnage (`TransferAuQG`, Weapons).

- **Règle** : les armes portées sont saisies (GD §8). Le bandit réapparaît avec le **couteau**, le **pistolet** et **36 munitions** (GD §6, « Armes et objets » : couteau et pistolet au départ ; « Munitions limitées » : 36 au départ). Pendant les essais J1/J2, les armes supplémentaires sont retirées du personnage pour vérifier la saisie ; en V1, elles sont enregistrées aux scellés du commissariat.
- **Qui code** : `Weapons/` (Ibrahim) diffuse `OnArmeSaisie(Policier, Bandit, Arme)` pour chaque arme saisie, avant la destruction du personnage (sauf le couteau et le pistolet de départ) ; le registre des scellés d'argent-sac l'écoute (accord du 06/11). L'équipement de départ du nouveau personnage fait le reste.
- **Bandit** : il perd sa mitraillette ou sa mitrailleuse s'il en avait une. **Police** : rien. **PNJ** : aucun.
- **Ce que voient les joueurs** : le bandit réapparaît avec ses deux armes de départ (touches 1 et 2).
- **Si ça rate** : aucune arme ne tombe au sol à l'arrestation (elle est saisie, pas lâchée).
- **Chiffres** : 36 munitions (GD §6).
- **Carte** : à la planque de réapparition.
- **Liens** : armes (Ibrahim) ; argent-sac (armes mises à l'abri : question ASR) ; commissariat (scellés, version 1).
- **Essais** : `HotPoint.T08a.Armes` (un bandit avec une mitraillette et 80 munitions est arrêté : il réapparaît avec couteau, pistolet, 36 munitions ; aucune arme au sol ; vu de l'invité dans `ArrestationReseau`).

### A11. Mise à l'abri

- **Règle** : un bandit **à pied** qui porte quelque chose (sac, objet lourd) appuie sur **E — Mettre à l'abri** dans une planque ou un point d'extraction (GD l.51), puis y reste **10 s sans être vu** par la police (GD §10). Le compte repart à zéro s'il est vu (jauge pleine d'un policier IA ou étiquette rouge d'un policier humain), s'il sort de la zone, s'il est plaqué ou mis à terre, par qui que ce soit (police, bandit, PNJ qui riposte) (repères : Hunt, Arc Raiders [104][105][107]). Sans rien sur lui, le message n'apparaît pas.
  - **À pied seulement** (question 5 c, validée par le créateur le 06/11) : en voiture, la police IA ne voit pas le bandit (fiche T07a l.36) : la mise à l'abri serait sans risque ; et il faut sortir le butin pour le ranger (logique du réel, GD §3).
- **Ce qui est rangé** : le sac (plus de poches depuis le 07/11, GD §4), l'objet lourd ; ils deviennent des pièces dans la réserve du joueur (ASR 5.2 A et 5.7 A). Les armes en plus : selon la réponse à la question d'argent-sac sur les armes mises à l'abri. Le bandit reste recherché : sa chaleur ne bouge pas (seule la barre d'oubli va 2 fois plus vite en planque, GD §5). Ne plus porter de sac retire le × 0,5 de l'oubli (`OnButinPorte` faux, déjà écouté par Heat).
- **Qui code** : T08a (`Prison/`) compte les 10 s et diffuse `OnMisALAbri(Joueur)` (Core, demandé à Ibrahim) ; argent-sac range le butin et diffuse `OnButinRange(Joueur, Valeur)` ; la fouille diffuse `OnPlanque` (voiture comprise ; T08a ne compte que les joueurs à pied) et fournit `HotPointLieuxGeometrie::EstDedans` (fiche T06a, E12).
- **Police** : rien de spécial ; elle peut entrer et voir le bandit (« la planque n'est pas invincible », GD §5 l.152). **PNJ** : aucun.
- **Ce que voit et entend chaque joueur** : le bandit voit la barre « Mise à l'abri… 10 s », puis « Mis à l'abri : N pièces » et un son de caisse (TS3) ; s'il est vu : « Vu ! » et la barre retombe. Les autres voient seulement le sac disparaître de son dos.
- **Si ça rate** : vu, plaqué ou sorti : on recommence ; plaqué puis menotté : A7 et A8.
- **Chiffres** : 10 s (GD §10) ; extractions courtes des jeux : 6 à 20 s [104][106].
- **Carte** : quartier gris : 2 planques, 1 extraction (fiche T06a, E12) ; ville neuve : 6 planques, 4 extractions (`Lieux_VilleNeuve.csv`), si la décision 1 la retient.
- **Liens** : argent-sac (réserve) ; fouille (zones) ; piste (oubli) ; mesures (butin à l'abri) ; sauvegarde : la réserve est sauvegardée en version 1 (TR1, ASR 5.7).
- **Essais** : `HotPoint.T08a.MiseALAbri` (E puis 10 s sans être vu : rangé, sac vide, `OnButinPorte` faux ; vu à 7 s : zéro ; sorti à 9 s : zéro ; en voiture : rien ; sans butin : pas de message ; un policier : pas de message) ; `HotPoint.T08a.MiseALAbriReseau` (l'invité met à l'abri : les 10 s comptées par le serveur ; un client qui annonce « fini » tout de suite : refusé).
- **Bloqué par** : la décision 1 (carte) et la question d'argent-sac sur les armes (la question 5 c est validée, 06/11).

### A12. Réapparition du bandit : le lieu

> **11/11 (S5)** : la réapparition n'a lieu que si l'arrêté, après avoir succombé, **choisit le QG** (L4, touche E) ; son corps reste 60 s au sol. La règle du lieu ne change pas.

- **Règle** (question 2, réponse A du créateur, 06/11) : une **planque tirée au hasard** parmi celles où aucun policier (humain ou IA, gardes postés compris) n'est à moins de **50 m** ; s'il n'y en a aucune, la planque dont le policier le plus proche est le plus loin. Jamais au commissariat (accord avec le commissariat, 06/11).
- **Bandit** : il réapparaît debout, santé 100, endurance pleine, couteau, pistolet et 36 munitions (GD §6). **Police** : elle ne sait pas où il réapparaît. **PNJ** : aucun.
- **Ce que voient les joueurs** : le bandit voit un fondu, puis le nom de la planque (« Planque du port ») ; les autres ne voient qu'un personnage qui apparaît, hors de vue des policiers.
- **Si ça rate** (aucune planque sur la carte d'essai) : le point de départ de la carte (`FindPlayerStart`, `GameModeBase.h` l.416), écrit au journal.
- **Chiffres** : 50 m = distance de l'étiquette rouge (GD §8 l.299) ; réapparaître hors de vue : Sea of Thieves [86].
- **Carte** : lignes `PLANQUE` de `DT_Lieux` (quartier gris) ou de `Lieux_VilleNeuve.csv` (toutes à plus de 550 m du commissariat, étude §5).
- **Liens** : fouille (planques) ; police (positions des policiers) ; commissariat (jamais là) ; mesures (`REAPPARITION`).
- **Essais** : `HotPoint.T08a.Reapparition` (deux planques, un policier à 20 m de l'une : le bandit réapparaît à l'autre ; policiers près des deux : la plus éloignée ; aucune planque : point de départ ; équipement et santé de départ) ; vu de l'invité dans `ArrestationReseau`.
- **Bloqué par** : la décision 1 (quelle carte, donc quelles planques) ; la règle est décidée (question 2, 06/11).

### A13. Réapparition du bandit : la chaleur

> **11/11 (S5)** : la chaleur retombe à 0 à la **confirmation** (L5, `OnArrestationConfirmee`), plus au moment des menottes : un arrêté libéré reste recherché, sa chaleur ne change pas (GD §9). Demandé à la piste.

- **Règle** (question 1, réponse A du créateur, 06/11) : la chaleur est **remise à 0** à l'arrestation ; le statut « recherché » tombe ; son point chaud disparaît de la carte de la police.
- **Qui code** : la **piste** (`Heat/`, propriétaire de la chaleur) écoute `OnArrestation` : chaleur à 0, point chaud retiré, posture « armé » et description remises à leur valeur de départ, appel radio (accord du 06/11). Prison n'écrit jamais la chaleur ; T08a l'essaie.
- **Bandit** : il repart non recherché : personne ne peut le plaquer tant qu'il ne recommet pas un délit (GD §8). **Police** : le point chaud disparaît ; les policiers IA venus pour lui repartent s'il n'y a plus de recherché (T07a). **PNJ** : aucun.
- **Ce que voient les joueurs** : le bandit voit sa jauge de chaleur vide ; les policiers voient disparaître son point chaud.
- **Si ça rate** : si la piste ne remet pas la chaleur à 0, l'essai est rouge et la piste est prévenue.
- **Chiffres** : 0. Sources : Jailbreak, Mad City, Need for Speed Heat [2][4][10][82].
- **Carte** : la carte de la police (point chaud retiré).
- **Liens** : piste ; police IA (T07a, T07b) ; mesures (`RECHERCHE_FIN`).
- **Essais** : `HotPoint.T08a.Chaleur` (palier 3, arrêté : chaleur 0, plus recherché, plus de point chaud) ; vu de l'invité dans `ArrestationReseau` et `Rattrapage`.
- **Décidé** : question 1, réponse A (06/11).

### A14. Réapparition du bandit : la protection

- **Règle** (question 1, réponse A du créateur, 06/11) : **aucune protection** à la réapparition. La chaleur est à 0 (A13) et un non-recherché ne peut pas être plaqué (GD §8) : il est protégé tant qu'il ne recommet pas de délit. La protection de 10 s de DbD [84][85] n'aurait servi qu'avec les réponses B ou C : elle n'est pas codée, et sa colonne est retirée d'`Arrestation.csv`.
- **Bandit** : il repart libre, non recherché. **Police** : « E — Plaquer » n'apparaît pas sur lui. **PNJ** : aucun.
- **Ce que voient les joueurs** : rien de plus qu'en A13 (pas d'icône de protection à la réapparition).
- **Si ça rate** : une demande de plaquage envoyée quand même par un client (tricheur) est refusée par le serveur et écrite au journal (A3, `PlaquageTricheur`).
- **Chiffres** : aucun. **Carte** : à la planque de réapparition.
- **Liens** : piste (chaleur à 0, A13 ; nouveau délit = de nouveau recherché). La protection de **15 s des policiers** à leur réapparition (T08c, réponse 5.1 B du créateur, 06/11 au soir) est une autre règle : elle ne touche ni les bandits ni le plaquage.
- **Essais** : dans `Reapparition` (le bandit réapparu ne peut pas être plaqué ; après un nouveau délit, il le peut).
- **Décidé** : question 1, réponse A (06/11).

### A15. Le bandit qui se déconnecte pendant qu'il est plaqué, à terre ou menotté

> **11/11 (S5)** : menotté sur place qui part : l'arrestation (déjà diffusée) est **confirmée tout de suite** (L5), comme s'il avait succombé.

- **Règle** (question 3, réponse A du créateur, 06/11) : c'est une **arrestation** : le butin est saisi, le policier le plus proche est crédité (comme Jailbreak [4]). Un bandit en fuite qui se déconnecte sans être tenu suit la règle d'argent-sac (ASR 5.8 : tout tombe au sol).
  - Pourquoi ce changement par rapport au plan (l.1001 : « il tombe au sol ») : le plan parlait du bandit en fuite ; celui qui est déjà tenu par la police aurait, sinon, un moyen de priver le policier de son arrestation (Jailbreak, Payday 3 [4][38]).
  - **Mis à terre par un PNJ** (décision « comme un vrai criminel », 06/11 au soir) : avec un policier à moins de 50 m, la règle ci-dessus s'applique (le plus proche est crédité) ; **sans policier à moins de 50 m** (question 6, réponse A du créateur, 06/11 au soir) : pas d'arrestation, aucun policier crédité ; son butin **tombe au sol**, comme pour un fuyard (sac au sol d'argent-sac, fiche T06s S2), y **reste 5 min, puis disparaît** de la rue et entre au registre des scellés (règle commune à tout sac et tout objet au sol, adoptée par argent-sac le 06/11 au soir, S2, commit 9b2d7b2 ; durée ramenée à 5 min par le créateur le 07/11, commit 7ef9d92) (le créateur : « oui au sol mais il reste 20 min, après ça disparaît, ça évite de saturer le jeu »).
- **S'il revient dans la même partie** : pendant les essais J1/J2, aucune progression de test n'est persistée après déconnexion ; il repart comme après une arrestation (planque, A12 ; chaleur 0, A13).
- **Bandit** : il perd ce qu'il portait. **Police** : « Arrestation ! (déconnecté) ». **PNJ** : aucun.
- **Si ça rate** : le serveur ne voit pas la déconnexion (perte de connexion lente) : Unreal la constate à la fin du délai de connexion, et la règle s'applique à ce moment.
- **Chiffres** : aucun. Sources : Jailbreak [4], Payday 3 [38], serveurs FiveM [95].
- **Carte** : là où il était tenu.
- **Liens** : argent-sac ; mesures (déconnexions pendant une cavale, comptées à part, comme DbD [111]) ; réseau (Ibrahim : en version 1, chaleur gardée quelques minutes pour qui se déconnecte en fuite, plan l.504).
- **Essais** : `HotPoint.T08a.Deconnexion` (l'invité plaqué, à terre ou menotté quitte : arrestation créditée, butin saisi ; il revient : planque, chaleur 0 ; l'invité en fuite quitte : règle d'argent-sac ; mis à terre par un PNJ, policier à 30 m : arrestation ; sans policier à moins de 50 m : pas d'arrestation, le sac est au sol, encore là à 4 min 50 s, disparu à 5 min ; le minuteur est celui du sac au sol d'argent-sac, S2).
- **Décidé** : question 3, réponse A (06/11). Question 6, réponse A (06/11 au soir) ; butin au sol 5 min depuis le 07/11 (le créateur à argent-sac : « on redescend à 5 min », fiche T06s S2, commit 7ef9d92 ; remplace les 20 min du 06/11).

### A16. Les trois versions des chiffres (ARRÊT J1)

- **Règle** : `Data/Arrestation.csv` a trois lignes, **FACILE**, **MOYEN** (par défaut) et **DUR** (« facile » = pour le bandit). On passe de l'une à l'autre par la commande `HotPoint.Version FACILE|MOYEN|DUR`, du serveur seulement, absente de la version livrée. Elle est écrite par la piste dans `Heat/` (décision de la session d'origine du 06/11), avec un abonnement par système : T08a s'y abonne et choisit sa ligne. Elle change aussi les chiffres de la piste (oubli, piste) et ceux d'Ibrahim (vitesse et vue des policiers IA). La touche qui l'appelle est à T09a (Ibrahim).
- **Les chiffres** (tous tirés de l'étude) :

| Réglage | FACILE | MOYEN | DUR | Sources |
|---|---|---|---|---|
| Réserve d'endurance du bandit | 50 (25 s) | 50 (25 s) | 35 (17,5 s) | Payday 2 ; × 0,70 de son armure la plus lourde [52][54] |
| Réserve d'endurance du policier (humain et IA) | 35 (17,5 s) | 50 (25 s) | 50 (25 s) | idem |
| Portée du plaquage | 1,5 m | 1,5 m | 2,0 m | GD §8, TAM_Tackle [66] ; QBCore [64] |
| Au sol après un plaquage | 5 s | 5 s | 6 s | GD §8 ; esx_ktackle [65] |
| Protection après un plaquage sans arrestation | 10 s | 5 s | 5 s | DbD [85] ; GD §8 |
| Menottes | 4 s | 4 s | 3,5 s | GD §8 ; QBCore [16] |

- **Bandit, police** : les mêmes règles, des chiffres différents. **PNJ** : aucun.
- **Ce que voient les joueurs** : rien (seul le créateur change la version pendant l'essai).
- **Si ça rate** : un client qui envoie la commande : refusée, écrite au journal.
- **Carte** : —
- **Liens** : piste, Ibrahim (T07b, T09a) ; ARRÊT J1 du plan de production du jeu complet.
- **Essais** : `HotPoint.T08a.Versions` (la commande change les chiffres en cours de partie, sur le serveur et chez les clients ; envoyée par un client : refusée ; absente de la version livrée).

### A17. Mesures de partie : le journal (T10a)

- **Règle** : sur le serveur, chaque événement utile écrit une ligne dans `Saved/Mesures/arrestation.csv`.
  - **Format commun à toutes les sessions** (accord du 06/11 avec fouille, piste et argent-sac) : un fichier par système dans `Saved/Mesures/` (`fouilles.csv`, `piste.csv`, `distributeurs.csv`…), UTF-8, virgule, point décimal, une ligne d'en-tête, une ligne par événement, serveur seulement. Premières colonnes communes : `partie` (`FApp::GetSessionId()`, `Source/Runtime/Core/Public/Misc/App.h` l.292 : la même pour tous les modules du serveur), `temps_s` (`AGameStateBase::GetServerWorldTimeSeconds`), `joueur` (`PlayerId`, jamais le pseudo).
  - Nos colonnes ensuite : `evenement, camp, ia, autre, valeur, lieu, x_m, y_m, cause, posture`.
  - `cause` (pour `MIS_A_TERRE` et `ARRESTATION`) : `PLAQUAGE`, ou l'auteur de la mise à terre, `POLICE`, `BANDIT` ou `PNJ`, lu sur l'auteur de `OnMisATerre(Victime, Auteur)` (`Source/HotPoint/Core/HotPointEvenements.h` l.23, diffusé par `HotPointSante.cpp` l.128) ; `posture` : « armé » ou « à interpeller » au moment de l'arrestation (état exposé par la piste).
- **Événements** : `CONNEXION`, `DECONNEXION`, `RECHERCHE_DEBUT`, `RECHERCHE_FIN`, `RENCONTRE`, `CAMBRIOLAGE` (type de lieu, valeur), `VOL_CIVIL`, `PLAQUAGE`, `PLAQUAGE_SANS_ARRESTATION`, `MENOTTES_ANNULEES`, `ARRESTATION` (après plaquage ou après mise à terre, valeur saisie), `SAISIE_SOL`, `MISE_A_L_ABRI` (valeur), `MIS_A_TERRE` (avec la cause), `REAPPARITION`, `VOITURE_SAISIE`, `REFUS` (demande refusée d'un client, avec la raison).
  - `RENCONTRE` = un bandit « vu » (jauge pleine ou étiquette rouge) après 90 s sans l'avoir été. Les 90 s reprennent la « piste perdue » de GD §5 l.130 (90 s sans signalement ; un « vu » est un signalement).
  - Les valeurs saisies et rangées viennent de `OnButinSaisi` et `OnButinRange` (argent-sac) ; la source du dernier signalement avant une arrestation et la piste perdue sont dans `piste.csv` ; les fouilles dans `fouilles.csv` ; les forçages, retraits par carte et cartes refusées dans `distributeurs.csv` (accord du 06/11 avec la session distributeurs).
- **Images par seconde** : chaque machine (serveur et clients) écrit toutes les 10 s sa moyenne et son pire 1 % dans sa propre ligne `IPS`, comme les relevés de la ville neuve (« 93 images/s, 78 au pire 1 % »). C'est la seule ligne qu'un client écrit.
- **Qui code** : T08a (`Prison/Mesures/`), abonné aux événements Core. Le type de lieu demande le champ `TypeLieu` dans `FHotPointCrime` (Core, rempli par la fouille).
- **Bandit, police, PNJ** : rien à faire. **Ce que voient les joueurs** : rien (fichier pour le créateur et Claude Code).
- **Si ça rate** : dossier impossible à écrire : un message au journal d'Unreal, la partie continue.
- **Carte** : positions en mètres (`x_m`, `y_m`).
- **Liens** : toutes les sessions qui écrivent dans `Saved/Mesures/`.
- **Essais** : `HotPoint.T08a.Mesures.Journal` (une partie simulée écrit les bons événements dans l'ordre, avec la même `partie` que les autres fichiers ; une mise à terre par un PNJ écrit `cause` = `PNJ` ; un client n'écrit que ses images par seconde).

### A18. Mesures de partie : le résumé et les victoires (T10a)

- **Règle** : toutes les 10 min et à l'arrêt du serveur, un résumé `Saved/Mesures/resume.csv` (une ligne par point, avec `partie`), qui lit tous les fichiers de `Saved/Mesures/` :
  - **victoires par camp** (question 4, réponse C du créateur, 06/11) : le chiffre principal compte **par cavale** (une cavale commence quand le bandit devient recherché ; arrêté = victoire de la police ; chaleur revenue à 0 sans arrestation = victoire du bandit) ; à côté, **par butin** (pièces mises à l'abri contre pièces saisies) ;
  - durée moyenne d'une poursuite (de la rencontre à l'arrestation ou à la piste perdue) ; **temps avant la première rencontre** (Evolve : 2 min 23 sur une partie de 9 min 46 [115]) ; temps entre deux rencontres ;
  - arrestations par heure, dont après plaquage, après mise à terre par la police et après mise à terre par un PNJ ; part des « armés » parmi les arrêtés ; plaquages sans arrestation ; bandits mis à terre par un PNJ par heure (pour régler avec la session pnj-civils la part des volés qui ripostent, 15 % au départ, `TASKS/TM2-circulation-pietons.md` l.36) ;
  - butin mis à l'abri et butin saisi (pièces) ; gains par minute (pièces à l'abri par minute jouée en bandit) ; pièces volées par type de lieu ;
  - déconnexions pendant une cavale (à part, comme DbD [111]) ;
  - images par seconde (moyenne, pire 1 %) ; joueurs par camp et policiers IA.
- **Bandit, police, PNJ** : rien. **Ce que voient les joueurs** : rien.
- **Si ça rate** : un fichier d'une autre session absent : sa partie du résumé est vide, avec la mention « absent ».
- **Chiffres** : 10 min = 3 points pour une partie d'essai de 30 min (PR l.102) ; but de 50 % par camp (GD §10 ; Evolve 51,9 % [115], vérifié le 06/11).
- **Carte** : —
- **Liens** : piste, fouille, argent-sac (leurs fichiers ou événements) ; T10 (test entre amis).
- **Essais** : `HotPoint.T08a.Mesures.Resume` (un journal connu donne le résumé calculé à la main) ; `HotPoint.T08a.Mesures.Victoires` (une cavale finie par une arrestation, une par chaleur 0 : 50 % ; 300 pièces mises à l'abri et 100 saisies : 75 % bandit pour le butin ; une déconnexion pendant une cavale : comptée à part, pas dans les 50 %).
- **Décidé** : question 4, réponse C (06/11).

### A20. S'accroupir, ramper, grimper (déplacements prédits ; confié à T08a par personnages-joueurs le 07/11)

- **Pourquoi ici** : ces gestes changent la vitesse et la place du personnage : ils passent par le composant de mouvement de T08a, sinon le serveur et le joueur ne seraient pas d'accord (A2). Décision de personnages-joueurs (règle « Décider soi-même », 07/11) : T08a code les déplacements, personnages-joueurs (TA1) joue les gestes vus par les autres.
- **Règle** (GD §3, 07/11) : accroupi **1,8 m/s**, ramper **0,9 m/s**, grimper des obstacles jusqu'à **2,5 m** en **1,2 s** ; les policiers IA ne rampent ni ne grimpent. La corpulence reste visuelle : même capsule pour tous.
- **Touches** (tranché par la session) : **C** s'accroupir (un appui pour, un appui contre), **X** ramper (idem), **Espace** devant un obstacle de 0,6 à 2,5 m : grimper (sinon, un saut). Raison : en AZERTY, Z et W servent à avancer ; C est la touche habituelle (*Counter-Strike*, *Fortnite*) ; Espace devant un mur pour grimper, comme *GTA V* et le *Game Animation Sample* d'Epic.
- **Méthode éprouvée, vérifiée dans les en-têtes 5.8** (`Engine/Source/Runtime/Engine/Classes/GameFramework/`) :
  - **accroupi** : celui d'Unreal, déjà prédit et répliqué (`bWantsToCrouch` et `FLAG_WantsToCrouch`, `Crouch` et `UnCrouch` de `CharacterMovementComponent.h` l.1823-1829, `SetCrouchedHalfHeight` l.1836, `bCanCrouch` de `NavigationTypes.h` l.386) ; capsule de 60 cm de demi-hauteur ;
  - **ramper** : la même capsule (tranché : la carte n'a pas de passage sous un obstacle bas : une seule capsule réduite suffit ; *PUBG* et *Warzone* gardent eux aussi une forme simple pour se coucher), plus un drapeau dans chaque mouvement (`FLAG_Custom_1`, comme la course), 0,9 m/s ; la vue du joueur descend à 45 cm (caméra locale) ;
  - **grimper** : chez le joueur ET sur le serveur, dans le même mouvement (`DoJump`, appelé avant le déplacement par `CheckJumpInput` : `CharacterMovementComponent.cpp` l.6448, l.8739, l.10678), les mêmes traces cherchent un obstacle à moins de 0,9 m, haut de 0,6 à 2,5 m, avec la place pour le personnage au-dessus ; puis un **mouvement guidé** `FRootMotionSource_MoveToForce` (`RootMotionSource.h` l.549-563, `ApplyRootMotionSource` l.2807) le pose en haut en 1,2 s, en mode vol, et il repasse en marche à la fin (`ERootMotionSourceStatusFlags::Finished`, l.45-53). Epic : un mouvement guidé est ajouté séparément chez le joueur et sur le serveur, puis apparié (`Matches`) et corrigé par le serveur (`UpdateStateFrom`) : https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FRootMotionSource_MoveToForce et https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FRootMotionSource_MoveToForce/Matches ;
  - le serveur refait toujours la détection : un client qui grimpe là où il n'y a rien est ramené par une correction.
- **Bandit et police** : les mêmes gestes pour les humains des deux camps ; les **policiers IA** ne rampent ni ne grimpent (la détection ne vaut que pour un joueur). **PNJ** : aucun.
- **Endurance** (A1) : accroupi et ramper ne coûtent rien, la réserve remonte ; grimper coûte **2** (colonne `endurance_grimper`).
- **Plaquage** (A3) : accroupi ou couché : oui ; pendant l'escalade : non (« en train de grimper »).
- **Ce que voient les autres** (pour TA1) : `GetModeDeplacement()` (Debout, Accroupi, Rampe, Grimpe), lisible sur toutes les machines (répliqué) ; `GetEscalade()` : début (heure du serveur), départ, arrivée, hauteur, pour caler le geste (Motion Warping). **Police IA** : la vue baisse de 30 % (accroupi) et 60 % (couché) : le module Police (Ibrahim) lit `GetModeDeplacement()`.
- **Si ça rate** : pas de place pour se relever (sous un plafond bas) : il reste accroupi (règle d'Unreal) ; escalade refusée par le serveur : correction, le joueur est ramené en bas.
- **Chiffres** (`Arrestation.csv`, mêmes valeurs dans les 3 versions) : `accroupi_vitesse_cm_s` 180, `rampe_vitesse_cm_s` 90, `accroupi_demi_hauteur_cm` 60, `rampe_hauteur_yeux_cm` 45, `grimper_hauteur_min_cm` 60, `grimper_hauteur_max_cm` 250, `grimper_duree_s` 1,2, `grimper_portee_cm` 90, `endurance_grimper` 2.
- **Carte** : clôtures, bennes, murets, conteneurs statiques, échelles, toits accessibles (GD §3).
- **Liens** : personnages-joueurs (TA1, gestes) ; Police (vue de l'IA) ; A1, A3.
- **Essais** : `HotPoint.T08a.Deplacements` (vitesses accroupi et couché, capsule ; une boîte de 1,5 m : en haut en 1,2 s, −2 d'endurance ; une boîte de 3 m : un saut, pas d'escalade ; un plaquage pendant l'escalade refusé ; accroupi : plaqué) ; `HotPoint.T08a.DeplacementsReseau` (l'invité s'accroupit, rampe et grimpe : le serveur fait de même ; corrections comptées).
- **État (07/11, 16 h 05)** : **compilé et essayé** (lot 3, au tour de 15 h 35). `Build.bat` 0 (sans regroupement adaptatif). Essais : `HotPoint.T08a.Deplacements` vert (accroupi 1,8 m/s et couché 0,9 m/s, Maj sans effet, capsule 60 cm ; boîte de 1,5 m grimpée en 1,2 s pour 2 d'endurance, pas de plaquage pendant l'escalade ; boîte de 3 m : un saut ; accroupi : plaqué), et les 12 autres essais T08a verts ; T02c, T05a, T05b verts hors des 2 rouges connus de T02c (inchangés). Deux défauts trouvés par l'essai et corrigés : l'escalade en ligne droite traversait le coin de la boîte (maintenant en deux temps : monter le long du mur, puis avancer) ; en se relevant, Unreal reprenait la capsule par défaut d'ACharacter (88 cm) au lieu de celle de Joueur.csv (90 cm) : le personnage par défaut a maintenant la capsule de la ligne, vérifiée égale au CSV par `Tables`. **Défaut trouvé par personnages-joueurs (07/11, 16 h 20)** : le maillage du personnage par défaut était à 0 ; en s'accroupissant et en se relevant, Unreal le replace d'après lui (`Character.cpp` l.495-524), et le lissage du réseau aussi (`BaseTranslationOffset`, l.150 et l.192) : vu des autres joueurs, le corps flotterait. **Corrigé et vérifié (07/11, 16 h 35, tour de 16 h 19)** : le personnage replace lui-même son corps quand il s'accroupit et se relève (`OnStartCrouch` et `OnEndCrouch`, `Character.h` l.1008 et l.1023 : pieds au bas de la capsule d'après Joueur.csv, repère du lissage du réseau `BaseTranslationOffset` remis avec), sans dépendre du personnage par défaut ; celui-ci a aussi son maillage à −90 cm (constructeur, vu dans le journal de l'essai) et le repère est remis à jour au chargement du CSV (`CacheInitialMeshOffset`). `Build.bat` 0 ; `Deplacements` vert (corps à −60 cm accroupi, −90 cm relevé, repère du lissage égal) et les 12 autres essais T08a verts ; T05a 4/4, T05b 4/4 verts ; T02c : seulement les 2 rouges connus. **Reste : `DeplacementsReseau`** (écrit, gardé hors du dossier partagé) : au premier essai, l'invité grimpe mais pas le serveur (25 corrections). **Diagnostic (07/11 soir, tour de 16 h 33, journal `LogHotPointEscalade`)** : chez l'invité, saut demandé puis escalade commencée (montée 0,62 s, puis avance) ; sur le serveur, **`DoJump` n'est jamais appelé**, et aucune escalade n'y est refusée : le saut de l'invité n'arrive pas au serveur (`bPressedJump` jamais vrai dans `MoveAutonomous`, `CharacterMovementComponent.cpp` l.13411 ; `CheckJumpInput` appelle `DoJump` dès que `bPressedJump` est vrai, `Character.cpp`). Pistes à vérifier, dans l'ordre : le saut lancé par l'essai (`Jump` puis `StopJumping` au tour suivant) passe-t-il dans le mouvement enregistré (`SetInitialPosition`, l.12846) ; le mouvement du saut est-il fusionné ou rejeté (`CanCombineWith`, guide `bForceNoCombine`) ; sinon une demande d'escalade par le drapeau `FLAG_Custom_2`, comme la course. Le journal des refus et l'essai sont gardés hors du dossier partagé (rien d'enregistré). **Cause trouvée (08/11, dans le moteur, sans Unreal)** : `DoJump` passait en vol (`MOVE_Flying`) pour grimper ; `ACharacter::OnMovementModeChanged` appelle alors `ResetJumpState` hors chute (`Character.cpp` l.1527 et l.368), qui efface `bPressedJump` avant que le mouvement enregistré le copie (`SetInitialPosition`, `CharacterMovementComponent.cpp` l.12846, appelé par `SetMoveFor` après `CheckJumpInput`) : le drapeau du saut ne partait jamais. Le saut normal passe en chute (`MOVE_Falling`) et n'a pas ce piège. **Remède écrit (lot 4d, hors du dossier)** : `DoJump` décide toujours par les traces, mais l'escalade démarre au début du déplacement du même mouvement (`PerformMovement`), comme Unreal le fait pour `LaunchCharacter` (`HandlePendingLaunch`) ; même chemin chez le joueur, sur le serveur et en rejouant. À compiler et essayer au tour n°2 de la file d'Unreal.

### A19. Voiture saisie (lot T08b, session conduite, avec nous)

- **Règle** (GD §10) : à l'arrêt (moins de 5 km/h) avec au moins un véhicule de police à moins de 6 m pendant 5 s, la voiture d'un recherché est saisie. Le bandit **n'est pas arrêté** : il sort et s'enfuit à pied.
- **Qui code** : la détection et la voiture : **T08b** (session conduite) ; le coffre saisi : argent-sac (`OnButinSaisi`) ; la voiture rendue à son point de départ : le retour des voitures de T08c (E7), appelé par la saisie de T08b ; pas de fourrière (réponse 5.5 A du créateur à T08c, 06/11 au soir).
- **Part de T08a** : aucun plaquage ni arrestation à ce moment ; la ligne `VOITURE_SAISIE` des mesures (événement Core `OnVoitureSaisie`, qui existe déjà) ; l'essai commun ci-dessous.
- **Bandit** : il sort à pied, avec son sac. **Police** : elle peut ensuite le plaquer (A3). **PNJ** : aucun.
- **Ce que voient les joueurs** : messages et compte à rebours de T08b.
- **Si ça rate** : comme T08b le décrit.
- **Chiffres** : ceux de GD §10.
- **Carte** : sur les routes.
- **Liens** : T08b, argent-sac, T08c, mesures.
- **Essais** : `HotPoint.T08a.VoitureSaisie` (après une saisie de T08b : le conducteur n'est ni plaqué ni arrêté, il garde son sac, la ligne est écrite) ; le reste dans les essais de T08b.

### P1 à P6. La prison complète : supprimée le 11/11 (S5)

Décision du créateur du 08/11 (GAME_DESIGN §8 et §9) : **ni fourgon ni prison**. Le fourgon (P1), la cellule (P2), l'interception (P4) n'existent plus ; le sauvetage (P3) devient la **libération sur place** (L2) ; la trahison (P5) reste pour après les premiers essais (GD §9) ; la prime (P6) est partagée à la confirmation (L5). Le texte d'avant reste dans Git (commit précédent de cette fiche).

## Données : `Data/Arrestation.csv` (nouveau)

- **Colonnes** : `Name, endurance_reserve_bandit, endurance_reserve_police, endurance_baisse_par_s, endurance_recharge_par_s, endurance_pause_s, endurance_reprise, endurance_saut, endurance_ecart, plaquage_portee_m, plaquage_au_sol_s, protection_plaquage_s, menottes_s, arrete_sur_place_s, abri_s, reapparition_sans_police_m, rencontre_apres_s, resume_toutes_s`.
- **Lignes** FACILE, MOYEN, DUR (A16). Valeurs communes : baisse 2/s, recharge 3/s, pause 1 s, reprise 4, saut 2 (Payday 2 [52]) ; écart 1 (A2) ; menotté sur place 5 s (A7) ; abri 10 s (GD §10) ; réapparition à 50 m (A12) ; pas de protection à la réapparition (question 1 A, A14) ; rencontre après 90 s (A17) ; résumé toutes les 600 s (A18). En version 1, une ligne `PRISON` (90 s, 10 s, 30 s).
- **Pourquoi un fichier à nous** et pas les colonnes d'endurance de `Joueur.csv` ni celles du plaquage de `Police.csv` (prévus par le plan l.673, `_ENCHAINEMENT.md` l.103 et GD l.325) :
  - les 3 versions et les deux camps demandent plusieurs lignes ; `Joueur.csv` n'en a qu'une, partagée avec argent-sac ;
  - les chiffres du plaquage valent pour les humains et pour l'IA : un seul endroit pour les deux ;
  - `Police.csv` (Ibrahim) garde ce qui est propre à l'IA (délai de réaction, vitesse et vue par version).
  - **Autorisé** par la session d'origine (06/11) ; **demandé** à Ibrahim (les chiffres du plaquage hors de `Police.csv`) ; GD l.325 corrigé par la session documents. Les vitesses de marche et de course restent dans `Joueur.csv`.
  - T08a n'ajoute donc **aucune colonne** à `Joueur.csv`, `HotPointLigneJoueur.h` ni `DT_Joueur` : argent-sac y ajoute seul ses colonnes `sac_*` (dit à argent-sac le 06/11).

## Plan de code (étapes 3 à 9 ; écrit le 06/11 au soir, quand la session d'origine a ouvert le code)

Un lot à la fois, chacun enregistré puis compilé au tour donné par la session d'origine ; un lot n'est commencé qu'après la compilation du précédent quand il en dépend.

| Lot | Contenu | Fichiers | Essais |
|---|---|---|---|
| 1 | `Data/Arrestation.csv` (3 versions) ; le composant de mouvement (course demandée dans chaque mouvement, endurance prédite et corrigée par le serveur, saut à 2, objet lourd et arme en main) ; le composant d'arrestation (version, facteurs de vitesse, répliqués) ; le sous-système `UHotPointPrison` (version courante) ; le personnage branché dessus (fin du défaut de course en réseau) | `Prison/HotPointLigneArrestation.h`, `Prison/HotPointTableArrestation.*`, `Prison/HotPointEndurance.*` (le calcul seul), `Prison/HotPointMouvement.*`, `Prison/HotPointArrestation.*`, `Prison/HotPointPrison.*`, `Player/HotPointPersonnage.*` | `HotPoint.T08a.Tables`, `.EnduranceCalcul` (calcul seul, sans partie), `.Endurance`, `.EnduranceReseau`, `.EnduranceTricheur` ; `Atelier.CreerTableArrestation` |
| 2 | Plaquer (rejeu de l'historique de T05b), protection, menottes (avec la fouille : `ServeurDebutInteraction(Cible, bForcer, TempsVue)`, début et fin de maintien, appui simple), arrestation, 5 s sur place, réapparition (planque au hasard sans policier à 50 m, chaleur par la piste), déconnexion, versions | `Prison/HotPointArrestation.*`, `Prison/HotPointPrison.*`, `Player/HotPointPersonnage.*` | `.Plaquage`, `.PlaquageReseau`, `.PlaquageTricheur`, `.Menottes`, `.MenottesReseau`, `.Arrestation`, `.ArrestationReseau`, `.Reapparition`, `.Deconnexion`, `.Versions`, `.Rattrapage`, `.ServeurDedie`, `.PolicierIA` |
| 3 | Mise à l'abri (E, 10 s sans être vu, à pied) ; saisie au sol ; branchements vers argent-sac et fouille, sans deviner leurs règles | `Prison/HotPointMiseALAbri.*` | `.MiseALAbri`, `.MiseALAbriReseau`, `.SaisieSol` |
| 4 | Mesures de partie : `Saved/Mesures/arrestation.csv` (format commun), résumé toutes les 10 min, victoires par cavale et par butin | `Prison/Mesures/*` | `HotPoint.T08a.Mesures.*` (`HotPointT08aMesuresTest.cpp`) |

- **Branchements simples** (en attendant Core, fouille, argent-sac, piste) : les événements Core qui n'existent pas encore (`OnPlaque`, `OnMisALAbri`, `OnObjetLourd`, `OnArmeEnMain`…) restent dans la liste unique pour Ibrahim ; le code de T08a expose des fonctions du serveur (`ServeurDefinirObjetLourd`, `ServeurDefinirFacteurArme`, `UHotPointPrison::DefinirVersion`…) que leurs abonnés appelleront ; aucune règle d'une autre session n'est devinée.
- **État du lot 1 (06/11, 22 h 30)** : **compilé et essayé**. `Build.bat` code 0 du premier coup (96 s). Essais : `HotPoint.T08a.Tables`, `EnduranceCalcul`, `Endurance`, `EnduranceReseau` (le serveur fait courir l'invité : défaut corrigé ; 0 correction en 28 s de course), `EnduranceTricheur` (réserve annoncée pleine : corrigée par le serveur, écrit au journal) **verts**. Deux erreurs de mes essais corrigées en route (un allié laissé sur le chemin ; une fenêtre de mesure qui tombait sur la reprise). Anciens essais touchés par la course : `T02c` (sauf ses 2 rouges connus, `MonterDescendre` et `PanneauAPied`), `T05a`, `T05b`, `T07a` verts. Dans une longue série d'essais à la suite, `EnduranceReseau` a vu 102 corrections et `T07a.Arrivee` est tombé ; relancés seuls, les deux sont verts : charge de la machine, à surveiller. Journaux : `Saved/Claude/T08a/essais_lot1*/`. Défaut de T05a trouvé : un personnage mis à terre EN L'AIR peut marcher en retombant (la posture de `UHotPointSante` est appliquée pendant l'atterrissage, avant que le déplacement repasse en marche) : signalé à Weapons.
- **État du lot 2 (06/11, 23 h 05)** : **compilé et essayé**. `Build.bat` code 0 du premier coup. Essais **verts** : `Plaquage`, `Menottes`, `Arrestation`, `Reapparition`, `Deconnexion`, `Versions`, `ArrestationReseau` (au moment de l'appui, le serveur voyait le bandit à 2,11 m ; à l'instant vu par le policier il était à 1,31 m : plaquage accepté grâce à la position rejouée ; 10 demandes de menottes d'un coup = une seule action), et tout le lot 1 (12 essais `HotPoint.T08a.*` verts). Anciens essais touchés par E : `T02c.Interaction`, `Porte`, `Vol`, `T05a.ATerre`, `Reseau` verts ; T02c, T05a, T05b verts hors des 2 rouges connus de T02c. `T07a.Arrivee` : rouge par intermittence (3 fois sur 5) : à chaque échec, un policier IA apparaît à z 187, **hors du maillage de navigation**, et ne trouve aucun chemin ; **à prouver** (demande de la session d'origine : dans la suite de 15 h 57, avant T08a, il était vert). Analyse des 6 lancers (journaux `Saved/Claude/T08a/essais_*`) : 3 échecs sur 4 = un policier posé au point de secours hors du maillage (24 tirages sans chemin complet, puis trace vers le bas qui tombe sur un muret ou un toit : `HotPointPolice.cpp` l.419-456, z 187) ; le 4e = un policier apparu à 143 m, entré dans la zone à 24,9 s mais encore « Arrivée » au contrôle ; à 15 h 57, aucun n'était apparu à plus de 129 m. T08a ne change ni la vitesse de marche de l'IA (`MaxWalkSpeed` de `Police.csv`, `GetMaxSpeed` inchangé pour elle), ni la capsule, ni la pose à l'apparition (`AdjustIfPossibleButAlwaysSpawn` du module Police), ni la navigation (le composant d'arrestation n'est pas une forme). **Décision de la session d'origine (06/11, 23 h 20)** : l'analyse suffit, sans comparaison ; le vert de 15 h 57 était un tirage chanceux ; T07a.Arrivee est classé **rouge connu, instable, venant du module Police** (`HotPointPolice.cpp` l.419-478) ; correction demandée à Ibrahim (tableau des demandes). Ajouté pendant le tour : `CouperMaintien()` (demande de la fouille pour les gérants des commerces), une même demande répétée sur la même cible ignorée. **Pas encore écrits** : `PlaquageTricheur` en réseau, `Rattrapage`, `ServeurDedie`, `PolicierIA`, `EnduranceCharge`. **Attend d'autres sessions** : `Chaleur` (la piste remet la chaleur à 0 sur `OnArrestation`), `Armes` (Weapons : saisie des armes, refus de frapper ou tirer plaqué ou menotté).
- **Ce qui n'est pas dans le lot 1** : la mesure de coût à 15 personnages (`EnduranceCharge`) se fait avec le lot 2, sur la vraie carte, au même tour d'Unreal.

## Fichiers autorisés (session arrestation)

- `Source/HotPoint/Player/HotPointPersonnage.h` et `.cpp` (propriétaire depuis le 06/11 : composant de mouvement, composant d'arrestation, réponses à E, arrêt des actions si plaqué ou menotté).
- `Source/HotPoint/Prison/` (nouveau) : composant d'arrestation (plaqué, menottes, protection, arrestation), composant de mouvement (course, endurance, facteurs de vitesse), mise à l'abri, réapparition du bandit, lecture de `Arrestation.csv`, commande des versions ; `Prison/Mesures/` (T10a).
- `Data/Arrestation.csv` (nouveau ; autorisé par la session d'origine le 06/11, dans les chemins d'`enregistrer.py` avec `Source/HotPoint/Prison`).
- `Source/HotPoint/Tests/HotPointT08aTest.cpp`, `Source/HotPoint/Tests/HotPointT08aMesuresTest.cpp` ; en version 1, `HotPointT08dTest.cpp`.
- À tour de rôle, demandés à la session d'origine : `HotPointT03Test.cpp` et `HotPointOutilsEditeur.cpp` (création de la table d'`Arrestation.csv`).
- Cette fiche, l'étude, une ligne par étape dans `TASKS/_JOURNAL_TM3.md`.

## Fichiers interdits

- Tout `.uasset` et `.umap`.
- Les dossiers des autres sessions : on leur **demande** (tableau suivant).

## Ce qu'on demande aux autres (interfaces)

| À qui | Quoi | Pour |
|---|---|---|
| Ibrahim (`Core/`, par le créateur ; **une seule liste** pour arrestation, argent-sac, fouille, pnj-civils, commerces, piste et banque) | Pour T08a : `OnPlaque(Bandit, Policier)`, `OnMisALAbri(Joueur)` ; pour argent-sac : `OnButinSaisi(Policier, Bandit, Valeur)`, `OnButinRange(Joueur, Valeur)`, `OnObjetLourd(Joueur, bPorte, FacteurVitesse)`, `OnMunitionsTrouvees`, `OnArmeTrouvee`, `OnEpaveRetiree`, `OnArmeSaisie(Policier, Bandit, Arme)` (diffusé par `Weapons/`), `OnButinLache(const TArray<FHotPointObjetButin>& Objets, const FVector& Position, AActor* Source)` (diffusé par le module d'un PNJ tué, pnj-civils et commerces, et au besoin par `Weapons/` pour l'arme remplacée ; écouté par `Crime/Sac`, qui crée l'objet au sol ; fiche T06s, S5 ; ajouté le 06/11 au soir à la demande d'argent-sac), les interfaces `IHotPointPorteur` et `IHotPointBourse` ; pour pnj-civils et le commissariat (T08c, E9 et E10 ; ajoutés le 06/11 au soir à la demande de pnj-civils) : `OnCivilCede(AActor* Civil, AActor* Bandit)` (un civil braqué « donne » : portefeuille et code ; l'agent d'accueil ouvre la porte réservée) et `OnArmeVue(AActor* Civil, AActor* Bandit, const FVector& Position)` (un civil voit une arme sortie ; le commissariat lance `ALARME_LIEU`), diffusés sur le serveur par la classe du civil, écoutés par T08c et au besoin par la banque, les commerces et les distributeurs ; pour argent-sac (fiche T06s, S4 ; ajouté le 06/11 au soir) : `OnMessageJoueur(AActor* Joueur, const FText& Texte, FName Sorte)`, reçu du serveur par un appel `UFUNCTION(Client, Reliable)` du composant sac puis diffusé **sur la machine du joueur**, écouté par `UI/` (T09a : message en haut de l'écran, icône de téléphone) ; **à trancher par Ibrahim** : aujourd'hui Core ne diffuse rien sur un client (`Core/HotPointEvenements.h` l.5-6, `PeutDiffuser`), il faut donc une exception pour cet événement ou un canal côté client ; pour la fouille : `OnFouille`, champ `TypeLieu` dans `FHotPointCrime`. pour la piste (fiche T04b, « Interfaces », commit f155614 ; ajouté le 06/11 au soir) : dans `AHotPointEtatJoueur`, `bArmeSignalee` et `bCorrespondDescription` (répliqués à tous), `FHotPointPointChaud PointChaud` et `bTraceurActif` (`COND_OwnerOnly`) ; dans `UHotPointEvenements`, `OnSignalement(Joueur, Source, Centre, RayonCm)`, `OnRapport(const FHotPointRapport&)` (Source, Qui, Temoin, Lieu, Bandit, PositionVue, Direction, Voiture, Objet, RoleVictime, HeureObservation) et `OnBalise(IdObjet, Porteur, PositionFixe, Etat, bActive)`. Pour la banque, personnages-joueurs, pnj-civils et commerces (fiche TB1 B24, TP1 l.201 ; choix du créateur QB7 = B, GD §6 ; ajouté le 07/11) : `OnOrdreATerre(Bandit, Position)`, le geste « À terre ! » (touche F, couteau compris), diffusé par personnages-joueurs (TA1), écouté par pnj-civils et commerces (ils se couchent et n'appellent pas tant qu'un bandit armé reste dans la zone) ; nommé ainsi pour ne pas le confondre avec `OnMisATerre` (santé à zéro), accord de la banque le 07/11. | A1, A3, A7, A8, A11, A17 |
| Ibrahim (`Weapons/`) | Corriger `UHotPointSante::SurAtterrissage` : mis à terre en l'air (saut d'une voiture, balle en plein saut), le personnage retombe et peut marcher, car `LandedDelegate` est appelé avant le retour en marche (`CharacterMovementComponent.cpp`, `ProcessLanded` puis `SetPostLandedPhysics`) ; trouvé par l'essai `HotPoint.T08a.Endurance` le 06/11 au soir ; diffuser `OnArmeEnMain(Joueur, FacteurVitesse)` (mitrailleuse à 70 %, `Armes.csv`) et `OnArmeSaisie(Policier, Bandit, Arme)` à l'arrestation ; le tir sur un joueur **couché** (A20, remarque de personnages-joueurs le 07/11) : la capsule couchée garde 1,2 m de haut (la même que accroupi) ; si le tir de T05b rejoue la capsule, une balle qui passe au-dessus d'un joueur qui rampe le toucherait : quand `GetModeDeplacement() == Rampe`, ne compter que le bas de la capsule (45 cm, `rampe_hauteur_yeux_cm`) ou l'enveloppe du mannequin ; refuser de frapper et de tirer à un personnage plaqué ou menotté (`UHotPointArmes::ServeurPeutAgir`, `HotPointArmes.cpp` l.227, ne teste aujourd'hui que « à terre » : lire `UHotPointArrestation::EstImmobilise`, ou un état commun dans Core, au choix d'Ibrahim ; ajouté le 06/11 au soir) ; lecture seule de l'historique des positions (`UHotPointArmes::PositionA`) pour le plaquage, ou cet historique déplacé dans `Core/`, à son choix | A1, A3, A10 |
| Ibrahim (`Police.csv`) | Les chiffres du plaquage restent dans `Arrestation.csv` (communs aux humains et à l'IA) ; `Police.csv` garde l'IA (délai de réaction, versions de vitesse et de vue) ; pour la piste (fiche T04b, 06/11 au soir) : colonnes `tire_si_arme_seulement`, `jauge_mult_hors_description` (2) et `etiquette_hors_description_m` (20) | A4, A16 |
| Ibrahim (T07b, `Police/`) | Utiliser les fonctions de A4 ; **apparition des policiers IA** (`HotPointPolice.cpp` l.419-478, demandé par la session d'origine le 06/11 au soir) : prendre le point de secours sur le maillage de navigation (aujourd'hui une trace vers le bas qui peut tomber sur un muret, z 187, hors du maillage) et plafonner la distance d'apparition (un policier apparu à 143 m n'a pas fini son arrivée au contrôle) : cause de `T07a.Arrivee` rouge 3 fois sur 5 | A4 |
| Ibrahim (T09a, `UI/`) | Barre d'endurance ; « E — Plaquer », « E — Menotter (4 s) », « E — Saisir », « E — Mettre à l'abri » ; comptes à rebours (plaqué, menottes, protection, mise à l'abri) ; icône de protection au-dessus de la tête, vue des policiers ; messages d'arrestation ; touche des versions | A1, A3, A5 à A7, A11, A16 |
| Session d'origine | **Fait le 06/11** (commit cdef336, `TASKS/SESSIONS-SYSTEME.md`, « Git et fichiers partagés ») : `Prison/`, `Data/Arrestation.csv` et les essais `HotPointT08aTest.cpp`, `HotPointT08aMesuresTest.cpp`, `HotPointT08dTest.cpp` dans les chemins de la branche TM3 ; T08a **propriétaire** de `Player/HotPointPersonnage.h/.cpp` ; commande `HotPoint.Version` écrite par la piste. **À demander au moment du code** : le tour d'Unreal ; le tour des fichiers communs des tables (`HotPointT03Test.cpp`, `HotPointOutilsEditeur.cpp`) pour créer la table d'`Arrestation.csv` ; les autres fichiers de `Player/` (branche conduite) s'il en faut | A2, A3, A5, A16 |
| `Player/HotPointPersonnage.h/.cpp` (**à nous** depuis le 06/11 ; les autres sessions passent par T08a) | Le personnage utilise notre composant de mouvement (`SetDefaultSubobjectClass`) ; la course passe par lui (fin du réglage local, `HotPointPersonnage.cpp` l.290) ; il porte le composant d'arrestation ; E répond « Plaquer », « Menotter » et « Mettre à l'abri » comme « Relever » ; E envoie l'heure où la cible était vue ; l'arrêt des actions maintenues (l.244) teste aussi « plaqué » et « menotté » | A1 à A5, A11 |
| argent-sac (`Crime/Sac/`) | **Accepté le 06/11** (fiche T06s, L1, M1, R1, L3, S2) : vider sac et mains (plus de poches depuis le 07/11) sur `OnArrestation` ; « E — Saisir » pour la police (sac 1 s, objet lourd 2 s) ; lâcher l'objet lourd sur `OnPlaque` ; ranger dans la réserve sur `OnMisALAbri` ; diffuser `OnButinSaisi`, `OnButinRange`, `OnObjetLourd` ; fuyard qui se déconnecte : tout tombe (ASR 5.8) ; pas de fichier de mesures (leurs événements suffisent) | A1, A3, A8, A9, A11, A15 |
| fouille (`Crime/Lieux/`) | **Accepté le 06/11** (fiche T06a, E7, E12, E15, tableau « Partage ») : T08a lit les lignes `PLANQUE` et `EXTRACTION` de `DT_Lieux` et appelle `HotPointLieuxGeometrie::EstDedans` ; `OnPlanque` (voiture comprise) ; `TypeLieu` dans les crimes ; `fouilles.csv` au format commun (`partie`, `temps_s`, `joueur` en tête : intégré le 06/11) ; mise à terre, plaquage ou menottes = fouille perdue, par la fonction « neutralisé » demandée au propriétaire de `Player/` | A3, A11, A12, A17 |
| piste (`Heat/`) | **Accepté le 06/11** (fiche T04b, T3 et T6) : la commande `HotPoint.Version` est écrite par la piste, avec un abonnement par système (T08a s'y abonne pour choisir sa ligne d'`Arrestation.csv`) ; sur `OnArrestation`, chaleur à 0 (Q1 A, validée le 06/11), point chaud retiré, posture et description remises, appel radio ; `piste.csv` au format commun ; prime calculée par la piste (version 1) ; lignes FACILE, MOYEN, DUR de l'oubli et de la piste | A7, A13, A16, A17, P6 |
| commissariat (T08c) | **Accepté le 06/11** : jamais de réapparition de bandit au commissariat ; en version 1, cellules, portes, cour, sortie par le hall, butin saisi arrivé aux scellés. **Réponses du créateur à T08c (06/11 au soir)** : pas de fourrière, la saisie de T08b appelle le retour des voitures (E7) ; 15 s de protection pour les policiers à la réapparition, sans rapport avec le plaquage ; agent d'accueil braqué : porte réservée du hall seulement, le bloc garde ses 10 s (E12) | A8, A12, A14, A19, P1 à P3 |
| conduite (T08b) | La voiture saisie (détection, sortie du bandit) ; l'essai commun `VoitureSaisie` | A19 |
| pnj-civils (TM2) | **Accepté le 06/11 au soir** (noté dans `TASKS/TM2-circulation-pietons.md`). Décision « comme un vrai criminel » (06/11 au soir) : un PNJ qui riposte cesse de frapper et de tirer dès que sa cible est plaquée, à terre ou menottée (GD §6 l.179) ; il ne riposte qu'au moment du vol et ne reconnaît pas le bandit réapparu ; il ne s'en prend jamais à un policier ; ses coups et ses balles passent par `UHotPointSante::RecevoirDegats(Degats, Auteur)` sur le serveur (`Source/HotPoint/Weapons/HotPointSante.h` l.40), avec le **pion du civil** comme auteur, comme `Weapons/` le fait (`HotPointArmes.cpp` l.479 et l.652) : `ApplyDamage` d'Unreal ne toucherait pas la santé, car `AHotPointPersonnage` ne redéfinit pas `TakeDamage` (lu le 06/11) ; la cause `PNJ` des mesures en a besoin. La riposte dure au plus 10 s après le vol | A5, A12, A17 |
| personnages-joueurs (TA1) | Animations : être plaqué, au sol, se relever, à genoux menotté, policier qui menotte | A3, A5, A7 |
| sons (TS3) | Chute du plaquage, souffle à endurance vide, cliquetis et déclic des menottes, son de caisse de la mise à l'abri | A1, A3, A5, A7, A11 |
| ressources | Un modèle libre de menottes (aux poignets du bandit à genoux), licence notée | A7 |
| documents (étape 12) | **Accepté le 06/11** (liste L0, entre dans `GAME_DESIGN.md` avec L0) : GD12 (§8 l.311-312 : 5 s menotté sur place, coup ou balle qui annule les menottes, planque au hasard sans policier à moins de 50 m, jamais au commissariat, chaleur à 0, aucune protection, bandit tenu qui se déconnecte = arrêté) ; GD19 (§10 l.336 et l.338 : mise à l'abri à pied seulement, victoire par cavale avec le butin à côté) ; GD15 (l.313 : la prime est celle des policiers, GD §5 l.139) ; GD16 (l.325 : chiffres dans `Arrestation.csv`, déjà fait) ; PR10 (`TASKS/JEU-COMPLET.md` l.773 : voiture saisie dans T08b) | étape 12 |

## Ce que les autres demandent à T08a (propriétaire de `Player/HotPointPersonnage.h/.cpp`)

| De qui | Quoi | Accord |
|---|---|---|
| fouille (fiche T06a, E4), 06/11 | 1. `ServeurDebutInteraction(Cible, bForcer, TempsVue)` : l'état de Maj part avec la demande (et, pour le plaquage, l'heure où la cible était vue : une seule demande pour les deux) ; `bForcer` ne compte que si le joueur va au plus à la vitesse de marche à ce moment ; le serveur le garde jusqu'à la fin du maintien. 2. `EstForcageDemande()` : la valeur gardée pendant un maintien, sinon la touche Maj locale (affichage). 3. `GetCibleMaintenue()` en lecture. 4. Appeler `IHotPointInteractif::DebutMaintien(this)` au début d'un maintien et `FinMaintien(this, bTermine)` à chaque fin ou changement de cible : relâcher, fin réussie ou annulée (« neutralisé » compris), nouvelle demande qui remplace l'ancienne (l'ancienne d'abord), `MonterDans`, `EndPlay`. 5. Option `HotPoint.Interaction.AppuiSimple` : un appui lance, un second arrête. | **D'accord** (06/11), fait avec le code de T08a. Précision : tenir Maj sans bouger ne coûte pas d'endurance (seule la vitesse de course en coûte), donc forcer (Maj + E) ne vide pas la barre. Essais ajoutés dans `HotPoint.T08a.Endurance` (Maj tenue à l'arrêt : rien) et repris par la fouille pour le reste. |

## « Comme un vrai criminel » : ce que ça change (décision du créateur du 06/11 au soir, GD §5 et §6)

Tout civil ou PNJ peut être volé, braqué, frappé ou tué ; le frapper, le blesser ou le tuer est une **violence** : le bandit devient « armé » et la police tire (GD §5 l.98). Parfois le volé frappe ou tire (15 % des volés au départ, partagés entre frapper et tirer : `TASKS/TM2-circulation-pietons.md` l.36). Un joueur n'est jamais tué : santé à zéro = mis à terre (GD §6 l.178-179). Vérifié élément par élément le 06/11 au soir :

| Élément | Effet | Changement |
|---|---|---|
| A1 Endurance | Fuir un PNJ coûte la même endurance ; la santé ne change pas la vitesse | aucun |
| A3 Plaquer | Un bandit « armé » reste plaquable par un policier humain (GD §8 l.322) ; un PNJ ne plaque jamais | aucun |
| A4 Police IA | Sur un « armé », elle tire (GD §5), puis menotte le bandit à terre avec les mêmes fonctions | précisé |
| A5 Menotter | Un recherché à terre se menotte, **quel que soit l'auteur** de la mise à terre (police, autre bandit, PNJ qui riposte) ; mis à terre par un PNJ **sans être recherché** (vol raté) : pas de menottes (GD §8 l.302) ; une balle de PNJ sur le policier annule aussi (Q5 b), mais le PNJ cesse de frapper et de tirer dès que sa cible est plaquée, à terre ou menottée (demandé à pnj-civils) | précisé, essais ajoutés |
| A8, A9 Saisie | Mis à terre par un PNJ, le bandit lâche son sac (GD §4 l.78) : la police le saisit au sol (A9) ou un bandit le reprend ; objets volés aux civils, portefeuilles des corps fouillés et cartes bancaires partent avec le sac à l'arrestation (argent-sac) | aucun |
| A10 Armes | Une arme prise à un PNJ est saisie comme les autres | aucun |
| A11 Mise à l'abri | Mis à terre par un PNJ : le compte repart à zéro ; un PNJ qui le voit n'est pas la police (son appel est un signalement de la piste, GD §5 l.115) | précisé |
| A12 Réapparition | Les gardes postés comptent comme policiers pour les 50 m ; aucun PNJ ne reconnaît ni n'attaque le bandit réapparu (la riposte n'a lieu qu'au moment du vol, TM2 l.36 ; demandé à pnj-civils) | précisé |
| A13, A14 Chaleur | 0 aussi après un civil tué (la réponse 1 vaut pour tous) ; la gravité va au casier en version 1 (GD §7) | aucun |
| A15 Déconnexion | Mis à terre par un PNJ, sans policier à moins de 50 m : pas d'arrestation, butin au sol 5 min, puis il disparaît (question 6, réponse A du créateur ; 5 min depuis le 07/11 (le créateur à argent-sac : « on redescend à 5 min », fiche T06s S2, commit 7ef9d92 ; remplace les 20 min du 06/11)) | décidé |
| A17, A18 Mesures | Colonnes `cause` et `posture` ; résumé : arrestations après mise à terre par un PNJ, part des « armés » parmi les arrêtés, mises à terre par un PNJ par heure | ajouté |
| Chiffres (`Arrestation.csv`) | Aucun ne change : les 30 s à terre (GD §6) laissent le temps des 4 s de menottes ; la réserve d'endurance et le plaquage ne dépendent pas de la santé | aucun |

## Règles du QG du 07/11 : ce qui change pour T08a (fusion d7c74dae ; règle « Décider soi-même » du créateur, 07/11)

La règle la plus récente gagne (CLAUDE.md, « Priorité ») : la fiche est mise d'accord ici. Les choix ci-dessous sont **tranchés par la session** (décision, raison, jeu de référence), comme le demande la règle « Décider soi-même » (`TASKS/SESSIONS-SYSTEME.md`, commit 909b034) ; le créateur en est informé.

| Règle du 07/11 (GAME_DESIGN) | Ce que T08a en fait | Décision et raison | Référence |
|---|---|---|---|
| §3 : s'accroupir (1,8 m/s), ramper (0,9 m/s), grimper (obstacles jusqu'à 2,5 m, 1,2 s) ; les policiers IA ne grimpent pas | Endurance (A1) : accroupi et ramper **ne coûtent rien** et laissent la réserve remonter ; **grimper coûte 2**, comme un saut. Le composant de mouvement refuse déjà la course accroupi (`CourseAutorisee`) | Grimper gratuit ferait des poursuites en boucle autour des murets ; le coût d'un saut garde une seule règle simple | Payday 2 (le saut coûte de l'endurance), *Breath of the Wild* (grimper coûte de l'endurance) |
| §3 (suite) | Plaquage (A3) : un bandit accroupi ou qui rampe **se plaque** ; pendant les 1,2 s d'escalade, **non** (il n'est plus au sol) ; arrivé en haut, il se plaque si un policier y monte | Ramper pour éviter le plaquage serait une parade gratuite | Jailbreak (on arrête au contact, quelle que soit la posture) |
| §3 (suite) | Les gestes eux-mêmes ne sont pas dans T08a ; ils doivent passer par `UHotPointMouvement` (des modes de déplacement prédits, comme la course), sinon le serveur et le joueur ne seraient pas d'accord : point d'appel offert à la session qui les code | Un seul composant de mouvement pour tout ce qui change la vitesse | Méthode d'Epic (étude 7.1) |
| §4 : plus de poches ; le sac a 6 emplacements ; mis à terre, tout le sac tombe ; argent sans plafond | Saisie (A8) : à l'arrestation, **tout le sac** et l'objet lourd sont saisis (argent-sac) ; « poches » ne vaut plus | Suit la règle d'argent-sac | — |
| §4 : dépôt direct au QG depuis des points de la carte, si le bandit n'est pas traqué | Pas dans T08a (autre façon de mettre à l'abri, session argent-sac ou lieux) ; les mesures (A17, A18) comptent ce butin comme « à l'abri » s'il passe par `OnButinRange` | Une seule mesure du butin rangé | — |
| §6 : armure (police +100 ; bandit +30/+50/+70) perdue à la mise à terre ; à l'arrestation, gilet acheté et plaques renforcées **rendus**, gilet de police et plaques de rechange **saisis** | Saisie (A10) : la liste suit cette règle (module de l'armure et Weapons) ; « E maintenu 4 s » sur un policier à terre pour prendre son gilet passera par la réponse à E du personnage (fichier de T08a) : le point d'appel sera ajouté quand la session de l'armure le demandera | Le personnage répond à E pour tout ce qui le concerne (relever, plaquer, menotter, gilet) | — |
| §6 : se cacher (arbre, buisson, conteneur, benne) ; la police fouille les cachettes | Plaquage et menottes : un bandit caché **ne se plaque pas** (il n'est pas à pied dehors : `ArrEstAPied`) ; trouvé et sorti, il redevient plaquable | Personne ne plaque à travers un conteneur | — |
| §8 : recherché si le sac visible dépasse 200 $ ou avec un objet lourd en main | Aucun changement de code : T08a lit le statut « recherché » de Core | — | — |
| §6 : protection du débutant (sac d'un niveau 3 ou moins non pris par un bandit) | Aucun effet sur l'arrestation (la police l'arrête normalement) | — | — |

## Liens avec le reste du jeu (étape 8)

- **Chaleur et recherché** : seul un recherché se plaque et se menotte ; arrestation → chaleur 0 (Q1 A, 06/11) ; l'allié qui frappe un policier devient « armé ».
- **Arrestation et saisie** : A7 à A10 ; voiture saisie : A19.
- **Argent et sac** : saisie (A8, A9), réserve (A11), objet lourd (A1, A3).
- **Sauvegarde** : pendant les essais J1/J2, les données de test ne sont pas persistées entre sessions. En V1 (TR1 et Nakama) : la réserve (argent-sac) ; le casier et les états de service (profil, GD §7, session progression, à partir de `OnArrestation`) ; la peine en cours (P2).
- **Réapparition et recharge** : A12 à A14 ; les lieux ne changent pas à l'arrestation.
- **Assets (vérifiés le 07/11 au soir, `SESSIONS-SYSTEME.md` « 2 bis »)** : déjà sur le disque, sans rien acheter : plaquer et mettre au sol (`Tackle`, `Takedowns`, paires _A et _V), se relever (`Ragdoll`), s'accroupir et grimper (`Crouch`, `Traversal`), bruit du plaquage (`Foley/Body`, `Combat`), tous dans `Assette/Exemples/GameAnimationSample` ; cellules de la prison (`QAPoliceStation` : `BP_Cell`, `BP_DoorCell`). Demandés au créateur (`DEMANDES-ASSETS.txt`, partie « arrestation (suite 2) », 3 propositions chacun) : bruit des menottes et souffle de l'essoufflé (Freesound CC0 d'abord) ; restent demandés plus haut : menottes en 3D, gestes de menottage. **Ajout du 08/11 (packs fournis, catalogues `Saved/Claude/Ressources/Packs_0811/`)** : `Content/IRAP` (squelette UE4, à recibler sur Manny avec l'IK Retargeter) donne **ramper** (A20 : `Front_Crawl_Forward`, `_Left`, `_Right` ; version sans `_RM`, le déplacement restant décidé par le serveur), le **bandit à terre** (`Front_Knocked`, `Back_Knocked`, `*_Injured_Idle`) et **se relever** (`Front_Revive`, `Back_Revive`, `Revive_Normal`, `Revive_Injection`, rôle relevé ou relevant à voir dans l'éditeur) ; ramper n'est donc plus à demander. `Content/Crime_Scenes` donne les **sachets de scellés** du butin saisi (A8, A9 : `SM_Evidence_Package_1`, `_1_closed`, `_2`, `_3`) et les boîtes de scellés du commissariat (`SM_Evidence_Box_1` à `_5`).
- **Heure du jeu** : aucun effet (l'arrestation marche de jour comme de nuit). Les effets de l'heure sur le jeu sont déjà une question de GD §16 l.417 ; elle ne touche pas ce système.

## Critères de fin (tous obligatoires)

- [x] Les réponses du créateur aux 5 questions sont écrites dans cette fiche et dans l'étude (06/11 : 1 A, 2 A, 3 A, 4 C, 5 A).
- [x] La réponse du créateur à la question 6 (ajoutée le 06/11 au soir) est écrite dans cette fiche et dans l'étude (A ; butin au sol 5 min depuis le 07/11).
- [x] Compilation `Build.bat` : code de sortie 0 (S5, 11/11).
- [ ] (S5, 11/11 : `HotPoint.T08a.*` 23/23 verts, dont serveur dédié, tricheur et rattrapage pour les blessés et la libération ; restent la mise à l'abri A11 et les mesures A17-A18, hors S5) Essais `HotPoint.T08a.*` et `HotPoint.T08a.Mesures.*` verts (A1 à A19), dont réseau (2 joueurs simulés, 50 ms, 1 %), serveur dédié simulé (`HotPoint.T08a.ServeurDedie` : courir jusqu'à l'épuisement, plaquer, menotter et mettre à l'abri en jouant comme client d'un serveur séparé), joueur tricheur, rattrapage.
- [ ] Les 5 rouges connus de `main` ne sont pas aggravés ; aucun essai vert d'une autre session ne devient rouge (`HotPoint.T02c.*`, `HotPoint.T05a.*`, `HotPoint.T07a.*` surtout : la course change).
- [ ] Les trois versions sont prêtes pour l'ARRÊT J1.
- [ ] Le tableau de suivi est à jour ; l'essai du créateur (note sur 20 et une phrase) ; revue « rien ne manque » par un agent neuf.

## Questions au créateur (posées le 06/11, en une fois ; réponses le 06/11)

**Réponse du créateur (06/11, au soir)** : « Oui, je valide tout » : **1 A, 2 A, 3 A, 4 C, 5 A** (les trois petites règles). Les éléments A5, A7, A11 à A15 et A18 sont écrits avec ces réponses.

Détail et sources : `TASKS/JEU-arrestation.md` partie 8.

1. **La chaleur après l'arrestation** — A : remise à 0 (Jailbreak, Mad City, Need for Speed) ; B : un palier de moins ; C : gardée. **Recommandé : A.**
2. **Où réapparaît le bandit arrêté** — A : une planque au hasard, sans policier à moins de 50 m ; B : une base fixe des bandits (Jailbreak : les joueurs détestent la police qui attend à la sortie) ; C : devant le commissariat (piège). **Recommandé : A.**
3. **Le bandit plaqué, à terre ou menotté qui se déconnecte** — A : c'est une arrestation (Jailbreak, Payday 3) ; B : son sac tombe au sol ; C : rien. **Recommandé : A.**
4. **Ce qui compte comme une victoire** (but : 50 % par camp) — A : par cavale (arrêté = police ; chaleur revenue à 0 = bandit) ; B : par butin (à l'abri ou saisi) ; C : les deux, A en chiffre principal. **Recommandé : C.**
5. **Trois petites règles nouvelles** : (a) le bandit reste 5 s menotté sur place avant de réapparaître (tout le monde voit l'arrestation) ; (b) un coup ou une balle sur le policier annule les menottes (un allié peut sauver) ; (c) la mise à l'abri se fait à pied seulement. — A : oui aux trois ; B : non aux trois ; C : une par une (dis lesquelles). **Recommandé : A.**
6. **Le bandit mis à terre par un PNJ, sans policier à moins de 50 m, qui se déconnecte** (ajoutée le 06/11 au soir, après ta décision « comme un vrai criminel ») — A : son butin tombe au sol, comme pour un fuyard (règle d'argent-sac) : aucun policier n'avait gagné l'arrestation ; B : c'est quand même une arrestation (butin saisi, aucun policier crédité). **Recommandé : A.** Avec un policier à moins de 50 m, ta réponse 3 s'applique : c'est une arrestation.
   **Réponse du créateur (06/11 au soir)** : « oui au sol mais il reste 20 min, après ça disparaît, ça évite de saturer le jeu » : **A**. Durée au sol : 5 min depuis le 07/11 (le créateur à argent-sac : « on redescend à 5 min », fiche T06s S2, commit 7ef9d92 ; remplace les 20 min du 06/11).

Décisions du plan qui bloquent aussi ce système (posées par la session d'origine, pas reposées ici) : décision 1 (carte), décision 2 (qui fait la police IA) ; et les questions d'argent-sac ASR 5.8 et « armes mises à l'abri ».

## Rapport de l'agent (10 lignes maximum)

- **S5 (11/11)** : fiche d'accord avec GAME_DESIGN §8-9 (2 min 30 sur place, libération, succomber, regarder ou QG ; prison supprimée) ; tout IRAP branché (joueurs, policiers IA, civils) ; pose « menotté à genoux » fabriquée ; 23/23 essais T08a verts (réseau, dédié, rattrapage, tricheur, charge 14), T05a 4/4. Reste : essai du créateur (note sur 20), revue « rien ne manque », gestes et menottes professionnels (DEMANDES-ASSETS.txt), branchements des autres (piste, S6, Weapons, pnj-civils).

- Fait : étape 1 (`TASKS/JEU-arrestation.md`, 118 sources, en-têtes 5.8 vérifiés) ; étape 2 (cette fiche : 19 éléments et 6 de version 1) ; relecture par un agent neuf, manques corrigés ; accords avec piste, fouille, argent-sac, commissariat ; 5 questions posées.
- Preuve : les deux fichiers ; ligne du 06/11 dans `TASKS/_JOURNAL_TM3.md`.
- Réponses du créateur reçues le 06/11 au soir : les 5 recommandations validées (1 A, 2 A, 3 A, 4 C, 5 A), écrites dans la fiche et l'étude.
- Décision « comme un vrai criminel » (06/11 au soir) vérifiée : aucun chiffre ne change ; menottes, mise à l'abri, réapparition, mesures (`cause`, `posture`) et prime précisées ; demande à pnj-civils ; question 6 répondue (A ; butin au sol, 5 min depuis le 07/11, puis il disparaît).
- Reste : les étapes 3 à 12 (tour d'Unreal et tour des fichiers des tables donnés par la session d'origine) ; décisions 1 et 2 du plan et questions d'argent-sac (ASR 5.8, armes mises à l'abri).
- Risques : la course passe par un nouveau composant de mouvement : les essais T02c, T05a et T07a sont à relancer ; le défaut réseau de la course (lu dans le code) touche aussi les autres sessions.
- Budget consommé : étude et fiche, sans Unreal.
