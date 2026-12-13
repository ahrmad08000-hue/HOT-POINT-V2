# TJ1 — Le joueur à pied sur le pack RPG_Engine (étape 0)

| Champ | Valeur |
| --- | --- |
| Statut | **en cours** : temps A **fait** le 14/11 à 14 h 15 (ancien joueur retiré, compilation verte, `Tools\Jouer.bat` contrôlé) ; temps B en cours (journal de bord plus bas) |
| Agent | session « Joueur » (Claude Code, Fable 5.2), lancée par le chef le 14/11 |
| Réseau | le serveur décide (dégâts, chaleur, arrestation, sac : inchangés) ; filet d'essais réseau avant et après le retrait |
| Branche | celle des sessions, `agent/claude/TM3-ville-neuve` (`Tools/ville_neuve/enregistrer.py`) |
| Dépend de | temps B : le feu vert du chef (le créateur dit quelle copie du pack utiliser) |

## REPRISE DU 16/11 (arrêt du 16/11 à 00 h 11, demandé par le créateur)

Mots du créateur, transmis par le chef (16/11, 0 h 05) : « je vais y aller dormir une fois que tous les agents ont fini, ne leur attribue pas de nouvelles tâches […] éteins mon PC lorsque les agents auront fini. Demain matin on continue. » Code compilé, aucun Unreal ouvert, tout est poussé. Essais au dernier palier : `HotPoint.TJ1` et `TU1` : 6 verts, 0 rouge ; lot large du palier e3 : 123 verts.

**Fait le 15/11 et dans la nuit** (détail dans le journal de bord plus bas, du plus récent au plus ancien) :

- Restes du réseau : compteur de balles sous retard, trait arrêté par les personnages, essai `T05b.Reseau`.
- **e1** une seule vie, la nôtre (`c1ab9fb0f`) ; **e2** le joueur du pack vole, conduit et quitte nos voitures (`a3e03082c`) ; **e3** le gilet encaisse d'abord, pour tous, et notre interface reste au volant (`c58ba1dae`).
- **Audit de faits** des 65 lignes de la grille (`TASKS/AUDIT-joueur-etat-1511.md`, `7f4afdbbc`) : la dispersion est un faux-semblant (le réticule suit notre table, la balle suit le pack) ; tout le déplacement est celui du pack.
- **Banc d'essai du saut, partie A, commencé** : touche **F6** dans `Tools\Jouer.bat` (d'origine / entre-deux / cible, nom affiché en haut à gauche), réglages dans `Data/Corps.csv`, mesure de chaque saut par le jeu.

**GEL en vigueur (décision du chef après la note du créateur, 15,9/20)** : aucun changement de tir, de visée ni de déplacement ; pas de point e4. Le banc ne change rien par défaut (réglage « d'origine »).

**Banc A : ce qui est mesuré** (jeu seul, 120 images par seconde, `Tools/joueur/controle_corps.py`, `bilan_corps.ps1 -Dossier corps_A`) :

| | D'origine (le pack) | Entre-deux | Cible |
|---|---|---|---|
| Réglages | saut 550 cm/s, gravité 1,0, contrôle en l'air 0,25, freinage en chute 0 | 571 ; 1,39 (descente ×1,2) ; 0,25 ; 600 | 555 ; 1,57 (descente ×1,4) ; 0,2 ; 300 |
| Saut sur place : hauteur, montée, en l'air | 154 cm ; 0,57 s ; 1,13 s | 120 cm ; 0,42 s ; 0,81 s | 99 cm ; 0,36 s ; 0,67 s |
| Saut en courant (500 cm/s), touche tenue | 564 cm | 405 cm | 336 cm |
| Même saut, touche lâchée au décollage | 566 cm (aucun freinage en l'air) | 217 cm | 272 cm |
| Saut sur place puis avancer en l'air | 127 cm gagnés | 65 cm | 38 cm |
| Double saut (2e appui à 0,30 s) | 276 cm ; 1,62 s en l'air | 228 cm ; 1,25 s | 196 cm ; 1,10 s |
| Élan au sol | 2 013 cm/s, 20,9 m | inchangé | inchangé |

Relevé des valeurs du pack que l'audit donnait « non relevé » : accélération 800 cm/s² (90 % de la vitesse en 0,61 s), freinage à pied 2 000 (arrêt en 0,27 s et 55 cm), frottement au sol 5, deux sauts permis (c'est le double saut), pas d'appui long, pente franchie 45°, marche montée 45 cm, déplacement standard d'Unreal (pas de classe à lui). Saut mis en mémoire et tolérance au bord : le pack n'en a pas, et un appui en l'air y déclenche le double saut.

**Premier constat du banc A** : la cible du rapport (1,0 m en 0,36 s, 0,66 s en l'air) est atteinte en jeu seul par les seuls réglages, sans toucher au pack.

**[RÉGLÉ le 16/11 à 09 h 43 : c'était ma sonde (commande lancée par Python), plus une vraie correction de 2 à 3 cm par saut, corrigée ; à 100 ms : 0 correction, même saut sur les 3 machines ; voir le journal de bord.]** Ce que j'écrivais hier : **DÉFAUT TROUVÉ, NON RÉGLÉ : en réseau le réglage n'arrive pas au serveur.** Essai serveur dédié + 2 clients avec 100 ms (`essai_serveur_dedie.ps1 -Deroule corps -Retard 100`, `Saved/Claude/TJ1/dedie_corps`) : le serveur est resté sur « d'origine » pour les trois réglages ; chez le sauteur, 7 corrections en « d'origine », 50 en « entre-deux », 55 en « cible », et ses sauts sont ramenés vers ceux du serveur (1,00 s en l'air au lieu de 0,67). Piste : la demande du joueur au serveur (`ServeurChoisir`) n'apparaît pas dans les envois de son journal ; cause non cherchée (arrêt de fin de journée). **Donc : F6 ne se juge qu'en jeu seul (`Jouer.bat`) pour l'instant.** À savoir aussi : le serveur compte 196 corrections dans cet essai, à comprendre (elles existent peut-être déjà sans le banc : jamais mesuré avant).

**Reste à faire, dans l'ordre (ordre du chef)** :

1. Banc A : réparer l'envoi du réglage au serveur, puis deux clients à 100 ms (même saut chez l'autre joueur, nombre de corrections ; si la gravité de descente posée image par image ne tient pas, l'écrire : il faudrait donner un parent C++ au personnage du pack) ; animations image par image (pieds, réception, saut coupé) ; double saut et élan avec « cible » ; franchissement automatique rendu volontaire ou non.
2. Partie B : personnage standard à nous avec les animations de Game Animation Sample, mêmes cibles, vitesses de notre table (350 et 600), carte d'essai, lanceur `Tools\Essai_corps_B.bat` ; point au chef au bout d'une heure si c'est bloqué.
3. Planche de mesures A contre B, sans conclure ; le créateur essaiera les deux à l'aveugle.
4. Plus tard : brancher le modèle d'arme de l'atelier B (dispersion, même tirage chez le joueur et le serveur). Demandé avant le gel et pas commencé : aucune force de l'ordre ne déclare de délit (attention : un « délit » sert aussi de signal au monde, les civils fuient un tir : séparer les deux) et la liste de ce que le code laisse voler à un policier (relevé commencé : fouille des lieux, sac d'un civil et sac au sol refusés à la police ; voiture garée permise).

**Pas vérifié** : la sensation de chaque réglage (personne ne l'a essayé) ; les animations de saut avec un saut plus court ; le banc en réseau (voir défaut) ; pentes et escaliers ; un policier joueur en jeu avec son gilet de service ; armes après une réapparition en réseau (le serveur en compte 0) ; fluidité de la voiture vue par l'autre joueur.

**Ce qui attend le créateur** : rien de bloquant. Il peut essayer F6 dans `Jouer.bat`, sans noter avant que le banc soit complet. Sa décision viendra après la planche A contre B.

## REPRISE DU 15/11 (pause du 14/11 à minuit, demandée par le créateur)

Mots du créateur à la session, 14/11 vers 23 h 35 : « met toi en pause et eteint la suite demain finalment ». Dernier palier poussé avant ce bloc : `89417665c`. Code compilé, aucun Unreal ouvert.

**Prêt à essayer (`Tools\Jouer.bat`)** : la visée dans le viseur de l'arme et le choix de la vue, demandés au 3e essai (15/20).

| Touche | Effet |
| --- | --- |
| clic droit | viser DANS le viseur de l'arme en main (point rouge du fusil, petit point rouge du pistolet), depuis la 3e et la 1re personne |
| C | changer de vue : 3e personne ↔ 1re personne (choix gardé) |
| ÉCHAP → Réglages | « Vue : 3e personne / 1re personne » et le champ de vision (70 à 110) ; c'est encore NOTRE menu fait à la main |
| ZQSD, MAJ, ESPACE, CTRL, ALT | marcher, courir et élan, sauter (deux fois : double saut), s'accroupir, écart |
| 1, 2, molette | fusil, pistolet, arme suivante puis ranger |
| clic gauche, R, B | tirer, recharger, viser de l'autre épaule (3e personne) |
| E, I, M, V | agir, sac, carte, type de munition |

**Pas vérifié** : le clavier et la souris réels (tout est mesuré sans fenêtre) ; la sensation de la visée en mouvement ; l'écran 3440 × 1440 ; l'endurance à la 1re personne ; une arme sans viseur monté ; rien à deux joueurs. **Limites connues** : à la 1re personne sans viser, on ne voit que le bout du canon ; le pistolet n'a pas de hausse et guidon (il vise par son point rouge).

**En cours, PAS activé : le pack de menus du créateur pour les réglages.** Il est copié, il compile, sa pause et ses réglages sont en français avec notre contenu, ses 6 barres affichent nos valeurs (captures `Saved/Claude/TJ1/menus/`). Il n'est pas vérifié par de vrais clics ni par ÉCHAP au clavier : il reste derrière `HotPoint.MenusPack.Actif` (0 par défaut). Soupçon à vérifier en premier : la sensibilité et les volumes ne font peut-être plus rien sur le joueur actuel (valeurs rangées chez Narrative Pro).

**Ce qui reste, dans l'ordre** : (1) finir le pack de menus (les 5 points du bloc « PAUSE du 14/11 à minuit », au début du journal de bord plus bas) ; (2) les 4 points de la revue du chef : `tout_corriger.ps1 -Recopier` jamais prouvé (et y ajouter les scripts `menus_10` et `menus_11`), coût de `T05c.Charge14`, serveur dédié et 2 clients, tri des 13 plugins ; (3) le réseau du pack (le serveur décide des tirs) ; (4) le branchement (voiture, arrestation, sac).

## Essai du créateur (14/11, 16 h 30) : 12/20

Écrit par le QG d'après le verdict du créateur. Règles : `GAME_DESIGN.md` §18. Dessin officiel de l'interface : https://claude.ai/artifact/371Sg9qaX8bThVCDnBeHdK

| # | Défaut | Attendu |
| --- | --- | --- |
| 1 | Musique de fond, bruits pas naturels | Tout retirer : on n'entend que la ville et l'action |
| 2 | Champ de vision fixe | Réglable dans les réglages du jeu (70° à 110°, 90° par défaut) |
| 3 | Recharger ne marche pas | La touche recharge toujours |
| 4 | Vie et bouclier pas au dessin voulu | Dessin officiel, artboards 1 et 2 |
| 5 | Pas de barre d'endurance | Barre liée à la course, au saut, à l'écart et au grimper (`Arrestation.csv`) |
| 6 | Animation de changement d'arme pas cohérente | Cohérente avec l'arme rangée et l'arme sortie |

## Objectif

Temps A : il ne reste plus rien, dans notre code, de l'ancien joueur (Narrative Pro) ni des accroches du pack de tir posées le 14/11 au matin ; le projet compile en 5.8.4 et `Tools\Jouer.bat` lance notre personnage de base, la ville et la voiture.
Temps B (au feu vert du chef) : le pack `RPG_Engine_Ultimate_Multiplayer_Framework` posé tel quel dans la ville, noté par le créateur, puis branché à la voiture, à l'arrestation et au sac (`ARCHITECTURE.md` §5).

## Six questions (`_METHODE.md` §2)

1. **Étape** : 0 de `PROCEDURE.md` (« supprime l'ancien système du joueur »).
2. **Règle** : `ARCHITECTURE.md` §5 : une base par système ; joueur à pied = RPG_Engine ; Narrative Pro (pour le joueur), FPSMultiplayerTemplate6 et multiplayer-fps-kit en réserve ; conduite intouchée.
3. **Existant** : état laissé par la session précédente, `TASKS/TS16-systemes-complets.md` (bloc du 14/11).
4. **Fini quand** : compilation complète verte ; filet d'essais sans changement entre avant et après (hors essais retirés) ; capture de `Tools\Jouer.bat` lancé sans fenêtre, regardée.
5. **Risques** : réseau (le mouvement et l'état de joueur changent de classe mère) ; les Blueprints du plugin rattachés à nos classes ; le menu ÉCHAP et le salon, qui lisent des réglages de Narrative.
6. **Du créateur** : rien pour le temps A.

## Temps A : ce qui part, ce qui reste (liste écrite avant tout Unreal, 14/11)

### Part

**a) Les accroches du pion de Narrative**
- `Source/HotPoint/Systemes/HotPointNarrativeKit.*` (kit d'armes du pack, option `?KitTir`, séquence de captures `?PhotosEssai`), `HotPointVuePack.*` (touche V, touches 1 et 2, visée dans le viseur, réglages `HotPoint.Vue.*`, retrait des touches du pack), `HotPointGestesPack.*` (soin et habillage sur le pion du pack).
- `Player/HotPointJeuGameMode.*` : option `?PionDuPack`, `InitGame` et `SpawnDefaultPawnAtTransform` (pion, contrôleur, état de joueur et état de partie du pack).
- `Player/HotPointPersonnage.*` : la marque `bCorpsDuPack` et ses branches ; `PossessedBy`, `OnRep_PlayerState`, `Landed`, `IsPlayerControlled`, `IsBotControlled` écrits pour le pack.
- `Prison/HotPointMouvement.*` : `EstDuPack()` et les 17 surcharges « pack ou CMC ».
- `Systemes/HotPointPas.cpp` : l'exception « pion du pack ». `Salon/HotPointSalon.cpp` : la branche qui équipait le pion du pack.

**b) L'héritage sur les classes de Narrative** (les quatre, pas seulement deux : sans le pion du pack, le personnage n'a plus de raison d'en hériter)
- `AHotPointControleurJoueur` : `ANarrativePlayerController` → `APlayerController`.
- `AHotPointEtatJoueur` : `ANarrativePlayerState` → `APlayerState`.
- `AHotPointPersonnage` : `ANarrativePlayerCharacter` → `ACharacter`.
- `UHotPointMouvement` : `UNarrativeCharacterMovement` → `UCharacterMovementComponent`.
- Dans la copie installée du plugin (hors Git) : les 3 Blueprints rattachés à nos classes (`BP_NarrativePlayerCharacter`, `BP_NarrativePlayerController`, `BP_NarrativePlayerState`) reprennent leur classe mère du pack, **avant** la compilation (sinon ils seraient cassés et `Tools\Essayer_civils.bat`, qui lance le mode de jeu du pack, aussi).

**c) Nos réglages d'armes et de visée bâtis sur Narrative**
- `Weapons/HotPointCombatAbility.*` (tir d'Arsenal rejoué par le serveur), `Weapons/HotPointReculCamera.*` (recul de caméra des armes d'Arsenal).
- Dans `Weapons/HotPointArmes.*` : `ServeurTirerArsenal`, `PredireTirArsenal`, la règle des deux armes d'Arsenal, `bModeArsenal`. Dans `Weapons/HotPointArmesMonde.*` : `MonterPiecesArsenal`.
- Contenu (suivi par Git, donc récupérable) : `Content/Armes/Arsenal/` (14 Blueprints d'armes d'Arsenal) et `Content/Armes/Capacites/` (4 capacités de tir).

**d) Les accroches du pack de tir du 14/11 au matin**
- `Systemes/HotPointPackFPS.*`, `Systemes/HotPointCanauxPackTest.cpp` (essai des canaux et outil `Atelier.CanauxDuPackFPS`).
- `Config/DefaultEngine.ini` : l'alias `PionFPS` et tout le bloc « S16 (14/11, consigne §26) » : canaux 5, 6, 7, profils `Penetrable` et `OnVehicle`, 5 retouches de profils, redirection `Projectile`, 5 surfaces physiques.
- `Tools/Jouer_brouillon_choix.bat`, `Tools/Essayer_tir_narrative.bat`.

**e) Les essais qui n'ont plus d'objet**
- `HotPoint.TS16.PionDuPack`, `HotPoint.T05c.Arsenal`, et l'outil `Atelier.CanauxDuPackFPS`.

### Reste

- `AHotPointPersonnage` (première personne) et tout ce qui le relie à la voiture : monter, descendre, voler ; `IHotPointInteractif` (touche E).
- Les règles du serveur : dégâts et santé (`HotPointSante`, `ServeurTirer` de nos armes), chaleur, crimes, arrestation, blessés, soins, sac ; chutes et pas (`HotPointChute`, `HotPointPas`).
- Tous les autres essais.
- **Le plugin Narrative Pro reste dans le projet**, parce que d'autres systèmes en dépendent encore :
  - le menu ÉCHAP (`UI/HotPointMenuPause`) lit et écrit la sensibilité et les volumes dans `UNarrativeInputSettings` et `UNarrativeGameUserSettings` ;
  - le salon (`Salon/HotPointSalon`) enregistre le profil par la sauvegarde du pack (`UNarrativeSaveSubsystem`) ;
  - les réglages du projet le nomment : `GameUserSettingsClassName`, `AssetManagerClassName` (`DefaultEngine.ini`), `UserSettingsClass` (`DefaultInput.ini`), les deux types d'assets et les chemins de signaux (`DefaultGame.ini`) ;
  - `Tools/Essayer_civils.bat` lance le mode de jeu du pack ; `Data/Armes_Visuels.csv` cite des contenus du plugin.
  - Donc `HotPoint.Build.cs` garde les modules `NarrativeArsenal` et `NarrativeSaveSystem`, et les canaux 1 à 4 du pack restent dans `DefaultEngine.ini`.
- La police IA ne dépend pas du code de Narrative (ses jetons d'attaque sont réécrits chez nous ; seuls des commentaires le citent).
- `Content/FPS` : pas touché (le chef le déplace lui-même).
- Les outils de nettoyage du texte (`Systemes/HotPointNettoyagePackTest.cpp`, `HotPointNettoyageProjetTest.cpp`) : gardés, ils servent au contrôle des packs.

### Ordre

1. Filet d'essais **avant** (binaires du 14/11 à 11 h 52).
2. Les 3 Blueprints du plugin remis sur leur classe mère du pack (Unreal sans écran, avec les binaires actuels).
3. Retrait dans le code, les réglages et les lanceurs ; compilation complète.
4. Filet d'essais **après**, comparé.
5. `Tools\Jouer.bat` lancé sans fenêtre, capture regardée.
6. Enregistrement, envoi, rapport au chef.

## Temps B : consigne reçue le 14/11 (mots du créateur, 13 h 37, transmis par le chef)

« elle se trouve ici [D:\Hot Point\Assette\nouve], tu dois respecter mes limites que j'ai imposées pour les assets ; j'ai déjà essayé Tools\Jouer.bat, la note est de 5/20, essayé ce matin ; l'asset que je donne doit être corrigé car elle ne fonctionne pas correctement et être améliorée si tu trouves des améliorations ou des bugs. »

- Copie à utiliser : `D:\Hot Point\Assette\nouve\RPG_Engine_Ultimate_Multiplayer_Framework_5.5` (un `.uproject`, tout en Blueprint). On **copie** dans `Content/` (hors Git) ; le dossier d'origine n'est jamais modifié ; le `.rar` ne s'ouvre pas.
- « Tel quel » ne tient plus pour ce pack : d'abord le faire tourner dans la ville par `Tools\Jouer.bat`, puis la liste de ses défauts constatés (capture ou journal), puis les corrections une par une, notées ici.
- À contrôler en premier : réplication, visée dans le viseur, passage en 5.8.4 ; canaux de collision 4 et 5 du pack (chez nous 1 à 4 sont pris).
- Limites sur les assets inchangées : ni provenance, ni lien, ni licence ; `.url` retirés et mot interdit contrôlé à la copie (`Tools/nettoyage`).
- L'ancien système a reçu 5/20 : on ne cherche pas à en garder le ressenti.
- Ne commence qu'après le temps A vert et enregistré.

## Temps B : journal de bord (14/11)

**DÉCISION DU CRÉATEUR (14/11, après le point d'arrêt de 17 h 05), mot pour mot : « Continue RPG Engine ».** Ordre du chef : (1) pour l'essai du créateur, `Tools\Jouer.bat` sur le joueur du pack, en français, puis une première passe sur l'interface ; (2) le réseau du pack (dégâts, hôte, le serveur décide) ; (3) le branchement (voiture, arrestation, sac).

### Reprise du 15/11, après le 5e essai du créateur (19/20 ; pistolet 19,5 ; fusil 14) : un seul point rouge sur la vitre, stabilité, tir en saut

**Mots du créateur (15/11, transmis par le chef)**, fusil 14/20 : « le viseur doit seulement avoir un point rouge dans le viseur, pas dans l'écran ; elle n'est pas stable ». Saut : « le joueur doit pouvoir tirer et recharger lors d'un saut normal, mais lors du double saut il ne peut pas tirer au moment même où le double saut se fait, mais il peut tirer dès que le double saut est fini, même s'il est en l'air ». Pistolet 19,5/20 : **on n'y touche plus.** Verdict : il a raison sur les trois points ; deux réticules (l'anneau du pack sur la vitre et notre point sur l'écran) qui ne coïncidaient pas en marche donnaient l'impression d'instabilité.

**1. Un seul point rouge, sur la vitre.**
- Plus rien n'est dessiné sur l'écran en visée (`UI/HotPointInterfaceJeu` : notre point d'écran est retiré).
- Le grand anneau violet à quatre repères du collimateur du pack est remplacé, dans notre copie, par un point rouge fin (`Tools/joueur/styler_pack_17_point_rouge.py` : matière `MI_Collim_1`, texture `T_HP_PointRouge` fabriquée par le script, couleur rouge ; convention de la texture du pack lue le 15/11 : ce qui brille est blanc et opaque).
- Le point marque la ligne de tir : mesuré sur l'image, sur fond de ciel (`Tools/joueur/mesurer_point.py`), il tombait à 7,6 px du centre de l'écran ; l'œil est recalé sur l'axe optique du viseur (43 px par centimètre, `ViseurHautFusil` 0,94 et `ViseurDroiteFusil` 0,012) : **0,1 px du centre**. Les balles partent du centre de l'écran.

**2. Stabilité : ce qui bougeait, mesuré image par image** (`verdict_visee.py`, fusil et pistolet, 3e et 1re personne) :

| Ce qui bougeait | Avant | Maintenant | Cible du chef |
| --- | --- | --- | --- |
| Deux réticules qui ne coïncident pas (anneau de la vitre, point de l'écran) | écart de 7,6 px au repos, jusqu'à 13,8 px en marche | un seul point | un seul point |
| La mire en marche (balancement des mains du pack laissé à 8 %) | 13,8 px | 2,1 px au pire sur 40 images | 3 px au plus |
| La respiration que j'avais ajoutée (0,12°) | 2,7 px à 1600 de large | 0,4 px au pire sur 60 images (0,03°) | 1 px au plus au repos |
| Le centre de la mire au repos | 0,0 px | 0,0 px sur 60 images | 1 px au plus |
| Après une rafale, à 0,3 s | non mesuré | point à 0,34 px ; nez de l'arme 0,00° ; regard à 0,44° de sa place d'avant | retour en moins de 0,3 s |
| Saut d'arme à la dernière image de l'entrée en visée depuis la 3e personne | 36 px | fondu sans seuil | pas de saut |

Le pistolet a les mêmes mesures (0,37 px au repos, 0,24 px à 0,3 s après un tir) et n'a pas été changé.

**3. Table du tir (remplace la règle du 14/11 sur le double saut)** :

| Mouvement | Règle | Mesuré en jeu (`controle_saut.py`) |
| --- | --- | --- |
| Saut simple | tirer ET recharger permis | un tir continue pendant le saut ; un tir peut COMMENCER en l'air (il ne le pouvait pas : « Movement.Jump » sortait le tir) ; une recharge demandée en l'air se fait |
| Double saut | tir et visée interdits pendant l'impulsion seulement, permis ensuite même en l'air | dans le pack l'impulsion dure une image et l'état « double saut » jusqu'à l'atterrissage (1,32 s) ; notre étiquette `HotPoint.ImpulsionDoubleSaut` est posée 0,30 s : tir coupé à l'impulsion, appui pendant l'impulsion refusé, appui 0,45 s après (encore en l'air) : il tire |
| Élan, roulade, franchissement | inchangés | non remesurés |

Comment : `Player/HotPointJoueurPack` (`FHotPointBlocageDoubleSaut`, `SuivreDoubleSaut` : le serveur pour tous, chaque client pour son joueur) pose l'étiquette dans les états du pack ; `regler_pack_13_table_du_tir.py` met cette étiquette, et non plus l'état « double saut », dans ce qui interdit le tir et la visée ; étiquette déclarée dans `Config/Tags/RPG_Engine.ini`. Durée : `HotPoint.JoueurPack.DoubleSautBlocageS` (0,30 s ; repère : la courte pause d'arme d'*Apex Legends* et de *Warzone* à l'impulsion).

**Preuves** : `verdict_visee.py mire` : 56 critères verts, 1 rouge (œil en saut 2,4 cm pour une borne de 2 que je m'étais fixée) ; essais automatiques `HotPoint.TJ1.DoubleSautTir`, `HotPoint.TJ1.ChaleurTirDuPack`, `HotPoint.TU1.MenuPause` verts ; planche avant / après du fusil en visée (repos, rafale, marche) : `Saved/Claude/TJ1/fusil/planche_fusil_avant_apres.png` ; captures de la ligne de `Tools\Jouer.bat`, sans fenêtre ; réglages du créateur intacts.

**Conditions du chef sur le déplacement rigide** : n° 2 regardée (regard à ± 60°, pas de côté, accroupi : rien du corps dans la vue ; ombre du joueur droite et normale, témoin à la 3e personne compris : `Saved/Claude/TJ1/conditions/planche_conditions.png`, `Saved/Claude/TJ1/ombre/planche_ombre.png`) ; n° 3 mesurée (fondu d'entrée et de sortie de 0,27 s, lisse à la 1re personne ; depuis la 3e personne la mire arrive au centre en 0,3 s pendant que la caméra voyage de l'épaule à l'œil) ; n° 1 et n° 4 : voir plus bas, inchangées.

**Pas vérifié** : la sensation (son essai) ; le double saut à deux joueurs ; l'écran 3440 × 1440. **Création** : la texture du point (128 × 128, un disque) est fabriquée par le script, pas prise dans un pack ; à remplacer si le créateur fournit un réticule.

**Retouches demandées par le chef après la planche du fusil (15/11, soir)** : « on ne voit presque pas le point rouge », et le tir maintenu doit repartir après le double saut.

- **Point rouge lisible partout.** Constat mesuré : le point était bien au centre mais pâle (orange clair) et sans halo ; la matière du pack le rendait à moitié transparent (opacité entre 0,1 et 0,75 selon un bruit animé), le fond passait donc au travers, et une force lumineuse élevée fait virer le rouge à l'orange à l'écran. Fait : texture à trois zones (`styler_pack_17_point_rouge.py` : petit centre très lumineux, corps rouge vif opaque, halo) ; opacité fixée (le cœur cache le fond) ; le point se dessine après la flamme et la fumée du canon. Réglable en console : `HotPoint.JoueurPack.PointRougeTaille` (1), `PointRougeForce` (12), `PointRougeOpacite` (1). Taille : cœur de 5 à 6 px sur une image large de 888, soit environ 10 px à 1600, halo compris environ 2 fois plus. Preuve : `Saved/Claude/TJ1/fonds/planche_point_rouge.png` et `planche_point_rouge_agrandi.png` : ciel, façade claire au soleil, peinture rouge, ombre, et deux rafales (voiture rouge, façade claire) : le point se lit dans les six cas ; il reste à 0,0 à 0,4 px du centre.
- **Tir maintenu après le double saut.** Si la touche de tir est restée enfoncée, une arme automatique repart toute seule à la fin des 0,30 s (notre code rejoue l'appui de la touche de tir du pack, chez le joueur local) ; une arme au coup par coup demande un nouvel appui. Mesuré en jeu (`controle_saut.py`) : fusil, tir coupé à l'impulsion puis reparti 0,29 s après, encore en l'air ; pistolet, pas de reprise, un nouvel appui en l'air tire. Essai `HotPoint.TJ1.DoubleSautTir` mis à jour (signal de reprise donné une seule fois, à l'image où le blocage finit).
- `verdict_visee.py mire` relancé : 56 verts, 1 rouge (œil en saut 2,4 cm). **Pas vérifié** : la lisibilité à l'œil sur son écran, l'effet du halo en plein soleil sur un mur vraiment blanc (le plus clair trouvé est beige), d'autres armes automatiques que le fusil.

### Reprise du 15/11, point d (réseau) : serveur dédié + 2 clients, et pourquoi un tir ne blessait pas

**Outil** : `Tools/joueur/essai_serveur_dedie.ps1` : 1 serveur dédié + 2 clients sur ce PC, sans fenêtre, 146 s par passage, journaux dans `Saved/Claude/TJ1/dedie/` (lignes « TJ1 RESEAU »). Chaque machine écrit ce qu'ELLE voit : le serveur par notre code (`HotPoint.JoueurPack.JournalReseau 1`, il n'a ni écran ni script), les clients par la sonde `controle_dedie.py`. Une seule horloge pour les trois (l'heure du serveur). Chaque machine écrit aussi les appels réseau qu'elle envoie (`net.RPC.Debug 1` du moteur). Cinq passages, 17 h 22 à 17 h 41 ; à la fin, seuls les trois processus lancés sont fermés (par leur numéro).

**État des lieux chiffré (serveur dédié, 2 clients)**

| Ce qu'on regarde | Résultat | Chiffres |
|---|---|---|
| Le serveur dédié démarre | **non, puis oui** | plantage au démarrage dans un menu d'éditeur de Narrative Pro (il construit des boutons, un serveur dédié n'a pas d'interface : `NarrativeEditorSaveMenus.cpp:302`). Une condition ajoutée dans notre copie du plugin (`corriger_narrative_serveur.py`, rejouable, original gardé) ; depuis : prêt en 35 s |
| Apparition | **oui** | 2 joueurs vus par les 3 machines, 2 armes portées chacun selon le serveur |
| Déplacement | **oui** | même place au centimètre sur les 3 machines (ex. −11390 ; −48176) ; un joueur déplacé par le serveur se voit à la place imposée |
| Arme en main, vue par l'autre | **oui** | prise à t+13,1, vue par l'autre client 0,2 s après, même arme et même indice des deux côtés |
| Visée, vue par l'autre | **oui pour l'état** | état « Weapons.Aim » vu par l'autre et par le serveur 0,1 s après ; la pose à l'image n'a pas été regardée |
| Tir, vu par l'autre | **oui** | 11 tirs par à-coups : 11 états « Shoot » vus par l'autre, rechargement vu aussi |
| Chaleur | **oui** | le serveur compte 10 puis 20 et « recherché » pour le tireur ; chaque client lit SA chaleur (20, palier 1), l'autre reste à 0 |
| **Dégâts d'un joueur sur l'autre** | **non avant, oui après la correction n° 18** | avant : 33 tirs sur 33 classés « rien touché » chez chaque tireur, à 2,5 m, point rouge sur le torse (capture) ; après : vie 100 → 46,8 → 20,2 → 0 en 0,5 s, mêmes valeurs sur les 3 machines |
| Vies du pack | **répliquées** | la mort du pack suit : « Death », puis mode spectateur du pack (ce n'est pas notre règle : voir le point e et les idées du 15/11 en attente du QG) |
| Qui décide des dégâts | **le client** (inchangé) | le tireur envoie 3 « Apply Damage Shot - Server » : c'est lui qui annonce le montant. À remplacer par notre tir serveur (étape suivante) |
| Le décor arrête les balles | **non** | après la mort de la cible, 24 tirs « rien touché » alors qu'il y a des voitures et des façades derrière : notre ville ignore le canal de balles du pack (à trancher avec le branchement sur notre tir serveur) |
| Appels du pack refusés par le moteur | 2 à 7 par passage | le pack appelle chez un client des fonctions serveur sur le joueur de l'AUTRE (« SetCanAttack - Server », « Replicate_RealTime Character State - Server ») : ignorés, sans effet vu |

**Pourquoi un tir ne blessait pas l'autre joueur (cause établie, corrigée)**. Dans un Blueprint, un tracé « par canal » ne nomme pas le canal : il donne son RANG parmi les canaux de tracé du projet (1 = visibilité, 2 = caméra, 3 = le premier canal ajouté par le projet…). Vérifié dans le moteur : `Engine/Source/Runtime/Engine/Private/Collision/CollisionProfile.cpp`, lignes 334 à 500. Le projet d'origine du pack n'a que deux canaux : « Projectile » (rang 3) et « Interact » (rang 4). Le nôtre déclare d'abord les trois canaux de Narrative Pro : chez nous le rang 3 est « NarrativeInteraction », que tout ignore. Le 14/11 j'avais gardé les NUMÉROS des canaux du pack, pas leur RANG : les balles du pack étaient tracées sur un canal où rien ne répond. Ce n'était pas propre au réseau : seul aussi, aucune balle ne touchait rien.

- **Correction n° 18** (`Tools/joueur/corriger_pack_18_canaux_de_trace.py`, dans `tout_corriger.py`) : dans notre copie du pack, le rang 3 devient le rang de « Projectile » chez nous (6) et le rang 4 celui d'« Interact » (7), lus dans `Config/DefaultEngine.ini`. 8 valeurs dans 3 fichiers : balles, balles explosives et électriques, coup de poing, tracé d'interaction, balayage, tête sous l'eau (composant principal), grenade électrique, réglages du personnage. Contrôle octet par octet : plus aucun ancien rang dans ces fichiers.
- Pas convertis (IA du pack et pose des pieds, pas en service chez nous) : `EQS_Dodge`, `EQS_MoveBackWalk`, `EQS_FindRunAwayPosition`, `CR_Mannequin_FootPlant`.
- **Effet de bord à surveiller** : le tracé d'interaction du pack passe du canal d'armes de Narrative (tout le bloquait) à son vrai canal « Interact ». Non essayé (ramasser, portes du pack).
- Après correction : jeu seul contrôlé sans fenêtre (`Saved/Claude/TJ1/apres_canaux` : chaleur 0 → 2 → 12 → 22 → 32 comme avant, capture regardée), essais `HotPoint.TJ1` et `HotPoint.TU1` verts (3 sur 3).

**Constat d'outillage** : la molette du pack injectée par script ne donne plus d'arme (notre code a repris la molette le 14/11) : les contrôles prennent l'arme par `HotPoint.JoueurPack.Arme`. Premier passage du 15/11 faussé pour cette raison (joueurs sans arme), pas par le réseau.

**Pas vérifié** : la pose de visée de l'autre à l'image ; le son ; un vrai retard réseau (même PC, 0 ms) ; plus de 2 clients ; le serveur en écoute après correction (« l'hôte ne tire pas » du 14/11 n'a pas été rejoué : notre jeu aura des serveurs dédiés) ; les conditions 1 et 4 du chef sur le corps déplacé (vu seulement chez le joueur local ; tirs reçus sur la pose non décalée) : à mesurer avec le branchement du tir serveur.

**Suite du point d (18 h 30) : le tir du pack est décidé par NOTRE serveur (décision du 14/11 : « le client annonce, le serveur vérifie et décide »)**

- **Ce qui change.** Le joueur n'envoie plus ses dégâts. À chaque balle, il annonce seulement d'où part le tir et dans quelle direction. Le serveur vérifie puis décide : tireur vivant, arme à feu en main chez lui, cadence de l'arme (`Data/Armes.csv`, marge de 25 %, 3 tirs groupés par le réseau tolérés), direction à moins de 30° du regard qu'il connaît, œil à moins de 5 m de la tête (`Data/Tir.csv`). Il refait le tracé avec les règles de nos armes (la balle part de la tête, le premier mur l'arrête, personnages touchés sur leur capsule) et applique les dégâts de `Data/Armes.csv`, avec la baisse selon la distance.
- **Où.** Code : `UHotPointTirPack` et `UHotPointPackJoueur::AnnoncerTirDuPack` (`Source/HotPoint/Player/HotPointJoueurPack.*`) ; le composant est posé par le serveur sur chaque joueur du pack et répliqué (vu présent chez les deux clients). Pack : branchement n° 19 (`Tools/joueur/brancher_pack_19_tir_serveur.py`, dans `tout_corriger.py`) : l'annonce est appelée juste avant le tracé de balle du pack ; le pack n'envoie plus ses dégâts ; les deux portes par lesquelles un joueur pouvait dicter des dégâts au serveur ne mènent plus à rien.
- **Les dégâts arrivent où.** À notre santé (`HotPointSante`) si la cible en a une (police IA, notre personnage) ; à la vie du pack, par SA fonction de dégâts appelée par le serveur avec NOTRE montant, pour un joueur du pack (armure du pack, réaction au coup, marqueur de touche chez le tireur, mort : inchangés) ; une vitre ou un civil reçoit la balle par l'interface de nos armes.
- **Pourquoi je n'appelle pas la fonction `ServeurTirer` de nos armes elle-même** : elle vit dans le composant de NOS armes et s'appuie sur son état (arme en main, chargeur, horloges de cadence, graine de dispersion), que le joueur du pack n'a pas. J'ai repris ses règles et ses morceaux publics (`PointDeTir`, `DebutRayon`, les tables, la santé, l'interface des cibles) ; le tracé lui-même (une soixantaine de lignes) est recopié dans `Player/`. À fusionner quand nos armes et notre santé seront portées sur le joueur du pack (point e) : décision pour le chef, le fichier des armes n'est pas à moi.

**Mesuré (serveur dédié + 2 clients, `Saved/Claude/TJ1/dedie`, derniers passages, 18 h 05 à 18 h 17)**

| Ce qu'on regarde | Résultat |
|---|---|
| Annonces du fusil | 30 envoyées par le client 2, 30 acceptées par le serveur, 0 refusée ; le pack n'envoie plus aucun dégât (0 « Apply Damage Shot - Server ») |
| Dégâts | 10 balles touchent, 10 points chacune (chiffre de `Armes.csv` ; le pack en donnait 53) : vie 100 → 0, mêmes valeurs sur les 3 machines |
| Décor | les 20 autres balles sont arrêtées par le décor chez le serveur (façade, voiture) |
| Pistolet | 16 appuis en 2 s : le pack ne tire que 5 fois, 5 annonces, 5 acceptées ; une balle brise une vitrine de NOTRE jeu (`HotPointCasseVitres`) |
| Cadence | le fusil du pack tire à 10 par seconde (0,095 à 0,108 s entre deux arrivées), notre table dit 9 : dans la marge. Un groupe de 6 annonces en 30 ms (artefact de mon script) : 3 refusées par le serveur, comme voulu |
| Chaleur | inchangée : 10 par rafale de fusil, 2 par tir de pistolet, lue par chaque client |
| Corps visible déplacé (condition 1 du chef) | chez le tireur en visée : (18 ; −32 ; 37) ; le même joueur vu par l'autre client : (0 ; 0 ; 0). Le déplacement n'existe que chez le joueur local |
| Tirs reçus sur la pose non décalée (condition 4) | le serveur touche sur la capsule : 10 balles sur 10 pendant que le corps du tireur était déplacé chez lui |
| Jeu seul | contrôle sans fenêtre : chaleur 0 → 2 → 12 → 22 → 32 comme avant, aucun tir « non annoncé » ; tir tenu après double saut : repart seul 0,30 s après |
| Essais | `HotPoint.TJ1` (dont le nouveau `TirServeurDuPack` : cadence et dégâts selon la distance) et `HotPoint.TU1` : 4 verts sur 4 |

**Faute trouvée et corrigée en route (mon code)** : pour appeler une fonction du pack par son nom, je réservais la mémoire de ses seuls paramètres alors que le moteur prépare aussi ses variables locales (`UStruct::InitializeStruct`, `Class.cpp` ligne 1148) : la mémoire voisine était écrasée et le serveur s'arrêtait net au premier coup au but, sans rapport de plantage. Le même appel existait depuis ce matin pour la reprise du tir après le double saut (jamais planté, par chance). Les deux passent maintenant par une seule fonction qui réserve la bonne taille.

**Ce que le serveur ne vérifie PAS encore** : les munitions (le pack les tient chez le joueur) ; le retard réseau (pas de retour en arrière des positions : prévu « plus tard, si les essais le demandent ») ; la dispersion (la direction annoncée est celle du joueur, à 30° près de son regard) ; les autres portes du pack (225 appels « - Server » : par exemple « HealthChanged - Server », par lequel un joueur modifié pourrait se rendre sa vie). Les balles explosives et électriques du pack (pas dans notre jeu) ne blessent plus.

**À trancher par le chef** : (1) chez le joueur qui tire, le trait et l'impact du pack traversent encore notre décor (notre ville ignore le canal de balles du pack) alors que le serveur, lui, arrête la balle au mur : pour les accorder il faut que notre décor réponde à ce canal (`Config/DefaultEngine.ini`, fichier commun, et les tirs du créateur changeraient d'aspect : impacts sur les murs) ; (2) la mort du pack mène à son mode spectateur, ce n'est pas notre règle (idées du 15/11 en attente du QG) ; (3) la cadence de notre table (fusil 9, pistolet 3 par seconde) et celle du pack (10 et environ 2,5) diffèrent un peu : laquelle fait foi.

**Pas vérifié** : le pistolet sur un joueur (seulement à côté) ; le client 1 qui blesse le client 2 (un seul sens) ; le serveur en écoute (l'hôte) ; un vrai retard réseau ; plus de 2 clients ; les dégâts du pack sur la police IA et les civils en jeu ; le marqueur de touche à l'image.

**Contrôle du jeu seul après le changement de canal (demande du chef, 18 h 45)** : `Tools/joueur/controle_regression.py`, sans fenêtre, dans notre ville (`Saved/Claude/TJ1/regression`).

| Ce qu'on regarde | Résultat |
|---|---|
| Changement d'arme | fusil (indice 0) puis pistolet (indice 1) : OK |
| Tir et recharge | 3 tirs : chargeur 12 → 9 ; touche R : état de recharge, puis 9 → 12 : OK |
| Menu ÉCHAP | la touche ouvre le menu, la même touche le ferme : OK |
| Balle sur un mur, une voiture garée, un personnage | le serveur arrête la balle au mur (3,6 m) et à la voiture (5,0 m) ; un civil reçoit la balle (12 points, par l'interface de nos armes) : OK |
| Touche E sur des objets du pack (munitions, bandage, porte posés devant le joueur par `HotPoint.JoueurPack.Poser`) | **ne ramasse pas et n'ouvre pas. Identique avec le Blueprint d'avant la correction n° 18** (comparaison faite, Blueprint remis, empreinte vérifiée) : ce n'est donc pas une régression du canal. Cause non cherchée ; notre ville n'a aucun objet du pack |

Dette notée (décision du chef) : le tracé du serveur existe en deux exemplaires (nos armes, et `UHotPointTirPack` dans `Player/`) ; au point e il n'en restera qu'un, une fonction commune appelée par les deux. La mort du pack mène à son mode spectateur : laissé tel quel (la suite attend le texte du QG).

**Le trait et l'impact du pack s'arrêtent sur notre décor (décision du chef n° 1, 19 h)**

- Constat : chez le joueur qui tire, le pack trace ce qu'il MONTRE (trait, impact) sur son canal « Projectile », que notre décor ignorait : le trait traversait murs et voitures alors que le serveur arrêtait la balle.
- Le plus petit changement : dans `Config/DefaultEngine.ini`, cinq profils de collision du moteur répondent maintenant à ce canal : `BlockAll`, `BlockAllDynamic` (murs, objets), `Vehicle` (voitures), `PhysicsActor`, `Destructible`. La réponse par défaut du canal reste « ignorer » : volumes invisibles, zones et déclencheurs ne sont pas touchés. Aucun autre canal n'est modifié ; les dégâts restent décidés par le serveur.
- Mesuré (serveur dédié + 2 clients) : sur 36 tirs, le pack en classe maintenant 36 « touché » et 0 « rien touché », en accord avec le serveur (26 arrêtés par le décor, 10 sur le joueur). Avant : 18 « rien touché » sur 33.
- Planche avant / après : `Saved/Claude/TJ1/trait_planche.png` (même cadrage, même flamme ; après : un éclat d'impact au centre, sur le mur et sur la carrosserie). Le trait lui-même ne se voit pas sur une image fixe (capture 0,12 s après le tir).
- Recontrôle après le changement : même tableau que ci-dessus, ligne pour ligne (armes, recharge, ÉCHAP, mur, voiture, civil, touche E inchangée). Rien d'autre ne trace sur ce canal (l'ancien « Traversable » de Narrative Pro, retiré du jeu le 14/11).
- Pas vérifié : l'impact sur une vitrine et sur un civil à l'image ; les capsules des personnages ne répondent pas à ce canal (le trait passe encore au travers d'un civil à l'image, alors que le serveur compte la balle).

**Cadences : une seule vérité, notre table (décision du chef n° 3, 19 h 30)**

- **Lu dans les fiches du pack** (`Tools/joueur/lire_cadences.py`) : fusil 600 coups par minute (10 par seconde), pistolet **200 coups par minute, soit 3,33 par seconde**. Mon chiffre de « 2,5 par seconde » donné au chef était faux : il venait du rythme d'appui de mon script (8 appuis par seconde), pas de l'arme.
- **Fusil** (pas encore noté par le créateur) : le pack tire maintenant à la cadence de la table, 9 par seconde (`regler_pack_20_cadence_fusil.py`, dans `tout_corriger.py` : il LIT `Data/Armes.csv`, 540 coups par minute écrits dans la fiche du fusil).
- **Pistolet** (noté 19,5 sur 20 : on n'y touche pas) : le chef voulait que la ligne de la table prenne la cadence du pack. **Essayé puis remis** : passer la table de 3 à 3,33 met au rouge quatre essais d'autres sessions (`T03.Tables`, `T03.Livrees`, `T05b.Tables`, `T05c.Tables`), parce que « pistolet : 3 tirs par seconde, environ 3 s pour mettre à terre » est une règle écrite de `GAME_DESIGN.md` §6 et que la table livrée (`DT_Armes`) doit être régénérée. Ce changement de règle appartient au QG et à la session des armes : la table est restée à 3.
- **Tolérance du serveur** (écrite) : la cadence de la table + 5 % (écarts d'horloge), et 3 tirs groupés tolérés (le réseau regroupe les envois). Mesuré sur serveur dédié + 2 clients : un chargeur de pistolet au rythme maximal (9 tirs à 0,367 s) et 30 tirs de fusil : 39 acceptés, 0 refusé. Le pistolet du pack (3,33) dépasse la table (3) de 11 % : il passe grâce aux 3 tirs tolérés, sur un chargeur de 12 ; ce n'est pas une vraie égalité, d'où la décision demandée ci-dessus.
- Essais après ces changements : `HotPoint.T03`, `T05`, `TJ1`, `TU1` : 25 verts, 1 rouge, **`HotPoint.T05b.Reseau`** (essai réseau de NOS armes : « un crime tir avec l'invité et l'hôte »). Je ne peux pas me l'attribuer ni l'écarter : dernier vert connu le 11/11 (`Saved/Claude/S8`), mon code d'aujourd'hui ne touche que les pions du pack. À regarder par la session des armes.

**Mort en jeu seul (question du chef, décision n° 2)** : on n'est PAS coincé. Mesuré sans fenêtre (`Tools/joueur/programmes/mort_seul.txt`, `Saved/Claude/TJ1/mort_seul`) : à la mort (vie 0, état « mort »), les commandes sont coupées et aucune touche ne fait rien (avancer, saut, E, entrée), aucun retour automatique après 30 s ; mais la souris apparaît et le pack affiche son bouton « RESPAWN » (en anglais) : un clic dessus relève le joueur (vie 100, commandes rendues, souris cachée). Rien n'est construit dessus ; à franciser plus tard.

**Munitions et recharge : le serveur tient son propre compte (suite du point d, 20 h)**

- **Constat** : le pack tient ses munitions chez le joueur (il envoie « OnAmmoQuantityUpdated - Server » : c'est lui qui dit combien il lui reste). Un joueur modifié pouvait donc tirer sans fin.
- **Règle du serveur** (`UHotPointTirPack`, `FHotPointChargeurTirPack`) : pour chaque arme, le serveur part d'un chargeur plein (taille de `Data/Armes.csv` : 12 au pistolet, 30 au fusil, comme le pack), retire une balle par tir accepté, **refuse un tir chargeur vide**, et ne remplit le chargeur qu'après une recharge qu'il a VUE durer au moins le temps de la table moins 15 % (`HotPoint.JoueurPack.TirToleranceRecharge`). Une recharge coupée (changement d'arme) ne remplit pas. Pas de tir pendant la recharge.
- **Écart trouvé entre le pack et la table** : le fusil du pack rechargeait en 1,70 s, la table dit 2,30 s. Même règle que pour la cadence (la table fait foi, le fusil n'est pas encore noté) : son geste est ralenti pour que la recharge dure 2,30 s (`AccorderRecharge`, chez le joueur qui recharge ; la vitesse est calculée d'après la table). **Le pistolet n'est pas touché** : sa recharge (2,0 s) est déjà plus longue que la table (1,5 s) ; le code ne fait que ralentir, jamais accélérer (le journal écrit « pas touché »).
- **Mesuré** (serveur dédié + 2 clients) : fusil, deux chargeurs et deux recharges : 60 tirs annoncés, 60 acceptés, recharges vues 2,30 s et 2,30 s, chargeur du serveur 0 → 30 les deux fois ; pistolet : 11 tirs acceptés, recharge vue 1,60 s, chargeur 1 → 12. Avant le réglage du geste : recharge du fusil vue 1,70 s, refusée, puis 26 tirs refusés « chargeur vide » (le contrôle marche). Jeu seul : chargeur 12 → 9 → 12 des deux côtés, 0 refus. Essai `HotPoint.TJ1.TirServeurDuPack` complété (20 tirs sans recharger : 12 partent ; recharge trop courte refusée ; recharge coupée).
- **Pas encore** : la RÉSERVE de munitions (l'inventaire du pack est tenu chez le joueur : à faire avec l'équipement emporté, point e) ; la durée de recharge vue par le serveur dépend de messages du joueur (un joueur modifié peut l'annoncer plus tôt, mais pas la raccourcir sous le temps de la table) ; le joueur honnête dont un tir est refusé n'en est pas averti à l'écran.

**Retard réseau : le serveur remonte la cible là où le tireur la voyait (suite du point d, 20 h 30)**

- **Méthode** (lue avant : `gamedev:fps-shooter` §6 et « Lag compensation window », `ue-networking-replication` ; modèle Counter-Strike, déjà celui de nos armes) : le tireur voit les autres en retard, et son tir met encore du temps à arriver. Le serveur garde 1 s de positions de chaque joueur du pack (`FHotPointHistoriquePositions`, durée de `Data/Tir.csv`) et, pour chaque tir, replace les cibles là où elles étaient il y a « le retard aller-retour du tireur », **plafonné à 0,5 s** (`rembobinage_max_s`). Ce retard est celui que le MOTEUR mesure chez le serveur (`APlayerState::GetPingInMilliseconds`, vérifié dans `Engine/Private/NetConnection.cpp` lignes 3110 à 3135 : aller-retour, hors durée d'image) : **le joueur ne fournit aucun instant**, il ne peut donc pas tricher dessus. L'instant que le joueur estimerait lui-même (heure du serveur répliquée) s'est révélé faux de plus de 0,5 s sur ce PC : écarté.
- **Mesuré** (`essai_serveur_dedie.ps1 -Retard 100` : 100 ms simulés à l'aller et au retour chez le tireur, par `NetEmulation` du moteur ; la cible court de côté à 5 m/s, aller et retour ; bilan par `Tools/joueur/bilan_dedie.ps1`) :

| Passage | Retard mesuré par le serveur | Cibles remontées de | Coups au but |
|---|---|---|---|
| Sans retard simulé (`Saved/Claude/TJ1/dedie`) | 54 ms | 54 ms | 10 en 11 tirs (91 %) |
| Retard 100 + 100 ms, cibles remontées (`dedie_retard`) | 277 ms | 277 ms | **10 en 11 tirs (91 %)** |
| Même retard, cibles NON remontées (`dedie_retard_sans`, `HotPoint.JoueurPack.TirRembobinage 0`) | 286 ms | 0 ms | **4 en 22 tirs (18 %)** |

- Essai `HotPoint.TJ1.TirServeurDuPack` complété (historique : prorata entre deux notes, plafond, instant trop vieux ou futur).
- **Défaut du pack révélé par le retard, PAS corrigé** : à chaque balle le joueur envoie toute sa liste d'armes au serveur (« ReplicateWeapons - Server »), qui la renvoie à tout le monde, y compris à lui (« ReplicateWeapons- ALL ») ; avec plus de 110 ms de retard aller-retour, cette copie périmée écrase son compteur de balles : il a tiré 58 fois avant de recharger au lieu de 30. Notre serveur a refusé les 28 tirs de trop (« chargeur vide chez le serveur »), comme il le doit, mais le joueur voit des tirs qui ne font rien. À corriger à part (ne plus appliquer cet écho chez le joueur qui en est l'auteur).
- **Pas vérifié** : un retard variable ou des pertes de paquets ; une cible qui saute ou s'accroupit (seule la place est remontée, pas la hauteur de la capsule) ; nos personnages et les civils ne sont remontés que s'ils ont leur propre historique (nos armes) ; plus de 0,5 s de retard (plafond jamais atteint dans l'essai).

**L'autre sens, le pistolet sur un joueur, la police IA et les civils (fin de la liste du chef, 20 h 10)**

| Ce qu'on regarde | Résultat |
|---|---|
| Client 1 au PISTOLET sur le client 2 (serveur dédié + 2 clients) | 5 tirs, 5 acceptés, 5 au but, 12 points chacun (`Armes.csv`) : vie 100 → 88 → 76 → 64 → 52 → 40, mêmes valeurs sur les 3 machines |
| Puis client 2 au FUSIL sur le client 1 (cible qui court) | 10 coups au but en 11 tirs, vie 100 → 0, mêmes valeurs sur les 3 machines ; 60 tirs acceptés sur deux chargeurs |
| Joueur du pack sur un CIVIL (jeu seul) | « touche HotPointCivil à 4,0 m » : le civil reçoit la balle (12 points) par l'interface de nos armes |
| Joueur du pack sur un POLICIER IA (jeu seul, `controle_regression.py`) | « touche HotPointPersonnage à 5,0 m, 10 de dégâts à notre santé » : le policier perd de la vie par NOTRE santé |
| Policier IA sur le joueur du pack | **rien** : 6 s à 5 m d'un policier IA armé, vie du joueur restée à 100. Le joueur du pack n'a pas notre santé : nos armes le prennent pour un personnage sans vie. À faire au point e (santé, à terre, menottes) |

Constaté en passant : la vie du pack **remonte toute seule** après un coup (40,0 → 40,5 → … : régénération du pack). Ce n'est pas une règle écrite de notre jeu : laissé tel quel, à trancher avec les règles de santé (QG).

**Décisions du chef notées (15/11 soir)** : au créneau de la recopie, la table suit le pistolet noté 19,5 : `Armes.csv` ligne PISTOLET, cadence 3 → 3,33 et recharge 1,5 → 2,0 s, table livrée `DT_Armes` régénérée, valeurs attendues des 4 essais (`T03.Tables`, `T03.Livrees`, `T05b.Tables`, `T05c.Tables`), puis tolérance du serveur ramenée à « table + 5 % » sans les 3 tirs groupés si elle n'est plus nécessaire ; le texte de `GAME_DESIGN.md` §6 est signalé au QG. La recharge du fusil (2,30 s, lue dans la table) sera jugée par la note du créateur. Dettes pour le point e : réserve de munitions côté serveur, avertissement à l'écran d'un tir refusé, un seul tracé de tir commun.

**Compteur de balles du pack sous retard réseau : corrigé (correction n° 21, demande du chef, 20 h 35)**

- **Défaut** : au-dessus de 110 ms de retard aller-retour, le compteur de balles du joueur remontait tout seul (29 28 29 28 27 26 27…) : 58 tirs avant de recharger au lieu de 30, et notre serveur refusait les tirs de trop.
- **Cause, en deux morceaux** (lue dans `BP_MainComponent`, graphe « Inventory ») : à chaque balle le joueur envoie toute sa liste d'armes au serveur. (1) Le serveur la rediffuse à tous, auteur compris (« ReplicateWeapons- ALL »). (2) Surtout, cette liste (variable « Weapons ») est une **variable répliquée** : le moteur renvoie de lui-même la copie du serveur au joueur. Dans les deux cas la copie arrive plus vieille que le compteur du joueur et l'écrase. Premier essai (couper seulement le message) : aucun effet, ce qui a montré le second chemin.
- **Correction** (`Tools/joueur/corriger_pack_21_echo_armes.py`, dans `tout_corriger.py`) : (A) la variable « Weapons » n'est plus répliquée À SON PROPRIÉTAIRE (condition « sauf le propriétaire » ; les autres joueurs la reçoivent toujours ; réglée par notre commande d'éditeur `HotPoint.Atelier.ConditionReplication`, les outils Python ne savent pas le faire) ; (B) le joueur compte ses envois et n'applique pas l'écho de son propre message, mais applique une liste venue du serveur lui-même (`UHotPointPackJoueur::EchoArmesEnvoye` / `EchoArmesRecu`, `FHotPointEchosArmes`).
- **Mesuré** (serveur dédié + 2 clients, `Tools/joueur/bilan_balles.ps1`) :

| Retard simulé | Retard mesuré par le serveur | Avant la correction | Après |
|---|---|---|---|
| 50 + 50 ms (`dedie_retard50`) | 185 ms | 28 remontées du compteur, 14 tirs refusés | compteur du joueur = chargeur du serveur à chaque balle (63 balles), 0 remontée, 0 refus, 2 recharges |
| 100 + 100 ms (`dedie_retard`) | 279 ms | 30 remontées, 33 tirs refusés | identique : 63 balles, 0 remontée, 0 refus ; 10 coups au but en 11 tirs |

- Rien d'autre n'a bougé : l'arme en main de chacun est toujours vue par l'autre, les dégâts passent dans les deux sens, le jeu seul est inchangé (12 → 9 → 12, 0 refus), essai `HotPoint.TJ1.TirServeurDuPack` complété (échos).
- **Pas vérifié** : une liste d'armes changée PAR LE SERVEUR (aucun cas dans notre jeu aujourd'hui : ramassage et dons viendront au point e) ; la liste d'inventaire du pack suit sans doute le même schéma (réserve de munitions), pas regardée ; un joueur qui rejoint en cours de partie.

**Le trait et l'impact du pack s'arrêtent sur les personnages (reste 2 du chef, 21 h)**

- **Constat mesuré** (serveur dédié + 2 clients, `Tools/joueur/bilan_trait.ps1` ; la commande `HotPoint.JoueurPack.TraceDuPack` écrit ce que touche le tracé de balle du pack depuis la caméra du tireur) : en visant un civil à 4 m, le tracé du pack ne voyait que le mur 12 m derrière, alors que le serveur comptait 12 balles sur le civil. Sur un joueur qui court, il ne voyait que son corps animé (mince) : 1 relevé sur 4, alors que le serveur, qui juge sur la capsule, comptait 10 coups au but en 11 tirs.
- **Lu** (`Tools/joueur/lire_collisions.py`) : le corps du joueur du pack « signale sans arrêter » le canal de balles du pack ; les capsules et les corps de nos personnages (policier IA, civils) l'ignoraient.
- **Essayé et retiré** : faire répondre le profil des corps de personnages du moteur (`CharacterMesh`) dans `Config/DefaultEngine.ini` : sans effet sur les civils (leur corps n'a rien à tracer). La ligne n'est pas restée : `DefaultEngine.ini` est tel qu'au palier `4c61ee26c`.
- **Fait** : notre code du joueur du pack fait « signaler sans arrêter » ce canal à la capsule de TOUS les personnages (deux fois par seconde, sur chaque machine : `UHotPointJoueurPackSysteme::Tick`). Le tireur et le serveur jugent ainsi sur la même forme. C'est un canal de tracé que seul le pack utilise : ni le déplacement ni le plaquage ne le lisent ; le tracé du pack ignore le personnage du tireur lui-même (son corps déplacé en visée et sa capsule sont à lui). Aucune classe d'une autre session n'est modifiée.
- **Mesuré après** (`Saved/Claude/TJ1/dedie_civil_apres`, avant : `dedie_civil_avant`) :

| Cible | Ce que le tracé du pack montre au tireur | Ce que le serveur décide |
|---|---|---|
| Joueur qui court de côté | 4 relevés sur 4 : la capsule de l'autre joueur d'abord (2,4 à 3,2 m), avant le mur | 10 coups au but |
| Civil à 4 m | 5 relevés sur 6 : la capsule du civil à 3,6 m, avant le mur (le 6e après sa chute) ; avant : 0 sur 3 | 12 balles sur le civil |

- Rien d'autre n'a bougé : places des deux joueurs identiques au centimètre sur les 3 machines, jeu seul inchangé (mur, voiture, civil, 0 refus ; capture : l'impact est au mur, rien sur le tireur).
- **Pas vérifié** : l'effet d'impact joué sur une capsule (poussière ou sang : pas regardé à l'image) ; le plaquage lui-même (il n'est pas encore branché sur le joueur du pack : point e5) ; les coups de poing du pack, qui utilisent le même canal et voient donc aussi les capsules.

**Essai `HotPoint.T05b.Reseau` rouge : cause trouvée et corrigée (reste 3 du chef, 21 h 15, méthode `superpowers:systematic-debugging`)**

- **Symptôme** : « Un crime tir avec l'invité et l'hôte » faux, à chaque passage (essai rejoué seul : rouge 3 fois sur 3), alors que le tir, les dégâts (100 → 88) et le chargeur étaient justes.
- **Comparaison** avec le dernier journal vert (11/11, `Saved/Claude/S8/…/tests.log`) : une seule ligne nouvelle avant le contrôle, « Police : … est armé … la police IA peut tirer » (lot A de la police, 13/11, commit `fe61fa35d`).
- **Preuve** (journal de chaque délit diffusé, ajouté à notre code : lignes « TJ1 DELIT ») : après le tir de l'invité sur l'hôte arrive un TROISIÈME délit avant le contrôle : « ObjetIllegalSorti, auteur HotPointPersonnage_2 », le personnage du policier IA qui dégaine pour riposter. L'essai attendait que le tir soit le dernier délit.
- **Cause** : `UHotPointArmes::DiffuserSortie` (`Weapons/HotPointArmes.cpp`) déclare « objet illégal sorti » pour TOUT personnage qui sort une arme à feu dehors, sans exception pour les forces de l'ordre. Sans conséquence tant que les policiers IA ne dégainaient pas ; depuis le 13/11 chaque policier IA « commet » ce délit. Ce n'est pas mon code du jour, et pas seulement un défaut d'essai : un policier qui sort son arme de service ne commet pas de délit (`GAME_DESIGN.md` §8 parle du joueur bandit).
- **Correction** (une condition, à la racine) : un personnage tenu par un policier IA ne déclare plus ce délit. L'essai n'est pas modifié.
- **Vérifié** : `HotPoint.T05b.Reseau` vert ; lot `T03 + T04 + T05 + T08 + Police + Armes + TJ1 + TU1` : 68 verts sur 70. Les 2 rouges (`T08a.ArrestationReseau`, `T08a.BlessesReseau` : « n'arrive pas chez l'invité ») passent quand on les rejoue seuls (2 passages, 2 verts chacun) : instabilité en lot déjà notée le 14/11, sans lien avec cette correction.
- **Non traité** : un policier JOUEUR qui sort son arme déclare encore ce délit (la règle de l'équipe est appliquée plus loin, pas regardée) ; l'instabilité des deux essais `T08a` en lot.

### Arme : la cadence jugée par le serveur refuse des tirs honnêtes en tir tenu : mesure et méthode, AVANT de changer (16/11, 12 h 32)

**Décision du chef (12 h 35)** : « ce sont des tirs honnêtes perdus », à corriger aujourd'hui par un « seau à jetons », taille choisie d'après la mesure, derrière un réglage console ; fini et prouvé à 15 h 30, sinon retour au réglage d'avant.

**Ce qui existe déjà (lu)** : notre contrôle est DÉJÀ un seau à jetons (`FHotPointCadenceTirPack::Accepter`, 15/11) : les jetons reviennent à la cadence de la table + 5 % (`HotPoint.JoueurPack.TirMargeCadence` 0,05), le seau contient 3 tirs (`HotPoint.JoueurPack.TirGroupe` 3), un tir en prend un, refus si le seau est vide. Il n'y a donc pas de mécanisme à écrire : il y a deux valeurs à choisir par la mesure.

**Mesure avant de choisir** (`Tools/joueur/bilan_rafales.py`, qui rejoue les arrivées écrites par le serveur avec d'autres tailles de seau) : sur les 30 rafales tenues des essais « chargeur » (780 tirs, 100 ms de retard, sans pertes), le tir tenu arrive à 9,0 par seconde, mais il arrive qu'après un silence de 0,37 s **4 tirs soient jugés dans la même image du serveur** : le 4e est refusé avec un seau de 3. Rejoué : seau de 3 → 9 refus ; de 4 → 3 ; **de 5 → 0** ; la marge (5 ou 10 %) ne change rien à ces refus. Reste à mesurer avec 1 % de paquets perdus (essai `-Deroule rafales -Retard 100 -Pertes 1`).

**Règle fixée par le chef (12 h 45), qui remplace mon premier choix (« la plus petite taille sans refus, plus un »)** : la taille du seau est exactement ce qu'un tricheur peut tirer D'UN COUP en sortant d'un coin (abus) ; la victime mourrait « en une image » (vécu) ; on veut pardonner le réseau, pas offrir une rafale gratuite (identité). Donc **la tolérance se compte en TEMPS, pas en tirs, et vaut le plafond de notre compensation du retard : 0,5 s** (« le serveur pardonne une demi-seconde de réseau, pour les balles comme pour les positions »). Repère : les jeux de tir compétitifs traitent au plus un petit paquet de commandes en retard (0,1 à 0,25 s) ; nous sommes plus généreux, mais bornés.

**Méthode (une seule mise en œuvre)** : capacité du seau = le plus grand de `TirGroupe` (3, inchangé : le pistolet ne bouge pas) et de l'arrondi supérieur de `TirGroupeS` (0,5 s, nouveau réglage) × cadence de l'arme : fusil à 9 par seconde → 5 (`FHotPointCadenceTirPack::Capacite`). Marge : reste à 5 % (la mesure dit que 10 % n'y change rien). `HotPoint.JoueurPack.TirGroupeS 0` rend le contrôle d'avant. Preuve : 10 rafales de 30 balles par chemin à 100 ms et 1 % de pertes : compter les refus de cadence ; **s'il en reste (blocage du réseau de plus de 0,5 s), on ne monte pas plus haut : le taux restant est le prix de la borne** ; tricheur à cadence doublée pendant 3 s : la cadence de la table + 5 % (28,35 tirs) plus le seau (5) une seule fois (essai de la règle) ; essais de cadence existants verts.

**Pour plus tard (pas ce soir)** : la vraie solution sans perte ni rafale est de DIFFÉRER le tir en trop (le serveur le traite à la cadence, en remontant le temps à l'heure du tir) au lieu de le refuser.

### Arme : le chargeur du serveur perdait une recharge (trouvé par la preuve en réseau) : constat, cause, méthode (16/11, 11 h 45)

**Constat** (essai « dispersion » à 100 ms, `Saved/Claude/TJ1/dedie_dispersion`, puis essai ciblé `Tools/joueur/controle_dedie_chargeur.py`, `bilan_chargeur.py`) : après certaines recharges le serveur écrit « RECHARGE vue pendant 0,03 s (ou 0,17 s) : TROP COURTE », garde son chargeur à 0 et **refuse tous les tirs suivants** (« chargeur vide chez le serveur »), alors que le joueur a rechargé normalement. Vu 3 fois sur 14 recharges avec le modèle d'arme, 0 fois sur 10 avec l'ancien chemin : trop peu pour dire que le modèle en est la cause, et les envois du joueur sont les mêmes dans les deux cas (journaux comparés).

**Cause lue dans le journal du serveur** : dans le cas raté, le serveur traite la demande de recharge du pack **deux fois, en deux images consécutives** (« Play Reload Montage - ALL » envoyé aux images 822 et 823) : à la seconde, l'état « recharge » du pack retombe chez le serveur et n'y revient plus, alors que chez le joueur la recharge continue jusqu'au bout. C'est le pack qui gère cet état (envoyé par le joueur) ; notre compte du chargeur (15/11) exigeait de VOIR l'état pendant toute la durée de la table.

**Méthode (une seule, dans notre règle, sans toucher au pack)** : quand l'état retombe trop tôt **avec la même arme encore en main**, le serveur ne conclut plus : la recharge reste « en cours » depuis son début et le tir suivant la juge sur le temps écoulé (`FHotPointChargeurTirPack::EtatDeRechargeRetombe`, puis `TerminerSiAssezLongue` déjà en place) : personne ne tire plus tôt qu'après une recharge complète, et aucun tir honnête n'est perdu. Arme changée : la recharge est coupée comme avant (un changement d'arme ne remplit pas). Si le joueur tire avant la fin alors qu'il lui restait des balles (recharge abandonnée), le tir est jugé avec ces balles (`AbandonnerRechargeSiBalles`). Essai de la règle ajouté à `HotPoint.TJ1.TirServeurDuPack`. Preuve : l'essai « chargeur » et l'essai « dispersion » rejoués, 0 tir refusé pour « chargeur vide » alors que le joueur a rechargé.


**Suite du même jour (12 h 30) : la cause, confirmée par la mesure, et la protection complète.** Piste du créateur (« il faut des munitions correspondantes à l'arme dans le sac ») : **elle est juste**. Lu dans le graphe du pack : la recharge passe par le contrôle « AC Reload », qui exige des munitions du bon type dans l'inventaire (« AC Find All AMMO Of Active Weapon In Inventory » > 0) et un chargeur pas plein. Mesuré sur 10 passages de l'essai « chargeur » (9 recharges chacun, ancien chemin et modèle) : **les 7 recharges ratées côté serveur sont toutes la dernière, celle où le sac n'a plus que 8 balles pour un chargeur de 30** ; 0 raté sur 80 recharges avec un sac garni ; les deux chemins de tir sont touchés. Deux formes : (1) le serveur traite la demande deux fois, en deux images, et l'état « recharge » retombe chez lui après 0,03 s ; (2) il ne la traite pas du tout : aucun geste de recharge nulle part, et le joueur reçoit quand même ses 8 balles. **Pour le QG : la recharge du pack avec un sac presque vide n'est pas fiable côté serveur.** Non lu : ce que le serveur voit du sac à cet instant.

**Protection en deux temps (approuvée par le chef pour ce soir)** : (a) état retombé avec la même arme en main → recharge gardée « en cours », jugée sur le temps écoulé : suffit pour la forme 1 ; (b) pour la forme 2 : le joueur annonce lui-même sa recharge à notre serveur par un appel fiable dès que SON état de recharge s'allume (`UHotPointTirPack::AnnoncerRecharge`, `ServeurRechargeAnnoncee`) ; le serveur la date, et le tir suivant est jugé sur le temps écoulé depuis ce début.

**Faiblesse ouverte par (b), à fermer** : un tricheur peut s'annoncer « en recharge » sans munitions dans le sac et faire remplir notre compte du chargeur ; il doit quand même attendre la durée de la table. Bornes en place : l'arme annoncée doit être celle que le serveur voit en main ; une seule annonce comptée par durée de recharge (une annonce reçue pendant une recharge en cours ne la redémarre pas). **La vraie fermeture est la réserve de munitions tenue par notre serveur (point ouvert depuis le 15/11) : suite obligatoire, pas ce soir.**


### Arme : le branchement du modèle d'arme, méthode finale écrite AVANT le code (16/11, 10 h 49)

**Ordre du chef** (10 h 45) : les 10 fichiers de l'atelier B sont copiés ici (`Source/HotPoint/ModeleArme/`, `Data/ModeleArme.csv`, commit d210f7c95 de B) ; une seule mise en œuvre, avec un **interrupteur** qui rend d'un coup l'ancien chemin de tir ; « branché » pour ce soir = la balle part dans la direction du modèle chez le joueur ET chez le serveur, le réticule lit `ReticuleDeg()`, le recul vient du résultat du modèle ; aucune valeur de `Armes_Tir.csv` ni de `ModeleArme.csv` changée. Sources : le bloc d'étude ci-dessous (graphes du pack lus en entier), les « Lignes d'accroche pour la session Joueur » de l'atelier B, ses fichiers lus (`HotPointTirModele.h/.cpp`, `HotPointTireurPersonnage.h/.cpp`, `HotPointModeleArme.h`).

1. **Interrupteur** : `HotPoint.JoueurPack.TirModele` (1 = le modèle ; 0 = le chemin d'avant, tel quel). Il se lit chez le joueur qui tire : à 0 son tir part par l'ancienne annonce (`UHotPointTirPack::Annoncer`), que le serveur traite comme avant ; le réticule et le recul reprennent leur ancien calcul. Rien à régler côté serveur : il traite le chemin par lequel le tir arrive.
2. **Composants** (accroche n° 1 de B) : le serveur pose `UHotPointTireurPersonnage` et `UHotPointTirModele` sur le joueur du pack, juste après `UHotPointTirPack`, et abonne `UHotPointTirPack::ServeurTirerDuModele` à `OnTirServeur`.
3. **Crochets** (accroche n° 2) : arme = `LigneArmeDeLaBase` ; visée = l'état `CharacterStates.Weapons.Aim` du pack (lu de la même façon par le joueur et par le serveur, comme l'état de recharge que le serveur lit déjà) ; **sprint : pas de crochet ce soir** (le modèle ne refuse donc jamais un tir pour « sprint » ni « course → tir » : les délais ne font pas partie de « branché pour ce soir », et le pack retire la balle et joue le son sans rien demander).
4. **Chez le joueur, dans le graphe du pack** (script rejouable `Tools/joueur/brancher_pack_22_modele_arme.py`, calqué sur le n° 19, sauvegarde dans `Saved/Claude/TJ1/avant/`, garde `GEL_PACK`) : dans « Make Damage Linetrace », notre nœud `AnnoncerTirDuPack` est remplacé au même endroit par `TirerDuPack(Depart, Fin) → FinCorrigee` ; un « Set EndLocation_temp » ← `FinCorrigee` est ajouté juste après, et la broche `End` du tracé est reliée à `FinCorrigee`. En C++ : interrupteur à 1 et modèle présent → `TirerLocal` ; `FinCorrigee = Depart + direction du modèle × longueur(Fin − Depart)`. **Si le modèle refuse ce tir chez le joueur** (sel pas encore reçu, cadence au-delà de la marge) : le tir part par l'ancienne annonce avec la direction du pack (jamais de balle sans jugement du serveur), et le refus est compté et écrit au journal. Interrupteur à 0 : ancienne annonce, `FinCorrigee = Fin`.
5. **Chez le serveur** (accroche n° 4) : `ServeurTirerDuModele(Oeil, Resultat)` trace chaque direction du résultat par `ServeurTirer(…, bDuModele, bPlombSuivant)` : pas de contrôle des 30° pour un tir du modèle (il a borné la visée à 5°), cadence et balle comptées une fois par tir ; œil, chargeur, remontée des cibles, dégâts selon la distance : inchangés.
6. **Réticule** : interrupteur à 1 et modèle présent → `Etat.DispersionDeg = ReticuleDeg()` ; sinon l'ancien calcul. **Recul : inchangé ce soir** (décision du chef à 10 h 56, qui annule ce point de son ordre : il reste celui d'aujourd'hui, déclenché par la baisse du chargeur).
7. **Journal de preuve** (`HotPoint.JoueurPack.JournalReseau`) : chez le joueur, chaque tir du modèle (numéro, dispersion, direction, écart caméra / regard) ; chez le serveur, chaque tir jugé (numéro, dispersion, direction, impact) et les compteurs du modèle (acceptés, refus, traits corrigés, états corrigés).

**Preuve demandée** : serveur dédié + 2 clients à 100 ms, 30 tirs : 0 trait corrigé, aucun tir honnête refusé (heure commune surveillée) ; dispersion mesurée sur un mur à 10 m = la table à ± 5 % dans 3 états (visée immobile, hanche en marchant, en l'air) ; cadence, chargeur et dégâts inchangés ; `TJ1`, `TU1`, `T05b`, `TR1.ModeleArme` et le lot large verts. **Si la preuve n'est pas faite à 16 h 30 : interrupteur à 0 par défaut.**

**Décisions du chef sur mes cinq points (10 h 56)** : ce soir la dispersion seule et le réticule ; les délais du modèle restent éteints ; filet par tir (un tir que le modèle refuse chez le joueur passe par l'ancien chemin, jamais de tir perdu) ; l'atelier B livre une correction (numéro imposé « précédent + 1 », plus de refus pour l'horloge, visée tolérée à 30° au lieu de 5°) avant le côté serveur ; fusil de précision hors périmètre. « `git lfs lock` avant » : sans objet, la copie du pack (`Content/RPG_Engine`) n'est pas suivie par Git (0 fichier suivi) ; la garde `GEL_PACK` et la sauvegarde dans `Saved/Claude/TJ1/avant/` en tiennent lieu.

**Risques connus avant de commencer** : (a) le regard connu du serveur (`GetBaseAimRotation`) doit rester à 5° de la visée annoncée : à mesurer (un coup de souris rapide pourrait faire refuser un tir honnête) ; (b) l'heure commune d'un client (refus au-delà de 0,125 s d'avance ou 0,5 s de retard) ; (c) pistolet du pack à 3,33 tirs/s contre 3 dans la table (marge du modèle : 10 %) ; (d) si la caméra et le regard (rotation de contrôle) ne pointent pas au même endroit, la balle ne part pas au centre du réticule : mesuré par le journal.

### Arme : la méthode pour brancher le modèle d'arme de l'atelier B, écrite sans rien changer (16/11, 10 h 45)

**Étude en lecture seule** (le tir et la visée restent gelés ; je ne code ce branchement que lorsque le chef aura copié les fichiers de l'atelier B). Pièces : `Saved/Claude/TJ1/etude_branchement_arme.md` (notre code), `etude_branchement_arme_graphes.md` (les graphes du pack, relevés en entier : `lire_sortie_tir_complet.txt` et `lire_sortie_tir_complet2.txt`), note de l'atelier B (`TASKS/TR1-regles-atelier-b.md` de sa branche, « Chose 8 » et « Note d'intégration »).

**1. Ce que fait le pack aujourd'hui (lu dans ses graphes)**

- Un tir = « Shoot Post Event - Solver » : **d'abord** le tracé (« Make Damage Linetrace » pour une balle tracée, « MakeActorBulletDamage » pour une balle-acteur), **ensuite** la balle retirée du chargeur (« RemoveAMMO »), puis le son, la flamme et le geste (« Shoot Post Event » → « PlayShootMontage »), relayés aux autres machines. **Une fois par tir** : aucune boucle par plomb.
- Dans « Make Damage Linetrace » : départ = **la caméra** (centre de l'écran reprojeté) ; fin = départ + direction × portée + **« CalculateAccuracy » × 10** (× 5 à la lunette, où départ et direction viennent du composant de la lunette). « CalculateAccuracy » rend trois nombres au hasard **sans graine**, ajoutés dans les axes du monde (un cube, pas un cône ; l'angle dépend de la portée) : le serveur ne peut pas le rejouer. Un seul tracé lit `StartLocation_temp` et `EndLocation_temp` ; après lui, `EndLocation_temp` n'est relu que si rien n'est touché (trait bouche de l'arme → fin, explosion).
- Notre nœud `AnnoncerTirDuPack` est juste avant ce tracé (entre « Set ReturnFromShooting » et « Multi Line Trace By Channel »), avec les mêmes départ et fin que lui : la direction annoncée contient donc déjà le hasard du pack.

**2. Ce que fait notre code** : `UHotPointPackJoueur::AnnoncerTirDuPack` → `UHotPointTirPack::Annoncer` → `ServeurTirer` : le serveur accepte la direction à 30° du regard, vérifie cadence, chargeur, œil, remonte les cibles et trace ; **aucune dispersion côté serveur**. Le réticule (`UHotPointInterfaceJeu::SuivreLesTirs`) suit `Armes_Tir.csv` avec 14 pixels par degré fixes (faux en visée).

**3. Ce que livre l'atelier B** : `FHotPointModeleArme` (dispersion = (base + chaleur) × état, même tirage par graine « sel de la vie + numéro du tir + plomb », recul, délais), l'interface `IHotPointTireur` (arme en main, état, œil, visée) et le composant `UHotPointTirModele` : chez le tireur `TirerLocal(Resultat)` ; chez le serveur `OnTirServeur(Oeil, Resultat)`, dont le trait fait foi.

**4. La méthode (une seule)**

1. Le chef copie `Source/HotPoint/ModeleArme/` et `Data/ModeleArme.csv` ; `HotPoint.TR1.ModeleArme` verts ici avant toute accroche.
2. **Pont** dans `HotPointJoueurPack` : un composant à nous sur le personnage du pack fournit `IHotPointTireur` (arme = `LigneArmeDeLaBase` ; état = `HotPointModeleArme::AllureDepuisPersonnage` + la visée du pack ; œil et visée = la caméra chez le joueur, `GetBaseAimRotation` chez le serveur). Le personnage du pack est un Blueprint : il faut que le modèle cherche l'interface **sur les composants** (l'atelier B a annoncé un composant prêt pour cela).
3. **Dans le graphe du pack** (script numéroté rejouable `brancher_pack_22_modele_arme.py`, calqué sur le n° 19 ; garde `GEL_PACK` pendant l'enregistrement) : notre nœud devient `TirerDuPackParLeModele(Depart, Fin, FinCorrigee)`. Chez le joueur local : `TirerLocal`, puis `FinCorrigee = Depart + direction du modèle × longueur(Fin − Depart)` ; ailleurs `FinCorrigee = Fin`. Un « Set EndLocation_temp » ← `FinCorrigee` est ajouté juste avant le tracé, et la broche `End` du tracé est reliée aussi à `FinCorrigee`. Le hasard du pack est ainsi **remplacé**, pas additionné, et « CalculateAccuracy » n'est pas touché.
4. **Serveur** : `UHotPointTirPack` s'abonne à `OnTirServeur` et trace `Resultat.Directions` à la place de la direction annoncée ; le contrôle des 30° disparaît (le modèle borne à 5°) ; chargeur, œil, cadence à l'heure du serveur et remontée des cibles restent. Un seul envoi par tir.
5. **Réticule** : `Etat.DispersionDeg = ReticuleDeg()` du modèle, en pixels calculés avec le champ de vision réel.

**5. Ce qu'il faut régler avec le chef et l'atelier B avant de coder**

- **Tir refusé par le modèle** (cadence, sprint, délai course → tir) : dans le pack, la balle est retirée et le son joué APRÈS le tracé, sans condition. Tant que les délais du modèle ne sont pas imposés en amont (là où le pack décide de tirer), un refus laisserait partir le son et la balle sans trait. Proposition : à 12 h 30 la dispersion seule (le modèle rend toujours un trait quand le pack tire), les délais à 15 h avec une porte en amont, lue et écrite avant.
- **Cadence du pistolet** : 3,33 tirs/s dans le pack, 3 dans la table : à la limite de la marge de 10 % du modèle (tirs refusés possibles). À trancher par donnée avant le branchement.
- **Numéro du tir** : le serveur doit imposer « précédent + 1 » (sinon un tricheur choisit ses tirs précis).
- **Heure commune** : le modèle refuse un tir daté de plus de 0,125 s dans le futur ; nous avons déjà mesuré plus de 0,5 s d'écart d'horloge chez un client : à mesurer à 100 ms avant de s'y fier.
- **Lunette** : le tracé part du composant de la lunette, pas de la caméra : garder ce départ, prendre la direction du modèle, mesurer l'écart.
- **Balle-acteur** (« MakeActorBulletDamage ») : rien n'y est branché (ni l'annonce, ni le modèle). Fusil et pistolet passent par le tracé (prouvé par les essais réseau du 15/11) ; le fusil de précision n'a pas été essayé.
- Type de la variable `EndLocation_temp` (locale ou du composant) : se lit dans le script lui-même (`list_local_variable_names`), qui s'arrête « rouge » s'il ne la trouve pas.

**6. La preuve prévue** : un déroulé `-Deroule dispersion` de `essai_serveur_dedie.ps1` (100 tirs sur un mur à 10 m : hanche, visée, marche, puis 100 ms de retard et 1 % de pertes) et un `bilan_dispersion.ps1` : écart d'impact joueur / serveur 0 cm, 0 trait corrigé, 0 refus, cône mesuré = table à ± 5 %, réticule = dispersion du tir suivant ; `bilan_trait.ps1`, `bilan_balles.ps1`, `HotPoint.TJ1` et `TR1.ModeleArme` verts.

### Déplacement, lignes 50 à 57 de la grille : seulement des valeurs sourcées (16/11, 10 h 44)

Règle du jour : aucune valeur « au jugé ». Sources : le relevé du banc (ce que fait le pack), `TASKS/RECHERCHE-arme-fps-1511.md` §1 F et §2 (références), la lecture de l'exemple d'Epic (`Saved/Claude/TJ1/lecture_exemple_epic.md`), et le moteur 5.8 (`Engine/Source/Runtime/Engine/Private/Components/CharacterMovementComponent.cpp` lignes 677 à 737, `Private/Character.cpp`).

| n° | Aujourd'hui (mesuré) | Référence et source | Ce que le moteur offre | Décision |
|---|---|---|---|---|
| 50 Vitesses | course 500 cm/s, course rapide 700 (relevé du banc) | rapport : course 4,8 m/s, sprint 6,5 ; exemple d'Epic : course 500, sprint 700, marche 200, accroupi 225 (lus dans son personnage) | `MaxWalkSpeed` (600 par défaut, l. 694), réécrit à chaque image par le pack comme par l'exemple d'Epic | **gardé** : ce sont les valeurs de l'exemple d'Epic, pour lesquelles ses animations de course sont faites (cadence de course bornée à 0,75–1,25) ; l'écart avec le rapport est de 4 % et 8 % |
| 51 Accélération, freinage | accélération 800, freinage 2 000, frottement 5 : 90 % de la vitesse en 0,61 s, arrêt en 0,27 s et 55 cm | rapport : course atteinte en 0,25 s, arrêt en 0,15 s (Valorant 0,16 s) ; exemple d'Epic : constantes 800 / 2 000 / 5 présentes dans ses fonctions de calcul (rôle exact non établi) | `MaxAcceleration` 2 048, `BrakingDecelerationWalking` 2 048, `GroundFriction` 8 (l. 733, 736, 678) | **gardé pour ce soir, écart signalé** : le départ est 2,4 fois plus lent que la référence des jeux de tir. Le changer demande de modifier les données du pack ET de prouver que ses animations de départ et d'arrêt suivent (même travail que pour le saut) : pas faisable « sûr à 100 % » aujourd'hui. À juger par le créateur à 18 h |
| 52 Saut : hauteur, durée | **cible par défaut** : 100 cm, montée 0,36 s, 0,68 s en l'air (d'origine : 154 cm, 1,13 s ; F6) | rapport : 0,95–1,05 m, 0,62–0,68 s (Pittman, GDC 2016 ; CS2 0,76 s) ; exemple d'Epic : 500 cm/s, gravité 1 (1,28 m, 1,02 s) | `JumpZVelocity` (l. 679) | **fait** (`Data/Corps.csv`, ligne CIBLE) ; animation accordée (bloc de la preuve) |
| 53 Gravité montée / descente | montée 1,57, descente ×1,4 | rapport §2 (Pittman ; Mario triple la gravité après le sommet) | `GravityScale` (l. 677) ; la descente plus forte est posée à la fin de chaque pas de déplacement (`ACharacter::OnCharacterMovementUpdated`) : 0 correction à 100 ms | **fait** |
| 54 Contrôle en l'air | 0,20 ; freinage en chute 300 cm/s² (d'origine : 0,25 et 0) | rapport : 0,2 et 200–400 | `AirControl` (0,05 par défaut, l. 729), `BrakingDecelerationFalling` (0, l. 737), doublement sous 25 cm/s (`AirControlBoostMultiplier` 2, l. 730) | **fait** ; le doublement est laissé comme le pack (aucune source pour le changer) |
| 55 Mémoire de saut, tolérance au bord | absents ; mais le pack permet 2 sauts : après un rebord quitté, ESPACE déclenche encore un saut (le second) | rapport : tolérance 0,1 s, mémoire 0,12 s (Celeste ; guides 100–150 ms) | **rien de prêt dans le moteur** : `ACharacter::CanJumpWhileFalling()` rend faux (`Character.cpp` l. 1570 ; fonction à réécrire en C++ dans une classe fille, `Character.h` l. 1101) ; en chute le premier saut est « consommé » (`CheckJumpInput`, l. 1585-1588) ; la touche n'est gardée que pendant `JumpMaxHoldTime` (l. 1609-1620) | **pas fait** : le personnage du pack est un Blueprint (pas de classe fille C++ sans le reparenter), et son double saut couvre déjà le rebord. La mémoire de saut se heurterait au double saut (un appui en l'air le déclenche). À reprendre seulement si le double saut est retiré |
| 56 Hauteur selon l'appui | fixe (`JumpMaxHoldTime` 0) | rapport : fixe dans les jeux de tir | `JumpMaxHoldTime` (0 par défaut, `Character.cpp` l. 88) | **gardé** |
| 57 Réception | accroupi du pack, debout 0,75 s après le contact (mesuré), sans ralentissement ; choix léger / lourd par la vitesse d'arrivée | rapport : légère 85 % de vitesse pendant 0,12 s, lourde 50 % pendant 0,35 s : **proposition de l'auteur du rapport, pas une mesure d'un jeu** ; exemple d'Epic : seuil lourd 700 cm/s (nos arrivées : 551 et 640) | `ACharacter::Landed` (`Character.cpp` l. 301) | **gardé** : pas de valeur sourcée à poser. La durée de l'accroupi est le défaut visible qui reste (c'est l'animation du pack) : à juger par le créateur |

**Bilan** : 52, 53, 54 et 56 sont réglés d'après des sources ; 50 est conforme à l'exemple d'Epic ; 51, 55 et 57 restent ceux du pack, avec la raison écrite. Rien n'a été changé « pour voir ».

### Saut : seconde tentative, la preuve PASSE sur les cinq critères ; « cible » + cadence deviennent le réglage par défaut (16/11, 10 h 43)

**Mise en œuvre** (méthode du bloc suivant) : `UHotPointCorpsEssai` : en l'air et sans geste joué par-dessus, `GlobalAnimRateScale` = cadence du réglage ; sinon 1 ; plus aucune écriture sur les gestes. Chaque saut écrit au journal le temps passé avec la cadence et le temps passé avec un geste.

| Critère du chef | Mesure | Résultat |
|---|---|---|
| 1. En l'air, mêmes poses au contact que « d'origine » | dernière image en l'air, hauteurs par rapport au centre du joueur (tête / pied gauche / pied droit, cm) : sur place : d'origine 44 / −62 / −69, cible 44 / −64 / −67 ; en courant : 36 / −86 / −52 et 37 / −86 / −53 ; fusil en main : 42 / −64 / −68 et 42 / −64 / −67. Planches agrandies regardées (`corps_cadence2/zoom/c1_*`) | **tenu** (2 cm au plus) |
| 2. Du contact à debout : cible ≤ d'origine + 0,05 s | tête revenue à sa hauteur de repos : d'origine 0,78 s, **cible 0,75 s** ; fusil en main : 0,81 s et **0,72 s** ; en courant (touche tenue) la tête suit la même courbe à 3 cm près pendant 0,9 s (ni l'un ni l'autre ne revient à la pose de départ : il court) | **tenu** |
| 3. Recharge au sol et en l'air = la table ; cadence de tir inchangée | recharge du fusil : au sol 2,28 s et 2,28 s, en l'air 2,27 s et 2,27 s (table 2,30 s) ; accord « ralenti à 0,74 » écrit aux 5 recharges ; tir tenu 0,6 s : 6 balles au sol, 6 en l'air, deux fois | **tenu** |
| 4. Deux clients à 100 ms : 0 correction, planche du second client | 0 correction dans les trois journaux ; mêmes sauts sur les trois machines ; la cadence est posée aussi chez le serveur (0,66 s et plus par saut) et chez l'autre joueur (0,58 à 0,60 s) ; planche prise depuis le client 2 (`dedie_corps2/zoom/client2_cible.png` contre `client2_origine.png`) : mêmes poses en l'air, même réception | **tenu** |
| 5. `HotPoint.TJ1` + `TU1` | 7 verts | **tenu** |

**Ce que le journal dit des gestes (demandé par le chef)** : le **tir** joue un geste sur le corps (saut en tirant : cadence du saut pendant 0,05 s, geste pendant 0,61 s) : **sauter en tirant garde donc l'ancienne animation en l'air** (accepté pour ce soir) ; la recharge aussi ; le **double saut** est un geste du pack (0,66 s), la cadence ne joue qu'avant et après lui ; **tenir une arme ou viser n'est pas un geste** (fusil en main : cadence pendant 0,66 s) ; mise en joue de la caméra : 0,23 s au sol, 0,25 s en l'air (une image d'écart).

**Réglage par défaut** : `HotPoint.JoueurPack.CorpsParDefaut` = « cible » (posé une fois par le serveur, répliqué comme un choix de F6), `HotPoint.JoueurPack.CadenceSaut` = 1. F6 garde « d'origine » et « entre-deux ». Vérifié après le changement : nouvel essai réseau à 100 ms (`dedie_corps3`) : les trois machines partent en « cible » sans rien choisir (serveur, joueur, autre joueur), premier saut 100 cm et 0,70 s avec la cadence pendant 0,67 s, 0 correction dans les trois journaux ; `TJ1` + `TU1` : 7 verts. Constat sans rapport avec ce changement : le premier saut après une immobilité est vu en retard par l'autre joueur (0,47 s vu au lieu de 0,70 ; déjà 0,98 s au lieu de 1,13 avant ce changement) : ligne 65 de la grille, à reprendre.

**Ce qui n'est PAS changé et reste vrai** : la réception du pack est un accroupi d'environ 0,75 s pour tous les sauts (c'est son animation) ; le saut « cible » (1,0 m, 0,68 s) n'a pas été jugé par le créateur : seul son essai de 18 h dira si c'est « naturel ». Pour revenir en arrière sans compiler : `HotPoint.JoueurPack.CorpsParDefaut ""` dans le lanceur, ou F6 en jeu.

### Saut : seconde et dernière tentative de la cadence en l'air, la méthode écrite AVANT de toucher au code (16/11, 10 h 27)

Autorisée par le chef après lecture des planches (ses mots : le critère « debout 0,15 s après » était faux, la réception accroupie d'environ 0,5 s est celle du pack pour tous les sauts ; et c'est la compensation de la cadence des gestes qui a créé le conflit avec la recharge).

1. **En l'air seulement** : cadence du graphe d'animation = « durée attendue par l'animation / durée réelle » (`FHotPointCadenceSaut`, inchangée, déjà prouvée : cible à 0,51-0,66 s = poses d'origine à 0,84-1,02 s), par `USkeletalMeshComponent::GlobalAnimRateScale`. **Remise à 1 dès le contact** : la réception reste celle du pack.
2. **Pendant un geste joué par-dessus le corps** (recharge, changement d'arme, double saut, tir s'il en joue un : `UAnimInstance::IsAnyMontagePlaying`, `AnimInstance.h` ligne 749) : cadence à 1. **Ce code n'écrit plus JAMAIS la cadence d'un geste** (toute la compensation est retirée) : `AccorderRecharge` reste le seul à l'écrire.
3. Même calcul sur chaque machine (le joueur, le serveur, le personnage vu par les autres). Rien d'autre ne change : ni le saut, ni le pack.
4. Chaque saut écrit au journal le temps passé en l'air avec la cadence et le temps passé avec un geste : la preuve dit ainsi d'elle-même si le tir ou l'arme en main jouent un geste.
5. **Critères du chef, tous mesurés** : (1) en l'air, mêmes poses au contact que « d'origine », sur place et en courant ; (2) du contact à debout, « cible » pas plus long que « d'origine » + 0,05 s (hauteur de la tête relevée à chaque image, série assez longue) ; (3) recharge au sol et en l'air = la table, « ralenti à 0,74 » retrouvé, cadence de tir inchangée ; (4) deux clients à 100 ms : 0 correction, planche du second client ; (5) `TJ1` + `TU1` verts. **Si un seul point échoue : cadence à 0, « d'origine » par défaut, et c'est fini pour aujourd'hui.** Si tout passe : « cible » + cadence par défaut, F6 garde les deux autres.

### Saut : la cadence de l'animation en l'air, mise en œuvre UNE fois : la preuve échoue, changement ANNULÉ (16/11, 10 h 24)

**Ce qui a été fait (méthode du bloc suivant, approuvée par le chef avec trois précautions)** : en l'air, le temps du graphe d'animation du joueur multiplié par « durée attendue par l'animation / durée réelle » (`USkeletalMeshComponent::GlobalAnimRateScale`), calculé d'après la vitesse de saut et la gravité (`FHotPointCadenceSaut`, essai `HotPoint.TJ1.CadenceSaut` : cible 1,56 en montée puis 1,84 en descente, entre-deux 1,34 puis 1,47, d'origine 1 exactement), sur chaque machine, sans toucher au pack. Précaution n° 1 du chef (le tir et la recharge du pack sont des gestes joués par-dessus le corps : `PlayShootMontage_Character`, `PlayReloadMontage_Character`) : au lieu de couper la cadence pendant un geste, la cadence du geste était divisée par la même valeur pour garder sa durée.

**Mesures** (`Tools/joueur/controle_corps_images.py`, dossier `Saved/Claude/TJ1/corps_cadence`, planches agrandies par `Tools/joueur/planche_zoom.ps1` dans `corps_cadence/zoom`, regardées) :

| Point de la preuve | Résultat |
|---|---|
| Le saut lui-même | inchangé : cible 100 cm, montée 0,36 s, 0,68 s en l'air ; d'origine 154 cm, 1,13 s |
| En l'air, « cible » | **accordé** : de 0,51 à 0,66 s le joueur montre exactement les poses de « d'origine » de 0,84 à 1,02 s (un bras qui descend, une jambe tendue vers le sol). Avant : genoux remontés jusqu'au contact |
| « d'origine » à l'image | inchangé (cadence 1, rien n'est écrit) |
| **Debout au plus 0,15 s après le contact** | **ÉCHEC.** Contact à 0,68 s ; à genoux jusqu'à 1,05 s ; debout vers 1,20 s : environ 0,5 s, avec ou sans la cadence. « D'origine » est lui aussi encore accroupi 0,17 s après son contact (fin de la série) |
| Mise en joue en l'air (précaution n° 3) | caméra : 90° → 70°, 90 % du chemin en 0,23 s au sol, en l'air sans cadence et en l'air avec cadence (2 essais chacun) : pas raccourcie |
| Recharge en l'air (précaution n° 1) | **ÉCHEC.** Notre accord de la recharge (`UHotPointJoueurPackSysteme::AccorderRecharge`) lit la cadence du geste : il a lu 0,64 (notre valeur divisée) au lieu de 1,00 et n'a plus ralenti le fusil (« pas touché » au lieu de « ralenti à 0,74 ») : recharge plus courte que la table |
| `HotPoint.TJ1` + `TU1` | 7 verts, dont `CadenceSaut` |
| Deux clients à 100 ms, planche du second client | **non fait** (inutile après l'annulation ; les sondes sont écrites : `controle_dedie_corps.py` photographie le sauteur depuis le client 2) |

**Pourquoi la preuve ne pouvait pas passer (et mon erreur)** : la réception du pack est une animation d'accroupi profond d'environ 0,5 s, jouée après le contact à sa vitesse normale, pour tous les sauts. J'avais écrit le matin « d'origine : réception debout, à peine fléchie » et « cible : debout à 0,95 s » : **c'était faux**, lu sur des planches trop petites. La cadence en l'air corrige ce qu'elle vise (la pose à l'arrivée) mais pas la durée de la réception.

**Annulation (règle du chef : pas de deuxième tentative sans lui)** : `HotPoint.JoueurPack.CadenceSaut` vaut **0 par défaut** : la cadence reste à 1 partout, à tous les réglages, et aucun geste n'est touché ; le code est gardé dormant (1 pour le rallumer au banc). Le réglage de saut par défaut reste « d'origine », F6 garde les trois. Recompilé.

**Lecture de référence de l'exemple d'Epic** (sans Unreal, dans la copie hors projet `D:\Hot Point\HorsProjet\Essai_corps_B`, copie nécessaire : l'original n'est pas touché ; relevé `Saved/Claude/TJ1/lecture_exemple_epic.md`) : saut 500 cm/s (le pack : 550), gravité 1, contrôle en l'air 0,25, un seul saut (le pack : deux), réception « lourde » au-dessus de 700 cm/s d'arrivée (nos arrivées : 551 d'origine, 640 en cible) ; mêmes fonctions de saut et de réception que le pack.

**Pour une deuxième tentative (à décider par le chef, méthode à écrire d'abord)** : (a) lire quelle réception le pack choisit et son seuil ; (b) tenir la cadence aussi pendant la réception, ou raccourcir la réception par donnée ; (c) un seul endroit qui écrit la cadence des gestes (la recharge et la cadence du saut ne doivent pas écrire la même valeur chacune de son côté).

### Saut : la méthode pour que l'animation suive le saut « cible », écrite AVANT de changer quoi que ce soit (16/11, 10 h 07)

**Règle du jour (créateur, 16/11, 9 h 45, transmis par le chef)** : « je veux que tu te renseignes avant, en créant quelque chose de fiable et sûr à 100 % que ça va marcher » : méthode et sources d'abord, une seule mise en œuvre, puis la mesure.

**1. Comment le pack choisit et fait avancer l'animation de saut (lu dans son graphe `ABP_SandboxCharacter`, relevé `Saved/Claude/TJ1/lire_sortie_saut.txt`)**

- Le pack utilise la voie « automate » de l'exemple d'Epic : un automate d'états (« Idle Loop », « Locomotion Loop », « Transition to In Air Loop », « In Air Loop »…), chaque état demandant UNE animation à une table de choix (`SetBlendStackAnimFromChooser`, table `CHT_AnimationsForStateMachine`), jouée par un empilement de fondus (« State Machine Blend Stack »).
- À l'entrée dans « Transition to In Air Loop » : une animation de départ de saut (`M_Neutral_Jump_*_Start_*`). Elle se joue **à sa propre vitesse, quelle que soit la physique**. Le passage à « In Air Loop » (la chute, jambes dépliées) se fait quand il reste 0,75 s d'animation (`IsAnimationAlmostComplete` : `GetCurrentAssetTimeRemaining <= 0.75`). **C'est une horloge, pas une lecture de la hauteur** : exactement ce que montrent les planches.
- La réception est choisie d'après la vitesse d'arrivée (`Get_LandVelocity`, `JustLanded_Light`, `JustLanded_Heavy`).
- La cadence de lecture de cet empilement vient de `Get_DynamicPlayRate` (graphe `AnimationBlendStackGraph_0`, broche `PlayRate`) : vitesse du joueur divisée par la courbe `MoveData_Speed` de l'animation, bornée entre 0,75 et 1,25, seulement pour les animations qui portent la courbe `Enable_PlayRateWarping` (la marche et la course). Pour le saut elle rend 1.
- L'autre voie de l'exemple d'Epic (recherche de pose sur la trajectoire prévue, fonctions `Update_MotionMatching…`) est présente dans le même graphe mais ce n'est pas elle qui joue le saut ici.

**2. L'exemple d'Epic, lecture de référence (la « partie B » réduite à une lecture)** : le graphe `Content/Blueprints/SandboxCharacter_CMC_ABP` copié le 13/11 **ne se charge pas** dans notre projet (« introuvable » : il vient d'une autre version et son personnage `SandboxCharacter_CMC` est absent) ; je ne l'ai donc pas lu. Une copie complète de l'exemple du créateur (5,5 Go, 3 911 fichiers) existe depuis ce matin hors du projet (`D:\Hot Point\HorsProjet\Essai_corps_B`, copiée avant le contre-ordre du chef ; l'original n'est pas touché) : elle servira si la partie B est décidée. Ce que je sais par le graphe du pack, qui en dérive : mêmes fonctions, mêmes animations de saut (`M_Neutral_Jump_…`). **Pas lu : les valeurs de saut du personnage d'Epic.**

**3. Ce que le moteur 5.8 offre pour régler la cadence (en-têtes lus)**

- `USkeletalMeshComponent::GlobalAnimRateScale` (`Engine/Source/Runtime/Engine/Classes/Components/SkeletalMeshComponent.h` ligne 677) : le temps donné à TOUT le graphe d'animation de ce corps est multiplié par cette valeur (`SkeletalMeshComponent.cpp` lignes 1765 à 1784 : `UpdateAnimation(DeltaTime * GlobalAnimRateScale, …)` pour le graphe, ses graphes liés et le graphe de post-traitement).
- Le nœud d'empilement de fondus a une broche de cadence (`FAnimNode_BlendStackInput::PlayRate`, `bOverridePlayRate`, `Engine/Plugins/Animation/BlendStack/Source/Runtime/Public/BlendStack/AnimNode_BlendStackInput.h` lignes 29 à 35) : c'est elle que le pack alimente par `Get_DynamicPlayRate`.

**4. La solution choisie : UNE, et pourquoi**

Pendant que le joueur est en l'air, le temps de son graphe d'animation est multiplié par **« durée que l'animation attend » divisée par « durée réelle »**, calculé d'après la vitesse de saut et la gravité (la piste du chef, confirmée par la lecture), par `GlobalAnimRateScale`, depuis notre composant du banc (`Player/HotPointCorpsEssai`), sur chaque machine :

- en montée : `(V0 d'origine / g d'origine) / (V0 du réglage / g de montée du réglage)` ;
- en descente : `racine(2 h d'origine / g d'origine) / racine(2 h du réglage / g de descente du réglage)`, avec `h = V0² / (2 g de montée)` ;
- au sol, ou pendant un geste joué par-dessus (recharge, double saut du pack : `IsAnyMontagePlaying`) : 1, pour ne changer la durée d'aucun geste ;
- les valeurs « d'origine » sont celles du pack, relevées par le composant (550 cm/s, gravité 1,0) : avec le réglage d'origine la cadence vaut exactement 1, donc **rien ne change à l'image** ; « cible » : 1,56 en montée et 1,84 en descente ; « entre-deux » : 1,34 et 1,47.

Pourquoi celle-ci et pas la broche du pack : (a) aucun fichier du pack n'est modifié (un graphe d'animation modifié par script peut ne plus compiler, et ce risque ne se mesure qu'après) ; (b) c'est une propriété du moteur faite pour cela ; (c) tout le graphe avance ensemble : l'animation de départ, le seuil des 0,75 s et le fondu restent accordés ; (d) elle s'annule en remettant 1. Ce que cela ne fait pas : choisir une autre animation de réception (inchangé).

**5. La preuve attendue (une seule mise en œuvre, puis ces mesures)** : mêmes planches qu'au point précédent : en « cible », jambes dépliées avant le contact et debout au plus 0,15 s après ; « d'origine » inchangé à l'image ; saut en courant et double saut sans à-coup ; `HotPoint.TJ1` et `TU1` verts ; deux clients à 100 ms sans correction. **Si la preuve échoue : j'annule, le réglage par défaut reste « d'origine », et je le dis au chef (pas de deuxième tentative sans lui).**

### Banc d'essai du saut, partie A : animations, double saut, élan, franchissement (16/11, 09 h 58)

**Demande du chef** : « animations image par image avec le réglage « cible » (pieds, réception, saut coupé), double saut et élan, franchissement volontaire ou non, les lignes « non relevé » de ton audit ».

**FAIT À SAVOIR AVANT TOUT (trouvé en lisant le pack) : le pack du créateur est DÉJÀ bâti sur Game Animation Sample.** Son graphe d'animation s'appelle `ABP_SandboxCharacter` (le nom de celui d'Epic), il porte des bases de recherche de pose (`PSD_SM_Idles`, `PSD_SM_LocoLoops`, `PSD_SM_LocoTransitions`, dossier `Locomotion/ExperimentalStateMachineData` : la variante « automate » de l'exemple), une table de choix de franchissement (`CHT_TraversalAnims`) et son franchissement est rangé dans un graphe nommé « GASP ». La partie B (personnage standard + animations de Game Animation Sample) comparera donc l'exemple d'Epic tel quel à sa version retravaillée par le pack, pas deux familles d'animations différentes.

**Animations image par image** (`Tools/joueur/controle_corps_images.py` : jeu ralenti 4 fois, une capture tous les 0,03 s de jeu, caméra en plongée ; planches `Saved/Claude/TJ1/corps_images/planche_*.png`, regardées) :

| Séquence | Ce que montrent les images |
|---|---|
| Saut sur place, d'origine (1,13 s) | bras écartés au départ ; genoux remontés de 0,2 à 0,65 s ; **les jambes se déplient de 0,7 à 1,0 s, avant le sol** ; réception debout, à peine fléchie **(FAUX, corrigé le 16/11 à 10 h 24 : accroupi profond, voir le bloc de la preuve)** |
| Saut sur place, cible (0,68 s) | même animation, au même rythme : à 0,63 s, 27 cm au-dessus du sol, **les genoux sont encore remontés** ; il touche le sol plié (0,69 s), reste accroupi jusqu'à 0,85 s, debout à 0,95 s. La phase « jambes qui se déplient » n'est jamais jouée |
| Saut en courant, cible | même constat : assis en l'air jusqu'au sol, puis accroupi et en mouvement pendant au moins 0,45 s après la réception |
| Double saut, cible | 2e impulsion à 0,30 s : pirouette et lueur dans le dos (l'effet du pack), sommet à 197 cm (276 d'origine), 1,10 s en l'air (1,62 d'origine) ; réception accroupie longue (plus de 0,5 s) |
| Élan au sol | inchangé par les réglages : 2 013 cm/s, 20 m |

**Conclusion sur les animations (c'est la preuve attendue)** : l'animation de saut du pack suit le TEMPS, pas la hauteur ni la vitesse de chute (à 0,54 s la pose est la même que le joueur monte encore ou tombe déjà à 370 cm/s). Elle est calée sur un saut d'environ 1,1 s. La cible physique est atteinte par les seuls réglages, mais **pour que les jambes se déplient avant le sol avec un saut de 0,68 s, il faut toucher au graphe d'animation du pack** (accélérer l'animation de saut d'environ 1,6 fois, ou la faire dépendre de la vitesse de chute). Sans cela le saut « cible » se lit comme une réception lourde, accroupie. Je n'ai pas jugé la sensation : ce sont des images arrêtées.

**Franchissement automatique rendu volontaire : possible par donnée, à moitié** (`Tools/joueur/controle_franchir.py`, `Saved/Claude/TJ1/franchir`) :

- Le pack décide du franchissement par sa table d'états (lu : « Activate State » → « Additional Check By State Type » → « TryTraversalAction »). Une ligne ajoutée à cette table par le réglage n° 13 (`Movement.Parkour` interdit tant que notre étiquette `HotPoint.FranchirInterdit` est tenue) et notre code qui tient l'étiquette seulement si `HotPoint.JoueurPack.FranchirVolontaire` vaut 1 (**0 par défaut : rien ne change en jeu**).
- Mesuré, en courant vers une voiture garée : réglage à 0, ESPACE → franchissement (0,4 s, monte de 84 cm sur le capot) ; réglage à 1, ESPACE → **saut simple** (154 cm), aucun franchissement ; retour à 0 → franchissement de nouveau.
- **« Tenir la touche pour franchir » ne marche pas** : demandé après 0,2 s de maintien, le pack répond « ne franchit pas » (le joueur est déjà en l'air). Il faudrait une touche à part, ou une autre règle (par exemple franchir seulement en course rapide) : non essayé.

**Lignes « non relevé » de l'audit, maintenant relevées** (`HotPoint.JoueurPack.Corps`, jeu seul) : contrôle en l'air 0,25 (doublé sous 25 cm/s) ; freinage en chute 0 (lâcher la touche en l'air ne ralentit pas : 566 cm contre 564) ; frottement en chute 0 ; accélération 800 cm/s² (90 % de la vitesse en 0,61 s) ; freinage à pied 2 000 (arrêt en 0,27 s et 55 cm) ; frottement au sol 5 ; deux sauts permis ; pas d'appui long (hauteur fixe) ; pente franchie 45° ; marche montée 45 cm. Saut mis en mémoire et tolérance au bord : absents du pack (un appui en l'air y déclenche le double saut). **Toujours pas relevés** : pentes et escaliers en jeu, secousse de tir, ralentissement en visée, arme contre un mur, douilles (lignes de tir et de visée : gelées).

**Essais** : `HotPoint.TJ1` et `TU1` : 6 verts, 0 rouge.

### Banc d'essai du saut, partie A : le réglage en réseau (16/11, 09 h 43)

**Demande du chef** : « le réglage choisi (F6) doit arriver au serveur et être appliqué par lui, sans correction chez le sauteur ; preuve à deux clients avec 100 ms ».

**Cause du défaut d'hier (méthode `superpowers:systematic-debugging` : traces aux deux bouts, puis lecture du moteur)** : ce n'était pas le jeu mais ma sonde. Une commande de console lancée par un script Python tourne sous la garde « script d'éditeur » du moteur (`PyUtil.cpp` ligne 644, `FEditorScriptExecutionGuard`) ; sous cette garde, `AActor::GetFunctionCallspace` rend « sur place » et la fonction « vers le serveur » s'exécute chez le client au lieu de partir. Trace : « demande arrivée » écrite 4 fois chez le client, 0 fois chez le serveur. La touche F6 du jeu, lue hors de tout script, n'a jamais eu ce défaut. Correction : la commande `HotPoint.JoueurPack.Corps` ne fait que noter la demande, que le composant exécute à l'image suivante.

**Deux défauts de mon montage d'essai, corrigés aussi** : l'ordre d'arrivée des deux clients varie, le sauteur n'était pas toujours celui que le serveur posait devant (il butait sur l'autre joueur, puis « franchissait » la voiture) : les deux joueurs sont maintenant posés à 18 m l'un de l'autre sur la chaussée libre ; et mon bilan comptait la pose du début par le serveur comme des corrections.

**Vrai défaut trouvé ensuite, et corrigé** : avec une descente plus rapide que la montée, le sauteur recevait environ une correction de 2 à 3 cm par saut (0 avec le réglage d'origine). Cause : j'écrivais la gravité « à chaque image », alors que le serveur rejoue les pas du joueur à son propre rythme. La gravité est maintenant posée à la fin de CHAQUE PAS de déplacement (`ACharacter::OnCharacterMovementUpdated`, `Character.h` ligne 1076, diffusé par `PerformMovement`) : le joueur et le serveur rejouent les mêmes pas, donc la même gravité au même pas. Aucune classe du pack n'est changée, aucun parent C++ n'est nécessaire.

**Mesuré** (serveur dédié + 2 clients, 100 ms de retard chez le sauteur, `essai_serveur_dedie.ps1 -Deroule corps -Retard 100`, `bilan_corps.ps1 -Dossier dedie_corps`) :

| Réglage | Chez le sauteur | Chez le serveur | Vu par l'autre joueur | Corrections |
|---|---|---|---|---|
| D'origine | 154 cm ; 1,13 s en l'air ; 567 cm en courant | 154 cm ; 1,15 s ; 567 cm | 155 cm ; 1,08 s ; 533 cm | 0 |
| Entre-deux | 120 cm ; 0,83 s ; 417 cm | 120 cm ; 0,83 s ; 417 cm | 121 cm ; 0,79 s ; 400 cm | 0 |
| Cible | 100 cm ; 0,70 s ; 350 cm | 100 cm ; 0,69 s ; 350 cm | 102 cm ; 0,65 s ; 333 cm | 0 |

Jeu seul inchangé (120 images par seconde) : cible 100 cm, montée 0,36 s, 0,68 s en l'air. Essais `HotPoint.TJ1` et `TU1` : 6 verts.

**Pas vérifié** : des pertes de paquets (le rapport demande 1 %) ; le changement de réglage PENDANT un saut ; l'autre joueur voit le saut un peu plus court (0,04 à 0,05 s) : c'est le lissage normal d'un joueur distant, pas regardé à l'image.

### Reprise du 15/11, point e3 : le gilet, et notre interface gardée au volant (16/11, 00 h 03)

**Demandes du chef** : « Gilet : barre de bouclier du dessin officiel (`Armure.csv`), le gilet encaisse d'abord » ; puis, après e2 : « on garde notre interface au volant : boussole, mini-carte et quartier, CHALEUR, vie (et bouclier), équipe ; on retire seulement les cases d'armes et les munitions ; le tableau de bord de la voiture garde son coin ».

**Constat avant de faire** : la règle existe (`GAME_DESIGN.md` §6 « Armure » : « une barre à part qui absorbe les dégâts avant les 100 points de santé ; elle ne se régénère pas et se perd à la mise à terre ») et le composant aussi (`Equipement/HotPointArmure`, S14), mais **aucun gilet n'encaissait, pour personne** : la fonction `ServeurAbsorber` n'était appelée nulle part, alors que son en-tête dit « `UHotPointSante` l'appelle ». Vérifié dans l'historique : l'appel n'a jamais été posé.

**Fait** :

- **La santé appelle le gilet** (`Weapons/HotPointSante::RecevoirDegats`) : le gilet encaisse d'abord, seul le reste touche la santé. **Vaut pour tous les personnages** (un policier joueur avec son gilet de service encaisse maintenant 100 points de plus). Un paramètre « sans gilet » sert aux morts décidées ailleurs (mort du pack, essais).
- Le serveur pose `UHotPointArmure` sur le joueur du pack (le système des gilets ne connaît que notre personnage) et donne le gilet de service à un policier, à chaque (ré)apparition. Mise à terre : le gilet tombe à zéro par l'événement existant.
- La barre bleue du dessin officiel s'affiche dès qu'un gilet est porté (`UI/HotPointInterfaceJeu`).
- **Au volant**, notre interface reste : boussole, mini-carte, quartier, chaleur, vie, gilet ; cases d'armes, munitions, réticule et endurance retirés ; le tableau de bord de la voiture garde son coin.
- Commande de développement `HotPoint.JoueurPack.Gilet <ligne d'Armure.csv> [plaques]` (celle du système des gilets ne trouve pas ce joueur).

**Mesuré** :

| Contrôle | Résultat |
|---|---|
| Jeu seul, sans fenêtre (`programmes/gilet_seul.txt`, `Saved/Claude/TJ1/gilet_seul`) | gilet civil 2 (50) : 20 points de dégâts → gilet 30, santé 100 (barre bleue « 30 » au-dessus de la vie, capture) ; 40 de plus → gilet 0, santé 90 ; gilet civil 1 (30) puis 20 points par la fonction de dégâts du pack → gilet 10, santé 90 ; dégâts mortels → gilet 0, mort ; retour : santé 100, gilet 0 |
| Serveur dédié + 2 clients (`essai_serveur_dedie.ps1 -Dossier dedie_gilet`, `bilan_vie.ps1`) | le serveur met un gilet civil 1 au 2e joueur ; 6 balles de pistolet (12 points) : gilet 30 > 18 > 6 > 0, santé 100 > 94 > 82 > 70 > 58, identiques chez le serveur et les deux clients |
| Au volant (`controle_voiture.py`, capture `Saved/Claude/TJ1/voiture_seul/ecran_4.png`) | boussole, mini-carte, « Centre-ville », chaleur 10, vie 100 et tableau de bord de la voiture visibles ; ni cases d'armes ni réticule |
| Essais automatiques | lot santé, armes, chaleur, lieux, arrestation, police, forces, salon, soins et joueur : 123 verts, 0 rouge (sans les essais de photos `HotPoint.S13`) |

**Pas vérifié, ou à savoir** :

- Les effets du gilet sur nos autres personnages ne sont couverts que par les essais automatiques : aucun essai en jeu avec un policier joueur.
- Les plaques de rechange (touche 4) et le gilet acheté au salon ne sont pas branchés sur le joueur du pack (salon et sac : point e4, gelé).
- Un saut de voiture en marche passe aussi par le gilet (comme pour notre personnage) : à trancher avec les règles.
- L'équipe n'est pas affichée par notre interface (rien n'existait à afficher).
- Un essai des lieux (`HotPoint.S13`, photos de l'armurerie) plante l'éditeur en ligne de commande (il lui faut un rendu) : sans lien avec le gilet, signalé au chef, sorti de mon lot.

### Reprise du 15/11, point e2 : le joueur du pack et nos voitures (23 h 07)

**Demande du chef** : « le joueur du pack monte, conduit et descend d'une voiture DriftVehicleKit (conduite notée 20/20, on ne touche à aucun de ses réglages), vol d'une voiture garée, caméra et touches de la conduite, retour à pied avec arme et interface ; à deux clients ».

**Méthode, écrite avant de faire** : celle de notre personnage, déjà éprouvée (`AHotPointPersonnage::MonterDans` / `QuitterVoiture`, banc réseau T02) : le serveur cache le joueur, l'attache à la voiture et donne la voiture à son contrôleur ; à la descente il le repose à côté (côté conducteur, puis l'autre, puis derrière) et lui rend son personnage. Nos voitures (`AHotPointVoiture`) acceptent déjà un contrôleur sans « conducteur » : c'est ainsi que les essais de conduite la pilotent. Jeux de référence : *GTA Online* (maintenir pour voler une voiture garée, un appui pour une voiture libre, saut en marche qui blesse).

**Fait (code du joueur seulement : ni le code de la voiture, ni ses réglages, ni un fichier du pack ne sont modifiés)** :

- `UHotPointConduitePack` (`Player/HotPointJoueurPack`), posé par le serveur sur chaque joueur du pack, répliqué. Le joueur demande, le serveur décide : voiture libre (ni conducteur ni contrôleur : les voitures de la circulation restent fermées), à portée (`distance_interaction_cm` de `Joueur.csv`, plus 1,5 m de tolérance de réseau, `HotPoint.JoueurPack.VoitureMargeReseauCm`), joueur debout.
- Touche E : tenue `duree_vol_voiture_s` (2 s) pour une voiture garée, un appui pour une voiture libre ; E au volant : descendre. L'invite « E (maintenir) — Voler la voiture » ou « E — Monter » et la barre du maintien sont dessinées par notre interface (règle pure `FHotPointMaintienTouche`, essai `HotPoint.TJ1.MaintienTouche`).
- Vol d'une voiture garée : le délit « VolVoiture » et la chaleur passent par nos événements, comme pour notre personnage.
- Au volant : caméra, touches, tableau de bord et son sont ceux de la voiture, inchangés. Ce que le joueur porte (armes attachées) est caché, et sa collision coupée : sans cela elle retenait la voiture sur place (mesuré : moteur à 3 950 tr/min, 0 km/h).
- Descente : à côté de la voiture ; au-dessus de `vitesse_sortie_normale_kmh` (20 km/h) il saute et perd `sante_perdue_saut` (10 points) de NOTRE santé. La caméra du pack lui est rendue (chez un client, le moteur remettait la vue sur le personnage).
- Le serveur ne laisse personne coincé : voiture détruite, joueur parti, joueur à terre.

**Mesuré** :

| Contrôle | Résultat |
|---|---|
| Jeu seul, sans fenêtre (`controle_voiture.py`, `Saved/Claude/TJ1/voiture_seul`, captures regardées) | invite et barre affichées ; E tenue 2 s : au volant, délit « VolVoiture », chaleur 10 ; 34 km/h après 1,2 s de gaz (caméra de la voiture, tableau de bord) ; E : descendu à 1,7 m, caméra du pack, fusil repris (30 \| 120), interface revenue ; un appui sur E : remonté ; E à 61 km/h : saut, notre santé 100 → 90 |
| Serveur dédié + 2 clients (`essai_serveur_dedie.ps1 -Deroule voiture`, `bilan_voiture.ps1`, `Saved/Claude/TJ1/dedie_voiture`) | le serveur décide le vol (délit, chaleur 10 chez le conducteur), 34 km/h, la descente, la remontée, le saut à 59 km/h (santé 90 chez le serveur et chez le conducteur) ; le conducteur retrouve la caméra du pack à chaque descente ; l'autre joueur le voit « au volant, personnage caché » puis « à pied » à la bonne place ; autre passage : 100 km/h, saut à 104 km/h |
| Essais automatiques | `HotPoint.TJ1` : 6 verts ; lot armes, chaleur, arrestation, police, joueur : 70 verts sur 72 ; les 2 rouges (`T08a.BlessesReseau`, instable en lot ; `T08c.Reseau`, qui a compté comme erreur une ligne de journal d'un outil extérieur) sont verts rejoués seuls, 2 fois chacun |

**Pas vérifié, ou à savoir** :

- **Au volant, notre interface s'efface** (ni carte, ni chaleur, ni vie) : seul le tableau de bord de la voiture reste. À décider par le chef : garder notre interface au volant (sans les cases d'armes) ou non.
- La fluidité de la voiture vue par l'AUTRE joueur n'a pas été regardée à l'image ; les vitesses lues chez les clients par mes sondes sautent (jusqu'à 566 km/h lus), celles du serveur sont justes (0 à 104 km/h).
- La touche E déclenche aussi l'interaction du pack (qui ne ramasse rien aujourd'hui) : à régler avec le point e4.
- « Sortir le conducteur » (règle de notre personnage) ne s'applique pas encore à un joueur du pack au volant ; la poursuite d'une voiture volée par la police IA n'a pas été regardée.
- Voiture détruite ou joueur qui se déconnecte au volant : prévu dans le code, pas essayé. Pas de passager (comme avant). La voiture se conduit au clavier (comme avant).
- Mes premiers passages ne roulaient pas : la voiture choisie par ma sonde avait un véhicule garé devant elle. Les sondes choisissent maintenant une voiture à la voie libre sur 40 m.

### Reprise du 15/11, point e1 : une seule vie, la nôtre (22 h 20)

**Demande du chef** : « le joueur du pack porte notre santé (`HotPointSante`), décidée par le serveur ; la barre de vie affiche la nôtre ; la régénération du pack est coupée ; le policier IA et nos armes le blessent ; la mort reste celle du pack pour l'instant ».

**Lu avant de faire** (graphes du pack, `Tools/joueur/lire_graphes.py`) : la vie du pack s'écrit par « Health Changed » ; sa régénération part d'un minuteur lancé après le réglage « Health Regeneration Starts After N Seconds » (« Start Health Regeneration », côté serveur) ; sa mort (« Control Death State Solver ») fait tomber armes et équipement au sol, sauf si l'état « SkillTree.Health.SafeInventory » est actif (alors le joueur revient avec) ; sa réapparition garde le même personnage (bouton « RESPAWN », état « Global.Respawn »).

**Fait (code seulement, aucun fichier du pack modifié, aucune recopie)** :

- Le serveur pose `UHotPointSante` sur chaque joueur du pack (`UHotPointJoueurPackSysteme::Tick`). C'est LA vie : la police IA et nos armes la blessent sans autre branchement, la barre de vie de notre interface la lit (`UI/HotPointInterfaceJeu.cpp`), elle est répliquée.
- La vie du pack la suit, à chaque image du serveur (`AccorderVie`, règle pure `FHotPointVieCommune`, essai `HotPoint.TJ1.VieCommune`) : notre santé baisse → le pack reçoit l'écart par SA fonction de dégâts (réaction, mort) ; le pack est blessé par ses propres moyens (sa grenade, une chute) → notre santé perd l'écart ; un tir appliqué des deux côtés n'est compté qu'une fois ; un soin chez nous remonte le pack ; une remontée du pack seul est annulée.
- Tir d'un joueur du pack sur un autre (`UHotPointTirPack::ServeurTirer`) : notre santé perd les points de `Armes.csv`, puis le pack joue sa réaction avec le coup réel (point d'impact, marqueur de touche du tireur) pour les mêmes points.
- À zéro : la mort est celle du pack (écran, bouton « RESPAWN »), demandée une seule fois ; notre santé ne se relève pas seule (option ajoutée à `UHotPointSante` : `ServeurDefinirReleveSeul`, vraie par défaut, donc rien ne change pour nos personnages) ; au retour du pack, notre santé repart au maximum.
- Régénération du pack coupée à la source : son délai de départ est posé si loin qu'elle ne part jamais (`CouperRegenerationDeLaBase`).
- **Décision PROVISOIRE, confirmée comme telle par le chef (15/11 au soir)** : la règle du créateur du 15/11 est l'inverse (mort = on perd tout ce qu'on porte, on se rééquipe depuis sa réserve) ; elle attend le QG et viendra avec e4 et le salon ; le réglage ci-dessous servira de bascule. Ce que j'avais décidé seul : depuis que la police IA blesse ce joueur, il meurt vraiment ; or la mort d'origine du pack le fait revenir les mains vides et sa touche E ne ramasse pas encore (point e4). Le serveur tient donc l'état du pack « garde son inventaire à la mort » : le joueur revient avec ses armes. Réglage : `HotPoint.JoueurPack.GarderEquipementALaMort` (1 ; 0 = mort d'origine). Provisoire : les règles de la mort attendent le QG. Référence : *GTA Online* (on revient avec ses armes).

**Mesuré** :

| Contrôle | Résultat |
|---|---|
| Jeu seul, sans fenêtre (`programmes/vie_seul.txt`, `Saved/Claude/TJ1/vie_seul`) | 30 points par la fonction de dégâts du pack : notre santé 70, vie du pack 70 ; 16 s plus tard : 70 et 70 (plus de remontée) ; 20 points à notre santé : 50 et 50, barre de vie à 50 (capture) ; à zéro : mort du pack, barre à 0, bouton « RESPAWN » ; clic : 100 et 100, commandes rendues, fusil et pistolet de retour (capture : 30 \| 120) |
| Jeu seul, policier IA (`controle_regression.py`, `Saved/Claude/TJ1/regression_vie`) | le policier IA posé à 5 m met notre santé à zéro en moins de 6 s (avant : il ne blessait pas le joueur du pack) ; mort du pack |
| Serveur dédié + 2 clients (`essai_serveur_dedie.ps1 -Dossier dedie_vie`, `bilan_vie.ps1`) | à chaque balle, notre santé et la vie du pack sont identiques sur les 3 machines (joueur 1 : 100 > 90 > … > 0, joueur 2 : 100 > 88 > … > 28) ; 0 remontée ; mort vue par les 3 ; le client mort clique « RESPAWN » : santé 100 chez le serveur et chez les deux clients |
| Essais automatiques | `HotPoint.TJ1` + `TU1` : 5 verts ; lot `T03 + T04 + T05 + T08 + Police + Armes + TJ1 + TU1` : 71 verts, 0 rouge |

**Pas vérifié, ou à savoir** :

- **Armes après une réapparition EN RÉSEAU** : le serveur compte 0 arme portée pour le joueur revenu, 8 s après (en jeu seul elles reviennent). Cause non cherchée : c'est l'inventaire tenu par le client (point e4, sac et munitions côté serveur).
- Les soins du pack (trousses) ne soignent plus : seule notre santé monte (nos soins : `Prison/HotPointSoins`, à brancher avec le sac, point e4).
- Le policier IA tue en moins de 6 s à 5 m : ce sont les chiffres de la police d'aujourd'hui (`Police.csv`, `Armes.csv`), pas touchés.
- L'armure du pack n'entre plus dans le compte (le gilet : point e3). L'événement « mis à terre » de notre jeu est diffusé à la mort (police, chaleur) : ses effets sur un joueur du pack n'ont pas été regardés un par un.
- Deux des passages réseau ont tourné pendant qu'un autre jeu chargeait le PC (retard mesuré 300 à 460 ms au lieu de 50 à 75) : les vies sont restées identiques sur les 3 machines.
- Dette inchangée : un seul tracé de tir commun (point e6).

### Reprise du 15/11, point c (revue du chef) : en cours

**Point 1, « l'original + les scripts = le pack corrigé » : essayé pour de vrai le 15/11 à 15 h 28, ANNULÉ, à refaire à un créneau convenu.**

- Préparé : `tout_corriger.ps1 -Recopier` recopie maintenant les DEUX originaux (joueur et menus) ; `tout_corriger.py` rejoue aussi `brancher_pack_16_chaleur`, `menus_10_socle` et `menus_11_ecrans`. La copie corrigée du moment est d'abord mise de côté (déplacement sur le même disque, rien n'est supprimé) : `D:\Hot Point\HorsProjet\TJ1_avant_recopie_1511`.
- Ce qui s'est passé : gel écrit dans la file à 15 h 28, recopie lancée à 15:28:20 ; **un jeu `Tools\Jouer.bat` a été lancé à 15:28:53**, pendant la copie. Il a chargé le pack BRUT (sans nos corrections) et il tient ses fichiers : la correction n° 1 et la n° 3 ont pu s'enregistrer, la n° 4 non (« Error Code 32 » sur `BP_MainComponent.uasset`), et le pack de menus n'a pas été recopié (son script refuse de tourner quand un Unreal est ouvert). J'ai arrêté MON processus de correction (jamais la fenêtre de jeu) et prévenu le chef.
- Rétablissement : `Tools/joueur/recopie_restaurer.ps1` attend la fermeture de ce jeu (sans le fermer), puis remet la copie corrigée dans `Content` et range la copie neuve annulée à côté (`D:\Hot Point\HorsProjet\TJ1_recopie_annulee_…`).
- Suite (15 h 32 à 15 h 36) : le créateur a rouvert une fenêtre à 15:32:01, 24 secondes AVANT de fermer la première : aucun instant sans jeu ouvert, la remise n'a pas pu se faire, et ce deuxième jeu tourne aussi sur le pack brut. Ma ligne « FIN DU GEL » de 15 h 32 dans la file était fausse (écrite sans regarder le résultat du script) ; corrigée à 15 h 33. Depuis 15 h 34, `Tools\Jouer.bat` porte une **garde** : tant que `Saved/Claude/TJ1/GEL_PACK.txt` existe il affiche « le jeu est en cours de mise à jour » au lieu de démarrer. `recopie_restaurer.ps1 -Attendre` attend qu'aucun Unreal ne soit ouvert, remet la copie, retire la garde et n'écrit la fin du gel que si la remise a réussi.
- Décision du chef : aucun remplacement de dossier tant que la fenêtre du créateur peut être ouverte ; la recopie « pour de vrai » se fera à un créneau qu'il donnera.
- **Ma faute** : remplacer le pack pendant que le créateur peut lancer le jeu demandait un créneau convenu avec le chef, pas seulement une ligne dans la file. **Rien n'est prouvé** sur « original + scripts » : seul fait acquis, les corrections 1 et 3 passent sur une copie neuve.

**Point 5, les 13 plugins du moteur ajoutés au `.uproject` : relevé fait hors Unreal** (`python -I -B Tools/joueur/plugins_du_pack.py` : pour chaque plugin, les fichiers de notre copie du pack qui citent un de ses modules ; 7 240 fichiers lus) :

| Plugin | Fichiers du pack qui le citent | Verdict |
| --- | --- | --- |
| PoseSearch | 734 | indispensable (animation du joueur) |
| Mutable | 73 | indispensable (corps du joueur, `BP_MainComponent`) |
| MotionWarping | 44 | indispensable (franchissements) |
| HairStrands | 39 | cité par les personnages et l'IA du pack |
| Chooser | 23 | indispensable (plans d'animation) |
| MotoSynth | 12 | seulement les sons des voitures du pack (`Vehicles/Audio/Motosynths`) : candidat au retrait, à essayer |
| ContextualAnimation | 6 | cité par `BP_MainComponent` : reste |
| AnimationWarping | 4 | cité par les plans d'animation : reste |
| HairStrandsMutable | 1 | un seul objet Mutable (`CO_Body_Manny`) : reste tant que Mutable sert |
| AnimationLocomotionLibrary, ConsoleVariables, MotionTrajectory, RigLogic | 0 | **cités par aucun fichier : candidats au retrait** |

Limite du relevé : il lit les 2 premiers Mo de chaque fichier (là où sont les noms cités) ; un plugin peut aussi être exigé par un autre plugin (le moteur le charge alors de toute façon). **Reste à faire, avec Unreal** : retirer les 4 candidats (puis MotoSynth), relancer le jeu, lire le journal (aucune erreur de chargement), mesurer le temps de lancement de `Jouer.bat` avant et après.

**Point 2, coût de notre tir serveur (`HotPoint.T05c.Charge14`) : VERT, la mesure du 14/11 était faussée.** Relancé trois fois le 15/11 vers 17 h, un seul Unreal, aucun jeu ouvert : **0,505, 0,481 et 0,478 ms de tir par image au serveur** (budget 1,0 ; 0,55 le 12/11), 700 tirs en 5 s, 12 200 à 12 700 octets/s reçus par l'invité (budget 60 000). Le 2,8 ms du 14/11 a été mesuré pendant que d'autres Unreal tournaient : ni la 5.8.4, ni le retrait du temps A, ni le code du tir (inchangé depuis) ne sont en cause. Règle à garder : cet essai ne se juge qu'avec le PC au repos.

**Point 3** (serveur dédié + 2 clients) : pas commencé ; l'outil à deux joueurs existant (`essai_deux_joueurs.ps1`, `controle_reseau.py`) est un serveur en écoute, il faut lui ajouter un rôle « dédié » et un second client. À faire en tête du point d.

### Reprise du 15/11 : la barre de CHALEUR est portée par le joueur du pack (le serveur décide)

**Mots du créateur (15/11, transmis par le chef)** : « Important dans tout ça nous avons oublié le point chaud ? La barre de chaleur ? » Verdict : il a raison, c'est le nom du jeu, elle est sur le dessin officiel, et notre interface disait encore « chaleur : pas encore branchée ».

**Ce qui est fait** :

1. **Notre état de joueur sur le joueur du pack.** Notre chaleur vit dans `Core/HotPointEtatJoueur` (répliqué). Le mode de jeu du pack (`BP_RPG_Gamemode`) donnait l'état de joueur nu du moteur : notre état y est inscrit à sa place (`Tools/joueur/brancher_pack_16_chaleur.py`, dans notre copie seulement ; sauvegarde dans `Saved/Claude/TJ1/avant/`). Tout ce qui lit notre état (`AHotPointEtatJoueur::De`) trouve donc le joueur du pack : chaleur, palier, oubli, statut recherché.
2. **Le tir du pack est un délit, déclaré par le serveur.** Chaque tir du pack finit par l'une de deux diffusions lancées par le serveur (`BP_MainComponent`, graphe « Effects » : « Spawn Shot Effects - ALL » quand il touche, « … No Hit - ALL » quand il rate). Le même script y ajoute un appel à `UHotPointPackJoueur::TirDuPack`, qui n'agit que chez le serveur et diffuse un crime « Tir » sur notre canal d'événements, avec la règle de nos armes (`Weapons/HotPointArmes.cpp`) : chaque tir de pistolet compte (acte `TIR_PISTOLET`) ; une rafale de fusil d'assaut (tirs séparés de moins de `rafale_pause_s`) ne compte son acte qu'une fois. `Heat/HotPointChaleur` fait le reste (points de `Data/ChaleurActes.csv`, paliers de `Data/Chaleur.csv`, oubli de `Data/Oubli.csv`).
3. **La barre**, d'après le dessin officiel (`Docs/Style/interface_officielle_1411`) : panneau de 220 sous la mini-carte et le quartier, « CHALEUR », le chiffre, 4 segments de 25 points, orange `#FF7A3D`, creux blanc à 22 % (`UI/HotPointInterfaceJeu`). Elle lit notre état répliqué. Pas d'état de joueur à nous : pas de barre (aucune fausse donnée).

**Preuves** :

| Preuve | Résultat |
| --- | --- |
| Essai automatique `HotPoint.TJ1.ChaleurTirDuPack` (la règle, sans monde, sur le banc des essais T04) | vert : un tir de pistolet = ses points ; quatre tirs = quatre fois ; une rafale de dix tirs = une fois ; nouvelle rafale après la pause ; un palier perdu après la durée d'oubli ; police sans chaleur ; arme inconnue sans effet |
| Essais T04, T04b, T04c (chaleur, oubli, zone, recherche, réseau) et `HotPoint.TU1.MenuPause` relancés | 14 verts |
| En jeu, lancé par la ligne de `Tools\Jouer.bat`, sans fenêtre (`Saved/Claude/TJ1/chaleur/`, programme `Tools/joueur/programmes/chaleur.txt`) | départ 0 ; un tir de pistolet : 2 ; trois rafales de fusil : 12, 22, 32 (palier 2) ; statut recherché ; 8 s plus tard sans tirer : chaleur 32, barre d'oubli passée de 0,01 à 0,14 (un palier en 60 s) |
| Capture regardée (`ecran_5.png`) | « CHALEUR 32 », premier segment plein, deuxième entamé, deux en creux ; `ecran_1.png` : « CHALEUR 0 », quatre creux |

**Ce qui fait monter la chaleur aujourd'hui** : les tirs du joueur du pack (prouvé). Les autres actes sont déclarés par nos systèmes du monde avec l'auteur du délit (vols, cambriolages, civils, vitres) : ils trouveront maintenant notre état sur le joueur du pack, **mais aucun n'a été essayé avec lui**. **Pas dessinés** : le chrono et l'argent (pas de vraie valeur avec le mode de jeu du pack), l'icône de posture (« à interpeller » / « armé »). **Pas vérifié** : à deux joueurs (la barre lit l'état répliqué ; le tir d'un client distant passe par l'appel serveur du pack, non essayé) ; la descente d'un palier vue à l'écran (60 s : prouvée par l'essai automatique et par la barre d'oubli qui avance) ; l'écran 3440 × 1440. **Limite** : tant que le tir du pack n'est pas sur notre serveur (étape « réseau »), le serveur croit le client sur le fait qu'il a tiré (c'est le pack qui le lui dit).

### Reprise du 15/11, point b : l'œil reste à la tête, l'arme vient à l'œil (visée, hanche, recul), hausse et guidon du pistolet

**Mots du créateur (15/11, 11 h 30, 4e essai, note inchangée 15/20)** : « lorsque je vise, l'arme n'est pas droit. Compare des vraies photos, des vrais FPS pour voir comment est-ce que l'arme est censée se positionner. Comment est-ce que le recul doit être ? […] je vois correctement dans le viseur mais pas de façon naturelle. » Verdict : il a raison. J'avais amené l'œil derrière le viseur sans toucher à l'arme, et la mesure « réticule au centre » ne voyait pas le défaut. Un premier jet du 15/11 (palier `ef46721e0` : arme redressée, mais l'œil allait encore à l'arme) a été refusé par le chef : la vue descendait en visée. Ce bloc décrit la version d'après.

**Causes mesurées** (`HotPoint.JoueurPack.DecrireArme`, `Tools/joueur/controle_visee.py`) :

| Constat | Mesure |
| --- | --- |
| En visée, le canon ne pointe pas où l'on regarde : la pose du pack est faite pour être vue de l'extérieur | fusil : 6,9° à droite du regard ; pistolet : 6,3° à gauche et 1,7° en dessous |
| Le pack tient l'arme bas et la fait tourner autour du buste, pas autour de l'œil | avec un œil qui va à l'arme, la caméra part jusqu'à 43 cm en avant et 35 cm plus bas quand on regarde vers le bas |
| L'animation du pack secoue la tête et les mains | tête : 28 cm de plongeon à chaque départ de course, ±4 cm à chaque pas, 14 cm de côté en recharge ; mains : 18 cm en recharge |
| Le « mode première personne » du pack (`ABP_FP_Mode`, bras `SK_Mannequin_Arms`) | ne sert qu'à ses lunettes : une seule animation (fusil au repos), rien pour le pistolet ni la recharge ; pas retenu |
| Qui porte l'arme | l'arme tient au corps visible `Body`, enfant du maillage caché du moteur `CharacterMesh0` (boîtes de touche), lui-même sur la capsule |

**Choix de méthode** (demandé par le chef : « amener l'arme à l'œil, pas l'œil à l'arme », par IK à deux os). Retenu : **l'œil est un point fixe du corps et l'arme vient à l'œil par un déplacement rigide du corps visible du joueur local** (`Body` : rotation autour de la mire puis translation, bras et arme ensemble). Raison : même image qu'une IK, mains toujours exactement sur l'arme (plus d'écart de main gauche), aucun Blueprint d'animation à fabriquer, le maillage caché du moteur et ses boîtes de touche ne bougent pas, rien n'est répliqué. Modèles : la visée de *Call of Duty: Warzone* et de *Battlefield* (arme vue de derrière, canon sur l'axe du regard, œil immobile).

**Ce qui est fait** (code : `Player/HotPointJoueurPack`, classe `UHotPointChampDeVision`) :

1. **L'œil** : 166 cm au-dessus des pieds debout, 118 cm accroupi, 9 cm en avant de l'axe du corps ; il ne dépend ni de l'arme, ni de la pose, ni de l'animation. Le même à la hanche (1re personne) et en visée (les deux vues).
2. **L'arme devant l'œil** dans deux cas, en visée (toutes les vues) et à la hanche à la 1re personne : en visée la mire est sur l'axe du regard, canon exactement dans l'axe, sans roulis ; à la hanche l'arme est en bas à droite, canon vers l'avant, tourné de 6° vers l'intérieur.
3. **Pistolet : hausse et guidon.** Le collimateur du pistolet est retiré du kit de départ (`regler_pack_08_kit_depart.py`) ; la mire longe le dessus de l'arme ; le point rouge de notre interface ne se dessine plus (le guidon est le réticule). Arme reculée à 33 cm de l'œil (les mains ne couvrent plus le bas de l'image). Le fusil garde son collimateur.
4. **Ce que l'animation ajoute reste sur l'arme, pas sur la caméra** : tenue habituelle suivie lentement dans un repère qui tourne avec le regard autour d'un pivot du buste ; en visée à l'arrêt la mire est tenue exactement, en marche elle balance un peu ; à la hanche l'arme vit davantage ; une recharge se voit en entier, l'arme restant dans l'image.
5. **Recul en deux couches** : la vue (déjà en place, `Weapons/HotPointReculCamera`) ; l'arme (nouveau) : à chaque tir elle recule vers l'œil, lève le nez et roule d'un côté puis de l'autre, retour par ressort amorti exact (le même à toutes les cadences d'image) ; 60 % en visée ; posé après le placement, la mire revient donc exactement.
6. **Naturel** : respiration très faible en visée (autour de la mire, qui reste au centre), légère inclinaison en pas de côté, pas de flou de mouvement quand l'arme est devant l'œil.
7. La pose « arme levée » du pack est tenue à la 1re personne (son état `WantsToAim`, qui ne commande ni le zoom ni l'allure).

**Preuves, jeu lancé par la ligne de `Tools\Jouer.bat`, sans fenêtre** (`Saved/Claude/TJ1/mire/` : 28 captures ; verdict critère par critère : `python -I -B Tools/joueur/verdict_visee.py mire`) :

| Critère du chef | Fusil | Pistolet |
| --- | --- | --- |
| Canon / axe du regard en visée (≤ 0,5°), 3e et 1re personne | 0,00° (était 6,9°) | 0,00° (était 6,5°) |
| Roulis en visée (≤ 0,5°) | 0,00° | 0,00° |
| Centre de la mire / centre de l'écran (≤ 2 px) | 0,0 px | 0,0 px (hausse et guidon) |
| Arme centrée (± 3 % de la largeur) | 0,5 % | 0,0 % |
| Hauteur de l'œil, visée − hanche (± 3 cm), les deux vues | 0,0 cm | 0,0 cm |
| 0,5 s après une rafale : arme et regard revenus (≤ 0,5°) | 0,00° et 0,05° | 0,00° et 0,00° |
| Accroupi, en visée | 0,00°, 0,0 px | non essayé |

| Déplacement de l'œil dans le repère du joueur (1re personne, fusil) | 1er jet (œil lié à l'arme) | Livré |
| --- | --- | --- |
| En marche | 25,7 cm | 0,0 cm |
| En course | 15,7 cm | 0,0 cm |
| En recharge | 18,4 cm | 0,0 cm |
| En visée en marche, en écart | non mesuré | 0,0 cm |
| En saut | non mesuré | 2,4 cm |

En visée en marche la mire balance de 11,7 px autour du centre (voulu, réglable : `ViseeFermeteMarche`). Rien du corps n'entre dans la vue : regardé sur capture en marche, course, saut, écart, accroupi, regard à +35° et −35°, et sur cinq images d'une recharge. Essai `HotPoint.TU1.MenuPause` vert ; réglages du créateur intacts après le contrôle.

**Planche comparée** : `Saved/Claude/TJ1/mire/planche_reference.png` (`Tools/joueur/planche_reference.ps1`, sans bandes noires) : nos captures avec, en jaune, les proportions relevées en regardant de vrais jeux dans le navigateur (pages d'images « Warzone red dot sight aiming down sights », « Call of Duty pistol iron sights first person », « Fortnite first person mode ») : arme exactement centrée et vue de derrière en visée, boîtier du viseur sur 25 à 35 % de la hauteur, arrière du pistolet sur 10 à 15 % de la largeur avec les mains en bas, fusil de hanche dans le quart bas-droit. Les images de ces jeux ne sont pas recopiées dans la planche : seules leurs proportions y sont tracées.

**Accord du chef (15/11)** sur le déplacement rigide du corps visible, et planche acceptée pour l'essai du créateur. **Ne rien changer à la visée avant sa note, sauf bogue.** Quatre conditions à prouver ici :

| N° | Condition du chef | État |
| --- | --- | --- |
| 1 | Local seulement : les autres joueurs voient la pose du pack, jamais le corps décalé | **pas vérifié** (rien n'est répliqué par construction : on déplace un composant chez le joueur local ; à voir à l'essai à deux joueurs) |
| 2 | Regard à ± 60°, accroupi, pas de côté : rien du corps dans la vue, pas de jambes qui flottent ; ombre du joueur pendant la visée (la couper pour le joueur local si elle penche ou saute) | **à faire** : regardé à ± 35°, accroupi, saut, écart, recharge ; pas encore ± 60°, le pas de côté, ni l'ombre |
| 3 | Fondu d'entrée et de sortie sur la durée de mise en joue (0,2 à 0,27 s), sans saut d'image ; le coup de recul s'ajoute après | **à mesurer** image par image : le placement suit la mise en joue du pack (0,27 s), le coup est posé après le placement |
| 4 | Hôte en écoute : limite écrite ; au point d, les tirs reçus se testent sur la pose non décalée | **limite** : chez un hôte en écoute, pendant qu'il vise ou qu'il est à la 1re personne, son corps visible est décalé d'une vingtaine de centimètres sur SA machine ; si les tirs des autres y sont testés sur ce corps visible, ses zones de touche le sont aussi. Le maillage caché du moteur (`CharacterMesh0`) ne bouge pas. Cible : serveur dédié, où cela n'existe pas. À traiter au point d |

Noté par le chef pour le point e, sans y toucher : en visée au pistolet les bras arrivent en biais depuis le bas gauche (dans un vrai jeu ils montent du bas, presque symétriques) ; à revoir quand notre voleur remplacera le personnage du pack.

**Réponse au chef sur ses deux images** (planche du 1er jet) : le trait blanc était le marquage de la route ; la lueur sur « 13 | 120 » était le réticule du collimateur, l'arme étant basse en marche (elle reste plus haute maintenant) ; la masse bleue était le bras gauche du joueur passant devant l'œil pendant la recharge (l'œil suivait l'arme : corrigé, l'œil est fixe).

**Réglages** (variables de console `HotPoint.JoueurPack.…`) : `OeilDebout`, `OeilAccroupi`, `OeilAvantFixe` ; `ViseurReculFusil/Pistolet`, `ViseurHaut…`, `ViseurDroite…`, `MireHaut`, `MireRetrait` ; `HancheHaut/Gauche/ReculFusil` et `…Pistolet`, `HancheBiais`, `HancheFermete` ; `ViseeFermeteMarche`, `RepliFermete`, `RepliBas`, `RepliAvant` ; `PivotAvant`, `PivotHaut`, `HancheSuivi`, `HancheSuiviRepos`, `AlignerVitesse` ; `CoupReculFusil/Pistolet`, `CoupLeveFusil/Pistolet`, `CoupRoulis`, `CoupPartVisee`, `CoupRaideur` ; `Souffle`, `InclinaisonPas`, `FlouMouvement` ; `AlignerArme 0` rend la pose du pack, `TenueApprise 0` tient l'arme fixe.

**Pas vérifié** : la sensation (son essai) ; la force du recul et de la respiration à l'œil (valeurs de départ du chef) ; l'écran 3440 × 1440 ; le pistolet accroupi ; d'autres armes que le fusil et le pistolet du kit ; à deux joueurs (tout est local : les autres voient la pose du pack). **Limites connues** : le corps visible du joueur local est décalé d'une vingtaine de centimètres par rapport à sa capsule quand l'arme est devant l'œil (son ombre aussi) ; pendant l'écart l'arme sort de l'image (animation du pack) ; en course elle descend et s'incline (pose du pack) ; la fenêtre du collimateur fait environ 24 % de la hauteur d'écran, lue sur capture (le boîtier entier, mesuré, 46 %, la partie visible au-dessus de l'arme environ 35 %) ; l'arrière du pistolet fait environ 6 % de la largeur (10 à 15 % dans les jeux regardés) : il est reculé à 33 cm à la demande du chef pour dégager les mains, `ViseurReculPistolet` le rapproche.

**Remarques du chef sur le point a, à traiter plus tard (15/11)** : (1) les rappels du bas du menu montrent les boutons de manette « A Choisir / B Retour » alors qu'on joue au clavier : afficher Entrée / Échap quand la dernière entrée est le clavier ou la souris ; (2) le menu a encore l'allure grise du pack : il prendra le style de la maquette du salon (`Docs/Style/salon_maquette_1511`) quand le créateur aura choisi ; ne pas le styliser avant. **Ordre du chef (15/11)** : visée → barre de chaleur → fin du menu (a) → revue (c) → réseau (d) → reste du branchement (e).

### Reprise du 15/11, point a : le menu du créateur est EN SERVICE sur ÉCHAP (pack de menus), notre page à la main est retirée

**Résultat** : `Tools\Jouer.bat` ouvre le menu du pack du créateur sur ÉCHAP : Reprendre, Réglages, Quitter le jeu ; Réglages : **Jeu**, **Touches**, **Son**, **Image**. Toutes ses barres lisent et écrivent nos valeurs (une seule source). Notre page faite à la main n'existe plus (`UI/HotPointMenuPause` ne garde que le filtre d'ÉCHAP et l'enregistrement).

**Ce que les mesures ont trouvé et corrigé** :

| Sujet | Avant (mesuré) | Après (mesuré) |
| --- | --- | --- |
| Sensibilité | sans effet : même angle à 1 et à 2 (rangée chez Narrative Pro, dont le joueur n'est plus en jeu) | rapport 2,000 ; rangée chez nous, appliquée par un modificateur posé sur l'action de regard du pack |
| Inversion verticale | sans effet | signes contraires (−50° / +50°) |
| Sensibilité en visée | la même qu'à la hanche (rapport 1,000) | 0,700 = tan(35°) / tan(45°) : la cible défile à la même vitesse à l'écran (règle du paquet « fps-shooter ») |
| Regard et temps d'image | **conforme** : même angle à 30 et à 120 images/s | inchangé |
| Volume général | sans effet : même niveau à 100 % et à 20 % | 20 % → niveau 0,196 (−14,1 dB) ; volume principal de l'appareil audio |
| Volume « effets » | sans objet : 1 215 des 1 364 sons du joueur et du jeu n'ont aucune famille de son (`lire_classes_de_son.py`) | barre retirée ; reviendra avec les familles de son (session Sons, en réserve) |
| Réglages d'image | le pack du joueur réappliquait les siens à chaque lancement (anti-crénelage, éclairage, terrain remis au niveau « cinéma » ; « plein écran 1920 × 1080 » écrit dans le fichier alors que le jeu est en fenêtre) | correction n° 15 : il ne les applique plus ; au démarrage toutes les qualités restent à ce que dit le fichier |
| Touches | aucune page ; celle du pack réglait les anciennes touches du moteur, que le joueur n'utilise pas | 18 fonctions rangées chez nous (`Player/HotPointTouches`), appliquées en mémoire aux entrées du pack |

**Les quatre pages** (scripts `menus_10_socle.py`, `menus_11_ecrans.py` ; code `UI/HotPointMenusPack`, `Player/HotPointTouches`, `Player/HotPointJoueurPack`) :

- **Jeu** : vue du joueur (3e / 1re personne), champ de vision (70 à 110), sensibilité de la souris (0,1 à 3), inversion verticale.
- **Touches** (onglets Déplacement et Actions) : avancer, reculer, gauche, droite, sauter, s'accroupir, courir et élan ; tirer, viser, recharger, écart, autre épaule, agir, sac, carte, arme 1, arme 2, changer de vue. Un clic sur le bouton d'une fonction, puis la nouvelle touche (ou un bouton de souris). Règles : une touche déjà prise est **échangée** avec la fonction qui l'avait (jamais deux fonctions sur une touche) ; **ÉCHAP n'est pas modifiable** et annule l'attente ; bouton « Remettre les touches d'origine » ; les touches sont rangées par leur place (ZQSD d'un AZERTY) et écrites avec la lettre du clavier du joueur. Référence : *Call of Duty: Warzone*, *ARC Raiders* (échange en cas de conflit). Le pack met plusieurs actions sur une touche (MAJ : course, élan, élan en l'air) : on change donc une FONCTION, toutes ses actions suivent. « Type de munition » (V) n'est pas proposé : jamais vérifié dans notre jeu.
- **Son** : volume général.
- **Image** (onglets Affichage et Qualité) : mode de fenêtre, résolution (liste de l'écran), échelle de résolution, limite d'images (30, 60, 120, sans), synchronisation verticale ; qualité générale et huit qualités (textures, ombres, effets, post-traitement, anti-crénelage, végétation, distance d'affichage, matières). Ce sont les réglages d'affichage du moteur. Le lanceur garde sa fenêtre d'essai de 1600 × 900 tant que le joueur n'a pas choisi sa fenêtre dans cette page ; ensuite son choix vaut pour les lancements suivants. Retirés : flou de mouvement et gamma (le pack les rangeait dans sa propre sauvegarde), le bouton qui remettait les valeurs de démonstration du pack, son encart d'explication (image de démonstration et texte anglais).

**Preuves (jeu sans fenêtre, `controle_menus.py`, vrais clics et vraies touches par le chemin de Slate)** :

- ÉCHAP ouvre la pause ; clics sur Réglages, Jeu, Touches, Image ; ÉCHAP revient page par page puis rend le jeu ; « Reprendre » ferme le menu ; « Quitter le jeu » ferme le jeu.
- Page Jeu : 4 clics → vue 1re personne, champ 102, sensibilité 1,84, inversion OUI, relus dans nos réglages ; la vue réglée avant l'ouverture est bien celle allumée à l'ouverture.
- Page Image : limite d'images, synchro verticale (NON puis OUI), échelle 75, flèche de la résolution (rang 4 → 5), qualité générale « moyenne » → les huit qualités à 1, ombres « haute » ; les onglets relient 19 puis 24 barres.
- Page Touches : attente, Avancer sur T, puis sur S (échange avec Reculer), ÉCHAP annule, remise aux touches d'origine. **En jeu** : Avancer sur T → W tenue 1,5 s : 0 cm ; T tenue 1,5 s : 652 cm ; vue sur K → C ne fait plus rien, K bascule.
- Essai automatique `HotPoint.TU1.MenuPause` réécrit (touches : échange, refus d'ÉCHAP et de la manette, touche de secours, remise ; bornes des réglages ; registre des barres) : **vert**.
- Écran large : rendu en 3440 × 1440 (`r.SetRes`) : le menu garde un cadre 16:9, notre interface de jeu reste accrochée aux bords (`Saved/Claude/TJ1/menus_large/`).
- Captures regardées : `Saved/Claude/TJ1/menus/` et `menus_large/`.

**Une faute de ma part, réparée** : en essayant « qualité générale : moyenne », trois qualités que ma remise en état ne connaissait pas (éclairage, reflets, terrain) sont restées à 1 dans le fichier de réglages du créateur. Je les ai remises à 3 (valeur relevée dans le journal du lancement d'avant) et l'outil de contrôle mémorise maintenant tous les réglages, les touches et le choix de fenêtre, puis les remet (`HotPoint.MenusPack.Memoriser` / `Remettre`).

**Pas vérifié** : une vraie souris et un vrai clavier (les clics de contrôle passent par Slate ; dans un jeu sans fenêtre la place des éléments n'est pas toujours celle de l'image, mes clics la cherchent) ; le curseur à l'écran (le pack ne le montre qu'au premier mouvement de souris et passe en mode clavier sinon) ; la manette ; le mode de fenêtre et la résolution appliqués à une vraie fenêtre (jamais essayés : seulement écrits et relus) ; la taille des textes à l'œil (le pack écrit en petit ; son style vient ensuite, d'après les photos du créateur) ; la description à droite des barres (non remplie) ; deux joueurs.

**À savoir pour la suite** : `BP_GameInstance_RPG` hérite de l'instance de jeu du pack de menus (script `menus_10`) et ne réapplique plus ses réglages d'image (correction 15) : une recopie du pack du joueur (`tout_corriger.ps1 -Recopier`) doit rejouer `menus_10_socle`, `menus_11_ecrans` et la correction 15 (à mettre dans `tout_corriger` au point c).

### PAUSE du 14/11 à minuit (demandée par le créateur : « met toi en pause et eteint la suite demain finalment »)

**État laissé** : palier poussé, code compilé, aucun Unreal de la session ouvert. `Tools\Jouer.bat` lance le jeu comme au palier `c6f70da30` (visée dans le viseur, vue sur la touche C) ; **ÉCHAP ouvre encore notre menu fait à la main** (le menu du pack est derrière la variable `HotPoint.MenusPack.Actif`, 0 par défaut, parce qu'il n'est pas vérifié jusqu'au bout).

**À reprendre, dans l'ordre** :

1. Passer `HotPoint.MenusPack.Actif` à 1 dans un contrôle (`controle_menus.py`, programme dans `Saved/Claude/TJ1/menus_programme.txt`) et vérifier par de vrais clics et de vraies touches (commandes `HotPoint.MenusPack.Clic x y` et `HotPoint.MenusPack.Touche Escape`, écrites et compilées, **jamais essayées**) : ÉCHAP ouvre la pause, « Réglages », page « Jeu », un clic sur « 1re PERSONNE », sur la glissière du champ de vision, sur « OUI », puis lire `HotPoint.MenusPack.Reglage <Clé>` ; ÉCHAP revient d'une page puis ferme ; « Reprendre » ; « Quitter le jeu ».
2. Vérifier que la **sensibilité**, l'**inversion** et les **volumes** agissent vraiment sur le joueur du pack RPG_Engine : aujourd'hui ces trois valeurs sont rangées dans les réglages de Narrative Pro (`UHotPointMenuPause::GetSensibilite`, `GetVolume`), dont le joueur n'est plus en jeu. **Soupçon non vérifié : elles ne font plus rien.** Si c'est le cas : les ranger dans `HotPointReglages` et les appliquer nous-mêmes (échelles de la vue du contrôleur, volume du moteur), mesure à l'appui.
3. Une fois prouvé sur capture : `Actif` à 1 par défaut, retrait de notre page à la main (`UHotPointMenuPause` ne garde que les valeurs), `Tools\Jouer.bat`, puis le style d'après les photos du créateur.
4. Curseur de la souris : « souris 0 » relevé menu ouvert dans un contrôle sans fenêtre (le pack ne montre le curseur qu'au premier mouvement de souris) : à regarder avec une vraie souris.
5. Restent du 3e essai : arme peu visible à la 1re personne sans viser ; hausse et guidon du pistolet. Puis les 4 points de la revue du chef et le réseau.

### Pack de menus du créateur (« Ultimate Menu System »), décision du 14/11 à 22 h 35

**Mots du créateur** : « je ne trouve pas cohérent le choix qu'il fait. Pourquoi ne pas utiliser le pack que j'ai donné (UI) et que ce soit possible de modifier directement dans les réglages ? C'est une suggestion. » Verdict : il a raison, un seul menu, le sien ; nos valeurs restent la seule source.

**Fait (vu sur captures `Saved/Claude/TJ1/menus/`, écrans seulement)** :

- **Copie** : `Content/UltimateMenu` (hors Git, `.gitignore`), 243 fichiers, 96 Mo ; outil de nettoyage : 0 raccourci internet, 0 mot interdit ; original jamais modifié.
- **Ouverture en 5.8.4** (`menus_01_inventaire.py`) : 243 assets chargés, 78 Blueprints et écrans compilés, **0 erreur**. Deux remarques sans gravité : le pion de démonstration du pack cherche d'anciens axes de clavier (non utilisé) ; un écran de démonstration `WB_More` manque dans le pack (trois écrans d'exemple y renvoient).
- **Inventaire** (`menus_02_lire_donnees.py`, `menus_03_lire_elements.py`, sorties dans `Saved/Claude/TJ1/menus_*.txt`) : le pack est un **jeu d'écrans d'exemple** autour d'un widget maître (`WB_MenuMaster`) créé par son instance de jeu (`UMS_GameInstance`). Pages de réglages : **jeu** (12 barres de démonstration : HUD, journal des éliminations, couleur du réticule ; seule la couleur est vraiment enregistrée), **son** (général, musique, effets, interface, voix ; appliqué à SES classes de son), **image** (`WB_PausedVideoSettings`, réglages d'affichage du moteur), **touches** (`WB_PausedKeybindingsPanel`, sur les anciennes touches du moteur, pas sur les entrées du pack du joueur). Ses barres (`WB_SingleSettingBar`) existent en sept types : choix, liste, glissière, touche, couleur, titre, espace.
- **Socle** (`menus_10_socle.py`) : notre jeu tourne avec l'instance de jeu du pack du joueur (`BP_GameInstance_RPG`) et il n'y en a qu'une ; aucun nom commun entre les deux, donc **elle hérite maintenant de celle des menus**, sans toucher à un graphe. Dans la copie du pack de menus : l'erreur réseau ne renvoie plus à son niveau de démonstration ; ouvrir la pause **ne met plus le jeu en pause** (jeu en ligne) ; son écran « en jeu » (fausse mini-carte) est vidé. Le jeu se lance et se joue comme avant (capture).
- **Nos écrans dans son pack** (`menus_11_ecrans.py`) : pause « P A U S E / P O I N T  C H A U D » avec Reprendre, Réglages, Quitter le jeu (faux défis du jour, « Save Game », « World Map », « Inventory » et boutons d'exemple retirés) ; réglages : Jeu, Son, Retour ; page **Jeu** : Vue du joueur (3e / 1re personne), Champ de vision (70 à 110), Sensibilité de la souris (0,1 à 3), Inverser la vue verticale ; page **Son** : Volume général, Effets. Les pages « image » et « touches » du pack sont retirées de la liste (pas reliées à notre jeu).
- **Une seule source** (`Source/HotPoint/UI/HotPointMenusPack.h/.cpp`) : une barre du pack nommée `HP_<Clé>` est reliée à notre réglage `<Clé>` (ChampDeVision, Vue, Sensibilite, Inverser, VolumeGeneral, VolumeEffets) ; à la construction du panneau, notre code y pose la valeur et écoute ses changements (lus d'après la déclaration de l'événement du pack, sans réécrire ses graphes). Relevé en jeu : 6 barres reliées, valeurs affichées justes (3e personne, 90, 1,0, NON, 100, 100). Notre interface de jeu s'efface derrière le menu.
- Deux pièges du pack contournés : il refuse tout écran pendant l'animation de sa première construction (on le fait donc construire dès l'arrivée du joueur, sur son écran « en jeu ») ; il montrait d'abord son écran « Ultimate Menu System, press any key » (sauté).

**Pas fait ou pas vérifié** : tout ce qui est dans « À reprendre » ci-dessus ; la description à droite des barres (le pack l'affiche au survol, nos barres ne la remplissent pas) ; les pages image et touches ; la manette ; deux joueurs.

### Troisième essai du créateur (14/11, 22 h 28) : 15/20, deux corrections (viser dans le viseur, choix de la vue)

**Verdict, mot pour mot** : « on est à 15/20 mais il manque la visée, c'est-à-dire que lorsqu'on vise on doit pouvoir regarder dans notre réticule, et chaque arme doit avoir son réticule ; on doit pouvoir régler la vue 3e ou 1re personne ».

**Ce que le pack sait déjà faire (étudié d'abord, en jeu sans fenêtre et dans ses graphes)** :

- Sa visée « l'œil dans le viseur » n'existe que pour ses **lunettes** (`BP_Con_Scope`, `BP_ScopeData` : image dans l'image, bras séparés « First Person Mesh », graphe « Control Aim With Modifications »). Ses **points rouges** (`BP_CollimatorData`, `SM_Collimator_1`, `SM_Collimator_P_1`) ne sont que posés sur l'arme : avec eux, le clic droit reste par-dessus l'épaule (mesuré : œil à 210 cm de la tête, viseur à 32 cm de l'axe du regard).
- **Le clic molette** (« façon de viser ») ne fait rien sans lunette. **TAB** n'est pas une caméra : `IA_ToggleCamera` est la caméra des voitures du pack, et une touche Tab câblée dans `BP_RPG_PlayerController` ouvrait un panneau de développement en anglais (« Helpful Buttons (PIE Only) », téléportations). Mon lanceur disait « TAB = caméra » et « clic molette = façon de viser » sans que je l'aie vérifié : c'était faux, corrigé.
- Le pack n'a **aucune vue à la 1re personne à pied**. Les deux demandes sont donc faites dans notre code, par-dessus la caméra du pack, avec les viseurs du pack.

**Correction 1, viser dans le viseur** (`UHotPointChampDeVision`, `Player/HotPointJoueurPack.cpp`) :

- Chaque arme de départ porte maintenant son viseur du pack (`regler_pack_08_kit_depart.py` : `DA_CL_Collimator_1` sur le fusil, `DA_CL_Collimator_P_1` sur le pistolet, lus dans la fiche de chaque arme).
- Au clic droit, depuis la 3e comme depuis la 1re personne, l'œil vient derrière le viseur de l'arme en main, sur l'axe du regard (13 cm derrière pour le fusil, 26 cm pour le pistolet) ; il suit la mise en joue du pack (0,27 s). C'est la façon de viser par défaut, sans autre touche. La tête du joueur est cachée pour lui seul pendant ce temps (les autres joueurs la voient).
- **Chaque arme a son réticule : celui que son viseur porte sur sa vitre** (grand anneau à quatre repères pour le fusil, petit anneau pour le pistolet), amené au centre de l'écran par la place de l'œil. Notre point rouge fin marque le centre exact (là où partent les balles), plus fin pour le pistolet. Le réticule de l'écran (croix dynamique) est caché pendant la visée.
- Champ de vision en visée : le réglage du joueur moins le zoom de l'arme (90° → 70°), inchangé ; recul et dispersion réduits en visée : inchangés.
- **Mesure de l'alignement** (`controle_visee.py`, commande `HotPoint.JoueurPack.MesureViseur`) : écart entre l'axe du regard et le centre du réticule du viseur : fusil 0,002 cm (0,013 à 0,018 cm pendant le tir), pistolet 0,002 à 0,005 cm, dans les deux vues. Captures regardées : `Saved/Claude/TJ1/visee/ecran_2.png` (fusil, 3e), `ecran_4.png` (fusil, 1re), `ecran_5.png` (pistolet, 3e), `ecran_7.png` (pistolet, 1re) ; planche agrandie du centre (`planche_visee.ps1`) : l'anneau du viseur tombe sur le centre de l'écran à 1 pixel près.
- Réglages (variables de console, par famille d'arme) : `HotPoint.JoueurPack.ViseurReculFusil/Pistolet`, `ViseurHautFusil/Pistolet`, `ViseurDroiteFusil/Pistolet`, `OeilLissage`. Référence : la visée de *Call of Duty: Warzone* et d'*ARC Raiders* (3e personne qui vise dans le viseur).

**Correction 2, choix de la vue** :

- **Touche C** (« caméra ») en jeu : 3e personne ↔ 1re personne. TAB n'a pas été gardée : dans le pack elle n'était pas une caméra. Le panneau anglais que TAB ouvrait est débranché (`corriger_pack_14_panneau_tab.py`, sauvegarde dans `Saved/Claude/TJ1/avant/`) et `IA_ToggleCamera` passe hors jeu (`regler_pack_10`).
- **ÉCHAP → Réglages** : ligne « Vue : 3e personne / 1re personne » avec son bouton ; le choix est enregistré (`GameUserSettings.ini`, `[HotPoint.Reglages] VuePremierePersonne`) et relu au lancement. Commande : `HotPoint.JoueurPack.Vue 1|3`.
- À la 1re personne, l'œil est à la place de la tête (tête cachée pour le joueur seul, rien du corps dans la caméra sur les captures), le champ de vision réglé s'applique, l'interface est la même, le tir et la visée dans le viseur marchent (chargeur qui baisse, mesures ci-dessus).
- Vérifié sans fenêtre : touche C deux fois (1re puis 3e personne, tête revenue : `ecran_8.png`), TAB n'ouvre plus rien (`ecran_9.png`), page Réglages (`ecran_10.png`).

**Pas fait ou pas vérifié** :

- **À la 1re personne sans viser, on ne voit presque pas l'arme ni les bras** (seulement le bout du canon, `ecran_3.png` et `ecran_6.png`) : le pack tient l'arme basse, sa pose est faite pour la 3e personne. Dès qu'on vise, bras et arme sont à l'écran. Pour une vraie tenue d'arme à la 1re personne, la suite est de se servir des bras séparés et des poses « FP Idle » que le pack a pour ses lunettes : pas fait.
- **Hausse et guidon du pistolet** : pas fait. Le pistolet vise par son petit point rouge du pack. Aligner une hausse et un guidon demande que l'arme pointe exactement dans l'axe du regard, donc de toucher aux animations du pack.
- Une arme **sans viseur monté** (ramassée) : l'œil se place au-dessus de l'arme par un calcul de secours, jamais essayé.
- Endurance à la 1re personne : même code que la 3e, pas remesurée dans cette vue. Clavier physique (touche C), écran 3440 × 1440, sensation de la visée en mouvement (l'œil suit l'arme avec un lissage) : à l'essai du créateur.
- En réseau : la caméra et la tête cachée sont locales à chaque joueur ; rien n'a été essayé à deux joueurs.

### Règles du créateur du 14/11 au soir : mouvements du pack, table du tir, interface d'après ses photos

Ses mots (transmis par le chef). 20 h 55 : « le jeu doit ressembler aux photos envoyées et respecter le style artistique de ces photos ». 21 h : « le joueur doit pouvoir tirer lorsqu'il fait des mouvements ; par contre lorsqu'il fait un double saut ou un dash sur les côtés, au moment même de faire le dash il n'a pas le droit de tirer, mais dès qu'il finit il peut ; pareil pour le double saut ; pour le saut normal il peut ; dès que le double saut est activé il ne peut pas tirer. Suis cette même logique pour tous les autres réglages, relève ce qui n'est pas cohérent afin de le corriger. » 21 h 05 : « Le mécanisme actuel du pack fait qu'on a des dash sur le côté et un double saut déjà intégrés dans le personnage. Étudier les mouvements disponibles du personnage déjà existant, car ils existent déjà. »

#### Inventaire des mouvements que le personnage du pack sait déjà faire (aucun mouvement créé)

Mesuré sans fenêtre (`Tools/joueur/controle_mouvements.py` : chaque mouvement est déclenché par son action d'entrée, le clic gauche tenu pendant ; on relève à chaque image les états du pack, le montage joué, la vitesse, le chargeur). Le pack tient un état par mouvement (`CharacterStates.*`, fonction « Does State Exist ») : c'est lui qui dit quand le geste commence et finit.

| Mouvement | Touche | État du pack, durée, montage | Le pack consomme | Tir pendant, AVANT | Tir pendant, MAINTENANT |
|---|---|---|---|---|---|
| Marche, course normale | ZQSD | aucun état ; 500 cm/s | rien | oui | oui |
| Course rapide | MAJ tenue | `Movement.Run` ; 700 cm/s | son énergie −1/s (jamais vide) | non, et tirer ne coupait pas la course | **tirer ou viser coupe la course** (mesuré : 7 tirs, vitesse retombée à 535) |
| Accroupi | CTRL (bascule) | `Movement.Crouch` | rien | oui | oui |
| Saut simple | ESPACE | `Movement.Jump`, jusqu'à l'atterrissage (1 s) | rien | non : le saut annulait le tir, la visée et le rechargement | **oui** (réglé ; pas mesuré : le saut du contrôle est tombé sur un obstacle et est devenu un franchissement) |
| Double saut | ESPACE en l'air | `UnusualSkills.DoubleJump` jusqu'à l'atterrissage ; `AM_DoubleJump` 0,5 s | rien | non | non (mesuré) ; visée interdite aussi |
| Élan (« dash »), devant, derrière ou sur les côtés selon ZQSD | MAJ (la même touche que la course : le pack lance l'élan puis la course) | `UnusualSkills.SimpleDash` 0,45 s ; `AM_Dash_FW / BW / L / R` ; 2 000 cm/s | rien | non, et l'élan était interdit pendant le tir | non (mesuré) ; **l'élan coupe le tir et la visée** |
| Élan en l'air | MAJ en l'air | `UnusualSkills.JumpDash` ; `AM_JumpDash_*` | rien | — | interdit de tirer et de viser (réglé ; pas déclenché par mon contrôle) |
| Écart, roulade | ALT + direction | `UnusualSkills.StepDodge` ; `AM_Roll_*` | vérifie son énergie | — | interdit de tirer et de viser (réglé ; pas déclenché par mon contrôle, même reposé) |
| Franchir, grimper | automatique : ESPACE près d'un obstacle | `Movement.Parkour` ; `AM_*_Traversal_*` (1,6 à 5 s) | rien | non | non (mesuré) |
| Discrétion, échelle, nage, se pencher | W ; échelle et eau du décor | `StealthMode`, `OnLadder`, `Movement.Swim`, `Leaning` | l'air sous l'eau | — | non essayés (ni échelle ni eau à l'essai ; la discrétion n'a montré aucun état) |

#### La table « ce qu'on peut faire selon le mouvement » : UNE source, la table d'états du pack

Le pack a déjà une table de règles par état (`DT_CharacterStates`, 164 lignes : ce qui interdit de commencer un état, ce qu'il annule en commençant), et ses états sont répliqués à sa façon. La table du créateur y est réglée par données (`Tools/joueur/regler_pack_13_table_du_tir.py`, 16 règles, valeur d'avant écrite au journal du script) plutôt que par une seconde fonction à nous qui la doublerait. Références : *Call of Duty: Warzone*, *Apex Legends*, *ARC Raiders*, *The Division 2*.

| Situation | Tir | Visée | Rechargement | Changement d'arme | Ce qui a changé dans le pack |
|---|---|---|---|---|---|
| Marche, course normale, accroupi | oui | oui | oui | oui | rien |
| Course rapide | tirer coupe la course | viser coupe la course | permis | oui | AVANT : tir interdit en courant sans couper la course ; rechargement interdit en courant et annulé par la course |
| Saut simple | oui | oui | oui | oui | AVANT : le saut annulait le tir, la visée et le rechargement, et viser était interdit en l'air |
| Double saut | non | non | non | non | AVANT : la visée restait permise |
| Élan, élan en l'air, écart | non | non | ne commence pas | non (la demande attend la fin du geste) | AVANT : l'élan était interdit pendant le tir (maintenant il le coupe) ; la visée restait permise |
| Franchir, grimper | non | non | non | non | AVANT : la visée n'était pas coupée |
| Changement d'arme | pas avant la fin du geste | — | annulé | — | AVANT : le changement n'annulait pas le rechargement |
| Endurance à zéro | oui | oui | oui | oui | marche seulement ; ni course, ni élan, ni écart, ni double saut, ni franchissement ; **le saut simple reste permis** (mesuré : élan refusé, saut permis) |

#### Incohérences relevées et corrigées

| Où | Avant | Après |
|---|---|---|
| `Data/Arrestation.csv`, `endurance_ecart` (1) | lu comme « l'écart coûte 1 » (planche 2, revue) ; c'est en réalité la **tolérance entre le joueur et le serveur** (`HotPointMouvement.cpp`) ; l'esquive n'avait aucun coût | colonne inchangée ; **nouvelle colonne `endurance_esquive` = 3** (plus que le saut, 2) |
| `Data/Arrestation.csv`, double saut | aucun coût | **nouvelle colonne `endurance_double_saut` = 3** (en plus du saut) |
| Seuil de reprise (4) face au coût d'une esquive | — | 4 ≥ 3 : on peut esquiver dès que la course revient ; inchangé (la planche 2 dit « la course revient à 4 ») |
| Endurance à zéro | la course seule était refusée, puis (ma correction du 2e essai) le saut simple aussi | élan, élan en l'air, écart, double saut, franchissement refusés (`brancher_pack_12` : vérification propre à chaque geste dans le pack) ; saut simple permis |
| Pack : le saut annule le tir | oui | non |
| Pack : tirer en courant | interdit, la course continuait | tirer coupe la course |
| Pack : l'élan pendant le tir | interdit | permis, il coupe le tir |
| Pack : viser pendant l'élan, le double saut, le franchissement | permis | interdit |
| Pack : recharger en courant | interdit, et courir annulait le rechargement | permis |
| Pack : changer d'arme pendant un rechargement | le rechargement continuait | annulé |

**Pas fait ou pas vérifié** : le très court délai (0,15 à 0,2 s) entre la fin de la course et le tir (le pack coupe la course à l'instant) ; « le rechargement en cours est suspendu pendant l'élan puis reprend » (pas essayé) ; l'élan en l'air et l'écart (ALT) ne se sont déclenchés dans aucun de mes contrôles ; le tir pendant un saut simple n'a pas été mesuré après le réglage. Le pack garde sa propre énergie (100, −1 par seconde en course, jamais vide) : doublon avec la nôtre, sans effet, à retirer au branchement. La décision de tir du pack est encore prise chez le joueur : le serveur la reprendra au branchement du tir sur notre serveur (étape réseau). Essais automatiques de nos règles d'endurance après l'ajout des deux colonnes : `HotPoint.T08a.EnduranceCalcul`, `EnduranceReseau`, `EnduranceTricheur` verts.

#### L'interface rapprochée de ses photos (là où elles diffèrent du dessin du QG)

Ses 4 photos : `Saved/Claude/Style/references_createur_1411_interface`. Sa parole la plus récente passe devant le dessin du QG (signalé par le chef). Capture : `Saved/Claude/TJ1/essai2/ecran_15.png` (valeurs d'essai) et `ecran_2.png` (vraies valeurs).

| Élément | Dessin du QG | Ses photos | Fait |
|---|---|---|---|
| Cases d'armes | rectangles | penchées (losange incliné), bord orange pour l'arme en main, pictogrammes plus dessinés, touche sous la case | penchées, bord orange, pictogrammes à plusieurs pièces (encore schématiques), touches 1 et 2 |
| Munitions | bloc au-dessus des cases | « 26 \| 120 » à gauche des cases, sans fond | fait ; orange au quart avec « R Recharger » au-dessus, barre d'avancée dessous |
| Bouclier et vie | collés au bord | un peu de marge, barres à bouts ronds | fait |
| Endurance | panneau sombre | trait fin au centre bas, sans fond | fait |
| Boussole | fond sombre | sans fond, petits traits, cap dans un cadre penché | fait |
| Mini-carte | collée au coin | un peu de marge, touche M sur le bord, quartier dans une pastille dessous | fait |
| Joueurs « 12/20 », chrono, logo | chrono, argent, chaleur | sous le quartier ; logo en haut à gauche | **absents** : aucune vraie valeur, pas de logo dans le projet |
| Réticule | 4 traits | fin ; point rouge dans le viseur | croix fine dynamique ; point rouge quand la vue est dans le viseur (pas vu en capture) |
| Case soin (H) et touche G | présentes | présentes | absentes : pas de soin ni de touche de grenade à nous |

### Deuxième essai du créateur (14/11, 20 h 40) : 13/20, quatre corrections

Ses mots (transmis par le chef) : « la logique est là mais le système n'est pas parfait ; les armes n'ont aucun recul ; le réticule pas naturel, il doit être digne d'un vrai jeu FPS ; le changement d'arme marche mais le système n'est pas parfait : lorsque je veux changer mes armes avec les touches 1, 2 du clavier, non au pavé numérique, cela ne veut pas ; comme par exemple Warzone (s'inspirer de ce système des touches des armes) ; les touches ne sont pas assez réactives ; avec la molette coulissante de ma souris je dois insister pour pouvoir changer alors que ça doit être instantané ; la barre d'endurance : même lorsqu'elle est vide le joueur peut tout de même courir et faire ses mouvements ; l'endurance n'est pas assez logique et doit être mieux travaillée, comme par exemple le système dans ARC Raiders. » Ses 4 images d'interface (`Saved/Claude/Style/references_createur_1411_interface`) sont des références ; le dessin du QG fait foi. Son pack de menus attend (ordre du chef : ne pas y toucher).

| # | Correction | État | Cause établie | Ce qui est fait | Preuve (sans fenêtre) | Pas vérifié |
|---|---|---|---|---|---|---|
| 1 | Touches d'armes et réactivité (modèle : *Call of Duty: Warzone*) | **corrigé** | (a) son clavier est AZERTY : les touches 1 et 2 de la rangée du haut arrivent à Unreal sous les noms `Ampersand` et `E_AccentAigu` (`InputCoreTypes.h`), que notre code ne lisait pas (il lisait `One` et `Two`) ; mes contrôles passaient par une commande et ne pouvaient pas le voir ; (b) une demande faite pendant un changement était PERDUE, et le changement bloquait jusqu'à 2,5 s : d'où « je dois insister » | les deux jeux de touches sont lus ; la demande n'est jamais perdue (la plus récente gagne, elle change la cible du geste en cours) ; un cran de molette = un changement, les crans partent de l'arme demandée ; geste de rangement court (0,18 s) ; prise du pack accélérée (fusil × 1,6, pistolet × 1,2) ; l'arme de passage est abrégée ; une nouvelle demande coupe le geste | `controle_touches.py`, touches pressées au niveau du contrôleur du joueur : 8 cas sur 8 (`E_AccentAigu`, `Ampersand`, `Two`, `One`, molette haut, molette bas, deux crans à 0,12 s, touche 1 puis 2 à 0,15 s) ; arme en main 0,3 à 0,7 s après la touche ; tir parti 0,75 s après la touche 1 (30 → 27) | **le clavier physique** : un jeu sans fenêtre ne reçoit pas de vraies touches ; la simulation part du contrôleur du joueur |
| 2 | Recul | **corrigé** | le pack n'a pas de recul de visée ; nos règles en avaient déjà un par arme (`Data/Armes_Tir.csv` : coup vertical, dérive, motif, retour, part en visée) et un composant de caméra, retiré le matin avec l'ancien joueur | le composant est remis tel quel (`Weapons/HotPointReculCamera`) et branché sur les tirs du pack (chargeur qui baisse) ; chez le tireur seulement, pour la sensation : le serveur ne s'en sert pas | fusil à la hanche : 0,39° par tir, la visée monte pendant la rafale (1,6 à 3,3° selon la rafale) et revient à 0,00° ; en visée : 0,24 à 0,28° par tir ; pistolet : 1,05° par tir, avec dérive | la sensation (son essai) ; la dispersion des balles elle-même reste celle du pack (voir 3) |
| 3 | Réticule | **corrigé** (marque de touche non vue) | le réticule était fixe ; le pack dessinait en plus son cercle en pointillés | réticule à nous, dynamique : son ouverture est la dispersion de nos règles (`Armes_Tir.csv` : hanche, visée, déplacement, saut, tirs qui se suivent, retour) ; croix fine pour le fusil, plus courte et serrée avec un point pour le pistolet, simple point sans arme ; trait blanc à contour sombre ; caché dans le viseur (vue à la première personne) ; marque de touche brève quand le tir arrive sur un personnage ou un véhicule ; le cercle du pack est replié | `Saved/Claude/TJ1/essai3/reticules.png` : au repos, en tir, en visée, en marche | la marque de touche (aucune cible touchée dans le contrôle) ; accroupi ; la vue dans le viseur. **Limite** : le réticule montre la dispersion de NOS règles ; les balles du pack partent encore droit, jusqu'au branchement du tir sur notre serveur |
| 4 | Endurance stricte (modèle : *ARC Raiders* ; planche 2 : « vide : on ne peut plus que marcher ») | **corrigé** (écart et grimper : voir à droite) | à zéro, seule la course rapide était refusée : l'allure retombait à la « course normale » du pack (500 cm/s), ressentie comme « peut encore courir » ; le saut restait permis | essoufflé : l'allure du pack devient la MARCHE (`brancher_pack_12_endurance_stricte.py` : « GetDesiredGait »), le saut est refusé (notre composant, chez le serveur et chez le joueur), l'écart est refusé (« AC Can Dodge »), jusqu'au seuil de reprise ; le serveur décide | mesuré : à 0, allure WALK, 200 cm/s (700 en course) avec MAJ toujours tenue ; ESPACE : pas de saut ; après le repos : saut de nouveau permis (−2) | **l'écart** : branché, mais mon contrôle n'a déclenché d'écart dans aucun cas (même reposé), donc pas prouvé en jeu ; **le grimper** n'est pas refusé (je n'ai pas trouvé son déclencheur) |

Paliers : `c494d7300` (correction 1), puis les corrections 2, 3 et 4 ensemble (un seul code, une seule compilation).

### Essai du créateur du 14/11 (12/20) : les 6 défauts, traités dans l'ordre

Demande du créateur (19 h 05, mot pour mot) : « Lis GAME_DESIGN.md §18 et le haut de la fiche TJ1. Corrige les 6 défauts dans l'ordre, puis prépare-moi un essai. (exploite les bordures des écrans au maximum) ». Dessin officiel : `Docs/Style/interface_officielle_1411` (c'est lui qui fait foi). Mots du créateur reçus en direct pendant le travail, recopiés au chef : « Pour que recharger fonctionne correctement, peut-être qu'il faut avoir dans notre inventaire des munitions correspondantes à l'arme. »

| # | Défaut | État | Cause établie | Ce qui est fait | Preuve | Pas vérifié |
|---|---|---|---|---|---|---|
| 1 | Musique de fond, bruits pas naturels | **corrigé** (musique) | la musique ne venait pas du pack RPG_Engine mais du plugin **Narrative Pro** : son sous-système `NarrativeMusicSubsystem` joue `MS_MusicMaster` dans toutes nos cartes dès que deux réglages sont remplis (posés le 12/11 dans `Config/DefaultEngine.ini`) | les deux réglages sont vidés (`DefaultMusicSet`, `MasterMetaSound`), avec la raison écrite dans le fichier ; touche tous nos lanceurs | liste des sons joués, demandée au moteur en jeu (`au.DumpActiveSounds`, journal `Saved/Claude/TJ1/enquete`) : avant, `MS_MusicMaster` à plein volume ; après, plus aucune ligne ; il reste le lit de la ville (`A_Lit_Ville_Tram`, `A_Lit_Vent`, `A_Lit_Mer_Large`), les voitures de la circulation (son calculé, à 14 m et plus), des oiseaux et les tirs | à l'oreille ; je n'ai pas trouvé d'autre son étranger à la ville : si un bruit gêne encore, il faut me dire lequel (le lit « Tram » appartient à l'ambiance de la ville, pas à ce joueur) |
| 2 | Champ de vision fixe | **corrigé** | la caméra du pack est à 90° à la hanche et 70° en visée, sans réglage | menu ÉCHAP → Réglages : curseur de 70° à 110°, 90° par défaut, valeur en grand, bouton « Réinitialiser à 90° », textes de la planche 3 ; enregistré dans les réglages du joueur ; appliqué par un modificateur de caméra à nous (`UHotPointChampDeVision`) qui multiplie le champ de la base : le zoom de visée s'ajoute ; le curseur « Musique » est retiré | mesuré en jeu : réglage 110 → 110,0° à la hanche et 85,6° en visée ; réglage 70 → 70,0° ; capture de la page (`essai2/ecran_17.png`) | le curseur à la souris (les contrôles passent par une commande) ; la 1re personne du pack (touche TAB) : le modificateur s'applique à toute caméra à pied, non capturé |
| 3 | Recharger ne marche pas | **corrigé** | défaut reproduit sans fenêtre (3 tirs, R : chargeur resté à 9 sur 12). Le pack refuse de recharger une arme qui ne porte pas son **accessoire « chargeur »** (fonction « AC Reload »), et nos armes de départ n'en avaient pas ; de plus le chargeur du pistolet du pack fait 7 balles alors que l'arme en recevait 12 : « plein » pour le pack tant qu'il restait 7 balles. La piste du créateur était proche : les munitions étaient bien dans le sac (60), c'est le chargeur qui manquait | `regler_pack_08_kit_depart.py` : chaque arme de départ porte son chargeur, choisi et réglé à la taille de `Data/Armes.csv` (pistolet 12, fusil d'assaut 30) | R en jeu : 3 → 12 dans le chargeur, 60 → 51 en réserve, montage `AM_Pistol_Reload` joué ; barre d'avancée vue (`essai2/ecran_10.png`) | au vrai clavier |
| 4 | Vie et bouclier pas au dessin | **en partie** | l'interface du pack n'est pas la nôtre | **une interface de jeu à nous** (`Source/HotPoint/UI/HotPointInterfaceJeu`), fidèle au dessin et collée aux bords ; l'interface du pack est repliée (voir plus bas) | capture à côté de la planche 1 : `Saved/Claude/TJ1/essai2/planche/cote_a_cote.png` ; états de la planche 2 dessinés avec des valeurs d'essai : `essai2/ecran_15.png`, `ecran_16.png` | **le bouclier n'apparaît pas en jeu** : le gilet n'est pas encore branché sur ce joueur (étape « branchement »), et on n'affiche aucune fausse donnée ; son dessin est fait et vérifié avec des valeurs d'essai seulement |
| 5 | Pas de barre d'endurance | **corrigé** | l'énergie du pack ne baisse pas en courant (relevé : 100 sur 100 après 6 s de course) | **notre** endurance (`Data/Arrestation.csv`, calcul déjà essayé de `Prison/HotPointEndurance`) tenue par le SERVEUR dans un composant à nous posé sur le joueur du pack (`UHotPointEnduranceJoueur`) : il regarde la vitesse réelle, les sauts, les montages d'écart et de grimper ; la course du pack lui obéit (`brancher_pack_11_endurance.py` : sa fonction « CanSprint » demande `PeutCourir`) | mesuré en jeu : 50 → 0 en 26 s de course (−2/s) ; à 0 : « Essoufflé », allure retombée à la course normale ; reprise au-dessus de 4 ; repos : +3/s ; saut : −2 ; barre vue (`essai2/ecran_11.png`, `ecran_12.png`) | l'écart et le grimper (reconnus au nom du montage d'animation, pas déclenchés dans le contrôle) ; à deux joueurs |
| 6 | Changement d'arme pas cohérent | **corrigé en grande partie** (le mieux obtenu en 1 h 30, limites à droite) | vu de face, image par image, AVANT (`Saved/Claude/TJ1/armes_avant/`) : (a) l'arme rangée (fusil sur le dos, pistolet sur la cuisse gauche) **sautait dans la main** dès le début du geste ; (b) **ranger une arme n'avait aucune animation** : le pack n'a que des animations de prise (`AM_Rifle_Equip`, `AM_Pistol_Equip`) et aucun repère pour passer l'arme du dos à la main | notre code prend la molette et les touches **1 et 2** à la place du pack (`UHotPointJoueurPackSysteme::GestesArmes`) : (1) il joue d'abord un **geste de rangement**, l'arme restant dans la main (animation déjà dans le projet, reciblée : `Content/Animations/Reciblees/TPSFPS/AS_TP_SWITCHFIREARM_DOWN`, piste du bras droit du pack) ; (2) il demande ensuite le changement au pack ; (3) il **tient l'arme sortie à sa place de port** (dos, cuisse) puis la passe dans la main après un délai réglable par arme (`HotPoint.JoueurPack.DelaiPriseFusil` 0,30 s, `DelaiPrisePistolet` 0,16 s, `DureeRangement` 0,42 s) | planches APRÈS : `Saved/Claude/TJ1/armes/apres_geste1_sortir_fusil.png` (la main descend vide, le fusil reste sur le dos, il n'apparaît dans la main que bras levé), `apres_geste2_fusil_vers_pistolet.png` (le fusil descend le long du corps, disparaît bras baissé, puis la main va à la cuisse et le pistolet monte), `apres_geste3_ranger_pistolet.png` | **limites** : le geste de rangement baisse l'arme le long du corps, il ne la porte pas jusqu'au dos (pas d'animation qui le fasse dans le projet) ; il ne joue que chez le joueur lui-même (les autres joueurs voient encore le rangement d'un coup : à faire avec le réseau) ; passer du pistolet au fusil passe par « rien en main » (le pack ne sait qu'avancer d'un cran) ; touches au vrai clavier non vérifiées |

**Défaut 6, ce qui reste** : pour un rangement qui va vraiment au dos et à l'étui, il faudra des animations faites pour cela (les rangements de Narrative Pro sont une réserve à recibler) ; le socle étant gelé, ce n'est pas demandé au créateur maintenant. Jeux de référence : *The Division 2*, *GTA Online*.

#### Notre interface de jeu (choix de méthode conseillé par le chef, retenu)

Un seul écran à nous, dessiné par notre code, qui lit ses valeurs par un **adaptateur** (`FHotPointEtatInterface`, rempli par `LireLaBase`) : vie, arme en main et compteurs de munitions du pack, notre endurance, cap, quartier. Si la base du joueur change, seul l'adaptateur est à réécrire. Raison : retoucher un à un les écrans du pack (ma première passe) ne survit pas à un changement de base et ne permet ni les états de la planche 2 ni les ancrages.

| Bloc du dessin | État | Remarque |
|---|---|---|
| Bouclier et vie, coin bas gauche | fait (bouclier : dès que le gilet sera branché) | longueur de la barre = points du gilet ; creux visible ; vie rouge clair à 25 ou moins |
| Endurance, bas au centre | fait | orange sous le quart, « Essoufflé », disparaît 2 s après être revenue pleine |
| Munitions et cases d'armes, coin bas droit | fait en partie | « 30 \| 120 » ; orange au quart avec « R Recharger » ; rouge clair à vide ; barre d'avancée au rechargement ; cases fusil, pistolet (bord orange pour l'arme en main), grenades avec leur nombre. **les touches 1 et 2 sont affichées et marchent** (notre code change d'arme pour le pack) ; G et H ne sont pas affichées (grenade sans touche à nous, pas de soin) : à brancher |
| Boussole, haut au centre | fait | cap de la vue ; le nord est l'axe X de la ville |
| Mini-carte ronde et quartier, coin haut droit | fait | carte de la ville redessinée le nord en haut, **fond sombre et routes grises du dessin** (#1B2233, #57607A, #414A63, bord blanc), flèche du joueur, touche M, nom du quartier lu dans `Data/VilleNeuve/Quartiers.csv` ; l'heure du jour de notre ciel, qui s'affichait au même endroit, est repliée tant que cette interface est à l'écran |
| Équipe, chrono, argent, chaleur | absents | aucune vraie valeur pour ce joueur tant que la partie, l'argent et la chaleur ne sont pas branchés |
| Viseur | fait | 4 traits blancs à contour sombre |

Bords : chaque bloc est ancré à son bord (gauche, droite, centre, bas) et tout suit la hauteur de l'écran (dessin de 900 de haut). **Pas vérifié en 3440 × 1440** : les captures sans fenêtre sortent toujours en 888 × 500, quelle que soit la taille demandée. **Polices (décision du créateur, 14/11 au soir, mot pour mot : « Non, police proche »)** : aucun téléchargement de Barlow. Choix : les polices du moteur, déjà là. Chiffres et titres (Barlow Condensed 600 et 700 sur le dessin) : **Roboto Bold Condensed**, une linéale étroite et grasse ; texte (Barlow 500 et 600 : nom du quartier) : **Roboto Bold**. Les tailles du dessin sont gardées (chargeur 64, réserve 34, chiffres de vie 28, boussole 26 et 22, quartier 17). Limite : le moteur n'a qu'une graisse étroite, donc les 600 et les 700 du dessin sont rendus par la même.

Paliers enregistrés : `55c5a9408` (défauts 1 et 3), `e025f19a7` (défauts 2, 4 et 5).

### État au soir du 14/11 : premier essai (ce bloc décrit l'état d'avant l'essai noté 12/20)

- **`Tools\Jouer.bat` ouvre maintenant le joueur du pack RPG_Engine dans notre ville** (texte du lanceur en français, avec les touches du pack). L'ancien lanceur (notre personnage de base, voitures, police) est gardé : `Tools\joueur\Jouer_base.bat`. Les messages techniques du moteur (en anglais) sont masqués (`DisableAllScreenMessages`).
- **Vu sur capture du vrai lanceur lancé sans fenêtre** (`Saved/Claude/TJ1/essai_createur/ecran_*.png`, 17 h 40) : le joueur apparaît dans la ville, marche (13,9 m en 3 s), court (700 cm/s avec MAJ), prend le pistolet à la molette, vise à l'épaule (clic droit), tire (compteur 12 → 11) ; plus aucun texte anglais à l'écran ; barre de vie verte arrondie, chiffres en gras, munitions sur fond arrondi, **mini-carte ronde de notre ville qui suit le joueur**, sous l'heure du jeu.
- **Son** : mesuré, pas écouté : la sortie du son du vrai lanceur est enregistrée pendant les tirs (`Saved/Claude/TJ1/essai_createur/son_tirs.wav`, `Tools/joueur/mesurer_son.py`) : deux coups de feu nets, crête à −2 dB, aux instants exacts des deux clics (5,6 s et 9,4 s), sur un fond de ville vers −25 dB
- **Pas vérifié** (à dire au créateur) : les touches au vrai clavier AZERTY (les contrôles appuient sur les actions du pack, pas sur les touches ; la conversion ZQSD est celle de notre fenêtre de jeu, déjà en service) ; le son à l'oreille ; la sensation (c'est son essai) ; la grande carte du pack (touche M) et son sac (touche I), restés tels quels, en anglais ; les textes d'action du pack (« E » sur un objet), en anglais ; le premier lancement après un redémarrage du PC (préparation des animations, quelques minutes).
- **Pas encore branché sur ce personnage** (étape 3) : monter en voiture, l'arrestation, le sac de butin, la police. Le réseau du pack (étape 2) n'est pas corrigé : à deux joueurs les tirs ne font pas de dégâts et l'hôte ne tire pas (tableau plus bas).

### Première passe sur l'interface (14/11 au soir, bornée à 2 ou 3 heures)

Demande du créateur (transmise par le chef) : pas « type Delta Force, SWAT », mais « Fortnite, ROB RUN ». Référence retenue : *Fortnite* (barre de vie verte à bouts ronds, chiffres blancs en gras à liseré sombre, mini-carte ronde à anneau blanc, carte aux couleurs franches).

| Élément | Avant (pack) | Après | Comment |
|---|---|---|---|
| Barre de vie | trait fin lumineux, chiffre rouge | capsule verte à fond sombre, 300 × 26, chiffre blanc en gras à liseré | matière à nous `M_HP_Barre` (forme calculée, bande claire en haut) ; elle garde les noms de paramètres du pack (`Value_New`, `Value_Current`) : les graphes du pack la pilotent sans changement |
| Énergie (souffle) | trait fin cyan | capsule jaune fine sous la vie | même matière, autre couleur |
| Munitions, grenades | chiffres fins sans fond | chiffres en gras à liseré, fond sombre à bouts ronds (un par bloc, il se replie avec le bloc) | outil UMG du moteur (`WrapWidgets`, `AddWidget`), police Poppins Bold du pack |
| Mini-carte | carré, image de secours grise, figée | **ronde, anneau blanc, carte de notre ville, 240 m visibles, suit le joueur** | matière à nous `M_HP_MiniCarte` (mêmes paramètres que celle du pack, plus l'origine de la carte) ; carte dessinée depuis `Data/VilleNeuve` (`Tools/joueur/dessiner_carte_ville.py` : contour, mer, fleuve, quartiers, routes, 958 bâtiments ; commerces et lieux en rouge) ; ligne `L_VilleNeuve` dans la table des cartes du pack |
| Faim, soif, niveau, expérience | affichés | repliés | pas dans notre jeu (partie de 40 minutes) ; rien n'est supprimé |
| « PRESS TAB TO OPEN THE ASSISTANT WIDGET » | affiché en permanence | replié | défaut n° 7 |

Décisions prises seul (règle « décider soi-même ») : vie en vert et énergie en jaune (*Fortnite* : vert pour la vie) ; mini-carte orientée comme celle du pack (elle ne tourne pas ; l'axe X du monde va vers la droite de la carte) ; mini-carte descendue sous l'heure du jeu, que notre ciel affiche en haut à droite. **Reste pour une deuxième passe** : la grande carte (M) et le sac (I) du pack, les textes d'action, une icône de cœur et d'arme, la boussole, les marqueurs (équipiers, lieux) sur la mini-carte ; la mini-carte de la carte de démonstration du pack est décalée par notre origine (sans importance pour nous).

### Étape 2 (b) : qui décide des tirs (décision du chef, 14/11, 17 h 15 ; rien de fait encore)

Question du créateur, mot pour mot : « comment font Fortnite, Warzone ? un plugin plutôt que de le créer ? le plus rapide et efficace ? ».

**Choix** : on ne réécrit PAS le tir à l'intérieur du Blueprint de 66 Mo du pack (`BP_MainComponent`), et on n'ajoute aucun pack (socle gelé jusqu'au 21/11). **On branche le tir du pack sur NOTRE tir serveur**, déjà écrit et essayé : `ServeurTirer(Oeil, Direction, TempsVue, Numero)` de `Source/HotPoint/Weapons/HotPointArmes.h` (ligne 212), la santé de `Weapons/HotPointSante`, les dégâts de `Data/Armes.csv`, les essais T05c, la charge mesurée à 14 joueurs.

- Le client du pack envoie seulement : « j'ai tiré, avec telle arme, de tel point, dans telle direction, à tel instant ».
- Le serveur vérifie (munitions, cadence, distance et angle plausibles, ligne de vue), refait le tir et applique les dégâts. **Le montant des dégâts ne vient jamais du client.**
- On garde du pack ce qu'il fait bien : animations, armes, accessoires, effets, interface.
- Le retour en arrière des positions selon le retard du joueur viendra plus tard, si les essais le demandent.

**Raison** : c'est le modèle des grands jeux de tir (*Fortnite*, *Call of Duty: Warzone*) : prédiction chez le tireur pour que le tir réponde tout de suite, validation et dégâts au serveur, avec une tolérance en faveur du tireur. Un client qui annonce lui-même ses dégâts (le pack aujourd'hui : « Apply Damage Shot - Server (Damage, Hit, Critical) ») ouvre la porte à la triche, et notre règle est « le serveur décide » sans anti-triche au niveau noyau. Brancher sur du code déjà essayé est plus rapide et plus sûr que de refaire 225 événements réseau dans un Blueprint qu'on ne peut pas relire en entier. **Condition** : notre tir serveur doit d'abord repasser sous son budget de coût (point 2 de la revue ci-dessous).

### Revue du chef (14/11 au soir, demandée par le créateur) : sept points, sans changer l'ordre

| N° | Point | État |
|---|---|---|
| 1 | « L'original + les scripts = le pack corrigé » n'est pas prouvé : `tout_corriger.ps1 -Recopier` n'a jamais tourné | **à faire** avant le prochain gros palier, hors du temps d'essai du créateur (la copie du projet est remplacée pendant l'opération) |
| 2 | Notre tir serveur est rouge au coût : `T05c.Charge14` à 2,8 ms pour un budget de 1 (0,55 ms le 12/11), même sans les réglages du pack | **à faire** avant l'étape 2 (b) : chercher si c'est la 5.8.4, le retrait du temps A ou la mesure (un seul Unreal, PC au repos), et le dire au chef |
| 3 | L'essai à 2 joueurs n'a utilisé qu'un serveur en écoute ; notre jeu aura des serveurs dédiés | **à faire** en tête de l'étape 2 : serveur dédié + 2 clients, avant de chercher les causes (« l'hôte ne tire pas » est peut-être propre au serveur en écoute) |
| 4 | Pour l'essai du créateur : cacher ce qui n'est pas notre jeu | **fait** : faim, soif, niveau, expérience repliés (réglage n° 9) ; « PRESS TAB… » replié (n° 7) ; odorat et autres pouvoirs du pack sans touche (réglage n° 10) ; « Preparing Animation Sequences » masqué par `DisableAllScreenMessages` du lanceur : **vérifié dans le code du moteur** (`Engine/Source/Runtime/Engine/Private/UnrealEngine.cpp` : le texte « Preparing {0} ({1}) » est dessiné par `DrawMapWarnings`, ligne 13418, appelée seulement si les messages d'écran sont permis, ligne 13630), pas sur capture (les animations sont déjà préparées sur ce PC) |
| 5 | Les 13 plugins du moteur ajoutés au `.uproject` : lesquels sont indispensables ? (Mutable, HairStrandsMutable, MotoSynth…) | **à faire** : retirer ceux dont le pack se passe, mesurer le temps de lancement de `Jouer.bat` avant et après |
| 6 | Le canal 4 de Narrative (« Traversable ») a cédé sa place ; `Tools\Essayer_civils.bat` lance encore le mode de jeu de Narrative | **noté comme cassé, non vérifié** : ce lanceur ouvre `BP_NarrativeGameMode` avec l'option `KitTir`, deux choses que le temps A a retirées ou privées de leur canal. Anciens lanceurs encore dans `Tools` (le chef les retire, pas la session Joueur) : `Essayer_armurerie.bat`, `Essayer_civils.bat`, `Essayer_poursuite.bat`, `Essayer_sons_voitures.bat`, `Essayer_ville_neuve.bat` |
| 7 | Documents : TS16 encore « en cours » dans l'index ; carte du code après un changement de code | **fait** : TS16 marquée fermée (renvoi à TJ1) dans l'index et dans sa fiche ; `graphify extract` relancé |

Estimation à refaire avec le branchement sur notre tir serveur (au lieu de réécrire le tir dans le pack) : à donner au chef en arrivant à l'étape 2.

### Poser notre voleur sur le personnage bleu (note pour la suite, rien de fait)

Le personnage bleu est gardé pour l'essai. Dans le pack, une apparence est une donnée `BP_ItemData` (`DA_CS_*`) qui pointe trois fiches : générale, inventaire, et « précisions » (`DA_CL_CS_*` : le maillage et l'étiquette de reciblage). Le corps visible est le composant « Body » du pion ; il recopie par reciblage (`ABP_GenericRetarget`, reciblage choisi par l'étiquette) l'animation d'un mannequin caché. Le pack livre déjà des apparences d'autres squelettes (`DA_CS_Synty_1`, `DA_CS_CC4_Base`) : le chemin est prévu. Piste : une apparence `DA_CS_HP_Voleur` copiée de `DA_CS_UE5_Blue_AI` (maillage simple, le chemin qui marche en 5.8), avec le corps de notre voleur (squelette UE5 « Manny », le même que le corps bleu : même étiquette `RTG_UEFN_to_UE5_Mannequin`), puis `Start Character Skin`. Nos tenues en pièces (TP1) demandent en plus soit un maillage fusionné par tenue, soit de viser le composant « Body » dans notre assemblage (aujourd'hui notre garde empêche nos tenues de toucher le pion du pack). À prouver sur capture avant de s'engager.

**Seul (un joueur)** : le pack est copié, compile en 5.8.4, se lance dans notre ville et sur sa carte ; son joueur apparaît à la 3e personne avec son interface, **marche et court animé, prend son pistolet (molette), vise à l'épaule et tire : vus sur capture dans notre ville** (`Saved/Claude/TJ1/ville_pack/ecran_*.png` : compteur 12 → 11 → 10, 60 en réserve). Sur sa propre carte : mêmes sondes vertes au journal (arme, munition), **mais aucune capture** (les commandes de console « shot » et « quit » n'y arrivent pas au jeu ; le jeu ne se ferme pas seul). Son non vérifié.

### Essai à deux joueurs (réplication), sur la carte du pack, serveur en écoute + client, sans fenêtre

Outil : `Tools/joueur/essai_deux_joueurs.ps1` (sonde `controle_reseau.py` : chaque machine écrit ce qu'ELLE voit ; journaux `Saved/Claude/TJ1/reseau/`). Quatre passages valables entre 16 h 40 et 17 h 02, mêmes résultats.

| Ce qu'on regarde | Résultat | Preuve (journal des deux machines) |
|---|---|---|
| Le client rejoint la partie du serveur | **oui** | « Join succeeded », carte chargée en 13 s chez le client |
| Le joueur du serveur bouge → vu par le client | **oui** | même place au centimètre des deux côtés (10085 ; 11115) |
| Le joueur du client saute et marche → vu par le serveur | **oui** | saut vu (+18 à +77 cm), puis (9997 ; 11115) des deux côtés |
| Le serveur déplace le joueur du client | **oui** | le client se voit à la place imposée |
| Arme prise en main → vue par l'autre | **oui, dans les deux sens** | pistolet et son indice vus des deux côtés |
| Corps et animation de l'autre | **oui** | même maillage et même reciblage des deux côtés |
| Tirs du client → connus du serveur | **oui** | le serveur voit le chargeur du client descendre coup par coup, 12 → 0 |
| **Dégâts d'un joueur sur l'autre** | **NON OBTENUS** | 12 tirs visés du client sur le joueur du serveur à 6 m puis à 2,5 m : vie restée à 100 sur les deux machines. Cause non établie (ma visée automatique, ou le pack) |
| **Tirs du joueur hôte (serveur en écoute)** | **NON OBTENUS** | 8 s de gâchette (à-coups puis appui continu) : son chargeur reste à 12, alors que le même script tire quand il joue seul |
| **Qui décide d'un tir** | **le client** | lu dans `BP_MainComponent` : « Apply Damage Shot Solver », côté client, calcule les dégâts et l'impact puis appelle « Apply Damage Shot - Server (Damage, Hit, Critical) » ; le serveur applique ce qu'on lui envoie |

Autres constats de cet essai : le composant principal du pack porte **225 événements « - Server »** (l'étude du 13/11, faite sur les seuls noms de fichiers, parlait de « presque aucun appel au serveur » : c'était faux) ; une erreur d'animation du moteur (« SkeletonToCompactPose ») bloque chaque machine environ 10 s une fois par lancement ; quand l'hôte ferme, le client retombe sur notre ville avec le mannequin du modèle de projet.

**Verdict de réplication : EN PARTIE.** Déplacements, armes, apparence : oui. Tir entre joueurs : non obtenu, et le pack laisse le client décider des dégâts, ce que notre règle interdit (« le serveur décide »).

### Estimation honnête pour en faire la base à 14 joueurs

- Ce qui est acquis en une demi-journée : il tourne chez nous en 5.8.4 avec 3 défauts du pack corrigés, 1 garde dans notre code et 1 réglage ; les corrections se rejouent depuis l'original (`tout_corriger.ps1`).
- Ce qu'il reste, dans l'ordre : (1) comprendre pourquoi l'hôte ne tire pas et pourquoi un tir ne blesse pas l'autre joueur ; (2) **refaire le tir et les dégâts pour que le serveur décide** (aujourd'hui le client envoie ses dégâts) : c'est le cœur, dans un Blueprint de 66 Mo et 490 variables ; (3) retirer ou couper ce qui n'est pas notre jeu (faim, soif, odorat, télékinésie, quêtes, sauvegarde locale, boutiques) ; (4) brancher voiture, arrestation, sac, chaleur : nos règles sont en C++ sur notre personnage, il faut les porter sur le sien ; (5) nos personnages comme apparences du pack ; (6) interface en français, au style demandé ; (7) essais à 2 PC puis charge à 14.
- **Durée : 4 à 6 semaines pour une boucle jouable à 2-4 joueurs avec un tir décidé par le serveur ; tenir à 14 joueurs n'est pas prouvé et je ne peux pas le garantir** (aucune mesure de coût faite ; le chargement de sa carte prend 45 à 150 s). Le point (2) revient à réécrire la partie que notre propre code fait déjà (tir décidé par le serveur, essai « tricheur » vert ; l'essai de coût « charge à 14 », vert le 12/11, est rouge aujourd'hui sur ce PC : 2,8 ms pour un budget de 1).
- À mettre en face pour décider : notre personnage de base et nos armes (C++, le serveur décide, branchés à la voiture, à l'arrestation et au sac) tournent déjà dans `Tools\Jouer.bat` ; ce que le pack a de plus est la 3e personne animée (course, visée à l'épaule), les armes avec accessoires et une interface complète.

Rien n'a été perdu dans la coupure de courant de 15 h.

**Méthode (revue du chef, 15 h 25)** : (1) les corrections sont des scripts numérotés dans `Tools/joueur/` (dans Git) : l'original du créateur + `tout_corriger.ps1 -Recopier` = le pack corrigé ; (2) ordre : le pack sur SA carte de démonstration, puis l'essai à 2 joueurs (la réplication décide), puis notre ville, l'interface après ; (3) point d'arrêt avec des faits à la fin de l'essai à 2 joueurs ou à 19 h.

**Jusqu'à 17 h 05, `Tools\Jouer.bat` était resté sur notre personnage de base** (le pack n'était pas prouvé) ; il a été basculé sur le pack le soir même, après la décision du créateur (voir plus haut). Contrôle sans fenêtre : `Tools/joueur/controle.ps1` (notice : `Tools/joueur/LISEZMOI.md`).

**Les réglages du projet posés pour le pack ne cassent pas notre jeu (vérifié à 16 h 05)** : `Tools\Jouer.bat` de base lancé sans fenêtre avec ces réglages : à pied, « E » sur la voiture, au volant (capture regardée). Filet de 90 essais comparé au filet d'après le temps A : mêmes rouges d'avant (T02c ×2, TP1.Donnees.Armes, T08a instables) ; quatre autres essais rouges dans le passage à 3 Unreal en même temps : `T05c.Grenades` et `T06s.Rattrapage` repassent au vert seuls ; `T05c.Charge14` (coût du tir à 14 : 2,8 ms pour un budget de 1) reste rouge seul, **et tout autant avec les réglages d'avant le pack** (contre-épreuve : 2,835 ms) : ce n'est donc pas dû à ces réglages (il était déjà rouge dans le filet « avant » du temps A) ; `TS16.Charge14` (coût des pas) : 0,1507 ms avec les réglages, 0,1446 sans, pour un seuil de 0,15 : à la limite, écart de 4 %, non tranché.

### Ce qui est posé dans le projet pour le pack

| N° | Quoi | Où | Pourquoi | Revenir en arrière |
|---|---|---|---|---|
| 1 | Copie de `Content/RPG_Engine` (7 236 fichiers, 3,9 Go) et de ses acteurs externes (`__ExternalActors__/RPG_Engine`, `__ExternalObjects__/RPG_Engine`) ; contrôle `Tools/nettoyage` : 9 040 fichiers lus, aucun `.url`, aucun mot interdit | `Content/`, hors Git (`.gitignore`) | même chemin `/Game/RPG_Engine` que chez lui : aucun lien interne cassé ; l'original n'est pas modifié | supprimer ces trois dossiers |
| 2 | Canaux de collision **4 (Projectile) et 5 (Interact)** : ceux du pack, à SES numéros, mêmes noms et réponses | `Config/DefaultEngine.ini` | aucun de ses 872 Blueprints n'est renuméroté (moins de risque, corrections plus faciles à suivre) ; le canal 4 de Narrative Pro (« Traversable », franchissement de son personnage retiré le 14/11) lui cède la place | remettre la ligne « Traversable » (copie d'avant : `Saved/Claude/TJ1/avant/DefaultEngine_avant_B.ini`) |
| 3 | Ses 6 surfaces physiques (Meat, Metal, Concrete, Asphalt, Dust, Water), mêmes numéros | `Config/DefaultEngine.ini` | impacts, pas, sons du pack | retirer les 6 lignes |
| 4 | Ses 18 réglages de console `DDCvar.*` (tous à 0) | `Config/DefaultEngine.ini` | ses Blueprints les lisent | retirer les 18 lignes |
| 5 | Ses 216 étiquettes de jeu, telles quelles | `Config/Tags/RPG_Engine.ini` | — | supprimer le fichier |
| 6 | 13 plugins du moteur nommés dans `HotPoint.uproject` : MotionTrajectory, RigLogic, MotoSynth, **Mutable**, HairStrandsMutable, ConsoleVariables (nouveaux) ; PoseSearch, Chooser, AnimationWarping, AnimationLocomotionLibrary, MotionWarping, ContextualAnimation, HairStrands (déjà chargés par Narrative, nommés pour ne plus en dépendre) | `HotPoint.uproject` | le pack les demande | copie d'avant : `Saved/Claude/TJ1/avant/HotPoint_avant_B.uproject` |
| 7 | Son instance de jeu (`BP_GameInstance_RPG`), **donnée au lancement seulement** (`-ini:` dans la ligne de lancement) | lanceur | son contrôleur et sa sauvegarde en ont besoin ; le reste du projet garde la sienne | retirer le `-ini:` |

Pas repris : ses réglages de rendu, de physique, ses anciennes entrées, son plan de coupe proche (0,1), ses profils de collision (ce sont ceux du moteur, aucun ne cite ses canaux).

### Défauts constatés du pack et corrections (dans notre copie seulement)

| N° | Défaut constaté (preuve) | Cause | Correction | État |
|---|---|---|---|---|
| 1 | **Le pack ne compile pas en 5.8.4** : 46 nœuds en erreur dans 4 Blueprints, dont le personnage du joueur (`BP_RPG_Character`), son composant principal (`BP_MainComponent`, 19 nœuds), l'IA (`BP_RPG_AI`) et le visage (`BP_Face_Mutable`). Preuve : `Saved/Claude/TJ1/diag_erreurs.txt` ; les mêmes erreurs sont dans le journal du pack ouvert seul en 5.8.4 | trois changements du moteur entre 5.5 et 5.8, vérifiés dans les en-têtes 5.8 : (a) Mutable, `CustomizableSkeletalComponent.h` : la propriété `CustomizableObjectInstance` n'est plus lisible en Blueprint ; (b) Mutable, `CustomizableObject.h` : `FindParameter`, `GetParameterType(indice)`, `GetIntParameterAvailableOption` n'existent plus ; (c) `ContextualAnimSceneActorComponent` n'est plus un composant de scène ; plus 2 nœuds « vector + vector » à broches éclatées qui perdent leur fonction au chargement | `Tools/joueur/corriger_pack_01_compilation_584.py` : 20 lectures et 1 écriture de la propriété → `Get/SetCustomizableObjectInstance` ; 4 `FindParameter + GetParameterType` → `GetParameterTypeByName` ; 2 `GetParameterType(indice)` → `GetParameterName + GetParameterTypeByName` ; 1 `GetIntParameterAvailableOption` → `GetEnumParameterValue` ; 3 `Get…ParameterDefaultValue` rebranchés ; 4 « Get World Transform » du composant d'animation contextuelle → position de l'acteur (montée dans les véhicules DU PACK seulement) ; 2 « vector + vector » refaits | **fait** : 0 nœud en erreur dans les 4 (journal `corriger_pack_584.log`) |
| 2 | (annulée) J'avais changé `BP_MainComponent.DefaultCharacterSkin` en croyant que Mutable bloquait le démarrage | hypothèse fausse : le vrai blocage était le n° 3 | remise comme dans le pack à 15 h 15 (`DA_CS_UE5_Blue`) | **annulée**, plus aucun effet |
| 3 | **Écran de chargement du pack jamais retiré** dans notre ville : le joueur est là et bouge derrière, sans interface ni corps visible (captures `photos/avant_14*/ecran_*.png` ; sonde : le contrôleur n'a ni composant principal ni interface) | `BP_RPG_PlayerController`, graphe replié « AsyncLoadMapTextures » (au BeginPlay) : il lit dans `DT_MapsContainer` la ligne qui porte le nom du niveau ; si elle n'existe pas (notre ville), la sortie « ligne introuvable » n'est raccordée à rien et toute la suite du démarrage (interface, composant principal, inventaire, données de départ, apparence, retrait de l'écran) ne s'exécute jamais | `Tools/joueur/corriger_pack_03_carte_inconnue.py` : « ligne introuvable » raccordée à la sortie « Loaded » (on démarre sans image de carte) | **fait** (0 erreur, enregistré à 15 h 02) ; au lancement suivant le journal montre l'interface du pack créée (`WB_InGameContainer`, `WB_Map`) ; **capture non faite** (coupure du PC) |

| 4 | **Corps du joueur figé bras écartés** pendant qu'il avance (captures de 15 h 20 et 15 h 31) | le corps recopie l'animation d'un mannequin caché par un reciblage choisi par étiquette (`ABP_GenericRetarget`, variable `IKRetargeter`) ; avec l'apparence de départ du joueur (`DA_CS_UE5_Blue`, corps fabriqué par Mutable) ce réglage est vide en 5.8 ; **prouvé en jeu** : redonné à la main, le corps s'anime aussitôt (`photos/preuve_reciblage/ScreenShot00009.png`) | `corriger_pack_04_apparence_simple.py` : apparence de départ du joueur = `DA_CS_UE5_Blue_AI`, le même corps bleu en maillage simple (chemin où le pack pose bien le reciblage) | **fait**, vu sur capture (15 h 35) ; le chemin Mutable du pack reste cassé (à réparer seulement si on veut ses apparences fabriquées) |
| 5 | (notre code, pas le pack) **Nos tenues se posaient sur le joueur du pack** : pull, pantalon, sac par-dessus son corps, et son maillage meneur remplacé par notre mannequin | `UHotPointApparenceEtat` habillait tout personnage ; `HotPointAssemblage::PreparerMeneur` remplace le maillage meneur | garde dans `Source/HotPoint/Personnages/HotPointApparenceEtat.cpp` : nos tenues seulement sur `AHotPointPersonnage` ; compilé 15 h 22 | **fait**, vu sur capture ; les essais TP1 restent comme avant |
| 6 | **La mini-carte du pack ne suit pas le joueur** dans notre ville : elle reste figée sur le milieu de l'image (capture de 17 h 28) | `WB_Minimap`, fonction « Initialization » : le minuteur qui met la mini-carte à jour n'est lancé que DANS la boucle sur les acteurs `BP_MapBoundary` du niveau (les « bornes » de la carte du pack) ; un niveau sans cet acteur ne le lance jamais. Même famille que le n° 3 : une carte inconnue casse le pack | `corriger_pack_06_minicarte_sans_bornes.py` : la sortie « Completed » de la boucle (raccordée à rien) rejoint le réglage du zoom, qui lance le minuteur | **fait**, vu sur capture (17 h 34 : la mini-carte montre le quartier où est le joueur) |
| 7 | **Message anglais affiché en permanence** sur le bord gauche (« PRESS TAB TO OPEN THE ASSISTANT WIDGET ») | texte posé en dur dans `WB_Gameplay_Container` (`TextBlock_109`) | `corriger_pack_07_message_anglais.py` : le texte est replié (pas supprimé) | **fait**, vu sur capture (17 h 28) |

Réglage n° 8 (pas un défaut) : **équipement de départ du joueur** (`regler_pack_08_kit_depart.py`) : pistolet et fusil du pack avec leur chargeur, munitions 9 mm et 7 mm ; les 4 grenades explosives du pack restent pour l'instant (notre règle de jeu sur les grenades est à appliquer au branchement). Dans le pack l'équipement se choisit d'habitude dans son menu de départ.

Réglage n° 9 : **première passe sur l'interface** (`styler_pack_09_interface.py`), décrite plus haut.

Réglage n° 10 : **les pouvoirs du pack qui ne sont pas notre jeu n'ont plus de touche** (`regler_pack_10_touches_hors_jeu.py`) : odorat, télékinésie (3 actions), téléportation (3), visions nocturne et thermique, scanner (2), soin de groupe, appât, ordres d'escouade, danse, sauvegarde du pack : 16 actions, 85 liaisons → 69. Rien n'est supprimé (les graphes restent, une touche se remet en une ligne). Raison : le pack est un jeu de rôle, POINT CHAUD un jeu de braquage ; plusieurs de ces pouvoirs partageaient une touche utile (V : type de munition et odorat ; B : épaule et appât ; clic : tir et téléportation). Gardés : lampe de l'arme (T), discrétion (W), bonus 1 à 4, marquage (clic molette), caméra (Tab), sac (I), carte (M).

### Touches du pack (relevé de son contexte d'entrées, 85 liaisons)

Sur le clavier AZERTY du créateur, notre fenêtre de jeu convertit déjà les touches par leur place : ZQSD pour bouger, sans rien changer au pack. Lu dans le pack (touches QWERTY entre parenthèses quand elles diffèrent) : **ZQSD** (WASD) bouger ; **souris** regarder ; **Espace** sauter ; **Maj gauche** courir / élan ; **Alt gauche** esquive ; **Ctrl gauche** (bouton d'action, danse) ; **clic gauche** tirer / frapper ; **clic droit** viser ; **molette** changer d'arme (vu : elle met le pistolet en main) ; **clic molette** mode de visée / marquer ; **R** recharger (et utiliser vite) ; **V** changer de type de munition (et « odorat ») ; **B** changer d'épaule (et lancer un appât) ; **E** agir, ouvrir ; **F**, **G**, **A** (Q), **X**, **W** (Z, discrétion) : boutons d'action selon le contexte ; **C** escouade ; **T** lampe de l'arme / vision thermique ; **N** vision nocturne ; **1 à 4** bonus / emplacements ; **I** inventaire ; **M** carte ; **Tab** changer de caméra / assistant ; **Verr. maj** scanner ; **F5** sauvegarder ; **Échap** pause (chez nous c'est notre menu en français qui prend la touche). Le sens exact des boutons « selon le contexte » n'est pas vérifié.

### Constats à traiter ensuite

- Tir seul : vu (armes de départ déjà chargées : champs « munition » et « quantité » de la structure d'arme de départ ; sans eux, compteur 0 / 0). Deux réglages de confort du pack existent et sont à « non » : recharger tout seul à vide, changer de type de munition tout seul.
- Sur la carte du pack, les commandes de console n'arrivent pas au jeu (ni capture « shot », ni « quit ») : cause non cherchée.
- Un message du moteur « Preparing Animation Sequences » s'affiche à l'écran au premier lancement (préparation des animations) ; à masquer dans le lanceur final.
- Carte et mini-carte du pack : la ligne `L_VilleNeuve` est posée dans `DT_MapsContainer` (réglage n° 9) avec la carte de notre ville ; la grande carte (touche M) n'est pas vérifiée.
- L'heure affichée en haut à droite vient de notre ciel (`VilleNeuve/HotPointCiel.cpp`, session carte), pas du pack : la mini-carte est posée dessous.
- L'enregistrement du son d'un jeu sans fenêtre est vide si on ne règle pas `UnfocusedVolumeMultiplier` (le moteur coupe le volume hors premier plan) : `controle.ps1` le règle pour ses lancements, pas le lanceur du créateur.
- Le pack attend d'habitude un passage par son menu (`L_StartMenu`) qui remplit l'instance de jeu (apparence, sauvegarde, équipement de départ) ; lancé directement, il prend ses valeurs de secours.
- Interface : consigne du chef (14 h 40) : pas l'allure « Delta Force / SWAT », mais Fortnite / ROB RUN ; après l'essai à 2 joueurs (on ne restyle pas une base avant de savoir si elle tient en réseau). Vu sur capture : barre de vie et niveau en haut à gauche, boussole, mini-carte en haut à droite (image de secours), faim et soif en bas à gauche, munitions et grenades en bas à droite, « PRESS TAB TO OPEN THE ASSISTANT WIDGET » en anglais sur le bord gauche.
- Coupure du PC à 15 h, pendant le lancement du jeu : **c'était une coupure de courant** (confirmé par le créateur, transmis par le chef), pas la charge du PC. Plusieurs Unreal en parallèle sont de nouveau permis pour les filets d'essais ; on garde l'habitude d'enregistrer un palier dès qu'une chose est saine. Les contrôles sans fenêtre restent plafonnés à 30 images/s (sans coût).
- Non traités, notés pour plus tard (ordre du chef) : essais réseau `T08a` instables ; `T02c.MonterDescendre`, `T02c.PanneauAPied`, `TP1.Donnees.Armes` rouges depuis avant.
- **Pas vérifié** : `tout_corriger.ps1 -Recopier` sur une copie neuve de l'original (sans `-Recopier`, tout se rejoue sans dégât : vérifié à 16 h 12) ; deux joueurs dans notre ville ; plus de deux joueurs ; le coût par joueur.

## Rapport de l'agent (temps A, 14/11, 14 h 15)

- **Fait** : tout ce que liste « Part » est retiré. 13 fichiers de code supprimés (`Systemes/` : NarrativeKit, VuePack, GestesPack, PackFPS, CanauxPackTest ; `Weapons/` : CombatAbility, ReculCamera), 17 fichiers modifiés (`Saved/Claude/TJ1/outils/retrait_code.py`, chaque remplacement vérifié). `AHotPointPersonnage : ACharacter`, `UHotPointMouvement : UCharacterMovementComponent`, `AHotPointControleurJoueur : APlayerController`, `AHotPointEtatJoueur : APlayerState` (les trois derniers fichiers repris tels qu'avant la bascule du 13/11). `Config/DefaultEngine.ini` : les 25 lignes du pack de tir retirées. `Content/Armes/Arsenal` et `Content/Armes/Capacites` (18 Blueprints, toujours dans l'historique Git) retirés. Lanceurs `Jouer_brouillon_choix.bat` et `Essayer_tir_narrative.bat` retirés ; `Tools\Jouer.bat` lance notre mode de jeu sans option. Dans la copie installée du plugin, les 3 Blueprints rattachés à nos classes ont repris leur classe du pack (`outils/rendre_blueprints_au_pack.py`, « FINI vert » ; fichiers d'avant dans `Saved/Claude/TJ1/avant/blueprints`).
- **Compilation** (5.8.4, `Build.bat HotPointEditor Win64 Development -DisableAdaptiveUnity`) : **verte** à 13 h 53 (`Saved/Claude/TJ1/compil.log`). **Les 2 erreurs de règles du plugin `AdvancedShooterSystem` en double ont disparu** du journal. Reste un avertissement d'avant : le `.uproject` ne nomme pas le plugin `GameplayAbilities` dont notre module dépend.
- **Filet d'essais** (`Saved/Claude/TJ1/filet.ps1`, dossiers `filet_avant_*` et `filet_apres_*`) : 92 essais avant, 90 après (les 2 retirés : `TS16.PionDuPack`, `T05c.Arsenal`, ce dernier déjà rouge avant). Sur les 90 communs : `T02c.MonterDescendre`, `T02c.PanneauAPied` et `TP1.Donnees.Armes` rouges avant comme après, avec les mêmes messages ; `T05c.Charge14` rouge avant, vert après (mesure de coût, les 3 Unreal tournaient en même temps). **Essais réseau d'arrestation `T08a` instables** : avant, `ArrestationReseau` et `BlessesReseau` rouges ; après, 3 passages : (`BlessesReseau`, `LiberationReseau`, `SoinsReseau`), puis aucun rouge, puis `LiberationReseau`. Ce ne sont jamais les mêmes, et les journaux des sessions d'avant montrent les mêmes rouges par intermittence depuis le 11/11 (S5, S10, S14, S16 : `ArrestationReseau`, `LiberationReseau`, `BlessesReseau`, `DeplacementsReseau`). Rien n'indique que le retrait y change quelque chose ; je ne peux pas le prouver avec un seul passage « avant ».
- **`Tools\Jouer.bat`** : sa vraie ligne de lancement, sans fenêtre (`Saved/Claude/TJ1/photos_jouer.ps1`), 14 h 09 à 14 h 10, fermé tout seul. Journal : mode de jeu `HotPointJeuGameMode`, pion `HotPointPersonnage`, contrôleur et état de joueur les nôtres, **aucun n'hérite plus d'une classe de Narrative** ; 26 voitures dans la ville. Captures regardées (`Saved/Claude/TJ1/photos/`) : `ecran_1.png` à pied à la première personne dans la ville (couteau en main, « 1 Canif, 2 Furet 9 ») ; `ecran_2.png` à la portière, message « E (maintenir) — Voler la voiture » ; `ecran_3.png` au volant, caméra de conduite, compteur et turbo, « E — Descendre » (la demande de la touche E est envoyée par le script, pas par le clavier).
- **Pas vérifié** : rouler et descendre au clavier ; tirer, viser, recharger avec le personnage de base dans `Jouer.bat` ; le menu ÉCHAP dans `Jouer.bat` ; le son ; deux joueurs ; `Tools\Essayer_civils.bat` (mode de jeu du plugin, pas relancé).
- **Reste dans le projet, à décider par le chef** : le plugin Narrative Pro (menu ÉCHAP, salon, réglages du projet : détail dans « Reste ») ; la sensibilité réglée dans le menu ÉCHAP n'est lue par personne tant que le joueur n'est pas celui du pack (c'était déjà vrai pour le personnage de base) ; `Content/FPS` : 4 de ses Blueprints sont renumérotés pour les canaux 5-6-7 (originaux dans `Saved/Claude/S16/avant/canaux_fps`), à remettre si on veut la copie d'origine avant de la sortir ; les étiquettes `Config/Tags/NarrativePro.ini` et les deux types d'assets de `DefaultGame.ini` suivent le plugin.
- **Risques** : `T02c.MonterDescendre` est rouge depuis avant (« conduire 3 s trop longue ») : le branchement de la voiture au joueur du pack (temps B) devra avoir son propre essai vert.
