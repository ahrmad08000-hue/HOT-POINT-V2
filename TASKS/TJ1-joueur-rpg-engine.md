# TJ1 — Le joueur à pied sur le pack RPG_Engine

**Ce que c'est** : le personnage du pack `RPG_Engine_Ultimate_Multiplayer_Framework` (copie corrigée par nos scripts dans `Content/RPG_Engine`, hors Git) et notre code autour (`Source/HotPoint/Player/HotPointJoueurPack.*`, `UI/HotPointInterfaceJeu`, `UI/HotPointMenusPack`).
**Dernière note du créateur** : 15,9/20, qui a déclenché le gel (avant : pistolet 19,5/20, « on n'y touche plus » ; fusil 14/20).
L'historique complet de cette fiche : `Archives/archives-2911/TASKS/TJ1-joueur-rpg-engine.md`

**Statut** : en cours ; état au 16/11 vers 13 h (pause jusqu'au 29/11) ; branche `agent/claude/TM3-ville-neuve`. **Gel** (chef, après le 15,9) : tir, visée, déplacement et point e4 ne bougent que sur son ordre ; le 16/11 il a ordonné le banc du saut, le modèle d'arme, le chargeur et la cadence.

## Ce qui marche et est prouvé

- **Saut « cible » par défaut** : 100 cm, montée 0,36 s, 0,68 s en l'air (pack : 154 cm, 1,13 s) ; serveur dédié + 2 clients à 100 ms : même saut sur 3 machines, 0 correction. `Data/Corps.csv` (ligne CIBLE), `HotPoint.JoueurPack.CorpsParDefaut` (`""` = d'origine), **F6** : d'origine / entre-deux / cible.
- **Animation en l'air** : `HotPoint.JoueurPack.CadenceSaut` 1 (0 = éteinte) ; 5 critères du chef tenus (poses à 2 cm, debout 0,75 s contre 0,78, 0 correction) ; essai `HotPoint.TJ1.CadenceSaut`.
- **Tir et saut** : saut simple, tir et recharge permis ; double saut : tir et visée coupés 0,30 s (`HotPoint.JoueurPack.DoubleSautBlocageS`), puis permis en l'air ; essai `HotPoint.TJ1.DoubleSautTir`.
- **Mouvements** (`DT_CharacterStates`, `regler_pack_13_table_du_tir.py`) : tirer coupe la course ; élan, écart, franchir : ni tir ni visée ; essoufflé : marche et saut simple. `HotPoint.JoueurPack.FranchirVolontaire` 0 par défaut.
- **Visée** : œil fixe (166 cm debout), l'arme vient à l'œil, chez le joueur local seulement ; canon 0,00°, mire 0,0 px ; `verdict_visee.py mire` : 56 verts, 1 rouge (œil en saut 2,4 cm, borne 2). `HotPoint.JoueurPack.AlignerArme 0` rend la pose du pack. Touche C : 3e ↔ 1re ; champ de vision 70 à 110.
- **Fusil : un seul point rouge, sur la vitre** : 0,0 à 0,4 px du centre, lisible sur 6 fonds (`PointRougeTaille` 1, `PointRougeForce` 12, `PointRougeOpacite` 1). **Pistolet : hausse et guidon.**
- **Tir décidé par notre serveur** (`UHotPointTirPack`, branchement n° 19) : il vérifie (vivant, arme en main, cadence, 30° du regard, œil à moins de 5 m : `Data/Tir.csv`), refait le tracé, dégâts de `Data/Armes.csv` (fusil 10, pistolet 12) ; 30 tirs sur 30 acceptés, vies identiques sur 3 machines ; essai `HotPoint.TJ1.TirServeurDuPack` ; coût `HotPoint.T05c.Charge14` 0,478 à 0,505 ms (budget 1).
- **Retard** : cibles remontées du ping, plafond 0,5 s ; à 100 + 100 ms : 10 au but sur 11, contre 4 sur 22 avec `HotPoint.JoueurPack.TirRembobinage 0`.
- **Chargeur du serveur** : refus chargeur vide, recharge vue au moins la table − 15 % (`HotPoint.JoueurPack.TirToleranceRecharge`), fusil ralenti à 2,30 s ; 60 tirs sur 60. Écho des armes (n° 21) : à 279 ms, 63 balles, 0 refus.
- **Cadence** : fusil 9/s lu dans `Armes.csv` ; seau à jetons (`TirMargeCadence` 0,05, `TirGroupe` 3) : 39 acceptés, 0 refusé (15/11).
- **Trait du pack** arrêté par le décor (5 profils de `Config/DefaultEngine.ini`) : 36 sur 36 ; et par les capsules : civil 5 sur 6, joueur 4 sur 4.
- **Une seule vie** (e1) : `UHotPointSante` posé par le serveur, régénération du pack coupée ; policier IA : 0 en moins de 6 s ; « RESPAWN » : 100 sur 3 machines ; essai `HotPoint.TJ1.VieCommune`. `HotPoint.JoueurPack.GarderEquipementALaMort` 1 (provisoire).
- **Gilet** (e3, tous les personnages) : gilet 30 > 18 > 6 > 0 puis santé 100 > 94 > 82 > 70 > 58 sur 3 machines ; `HotPoint.JoueurPack.Gilet <ligne d'Armure.csv> [plaques]` ; 123 essais verts.
- **Voiture** (e2, `UHotPointConduitePack`, voiture inchangée) : E tenue 2 s = vol (chaleur 10), E = monter, descendre ; au-dessus de 20 km/h saut et −10 ; prouvé en réseau ; essai `HotPoint.TJ1.MaintienTouche`. Au volant : boussole, mini-carte, chaleur, vie, gilet.
- **Chaleur** : tir du pack = délit déclaré par le serveur : 0 → 2 → 12 → 22 → 32 ; essai `HotPoint.TJ1.ChaleurTirDuPack`.
- **Menu ÉCHAP du pack de menus, en service** : Jeu, Touches, Son, Image ; nos valeurs seule source ; essai `HotPoint.TU1.MenuPause`.
- **Armes** : touches 1 et 2 de l'AZERTY et molette, 8 cas sur 8 ; recharge 12 → 9 → 12.

## Ce qui n'est pas fini

- **Modèle d'arme de l'atelier B branché** (`Source/HotPoint/ModeleArme/`, `brancher_pack_22_modele_arme.py`) : `HotPoint.JoueurPack.TirModele` (1 = modèle, 0 = ancien chemin), réticule `ReticuleDeg()`, recul et délais inchangés. Preuve (dispersion = table ± 5 %, `HotPoint.TR1.ModeleArme`) non rapportée ; consigne : pas prouvé à 16 h 30 → interrupteur à 0 ; valeur par défaut non écrite.
- **Hors fiche** : le commit `7b36e9623` cite « livraison 3 du modèle d'arme, réticule au rayon du cône et F7 » ; rien n'en est décrit ici : lire ce commit d'abord.
- **Défauts** : premier saut après immobilité vu en retard par l'autre joueur (0,47 s au lieu de 0,70) ; sauter en tirant garde l'ancienne animation ; réception accroupie d'environ 0,75 s ; départ de course 2,4 fois plus lent que la référence.
- **Pistolet** : table 3 tirs/s, pack 3,33. Décision du chef, au créneau de la recopie : `Armes.csv` 3 → 3,33, recharge 1,5 → 2,0 s, `DT_Armes` régénérée, `GAME_DESIGN.md` §6 au QG.
- **Dettes** : avertir d'un tir refusé ; un seul tracé de tir (deux copies) ; 225 appels « - Server » du pack non fermés.
- **Point e4 (gelé)** : sac, salon, soins, plaques ; armes après réapparition en réseau (0 selon le serveur) ; touche E sur les objets du pack.
- Mort : « RESPAWN » du pack, en anglais ; la règle du créateur (tout perdre) attend le QG.
- `tout_corriger.ps1 -Recopier` jamais prouvé ; il doit rejouer `menus_10_socle`, `menus_11_ecrans` et la correction 15.
- Plugins cités par aucun fichier du pack (AnimationLocomotionLibrary, ConsoleVariables, MotionTrajectory, RigLogic) : retrait à essayer.
- Partie B (personnage d'Epic) réduite à une lecture ; planche A contre B pas faite.
- Jamais vérifié : vrai clavier et souris, manette, 3440 × 1440, plus de 2 clients, hôte en écoute, pentes.
- Contradictions (le plus récent gardé) : menu derrière `HotPoint.MenusPack.Actif` 0 (14/11) → en service (15/11) ; `CadenceSaut` 0 (16/11, 10 h 24) → 1 (10 h 43) ; interface effacée au volant (e2) → gardée (e3).

## Intégration de l'atelier B (29/11) — méthode écrite avant le code

Source : `origin/agent/claude/TR1-regles-atelier-b` (7ea2bcf3a), notes « chose 16 », « chose 17 », « livraison 4 ». Copie fichier par fichier (`git show`), aucune fusion. Repères : *Counter-Strike*, *Valorant*, ShooterGame d'Epic (le serveur tient chargeur et réserve, la recharge est un ordre) ; *Overwatch* (file d'entrées écoulée à son rythme) ; ShooterGame `ServerNotifyHit` (origine du tir recalculée près du pion).

1. **Copie** : `Munitions/` (2 fichiers + `Tests/`), `ModeleArme/HotPointFileTirs.*`, `HotPointModeleArme.*`, `HotPointTirModele.*`, `Tests/HotPointTR1FileTirsTest.cpp`, `Tests/HotPointTR1ModeleArmeTest.cpp` ; `Data/Munitions/Registre.csv`, `Data/ModeleArmeFile.csv`, `Data/ModeleArmeOeil.csv`. Ajout à B (seul écart) : `UHotPointTirModele::SetBornerOeil` (faux = œil d'avant), pour l'interrupteur.
2. **Trois interrupteurs, posés par le serveur à la naissance du joueur** : `HotPoint.JoueurPack.Munitions` (registre du serveur, remplace `FHotPointChargeurTirPack`, la recharge devient `ServerRecharger`), `HotPoint.JoueurPack.FileTirs` (`SetFileDeTirs` ; le seau `FHotPointCadenceTirPack` ne juge plus les tirs du modèle ; remontée des cibles à `HeureTirS`), `HotPoint.JoueurPack.OeilBorne`. Chacun à 0 tant que sa preuve n'est pas faite.
3. **Réserve de départ** : `Munitions.csv` donne LOURD 0 (règle du QG), mais le kit du pack porte 120 balles de 7 mm et 60 de 9 mm (`regler_pack_08_kit_depart.py`). Décision : le registre reçoit exactement le kit du pack (`Data/Munitions/KitPack.csv`), sinon le fusil ne rechargerait jamais chez le serveur alors que le joueur voit 120 balles. `Munitions.csv` n'est pas touché.
4. **Affichage** : le pack fait la même recharge partielle que le registre (vu le 16/11 : 8 balles pour 30) ; la recopie de l'état du serveur dans le sac du pack (note B, point 4) n'est pas faite : on mesure l'écart (chargeur du joueur contre chargeur du serveur) dans l'essai « chargeur ».
5. **Preuves, une par interrupteur** : serveur dédié + 2 clients, 100 ms, 1 % de pertes : « chargeur » (0 refus d'un honnête, recharge à 8 balles = 8), « rafales » (0 refus « cadence »), « dispersion » (dispersion = table ± 5 %, œils corrigés comptés). Puis `HotPoint.TR1` et `HotPoint.TJ1` verts. Ensuite seulement les règles de partie (`regles_actives`, `cartes_auto` vide d'abord).
6. **Abus** : recharge sans réserve refusée ; demande doublée sans effet ; 10 tirs d'un coup : 1 + 4 en file, 5 refusés ; œil annoncé derrière un mur ramené près de la tête. **Perdant** : il voit ses tirs comptés, sa recharge partielle marcher. **Identité** : le serveur décide de tout.

**État au 29/11 (22 h)** : preuves en réseau toutes vertes (100 ms, 1 % de pertes, PC au repos) : chargeur, ancien compte 144/144 mais serveur à 30 quand le joueur a 9 (faille fermée par le registre) ; **registre : 144/144, recharge à 8 balles exacte, joueur = serveur 20 points sur 20** (`dedie_chargeur_2911_registre`) ; rafales, ancienne règle `TirGroupeS` 150/150 ; **file + registre + œil : 150/150, aucun paquet, attente max 0,34 s** (`dedie_rafales_2911_file`) ; **dispersion avec les trois : 150/150, égale à la table, 0 œil corrigé** (`dedie_dispersion_2911`). Écarts à B : `SetBornerOeil`, `AttenteFileS` (remontée mesurée par le serveur). **Interrupteurs à 1 par défaut, compilé à 22 h** ; vus à 1 dans l'éditeur par le MCP (`SearchCVars HotPoint.JoueurPack`). Règles de partie copiées (62 fichiers, `cartes_auto` vide : rien ne démarre seul), compilées ; essais `TR1+TJ1+TU1+T05b` : **85 verts sur 85** (`Saved/Claude/essais_2911_soir`). Les cartes d'essai `L_TR1_Partie` et `L_TR1_ModeleArme` sont refaites par les essais et ne s'enregistrent pas. Capture du vrai lanceur (`Saved/Claude/TJ1/regression_2911`, images regardées) : l'écran du pack égale le registre (pistolet 10 | 57, fusil 29 | 120), recharge partielle du pistolet 9 → 12 en prenant 3 au sac ; ramassage au sol et mort sous les tirs du policier IA : comme avant. `T05c.Charge14` et `T07s.Charge` : rouges pendant qu'un autre jeu chargeait le PC, **verts rejoués au repos à 22 h 15**. Dispersion rejouée **avec les réglages par défaut** (sans rien forcer, `dedie_dispersion_2911_defaut`) : 150/150 acceptés, 0 refus, registre posé sur les deux joueurs ; 2 tirs corrigés par le serveur au premier tir d'un départ en course (joueur 6°, serveur 8,2° : le serveur garde son état, tir accepté, voulu).

## Ce qui attend l'atelier B (`agent/claude/TR1-regles-atelier-b`)

- Délais du modèle (sprint, course → tir) : éteints ; à poser là où le pack décide de tirer.
- Recopie de l'état du registre dans le sac du pack (note B, point 4) : pas faite ; inutile tant que le registre reçoit le kit du pack (`Data/Munitions/KitPack.csv`), à faire avant le ramassage et le salon.
- Mort et arrestation : `UHotPointMunitionsJoueur::ServeurPerdre()` pas appelé (sac au sol, lot 05).

## Ce que le créateur doit essayer (`Tools\Jouer.bat`)

| Touche | Effet |
|---|---|
| ZQSD, MAJ, ESPACE, CTRL, ALT | marcher ; courir et élan ; sauter (deux fois : double saut) ; s'accroupir ; écart |
| clic gauche, clic droit, R, B | tirer ; viser dans le viseur ; recharger ; autre épaule |
| 1, 2, molette, C | fusil, pistolet, arme suivante ; vue 3e ↔ 1re |
| E | tenue 2 s : voler une voiture garée ; un appui : monter, descendre |
| I, M, ÉCHAP, F6 | sac ; carte ; menu ; saut d'origine / entre-deux / cible |

À juger (essai prévu le 16/11 à 18 h, pas fait) : saut « cible » naturel ou non, réception, départ de course.

## Outils (`Tools/joueur/`, sauf le lanceur)

1. `Tools\Jouer.bat` : le jeu ; `Jouer_base.bat` : notre ancien personnage.
2. `essai_serveur_dedie.ps1` : serveur dédié + 2 clients sans fenêtre ; `-Deroule corps|voiture|rafales|dispersion`, `-Retard 100`, `-Pertes 1`, `-Dossier`.
3. Bilans : `bilan_dedie.ps1`, `bilan_corps.ps1 -Dossier`, `bilan_balles.ps1`, `bilan_trait.ps1`, `bilan_vie.ps1`, `bilan_rafales.py`, `bilan_chargeur.py`.
4. `python -I -B Tools/joueur/verdict_visee.py mire` : la visée.
5. `controle_regression.py` : jeu seul sans fenêtre (armes, recharge, ÉCHAP, mur, voiture, civil).
6. `controle_corps.py`, `controle_corps_images.py` : banc du saut.
7. `controle.ps1` : contrôle sans fenêtre (notice `LISEZMOI.md`).
8. Essais `HotPoint.TJ1` et `HotPoint.TU1` (7 verts au 16/11), `HotPoint.TR1.ModeleArme`.
9. `tout_corriger.ps1` / `tout_corriger.py` : rejouent les scripts numérotés de correction du pack (`corriger_pack_*`, `regler_pack_*`, `brancher_pack_*`, `menus_*`).
10. `recopie_restaurer.ps1 -Attendre` : remet la copie corrigée quand aucun Unreal n'est ouvert.

## Pièges à connaître

1. `Content/RPG_Engine` et `Content/UltimateMenu` ne sont pas suivis par Git : `git lfs lock` sans objet ; toute correction passe par un script de `Tools/joueur/` ; l'original du créateur n'est jamais modifié.
2. Garde `GEL_PACK` : tant que `Saved/Claude/TJ1/GEL_PACK.txt` existe, `Jouer.bat` ne démarre pas. Recopie seulement à un créneau convenu avec le chef : un jeu ouvert tient les fichiers (« Error Code 32 »).
3. Un tracé « par canal » de Blueprint donne le RANG du canal : chez nous Projectile = 6, Interact = 7 (correction n° 18).
4. Une commande de console lancée par Python tourne sous `FEditorScriptExecutionGuard` : une fonction « vers le serveur » s'exécute chez le client.
5. Appeler une fonction Blueprint par son nom : réserver aussi ses variables locales (`UStruct::InitializeStruct`), sinon le serveur s'arrête net.
6. La molette injectée ne donne plus d'arme : `HotPoint.JoueurPack.Arme`.
7. L'heure du serveur estimée par un client était fausse de plus de 0,5 s : le serveur se fie au ping ; les sondes écrivent à l'heure du serveur.
8. `T05c.Charge14` se juge PC au repos ; `T08a.ArrestationReseau` et `BlessesReseau` instables en lot.
9. Sans fenêtre : captures en 888 × 500 ; son vide sans `UnfocusedVolumeMultiplier`.
10. Narrative Pro plante le serveur dédié sans `corriger_narrative_serveur.py`.
