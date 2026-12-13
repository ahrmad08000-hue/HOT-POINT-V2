# TR1 — Règles de partie (atelier B)

> Session « Règles de partie » (Claude Opus 5.5), ouverte le 15/11/2026 vers 23 h par le chef. Atelier B : copie séparée du dépôt `D:\Hot Point\HotPoint_B`, branche `agent/claude/TR1-regles-atelier-b` (partie de `agent/claude/TM3-ville-neuve`). Seulement des systèmes de règles côté serveur, dans des dossiers neufs, avec leurs tables et leurs essais sans image. Le chef intègre dans l'atelier A.

## REPRISE DU 16/11

- **Dernier commit poussé** : `1f5e45d04` sur `agent/claude/TR1-regles-atelier-b` (copie `D:\Hot Point\HotPoint_B`). Les fichiers et les binaires compilés de la copie sont dans cet état ; la branche des sessions (`agent/claude/TM3-ville-neuve`, avec TJ1 e2 et e3) n'est **pas** encore fusionnée dans la copie (essai de fusion fait le 16/11 à 0 h 10, non compilé, retiré).
- **Fait, essais verts** : les choses 1 à 7 de la consigne du chef (chef d'orchestre et horloge, vies, compteur et victoire, réapparition, cœur de la piste, brique « piège » et alerte du lieu exact, calcul de l'XP). Commande : `UnrealEditor-Cmd.exe "D:\Hot Point\HotPoint_B\HotPoint.uproject" -ExecCmds="Automation RunTests HotPoint.TR1; Quit" -nullrhi -unattended -nosplash -nosound -LiveCoding=0 -log` → **27 verts sur 27** (16/11, 0 h 05), dont `HotPoint.TR1.Partie.Reseau` (serveur dédié + 2 clients, 12 étapes, tricheur à chaque système). Compiler la copie avec `-MaxParallelActions=6 -NoHotReloadFromIDE` si un jeu de l'atelier A est ouvert.
- **Mise à jour du 16/11 à 9 h 35** : le modèle d'arme est fait (chose 8, 33 essais verts) ; la suite est le lot 01 sans l'extraction (`GAME_DESIGN.md` §19 : modalités à décider).
- **En cours (au soir du 15/11)** : rien. Le modèle d'arme côté serveur avait seulement été préparé par des lectures (aucun code) : grille, recherche et audit lus ; à réutiliser : `FHotPointMotifRecul` (`Weapons/HotPointArmesDonnees.h`, recul à motif et hasard tiré d'une graine), `UHotPointArmes::DirectionDispersee` (graine = sel de vie + numéro du tir), `HotPointArmesDonnees::TrouverTir` et `HotPointTablesJeu::TrouverArme` (tables `Armes_Tir.csv`, `Armes.csv`). Constat : `Armes_Tir.csv` a déjà le recul (fusil 0,4°, pistolet 1,3°), la mise en joue (`visee_duree_s`) et une dispersion **additive** (`dispersion_mouvement_deg`, `dispersion_saut_deg`) ; la nouvelle dispersion multiplicative par état et la chaleur iront dans une table neuve (`Data/ModeleArme.csv`), sans changer les colonnes existantes (l'essai « colonnes = champs » de la table d'armes casserait).
- **Ordre de demain** : 1. modèle d'arme côté serveur, indépendant du personnage (`Source/HotPoint/ModeleArme/`, consigne du chef du 15/11 au soir : dispersion par état et chaleur, même tirage chez le joueur et le serveur, recul et délais en table, état du tireur par une interface, banc `HotPoint.TR1.ModeleArme` de 100 tirs à 10 m, note d'intégration) ; commencer par fusionner la branche des sessions dans la copie (`GIT_LFS_SKIP_SMUDGE=1 git merge origin/agent/claude/TM3-ville-neuve`), compiler, relancer `HotPoint.TR1`. 2. Suite du lot 01 : extraction (n° 7 et 8), fin et bouclage (n° 9), éliminé (n° 10), mise en place (n° 12), arrivée en cours (n° 13), déconnexion (n° 14), inactif (n° 15).
- **Pas vérifié** : rien n'a tourné sous le mode de jeu du pack (`Tools\Jouer.bat`) ni sur `L_VilleNeuve` (absents de la copie) ; aucune mort ni source réelle de la piste n'est branchée (lot 02, lot 03 n° 3) ; aucun piège posé sur la carte ; profil non écrit ; l'intégration dans l'atelier A est à faire par le chef (notes d'intégration plus bas). Risque principal : deux zones de recherche pour les policiers IA (piste + ancienne `UHotPointChaleur::DonnerLaZone`).

## Statut

| Chose | Statut | Preuve |
| --- | --- | --- |
| 0. Atelier B ouvert | **fait** | copie de 91 Mo, `HotPointEditor` compilé en 2 min (6 actions), `HotPoint.T04` vert sans image (T04c rouge : maillages des scènes de crime absents de la copie) |
| 1. Chef d'orchestre de la partie (lot 01 n° 0, 1, 2 côté serveur) | **fait, essais verts** | `HotPoint.TR1.Partie` : 7 essais verts (Tables, Horloge, Saut, Destinataires, FinTot, Forces, Reseau) |
| 2. Vies | **fait, essais verts** | `HotPoint.TR1.Vies` : 3 essais verts (Regles, Police, Camp) + 2 étapes ajoutées à `HotPoint.TR1.Partie.Reseau` (vies chez le client, tricheur) |
| 3. Compteur des camps et victoire | **fait, essais verts** | `HotPoint.TR1.Compteur` : 4 essais (Camps, Victoire, Egalite, FinTot) + compteur chez les clients et tricheur dans `.Partie.Reseau` |
| 4. Réapparition (règles) | **fait, essais verts** | `HotPoint.TR1.Reapparition` : 2 essais (Delais, Points) + 2 étapes réseau (écran de retour, « Valider » tôt, tricheur) |
| 5. Cœur de la piste (lot 03 n° 2) | **fait, essais verts** | `HotPoint.TR1.Piste` : 4 essais (Tables, PointChaud, Paliers, LieuExact) + 2 étapes réseau (ce que voit qui, alarme silencieuse, tricheur) |
| 6. Brique « piège » et alerte du lieu exact (lot 04 n° 3 et 4) | **fait, essais verts** | `HotPoint.TR1.Pieges` : 4 essais (Tables, AlerteLieuExact, Etats, Silencieuse) + 2 étapes réseau (sommeil à 150 m, même état chez les deux clients, tricheur) |
| 7. Calcul de l'expérience (lot 06 n° 7, partie serveur) | **fait, essais verts** | `HotPoint.TR1.Progression` : 3 essais (Courbe, Releve, Malus) |
| 9. Lot 01 n° 13 et 15 : arrivée en cours et inactif | **fait, essais verts** | `HotPoint.TR1.Presence` : 2 essais (Arrivee, Inactif) |
| 8. Modèle d'arme côté serveur, indépendant du personnage (demande du chef, 16/11) | **fait, essais verts** | `HotPoint.TR1.ModeleArme` : 6 essais (Tables, Cone, Chaleur, DelaisRecul, MemeTirage, Tricheur) + 2 étapes réseau (10 tirs : même trait chez le joueur et le serveur ; tricheur sur la direction et sur l'état) |
| 8 bis. Modèle d'arme, livraisons 3 et 4 (aucun tir honnête perdu ; œil borné) | **fait, essais verts** | commits a8999f625 et e2fed72d5 : 16 essais `HotPoint.TR1.ModeleArme` (Tricheur, Horloge, Delais, SansSel, ChangementArme, Oeil…) ; 48 essais `HotPoint.TR1` verts à 11 h 22 |
| 10. Lot 01 n° 10 et 9 : éliminé, voleurs pas sortis, interrupteur général | **fait, essais verts** | commit ff14ac40a : `HotPoint.TR1.Fin` (Elimine, NonSortis), `HotPoint.TR1.Partie.Interrupteur` |
| 11. Lot 01 n° 14 : déconnexion et retour | **fait, essais verts** | `HotPoint.TR1.Deconnexion` : 6 essais (Retour, Place, Tenu, Policier, FinTot, Simple) |
| 12. Lot 01 n° 12 : mise en place, 3 plus recherchés | **fait, essais verts** | `HotPoint.TR1.Recherches` : 2 essais (Classement, SansCrochet) |
| 13. Lot 01 n° 16 : résultats envoyés (local), serveur remis à neuf | **fait, essais verts** | `HotPoint.TR1.Resultats.Partie` |
| 14. Extraction, tronc commun aux trois façons (page 96) | **fait, essais verts** | `HotPoint.TR1.Extraction` : 5 essais (Cercle, Pause, Partir, Heures, Vue avec un vrai mur) ; table `Data/Partie/Extraction.csv` |
| 15. Façon B, appel au passeur (écrite, ÉTEINTE : `facon` vide) | **fait, essais verts** | `HotPoint.TR1.Passeur` : 5 essais (Appel, Vide, Interrompu, Heures, Refus), façon forcée le temps de l'essai |
| 16. Réserve de munitions tenue par le serveur (registre, composant, banc ; pas dans A aujourd'hui) | **fait, essais verts** | `HotPoint.TR1.Munitions` : 4 essais (Registre, Retard, Composant, Reseau à 100 ms) ; note d'accroche pour la session Joueur |
| 17. File de tirs : le tir en trop attend son tour (option du modèle, éteinte par défaut) | **fait, essais verts** | `HotPoint.TR1.FileTirs` : 3 essais (Paquet, Reseau simulé sur 1 500 tirs, Modele) ; note d'accroche |

**En tout (16/11, 13 h 09) : 74 essais `HotPoint.TR1` verts sans image** (dont 4 des munitions et 3 de la file de tirs). À 12 h 59 : 71. À 12 h 42 : **67 essais `HotPoint.TR1` verts sans image**, dont 16 du modèle d'arme, 9 des choses 11 à 13 et 10 de l'extraction (choses 14 et 15). Avant : **35 essais `HotPoint.TR1` verts sans image** (16/11, 9 h 43 ; 27 la veille) (dont `HotPoint.TR1.Partie.Reseau` : serveur dédié + 2 clients, 50 ms et 1 % de pertes, 12 étapes, client tricheur à chaque système), le 16/11 vers 00 h 05.

## Méthode et réponses aux six questions (`_METHODE.md` §2)

1. Étape : PROCEDURE / ordre de construction J2 (`01.0`, `01.1`, annonces `01.2`), préparée hors de la file de l'atelier A.
2. Règle : le QG n'a pas encore recopié `92_POUR-LE-QG.md` dans `GAME_DESIGN.md` ; on construit le **mécanisme** avec tous les chiffres en table (`_SOCLE-COMMUN.md` A, L, M, N ; fiche 01 B1, B4, f, g, i).
3. Existant : `UHotPointForces` (horloge des forces, ancien découpage), `HotPointUI::LireCsv` (lecture directe des CSV), canal `UHotPointEvenements` (non retouché).
4. Fini quand : l'horloge passe chaque moment à sa seconde, les annonces partent à leurs destinataires seulement, un client ne peut rien changer, essai réseau vert à 2 clients sous un mode de jeu nu.
5. Risques : réseau (serveur seul décide : vérifié par l'essai tricheur), pas d'image, aucun fichier de l'atelier A touché.
6. Besoin du créateur : rien pour ce lot.

## Chose 1 — le chef d'orchestre de la partie

### Ce qui est fait

- **Service du monde** `UHotPointPartie` (`UTickableWorldSubsystem`), indépendant du mode de jeu : il inscrit les joueurs à leur arrivée par l'événement du moteur `FGameModeEvents::OnGameModePostLoginEvent` (donc aussi sous `BP_RPG_Gamemode` du pack), les repère par leur `APlayerState`.
- **Horloge** de -0:20 (mise en place) à 46:00 (fermeture), tenue par le serveur, vitesse réglable (essais), envoyée à tous par `AHotPointPartieEtat` (moment + heure de partie à une heure du serveur ; le chrono de chaque écran = heure du serveur `AGameStateBase::GetServerWorldTimeSeconds`).
- **Moments** : `Attente, MiseEnPlace (-0:20), Police (0:00), Swat (20:00), Armee (30:00), ExtractionContinue (35:00), Convoi (40:00), Bouclage (44:00), Bilan (45:00), Fermee (46:00)` ; heures **seulement** dans `Data/Partie/PartieMoments.csv`. Un saut en avant dit **chaque moment franchi, dans l'ordre** ; en arrière, un seul changement.
- **Annonces à la seconde** : table unique `Data/Interface/Annonces.csv` (L23 ; colonnes `moment`, `decalage_s` : une annonce suit l'heure de son moment, changer l'heure du SWAT déplace aussi « Le SWAT arrive dans une minute »). Après un saut (`AllerA`), seules les annonces des 5 dernières secondes sont dites (`annonce_rattrapage_s`). Annonces dites par un système : `ServeurAnnoncer(Cle, Joueur, Argument)` (NOVICES, DERNIERE_VIE, EXTRACTION_EN_COURS « quartier {0} »…).
- **Destinataires** : TOUS / VOLEURS / POLICE / JOUEUR. Chaque joueur a un **canal privé** `AHotPointPartieJoueur` (possédé par son contrôleur, `bOnlyRelevantToOwner`) : une annonce de la police **n'est jamais envoyée** à la machine d'un voleur (L22).
- **Fin plus tôt** : `ServeurFinirTot(DelaiS)` (chose 3 l'appellera : plus aucun voleur en jeu après 15:00, `fin_tot_s` 30) : va droit au bilan, sans dire le convoi ni le bouclage, heure de fin réelle gardée (`GetHeureFinS`).
- **Une seule horloge** : au départ, à 0:00 et à chaque saut, la partie recale l'état-major existant (`UHotPointForces::ServeurCaler`, appel d'une fonction publique existante, aucun fichier retouché) ; réglage `caler_forces`.
- **Départ** : seul sur les cartes de `cartes_auto` (`L_VilleNeuve`) ; ailleurs (essais des autres tâches, salon) rien ne bouge. Commandes : `HotPoint.Partie.Demarrer`, `HotPoint.Partie.AllerA 19:50` (remplace `HotPoint.Forces.AllerA`), `HotPoint.Partie.Vitesse 30`, `HotPoint.Partie.Etat`. Sur un client, elles ne font rien.
- `EstGele()` : vrai pendant la mise en place, le bilan et la fermeture (personne ne bouge).

### Décisions prises ici (raison, repère)

- La fiche 01 se contredit sur « annonces SWAT/ARMÉE sans place IA » (B1 : jouées ; essai (i) : non jouées) : **B1 suivi** (la phase reste vraie ; « ne jamais annoncer une chose qui n'arrive pas »).
- `EXTRACTION_VOLEURS/POLICE`, `ROTATION_BIENTOT` sont des annonces **sans heure** : c'est l'extraction (chose 7 et 8 du lot 01) qui les dira avec les quartiers ; leurs heures restent dans `Extraction.csv` à venir.
- `saisie_arrestation_pct` (100) et `sac_mort_saisi_police_pct` (50) sont posés dans `Partie.csv` **en attendant** `Combat.csv` du lot 02 (alors : les retirer d'ici, une seule source).

### Classes et fonctions d'Unreal vérifiées (en-têtes 5.8)

- `UTickableWorldSubsystem` : `Engine/Source/Runtime/Engine/Public/Subsystems/WorldSubsystem.h:80`
- `FGameModeEvents::OnGameModePostLoginEvent / OnGameModeLogoutEvent` : `Engine/Source/Runtime/Engine/Classes/GameFramework/GameModeBase.h:655-656`
- `AGameStateBase::GetServerWorldTimeSeconds` : `Engine/Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h:72`
- `AActor::bOnlyRelevantToOwner` : `Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h:329`
- `UEditorLoadingAndSavingUtils::NewBlankMap / SaveMap` (carte vide de l'essai réseau) : `Engine/Source/Editor/UnrealEd/Public/FileHelpers.h:45, 75`
- `FAutomationTestBase::ShouldCaptureLogCategory` : `Engine/Source/Runtime/Core/Public/Misc/AutomationTest.h:1900`

### Essais (`HotPoint.TR1.Partie.*`, sans image)

| Essai | Vérifie |
| --- | --- |
| `Tables` | les 3 CSV sans erreur ; SWAT 20:00, armée 30:00, 35:00, 40:00, 44:00, 45:00 ; SWAT_BIENTOT suit l'heure du SWAT ; 4 vies |
| `Horloge` | rien sans départ ; 9 moments dans l'ordre, chacun à sa seconde (pas de 0,5 s) ; chaque annonce à l'heure dite une fois à sa seconde, les autres jamais ; arrêt à la fermeture |
| `Saut` | `AllerA 19:58` démarre, saute SWAT_BIENTOT ; 20:01 → 35:02 dit ARMEE puis EXTRACTION_CONTINUE aux systèmes, seule l'annonce CONTINU ; retour en arrière ré-arme le SWAT ; vitesse ×10 |
| `Destinataires` | TOUS à 4 joueurs (sans camp compris) ; POLICE au seul policier, texte rempli ; VOLEURS ; JOUEUR à un seul ; refus sans joueur ou clé inconnue |
| `FinTot` | refusée pendant la mise en place ; 30 s après : bilan, heure de fin 36:30, ni convoi ni bouclage, FIN dite ; fermée 60 s après |
| `Forces` | l'état-major est à l'heure de la partie (25:00, puis retour à 5:00) |
| `Reseau` | serveur dédié + 2 clients (50 ms, 1 % de pertes), mode de jeu `AGameModeBase` nu : SWAT et chrono chez les deux clients (écart ≤ 0,2 s) ; annonce police reçue par le policier seul, un seul canal chez le voleur (le sien) ; **client tricheur** : AllerA, départ, vitesse, fin, annonce, copie locale de l'état et commandes console refusés, serveur inchangé |

Commande : `UnrealEditor-Cmd.exe "<projet>" -ExecCmds="Automation RunTests HotPoint.TR1; Quit" -nullrhi -unattended -nosplash -nosound -log` (environ 1 min).

Note sur les essais : la base `FHotPointTR1Test` ne compte pas les erreurs de **chargement de contenu** (`LoadErrors`, `LogLinker`…) : dans l'atelier B, les packs ne sont pas téléchargés et l'état-major des forces précharge des tenues absentes au départ de chaque monde. Nos systèmes écrivent dans `LogHotPoint`, qui reste compté. Dans l'atelier A, ce filtre ne change rien.

### Ce qui n'est pas vérifié

- Sous le vrai mode du pack (`Tools/Jouer.bat`, `BP_RPG_Gamemode`) : non lancé ici (pack absent de l'atelier B). L'essai réseau tourne sous `AGameModeBase`, le mode le plus nu : même chemin d'inscription (`PostLogin` du moteur).
- Sur la carte `L_VilleNeuve` (départ seul) : non lancé ici.
- Aucun écran : chrono, bandeau, voix restent au lot 07 (ils écoutent `OnMoment` et `OnAnnonce`).
- Le gel des gestes pendant la mise en place (`EstGele`) : à brancher par la session Joueur.

### Note d'intégration pour l'atelier A (chose 1)

**Fichiers neufs** (rien d'existant n'est modifié) :
- `Source/HotPoint/Partie/HotPointPartieTypes.h`, `HotPointPartieDonnees.h/.cpp`, `HotPointPartieEtat.h/.cpp`, `HotPointPartie.h/.cpp`
- `Source/HotPoint/Partie/Tests/HotPointTR1Outils.h`, `HotPointTR1PartieTest.cpp`, `HotPointTR1ReseauTest.cpp`
- `Data/Partie/Partie.csv`, `Data/Partie/PartieMoments.csv`, `Data/Interface/Annonces.csv`
- `Content/Partie/Tests/L_TR1_Partie.umap` (carte vide de l'essai réseau, Git LFS ; l'essai la refait si elle manque)

**Lignes d'accroche** : aucune pour que ça marche (le service se crée seul dans chaque monde de jeu, `Partie/` est dans le module `HotPoint`). À décider par le chef :
- `Config/DefaultGame.ini` : rien ; tout `Data/` est déjà emporté dans la version jouable (`+DirectoriesToAlwaysStageAsUFS=(Path="../Data")`, ligne 99, règle du 06/11).
- La commande `HotPoint.Forces.AllerA` reste ; dire au créateur d'utiliser `HotPoint.Partie.AllerA`.

**Ce que d'autres sessions doivent faire** :
- **Lot 03 (forces)** : écouter `UHotPointPartie::OnMoment` (Swat, Armee, Bouclage) au lieu de leurs propres heures de `PoliceForces.csv` ; jusque-là l'état-major est seulement recalé sur notre horloge (son ancien découpage 35:00/40:00/44:00/45:00 reste le sien).
- **Session Joueur** : (1) appeler `UHotPointPartie::Get(this)->ServeurDefinirCamp(PlayerState, Camp)` sur le serveur quand le camp du joueur du pack est connu (sinon le camp est lu dans `AHotPointEtatJoueur` s'il l'est, sinon « aucun » : il ne reçoit que les annonces à tous) ; (2) couper les gestes quand `EstGele()` est vrai.
- **Lot 07 (interface)** : chrono = `UHotPointPartie::GetHeurePartieS()` ; bandeau et voix sur `OnAnnonce` (texte prêt, `BandeauS`, `Voix`) ; moment sur `OnMoment`.

**Risques** :
- `cartes_auto = L_VilleNeuve` : dès l'intégration, la partie démarre seule sur la ville et recale les forces ; si l'état-major ancien fait des choses à 45:00 que le créateur ne veut pas voir, mettre `caler_forces` à 0 (une ligne de CSV).
- Le nom de la carte comparé est le nom court (`L_VilleNeuve`) : une autre carte de partie devra être ajoutée à `cartes_auto`.

## Chose 2 — les vies

### Ce qui est fait

- Service `UHotPointViesPartie` (`Partie/HotPointViesPartie.h/.cpp`) : **4 vies** par joueur (`vies`), deux camps, données à l'inscription (aussi pour un joueur arrivé en cours) et rendues à chaque partie neuve.
- **Entrées** (serveur ; le lot 02 les appellera) : `ServeurSignalerMort(Joueur, Cause, Auteur)` (Agonie, Abandon, Decor), `ServeurSignalerArrestationConfirmee(Voleur, Forces, Cause)` (ArrestationConfirmee, SeRendre, DecorPresForce = L8, DeconnexionTenue = L10), `ServeurRetourEnJeu` (la réapparition), `ServeurSignalerParti` (convoi), `ServeurSignalerHorsPartie` (bouclage, partie quittée). Relevé ou délivré : **aucun appel**, rien n'est perdu.
- **Une seule vie par incident** : un joueur en attente de réapparition, éliminé, parti ou hors partie n'en perd pas d'autre (mort puis arrestation signalées pour le même incident = une vie). Refusé hors partie jouée (attente, mise en place, bilan). On n'arrête jamais un policier.
- **Annonces** : DERNIERE_VIE au joueur seul quand il ne lui en reste qu'une (`derniere_vie_restantes`), ELIMINE au joueur seul à zéro.
- **Policier éliminé ou parti** : sa place passe à l'IA après `remplacement_joueur_s` (90 s, en heure de partie) : `OnPlaceRendueIA(Ancien, Novice | Swat | Militaire)` selon le moment (avant 20:00, avant 30:00, après) ; NOVICES dite à tous pour un novice, **au plus une fois par minute** (colonne `intervalle_min_s` d'`Annonces.csv` : la même règle vaudra quand le lot 03 annoncera ses propres novices). Voleur éliminé : aucune place reprise.
- **Ce que voit chaque machine** : son canal privé porte ses vies, son état et la liste de **son camp** (Tab), jamais l'autre camp (`AHotPointPartieJoueur::GetVies/GetEtatVie/GetEquipe`).
- **Ponts vers l'existant** (réglables, `Partie.csv`) : `ecouter_prison` : `UHotPointPrison::OnArrestationConfirmee` coûte une vie ; `ecouter_bouclage` : `UHotPointForces::OnArreteParMilitaires` met un **voleur** hors partie sans vie perdue (un policier arrêté par l'ancien bouclage est ignoré : L15).
- `UHotPointPartie` gagne `OnAvance(Avant, Apres)` (les délais des règles se comptent en heure de partie, donc aussi en accéléré) et `OnCampDefini`.

### Ce qui n'est pas vérifié

- Aucune **mort** n'existe encore dans le code (pas d'événement « mort », `Weapons/HotPointSante` met à terre) : sans le lot 02, seule l'arrestation de l'ancienne prison coûte une vie dans l'atelier A.
- La place gardée 120 s d'un déconnecté (L10) : chose n° 14 du lot 01, pas faite ; un policier qui se déconnecte rend sa place après 90 s.
- Les novices eux-mêmes (IA moins forte) : lot 03, qui écoute `OnPlaceRendueIA`.

### Note d'intégration (chose 2)

**Fichiers neufs** : `Source/HotPoint/Partie/HotPointViesPartie.h/.cpp`, `Source/HotPoint/Partie/Tests/HotPointTR1ViesTest.cpp`. **Modifiés (à nous)** : `HotPointPartieTypes.h` (états, causes, remplaçant, ligne de la liste), `HotPointPartieEtat.h/.cpp` (vies sur le canal), `HotPointPartie.h/.cpp` (`OnAvance`, `OnCampDefini`, `intervalle_min_s`), `Data/Interface/Annonces.csv` (colonne `intervalle_min_s`), `Data/Partie/Partie.csv` (`ecouter_prison`, `ecouter_bouclage` ; lignes `annonce_novices_*` retirées).

**Lignes d'accroche** : aucune.

**À émettre par le lot 02 / la session Joueur (serveur)** :
- fin de l'agonie, « Abandonner », mort du décor : `UHotPointViesPartie::Get(this)->ServeurSignalerMort(PlayerState, EHotPointCauseVie::Agonie | Abandon | Decor, Auteur)` ;
- menotté non délivré, « Se rendre », mort du décor près d'une force (L8), déconnexion tenue : `ServeurSignalerArrestationConfirmee(PlayerState, Forces, Cause)` (les forces : joueurs ou IA, pour le compteur et la prime) ;
- réapparition faite : `ServeurRetourEnJeu(PlayerState)` (la chose 4 le fera elle-même quand la réapparition sera branchée) ;
- convoi : `ServeurSignalerParti`.
- Quand le lot 02 est branché : mettre `ecouter_prison` à 0 si l'ancienne prison n'est plus la source (sinon rien : un second signal du même incident ne coûte rien).

**À écouter** : lot 03 : `OnPlaceRendueIA` (faire apparaître le remplaçant) ; lot 07 : `GetVies`, `GetEquipe` du canal local (4 crans, liste Tab) ; lot 05 : `OnViePerdue` (perte de tout ce qu'il porte, M1).

**Commande d'essai** : `Automation RunTests HotPoint.TR1` (10 essais, environ 1 min).

## Chose 3 — compteur des camps et victoire

- `UHotPointCompteurPartie` (`Partie/HotPointCompteurPartie.h/.cpp`). **Compteur envoyé à tous** sur `AHotPointPartieEtat` (`FHotPointCompteurCamps`) : « Voleurs 5/7 » = voleurs en jeu (au moins une vie, pas partis, l'attente de réapparition compte) ; « Police 6/7 » = forces **debout** (joueur en jeu et pas à terre d'après `UHotPointEvenements::OnMisATerre/OnReleve` ; places sans joueur tenues par l'IA dès 0:00, L12, sauf les places vides des 90 s de remplacement) ; le lot 03 donne ses IA debout par `ServeurDefinirForcesIA(Tenues, Debout)`. Places : `places_voleurs`, `places_forces`.
- **Victoire** : voleurs = `ServeurAjouterExtraction(Voleur, Dollars)` (convoi déjà compris par l'appelant) ; police = `ServeurSignalerSaisie(Source, Valeur, Policier)` (Arrestation × `saisie_arrestation_pct` 100, SacMort × `sac_mort_saisi_police_pct` 50, FinDePartie et Direct × 100) + `arrestation_dollars` (500) par arrestation confirmée, lue seule dans les vies (joueur ou IA, L8 compris). Égalité, 0 contre 0 compris : personne.
- **Bilan** à 45:00 ou à la fin plus tôt (`FHotPointBilanPartie` : gagnant, deux totaux, arrestations, heure de fin réelle, une ligne par joueur : camp, état final, vies perdues, dollars, arrestations, extractions, gagnant) ; `OnAvantBilan` juste avant (restes de 45:00 du lot 05), `OnBilan` ; chaque joueur reçoit les totaux et **sa seule ligne** (`AHotPointPartieJoueur::GetBilan`).
- **Fin plus tôt** : après 15:00 (`arrivee_fin_s`), plus aucun voleur en jeu → bilan `fin_tot_s` (30 s) plus tard ; jamais sans voleur du tout (essai du créateur seul en policier).
- Pont : la valeur saisie de l'ancienne prison (`UHotPointPrison::OnArrestationConfirmee`, `ecouter_prison`) est comptée.
- **Pas vérifié** : la saisie réelle du butin (lot 02/05) n'existe pas : seul l'ancien code de la prison donne une valeur.

## Chose 4 — réapparition côté règles

- `UHotPointReapparitionPartie` (`Partie/HotPointReapparitionPartie.h/.cpp`), sur `OnViePerdue` : **voleur** : écran de retour ouvert tout de suite, « Valider » permis à `retour_min_s` (10 s ; validé avant, réapparition à 10 s), d'office à `retour_max_s` (20 s) ; **policier** : `reapparition_police_s` (10 s), sans écran (M7). Protection `protection_voleur_s` 5 / `protection_police_s` 10 (`EstProtege`, annulée par `ServeurSignalerTir`).
- **Point** : voleur tiré au hasard parmi les points à plus de 150 m de toute force (policiers joueurs, `AHotPointPolicierIA`, `AHotPointMilitaireIA`) et à plus de 200 m du lieu de sa perte ; sinon le moins exposé ; policier : un point du commissariat. Points = acteurs étiquetés `HotPoint.Reapparition.Voleur` / `HotPoint.Reapparition.Police`, ou `APlayerStart` de `PlayerStartTag` `Voleur` / `Police` (à poser par le lot 08).
- **Exécutant** (`executer_reapparition` = 1) : téléporte son personnage (`AActor::TeleportTo`), ou, sans personnage, `AGameModeBase::RestartPlayerAtTransform` (`GameModeBase.h:443`) du mode en cours ; à 0, seulement `OnReapparition(Joueur, Point, Protection)`. Puis `UHotPointViesPartie::ServeurRetourEnJeu`.
- **Intention du client** : `AHotPointPartieJoueur::ServerValiderRetour()` (appel serveur fiable, le seul envoyé par le client dans tout l'atelier B) ; le serveur vérifie qu'il est sur l'écran de retour. Minuteur de l'écran envoyé au seul joueur (`GetRetour()` : ouvert à, Valider dès, d'office à, validé, protégé jusqu'à).
- **Pas vérifié** : la pose sous le personnage du pack (`Jouer.bat`) ; le départ à 0:00 (groupes à 300 m) n'est **pas** fait ; le choix dans la réserve (lot 05) écoute `OnRetourOuvert` / `OnReapparition`.

## Chose 5 — le cœur de la piste

- `UHotPointPiste` (`Piste/`), tables `Data/Piste.csv` (paliers : délai et précision du central, alerte du palier 3, traque du palier 4), `Data/PisteReglages.csv` (3 m/s, 12 m/s, 400 m, perdu après 90 s, décalage 50 %), `Data/Signalements.csv` (16 sources : délai, précision, répétition, lieu exact, sans délai du central, vu par le voleur).
- `ServeurSignaler(FHotPointSignalement)` : source connue, suspect **voleur** (une force de l'ordre n'est jamais signalée, N1), répétition par source **et par émetteur** ; délai = délai de la source + délai du palier, précision × palier, sauf les alertes de lieu (L21 : ni délai ni ×palier) ; point chaud (centre, rayon, âge, description, lieu exact pour la police seule) qui grandit et **se perd à 90 s** (`OnPistePerdue`) ; palier 3 : zone de 100 m toutes les 10 s sans source ; palier 4 : traque 10 m toutes les 5 s, coupée en planque (`UHotPointEvenements::OnPlanque` ou `ServeurDefinirPlanque`) ; une zone ne remplace jamais un cercle plus précis. Arrestation ou mort : recherche effacée (R1).
- **Ce que voit qui** (`AHotPointPisteJoueur`, envoyé à son seul joueur) : police : tous les points chauds ; voleur : le sien, sans le lieu exact, et rien d'une alarme silencieuse ; sans camp : rien.
- Palier : `AHotPointEtatJoueur::GetPalier` si l'état du joueur en est un, sinon `ServeurDefinirPalier` (pont à poser par la session Joueur pour le pack).
- Les policiers IA existants reçoivent le même cercle par `UHotPointEvenements::DiffuserZoneRecherche` (`diffuser_zone_core`).
- **Pas vérifié** : les sources réelles (coup de feu, vu par une IA… : lot 03 n° 3) ne sont pas branchées ; l'ancienne zone fixe `UHotPointChaleur::DonnerLaZone` existe toujours dans l'atelier A (voir risques).

## Chose 6 — brique « piège » et alerte du lieu exact

- `AHotPointPiege` (`Pieges/`, acteur répliqué, posable) : `Dispositif` (ligne de `Data/Dispositifs.csv`, catalogue de la fiche 04 f.1), `Lieu`, `NomLieu` ; états Actif → Alerte (délai propre : 3 s du détecteur, 20 s d'une alarme silencieuse crochetée, 0 forcée) → Declenche (pour la visite, `visite_s` 600) ; Coupe (`coupure_s` : coffret 3 min, peinture 15 min) ; `ServeurAnnulerAlerte` (le détecteur évité) ; envoyé aux seuls joueurs à moins de `sommeil_m` (150 m : distance de pertinence du réseau).
- `UHotPointPieges::ServeurAlerterLieu` : **une alerte par lieu et par visite** ; signalement `PIEGE_LIEU` ou `ALARME_SILENCIEUSE` à la piste (lieu exact, sans délai, tous paliers) ; bandeau `ALERTE_LIEU` « La police sait : {lieu} » à toute la police **et** au voleur, au même instant ; muette : police seule, voyant rouge répliqué sur le piège ; `OnAlerteLieu` (carte et fil radio : lots 03 et 07). Une force de l'ordre ne déclenche rien.
- **Pas vérifié** : aucun piège n'est posé sur la carte (lot 04/08 : un Blueprint enfant avec son décor) ; les gestes qui déclenchent ou coupent (forcer, peinture, coffret) sont au lot 05.

## Chose 7 — calcul de l'expérience

- `UHotPointProgressionPartie` (`Progression/`), tables `Data/Progression.csv` (courbe, temps, bonus, malus) et `Data/Experience.csv` (barème des actes, camp, XP fixe, par unité, en %, points de service ; TIR à 0).
- Courbe 600 + 200 × (n − 1) : niveau 12 = 17 600, niveau 30 = 98 600, réputation tous les 10 000 XP après.
- Relevé tenu seul : extractions et saisies (compteur), arrestations confirmées (400 + 100 × palier du voleur, 10 points de service, une seule fois par couple policier-voleur et par partie), temps vivant en jeu (10 XP/min, 450 au plus, rien si inactif). Entrées : `ServeurNoterActe(Joueur, Acte, Valeur)`, `ServeurSignalerMortApresTerre(Policier, bExcuse)`, `ServeurSignalerInactif`, `ServeurDefinirXpCarriere` (XP du profil).
- Fin : base × (1 + bonus) × (1 − malus) ; bonus additionnés (victoire +20 %, plafond +60 %), malus −5 % par mort, plafond −50 %, insigne suspendu à la 3e ; niveau avant et après, points de compétence ; feuille envoyée au seul joueur (`AHotPointProgressionJoueur`).
- **Pas vérifié** : l'écriture du profil (salon, Nakama) ; l'anti-entente « par jour » (ici : par partie) ; chef de bande, contrats, prime.

## Note d'intégration (choses 3 à 7)

**Fichiers neufs** : `Source/HotPoint/Partie/HotPointCompteurPartie.h/.cpp`, `HotPointReapparitionPartie.h/.cpp`, `Tests/HotPointTR1CompteurTest.cpp`, `Tests/HotPointTR1ReapparitionTest.cpp` ; dossiers `Source/HotPoint/Piste/`, `Source/HotPoint/Pieges/`, `Source/HotPoint/Progression/` (code et `Tests/`) ; `Data/Piste.csv`, `Data/PisteReglages.csv`, `Data/Signalements.csv`, `Data/Dispositifs.csv`, `Data/Pieges.csv`, `Data/Progression.csv`, `Data/Experience.csv`. **Modifiés (à nous)** : les fichiers de `Source/HotPoint/Partie/` des choses 1 et 2, `Data/Partie/Partie.csv`, `Data/Interface/Annonces.csv` (`ALERTE_LIEU`).

**Lignes d'accroche dans le code existant** : **aucune**. Tous les services se créent seuls dans chaque monde de jeu.

**Ce que la session Joueur doit appeler (serveur)** :
1. `UHotPointPartie::ServeurDefinirCamp(PlayerState, Camp)` dès que le camp est connu.
2. `UHotPointViesPartie` : `ServeurSignalerMort` (fin d'agonie, abandon, décor), `ServeurSignalerArrestationConfirmee` (forces), `ServeurSignalerParti` (convoi).
3. `UHotPointPiste::ServeurDefinirPalier(PlayerState, Palier)` si le joueur du pack n'a pas d'`AHotPointEtatJoueur` ; puis les sources (`ServeurSignaler`) au lot 03.
4. `UHotPointReapparitionPartie` : soit laisser `executer_reapparition` = 1 (téléportation, ou nouveau personnage du mode en cours), soit le mettre à 0 et poser le personnage du pack sur `OnReapparition` ; `ServeurSignalerTir` quand il tire ; demander `EstProtege` avant d'appliquer des dégâts.
5. L'écran de retour (lot 07) appelle `AHotPointPartieJoueur::ServerValiderRetour()` sur le canal local (`UHotPointPartie::Get(this)->GetCanal(nullptr)`).
6. `UHotPointProgressionPartie::ServeurNoterActe` pour les actes du barème (allié délivré, relevé, police semée…).

**Ce que les écrans (lot 07) lisent sur la machine locale** : `UHotPointPartie::GetHeurePartieS`, `GetMoment`, `GetCompteur`, `OnAnnonce`, `OnBilanRecu` ; canal `AHotPointPartieJoueur` (`GetVies`, `GetEquipe`, `GetRetour`, `GetBilan`) ; `UHotPointPiste::GetPointsRecus` / `OnPointsChauds` ; `AHotPointProgressionJoueur::GetFeuille`.

**Commande d'essai** : `UnrealEditor-Cmd.exe "<projet>" -ExecCmds="Automation RunTests HotPoint.TR1; Quit" -nullrhi -unattended -nosplash -nosound -log` (27 essais, environ 2 min). Pendant qu'un jeu de l'atelier A est ouvert, compiler l'atelier B avec `-NoHotReloadFromIDE` (le contrôle Live Coding de l'outil de compilation confond les deux copies, qui portent le même nom de projet) et lancer l'éditeur avec `-LiveCoding=0`.

**Risques** :
- **Deux zones de recherche** pour les policiers IA : la piste (`diffuser_zone_core` = 1) et l'ancienne `UHotPointChaleur::DonnerLaZone` (période fixe de `Chaleur.csv`). À l'intégration, couper l'ancienne (lot 03 : colonnes `zone_*` de `Chaleur.csv` à retirer), sinon les policiers IA reçoivent les deux.
- **Ponts vers l'ancienne prison et l'ancien bouclage** (`ecouter_prison`, `ecouter_bouclage` = 1) : utiles tant que le lot 02 n'appelle pas les vies ; à remettre à 0 quand il le fera (un second signal du même incident ne coûte de toute façon rien).
- `cartes_auto = L_VilleNeuve` : la partie démarre seule sur la ville dès l'intégration et recale l'état-major (ancien découpage) : si gênant, `caler_forces` à 0.
- Les essais de l'atelier B ignorent les erreurs de **chargement de contenu** (packs absents de la copie) ; dans l'atelier A, les relancer tels quels.
- Le contrôle « Live Coding » vu plus haut : il ne concerne que les compilations de l'atelier B.

## Chose 8 — le modèle d'arme côté serveur (16/11)

Demande du chef après la note du créateur (tir 15,9/20 : « la dispersion de balle » oubliée). Constat de l'audit : le réticule s'ouvrait mais la balle partait droit, et le serveur acceptait la direction annoncée à 30° près.

### Ce qui est fait

- **Le modèle** (`Source/HotPoint/ModeleArme/HotPointModeleArme.h/.cpp`) : `FHotPointModeleArme` (l'état d'une arme d'un tireur : chaleur, heure du dernier tir, numéro, motif de recul), sans aucun lien avec un personnage.
  - **Dispersion** = (base + chaleur) × multiplicateur de l'état. Base : hanche ou visée, la mise en joue passe de l'une à l'autre en `visee_duree_s` (`Armes_Tir.csv`, déjà là). Multiplicateurs : immobile, marche, course, accroupi, en l'air (hanche et visée), glissade, avec un passage progressif (`passage_etat_s`). Chaleur : + par tir, plafond, retour linéaire après un délai. **Premier tir précis** en visée complète et immobile après `premier_tir_apres_s`. Exposant : les balles se serrent vers le centre du cône (Lyra, Valorant).
  - **Même tirage** : graine = sel de la vie (tiré par le serveur, envoyé au seul tireur) + numéro du tir + plomb (moteur Source). Avec la même heure, le même état et la même visée, les deux copies du modèle donnent le même trait **au bit près**.
  - **Recul** : le motif de recul existant (`FHotPointMotifRecul`, colonnes `recul_*` d'`Armes_Tir.csv`) tiré sur la graine du tir ; son retour (`recul_retour_pct` d'ici) par `HotPointModeleArme::ReculRendu`.
  - **Délais** : cadence (`Armes.csv`), tir impossible en sprint, `course_vers_tir_s` après le sprint.
- **L'interface** `IHotPointTireur` : ce que n'importe quel personnage fournit : `DonnerArmeEnMain()` (ligne d'`Armes.csv`), `DonnerEtatTireur()` (allure, allure précédente et depuis quand, visée et depuis quand, sprint fini depuis quand), `DonnerOeil()`, `DonnerVisee()`. Aide : `HotPointModeleArme::AllureDepuisPersonnage(ACharacter*, bSprint)` lit le composant de mouvement d'un personnage d'Unreal (immobile sous 30 % de sa vitesse, accroupi, en l'air, marche, course, sprint).
- **Le chemin réseau** (`HotPointTirModele.h/.cpp`) : composant `UHotPointTirModele` à poser sur le tireur. Chez le joueur, `TirerLocal()` tire avec sa copie : trait, recul et réticule affichés tout de suite. Il envoie ensuite au serveur une intention (`FHotPointTirAnnonce` : arme, numéro, heure commune, état, œil, visée en flottants exacts, trait affiché). Le serveur refait le tir avec sa copie, après ses contrôles :
  - l'arme est celle qu'il voit en main ;
  - le numéro est exactement le suivant (**livraison 3, 16/11 : voir « Livraison 3 » plus bas**) ;
  - l'heure : hors de [maintenant − `tolerance_heure_s`, maintenant + un quart], le serveur prend la sienne (jamais un refus depuis la livraison 3) ;
  - la visée est à `tolerance_visee_deg` (30° depuis la livraison 3) au plus de celle qu'il connaît ;
  - l'état : un joueur ne peut pas se dire plus précis que ce que voit le serveur (10 % de marge), sinon l'état du serveur est pris ;
  - la cadence, le sprint et le délai course → tir : seulement si `bDelaisActifs` (faux par défaut depuis la livraison 3).

  Le serveur rend `OnTirServeur(Oeil, Resultat)` : c'est son trait qui fait foi (compteur `NbTraitsCorriges` si le joueur avait affiché autre chose).
- **Table** `Data/ModeleArme.csv` (neuve, une ligne par arme d'`Armes.csv`) : valeurs de départ du rapport (`RECHERCHE-arme-fps-1511.md` §0 et §1). Fusil d'assaut : 3° / 0,25°, marche ×1,5, course ×3, accroupi ×0,75, en l'air ×5 (×2 en visée), glissade ×2,5, +0,4° par tir (plafond 8°), +0,06° en visée (plafond 1,2°), délai 0,12 s, retour 0,4 s, premier tir après 0,3 s, course → tir 0,21 s, retour du recul 65 %. Pistolet : 2,5° / 0,5°, en l'air ×4, +0,6° (plafond 6°), retour 0,3 s, course → tir 0,12 s, retour du recul 80 %. Les six autres armes sont proposées par moi dans le même esprit (raison : armes voisines du rapport ; à régler au banc et à l'essai du créateur).
- **Rien n'est doublé ni changé** dans les tables existantes : recul, mise en joue, plombs viennent d'`Armes_Tir.csv`, la cadence d'`Armes.csv`.

### Banc de mesure (`HotPoint.TR1.ModeleArme.*`)

| Essai | Mesure |
| --- | --- |
| `Tables` | les valeurs du rapport ; chaque arme existe dans `Armes.csv` et `Armes_Tir.csv` |
| `Cone` | 100 tirs à graine fixe sur un mur à 10 m, pour le fusil et le pistolet, dans 8 états (immobile, marche, course, accroupi, en l'air, glissade, visée accroupi, visée en l'air) : dispersion = table, cône mesuré au mur à ± 5 % ; premier tir précis (droit au centre), puis 0,31° au tir suivant, de nouveau précis après 0,35 s ; mise en joue à mi-chemin (2,4375°) ; passage d'une course à l'arrêt (6°) |
| `Chaleur` | fusil à la cadence de 9 tirs/s : 3° au 1er tir, 7° au 11e, plafond 11° ; rien ne revient pendant 0,12 s, 7° à mi-retour (± 5 %), 3° après 0,52 s ; en visée : 0,6375° au 11e tir, plafond 1,0875° |
| `DelaisRecul` | sprint refusé ; course → tir refusé à 0,1 s, permis à 0,25 s ; cadence refusée à 0,05 s, permise à 0,111 s ; recul de chaque tir = table × motif (± 8 %), 65 % en visée ; retour : rien pendant le délai, puis 65 % du recul |
| `MemeTirage` | 100 tirs, états et heures variés : même trait, même recul, même dispersion chez le « joueur » et le « serveur », **écart d'impact 0 cm** ; un autre sel donne un autre trait |
| `Tricheur` | tir honnête accepté, même trait au bit près ; refusés : numéro rejoué, visée à 20°, heure dans le futur, cadence doublée, arme pas en main ; « immobile en visée » d'un coureur : état remplacé (dispersion de la course) ; « trait droit » annoncé : la balle part dans le cône du serveur |
| `Partie.Reseau` (2 étapes) | serveur dédié + 2 clients (50 ms, 1 % de pertes) : le client tire 10 fois avec `TirerLocal`, le serveur retrouve **exactement** les 10 traits (aucun corrigé, dispersion de la marche bien tirée) ; un client qui appelle le serveur avec une visée à 40° est refusé ; un client qui se dit immobile en visée alors que le serveur le voit courir tire avec la dispersion de la course |

### Classes et fonctions d'Unreal vérifiées (en-têtes 5.8)

- `UInterface` / `GENERATED_BODY` d'interface : `Engine/Source/Runtime/CoreUObject/Public/UObject/Interface.h`
- `UCharacterMovementComponent::IsFalling`, `IsCrouching`, `GetMaxSpeed`, `Velocity` : `Engine/Source/Runtime/Engine/Classes/GameFramework/CharacterMovementComponent.h`
- `AGameStateBase::GetServerWorldTimeSeconds` (heure commune) : `Engine/Source/Runtime/Engine/Classes/GameFramework/GameStateBase.h:72`
- `FVector::FindBestAxisVectors`, `FRandomStream` : `Engine/Source/Runtime/Core/Public/Math/Vector.h`, `Math/RandomStream.h`
- `UWorld::TimeSeconds` (public, avancé à la main dans le banc) : `Engine/Source/Runtime/Engine/Classes/Engine/World.h:2010`

### Ce qui n'est pas vérifié

- Rien n'est branché sur le joueur du pack : c'est la note d'intégration ci-dessous. Le réticule, la caméra et le trait affiché du pack ne lisent pas encore ce modèle.
- Les valeurs sont celles du rapport : aucun essai de sensation. Le banc garde les valeurs sous contrôle quand le créateur fera régler.
- `Armes_Tir.csv` garde son ancienne dispersion **additive** (`dispersion_hanche_deg` 1,8, `dispersion_mouvement_deg`, `dispersion_saut_deg`…), lue par nos anciennes armes (`Weapons/HotPointArmes`) et par le réticule actuel (`UI/HotPointInterfaceJeu.cpp`). Quand le joueur sera branché sur le modèle, ces colonnes deviennent sans lecteur pour lui : le chef décidera de les retirer avec les anciennes armes.
- Recul du rapport (fusil 0,45 à 0,6° par tir, retour après 0,12 s) : la table actuelle dit 0,4° et 0,15 s. **Proposition** (pas appliquée, parce que c'est une sensation et que la session Joueur règle ce recul) : `FUSIL_ASSAUT` `recul_vertical_deg` 0,5 et `recul_retour_delai_s` 0,12, puis note du créateur.

### Note d'intégration (chose 8) pour la session Joueur

**Fichiers neufs** : `Source/HotPoint/ModeleArme/HotPointModeleArme.h/.cpp`, `HotPointTirModele.h/.cpp`, `Tests/HotPointTR1ModeleArmeTest.cpp` ; `Data/ModeleArme.csv`. **Modifié (à nous)** : `Source/HotPoint/Partie/Tests/HotPointTR1ReseauTest.cpp` (2 étapes). Aucune ligne d'accroche ailleurs.

**Ce que le personnage doit fournir** (le joueur du pack, par `UHotPointJoueurPack` ou un pont) : implémenter `IHotPointTireur` sur l'acteur qui porte `UHotPointTirModele`, ou poser le composant sur un petit acteur pont qui l'implémente :
1. `DonnerArmeEnMain()` : la ligne d'`Armes.csv` de l'arme en main (aujourd'hui `LigneArmeDeLaBase`).
2. `DonnerEtatTireur()` : allure (`HotPointModeleArme::AllureDepuisPersonnage(Perso, bSprint)`), l'allure précédente et depuis quand, visée (bouton de visée du pack) et depuis quand, sprint fini depuis quand. **Le serveur doit pouvoir le calculer lui-même** (mouvement et posture répliqués) : c'est lui qui vérifie l'état annoncé.
3. `DonnerOeil()` : la caméra du tireur ; `DonnerVisee()` : la direction de la caméra (côté serveur : `GetBaseAimRotation()`).

**Ce qu'il reçoit** :
1. Chez le tireur, `TirerLocal(Resultat)` à chaque clic de tir, à la place de la direction du pack : `Resultat.Directions` (le trait à dessiner, un par plomb), `Resultat.Recul` (à ajouter à la caméra : c'est ce que fait déjà `UHotPointReculCamera`, qui peut le prendre tel quel), `Resultat.ReticuleApresDeg`. Le réticule se dessine avec `ReticuleDeg()`.
2. Chez le serveur, `OnTirServeur(Oeil, Resultat)` : `UHotPointTirPack::ServeurTirer` trace avec `Resultat.Directions` au lieu de la direction annoncée. Sa vérification « 30° du regard » est faite par le modèle (30°, livraison 3) ; la dispersion s'y ajoute, donc pas de second contrôle à 30°. Il garde ses contrôles de chargeur et sa compensation du retard.
3. `HotPointModeleArme::ReculRendu(Arme, ReculCumule, DepuisDernierTir)` : le retour du recul.

**Essais** : `Automation RunTests HotPoint.TR1.ModeleArme` (6 essais, quelques secondes) et `HotPoint.TR1.Partie.Reseau` (le chemin réseau).

**Risques** :
- Le pack calcule aujourd'hui sa propre direction (« CalculateAccuracy ») : il faut que le tir du pack passe par `TirerLocal`. Sinon le trait affiché par le pack et celui du serveur différeront, et le serveur aura raison.
- **Heure commune** : le joueur date son tir avec `GetServerWorldTimeSeconds`. Hors de la fenêtre, le serveur prend sa propre heure (livraison 3 : jamais un refus) ; le trait peut alors être corrigé (`NbHeuresCorrigees`, `NbTraitsCorriges`).
- L'état vu par le serveur arrive avec retard : la marge de 10 % et le passage progressif (`passage_etat_s`) l'absorbent. Si des tirs honnêtes sont « corrigés » en jeu, augmenter la marge, pas les tolérances de visée.

## Chose 9 — arrivée en cours et inactif (lot 01 n° 13 et 15, 16/11)

- `UHotPointPresencePartie` (`Partie/HotPointPresencePartie.h/.cpp`).
- **Arrivée en cours** : `PeutArriver(Camp)` (avant `arrivee_fin_s`, 15:00, et une place libre : `places_voleurs`, `places_forces`). Un joueur arrivé pendant la partie jouée sans y avoir droit est mis hors jeu, et `OnArriveeRefusee(Joueur, Raison)` part pour le mode de jeu ou la mise en relation, qui le renvoie au salon. Les joueurs présents avant le départ sont toujours acceptés, et un camp redonné plus tard ne renvoie personne. Un policier qui arrive prend la place d'une IA : le compteur le compte déjà, et `OnPlaceReprise` prévient le lot 03 pour retirer une IA hors de vue.
- **Inactif** : `ServeurSignalerIntention(Joueur)`, appelé côté serveur par le pont du personnage (mouvement, visée, tir, touche maintenue). À `inactif_avertissement_s` (90 s) : annonce INACTIF au joueur seul. À `inactif_retrait_s` (180 s) : retiré comme « partie quittée » (`UHotPointViesPartie::ServeurRetirer` : hors jeu, sa place de policier à l'IA après 90 s), sans XP de temps (`UHotPointProgressionPartie::ServeurSignalerInactif`), puis `OnRetireInactif`. Ne compte qu'en jeu, pendant la partie jouée. **Sécurité d'intégration** : un joueur n'est surveillé qu'après une première intention reçue ; sans pont branché, personne n'est retiré par erreur.
- Essais : `Arrivee` (7e voleur accepté à 10:00, 8e refusé faute de place, policier qui prend une place d'IA avec un compteur toujours à 7/7, refus après 15:00, camp redonné sans renvoi) ; `Inactif` (avertissement à 90 s au seul absent, retour qui remet à zéro, retrait à 180 s, place d'IA 90 s après, aucune XP de temps, joueur sans pont jamais retiré).
- **Pas fait** : la déconnexion avec place gardée 120 s (n° 14, L10) ; l'éliminé et le spectateur (n° 10) ; la fin de 45:00 côté pertes (n° 9, avec le lot 05) ; la mise en place avec les recherchés présents (n° 12, données du lot 06).
- **Intégration** : fichiers neufs `Partie/HotPointPresencePartie.h/.cpp`, `Partie/Tests/HotPointTR1PresenceTest.cpp` ; `UHotPointViesPartie` gagne `ServeurRetirer`. Session Joueur : appeler `UHotPointPresencePartie::Get(this)->ServeurSignalerIntention(PlayerState)` sur le serveur à chaque mouvement ou geste reçu. Mode de jeu : écouter `OnArriveeRefusee` et `OnRetireInactif` pour renvoyer le joueur au salon.
- **À signaler au QG** : `GAME_DESIGN.md` §19 dit que **l'arrêté** voit aussi ce qu'il portait tomber au sol 4 minutes (pas seulement le mort). Le compteur de victoire (M3 : « 100 % du butin des arrêtés ») devra suivre : la saisie se fera quand un policier ramasse le sac (`ServeurSignalerSaisie`, source à choisir par le lot 05). Le code du compteur n'a pas à changer, seulement la source et la part (table).
- Fusion de la branche des sessions : la compilation groupée de l'atelier A réunit maintenant mes fichiers. Les noms locaux qui se heurtaient sont rendus uniques, et chaque fichier d'essai est fermé dans son propre espace de noms.

## Livraison 1 du modèle d'arme pour l'atelier A (16/11, demande du chef : seul le modèle d'arme entre aujourd'hui)

### Méthode et sources, mécanisme par mécanisme (écrites avant le code ; une seule mise en œuvre)

| Mécanisme | Méthode retenue | Source |
| --- | --- | --- |
| Dispersion de base, hanche et visée | demi-angle du cône, interpolé de la hanche à la visée pendant la mise en joue (`visee_duree_s`) | rapport `RECHERCHE-arme-fps-1511.md` §1 lignes 8 et 18 ; Lyra (rapport §3) |
| Selon l'état | un multiplicateur par allure ; passage progressif de l'ancienne à la nouvelle en `passage_etat_s` ; seuil « immobile » à 30 % de la vitesse | rapport §1 ligne 9 (CS2, Valorant, Lyra) |
| Croissance par tir et retour | « chaleur » : + par tir, plafond, délai puis retour linéaire complet en `retour_duree_s` ; à l'échelle de la hanche, ramenée à l'échelle de la visée | rapport §1 ligne 10 et §3 (Lyra : chaleur, délai avant refroidissement ; CS2 : 0,37 s) |
| Premier tir précis | 0° en visée complète, immobile, après `premier_tir_apres_s` sans tirer | rapport §1 ligne 11 (Fortnite, Lyra) |
| Répartition dans le cône | angle = demi-angle × u^(exposant/2) ; exposant 1 = disque uniforme ; 1,5 = serré au centre | rapport §3 (Lyra `SpreadExponent`, Valorant « Error Power ») |
| Même tirage | un seul générateur, `FRandomStream` (`Engine/Source/Runtime/Core/Public/Math/RandomStream.h`), graine = `HashCombine(sel de vie, numéro du tir, plomb)` ; même ordre d'appels (U puis V pour le centre, puis chaque plomb, puis la graine 99 du recul) ; visée et œil envoyés en trois flottants exacts ; heure en double exacte | rapport §1 ligne 48 et §3 (moteur Source : graine = numéro de commande) ; notre ancien `UHotPointArmes::DirectionDispersee` (même principe) |
| Bornes du serveur | numéro strictement croissant, heure dans [maintenant − 0,5 s ; maintenant + 0,125 s] et après le tir précédent, visée à 5° au plus du regard connu, état jamais plus précis que celui vu par le serveur (10 % de marge), cadence, sprint, course → tir | rapport §1 ligne 49 ; skill `ue-networking-replication` (le serveur décide, le client envoie des intentions) |
| Recul | le motif existant `FHotPointMotifRecul` (déjà réglé par la session Joueur) tiré sur la graine du tir ; retour `recul_retour_pct` | rapport §1 lignes 12 à 15 ; `Weapons/HotPointArmesDonnees.h` |
| Mise en joue (livraison 2) | `visee_duree_s` d'`Armes_Tir.csv` (déjà là : fusil 0,28 s, pistolet 0,18 s) : avancement 0 → 1, qui interpole la dispersion, la chaleur et le recul (65 % en visée) | rapport §1 ligne 18 (Warzone 270 à 350 ms) |
| Course → tir (livraison 2) | tir refusé en sprint (`tir_en_sprint` 0), puis `course_vers_tir_s` après la fin du sprint (fusil 0,21 s, pistolet 0,12 s) | rapport §1 ligne 33 (Warzone 190 à 252 ms) |
| Baisse des dégâts avec la distance (livraison 2) | déjà dans `Armes.csv` (`degats_baisse_apres_m`, `degats_baisse_pct`) et appliquée par le serveur (`UHotPointTirPack::DegatsSelonDistance`) : rien à ajouter au modèle | rapport §1 ligne 4 |

Preuve que le tirage est le même bit pour bit : `HotPoint.TR1.ModeleArme.MemeTirage` (100 tirs, états et heures variés : traits, reculs et dispersions égaux par `==`, écart d'impact 0,0 cm), `.Tricheur` (le trait du serveur `==` celui du joueur), `.Reseau` (10 tirs d'un vrai client vers un serveur dédié : 10 traits et 10 reculs égaux par `==`).

### Ce qui tourne et quand

**Rien du modèle d'arme ne tourne tant que `UHotPointTirModele` n'est pas posé sur un tireur.** Le dossier `ModeleArme/` ne contient aucun service du monde (aucun `UWorldSubsystem`), aucune commande console et aucun acteur qui se crée seul. La table `Data/ModeleArme.csv` n'est lue qu'au premier appel. Les autres dossiers de l'atelier B (`Partie/`, `Pieges/`, `Piste/`, `Progression/`) ne sont pas nécessaires au modèle : son banc n'en inclut rien.

### Fichiers à copier dans l'atelier A (tous neufs)

- `Source/HotPoint/ModeleArme/HotPointModeleArme.h`
- `Source/HotPoint/ModeleArme/HotPointModeleArme.cpp`
- `Source/HotPoint/ModeleArme/HotPointTirModele.h`
- `Source/HotPoint/ModeleArme/HotPointTirModele.cpp`
- `Source/HotPoint/ModeleArme/HotPointTireurPersonnage.h`
- `Source/HotPoint/ModeleArme/HotPointTireurPersonnage.cpp`
- `Source/HotPoint/ModeleArme/Tests/HotPointModeleArmeOutils.h`
- `Source/HotPoint/ModeleArme/Tests/HotPointTR1ModeleArmeTest.cpp`
- `Source/HotPoint/ModeleArme/Tests/HotPointTR1ModeleArmeReseauTest.cpp`
- `Data/ModeleArme.csv`
- `Content/ModeleArme/Tests/L_TR1_ModeleArme.umap` (carte vide de l'essai réseau, Git LFS ; l'essai la refait si elle manque)

Ce qu'ils lisent de l'atelier A, sans le changer : `Weapons/HotPointArmesDonnees.h` (`FHotPointMotifRecul`, `TrouverTir`), `Data/HotPointTablesJeu.h` (`TrouverArme`), `UI/HotPointTextes.h` (`HotPointUI::LireCsv`), `HotPoint.h`, `Data/Armes.csv`, `Data/Armes_Tir.csv`.

Commande : `Automation RunTests HotPoint.TR1.ModeleArme` (11 essais : Tables, Cone, Chaleur, DelaisRecul, MemeTirage, Tricheur, Personnage, Reseau, et pour la livraison 2 MiseEnJoue, CourseVersTir, ReculCumule).

**Livraison 2, mesurée contre la table à ± 5 %** (fusil d'assaut et pistolet) : `MiseEnJoue` (temps pour que la dispersion atteigne celle de la visée = `visee_duree_s` ; à mi-chemin, dispersion à mi-chemin), `CourseVersTir` (premier tir permis après le sprint = `course_vers_tir_s` ; rien en sprint), `ReculCumule` (recul cumulé sur 10 tirs à la cadence = somme du motif de la table ; retour = `recul_retour_pct`).

### Lignes d'accroche pour la session Joueur (dans `Source/HotPoint/Player/HotPointJoueurPack.h/.cpp`)

1. **Poser les deux composants** là où `UHotPointTirPack` est posé (vers la ligne 3005, bloc « le composant par lequel ce joueur annonce ses tirs ») :
```cpp
#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/HotPointTireurPersonnage.h"
// …
if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointTirModele::De(Pion))
{
	UHotPointTireurPersonnage* Tireur = NewObject<UHotPointTireurPersonnage>(Pion, TEXT("HotPointTireurPersonnage"));
	Pion->AddInstanceComponent(Tireur);
	Tireur->RegisterComponent();
	UHotPointTirModele* Modele = NewObject<UHotPointTirModele>(Pion, TEXT("HotPointTirModele"));
	Pion->AddInstanceComponent(Modele);
	Modele->RegisterComponent();
	if (UHotPointTirPack* Tir = UHotPointTirPack::De(Pion))
	{
		Modele->OnTirServeur.AddUObject(Tir, &UHotPointTirPack::ServeurTirerDuModele);
	}
}
```
(Les deux composants sont répliqués : ils existent aussi chez le joueur. Poser ce bloc **après** celui de `UHotPointTirPack`.)

2. **Les crochets du personnage**, une seule fois (par exemple dans `UHotPointJoueurPackSysteme::Initialize`, dans `HotPointJoueurPack.cpp`, où les aides `ComposantDeLaBase`, `LigneArmeDeLaBase` et `EtatDeLaBase` sont visibles) :
```cpp
UHotPointTireurPersonnage::FFournisseurs& F = UHotPointTireurPersonnage::Fournisseurs();
F.Arme = [](const APawn* P) { return LigneArmeDeLaBase(ComposantDeLaBase(P)); };
F.Visee = [](const APawn* P) { /* la visée du pack : la session Joueur la lit déjà (« WantsToAim », « Aim Timeline Position » > 0) */ return false; };
F.Sprint = [](const APawn* P) { /* le sprint du pack : son étiquette d'état, à lire par la session Joueur */ return false; };
```
**Non vérifié par moi** : le nom exact de l'état de visée et de sprint du pack (je n'ai pas le pack dans l'atelier B). Le serveur doit pouvoir lire les mêmes réponses (états répliqués du pack) : c'est lui qui contrôle l'état annoncé.

3. **Chez le joueur**, dans `UHotPointPackJoueur::AnnoncerTirDuPack` (vers la ligne 2787), avant `Tir->Annoncer(…)` :
```cpp
if (UHotPointTirModele* Modele = UHotPointTirModele::De(Pion))
{
	FHotPointResultatTir Resultat;
	EHotPointRefusTir Raison = EHotPointRefusTir::Aucun;
	if (Modele->TirerLocal(Resultat, &Raison) || Raison != EHotPointRefusTir::ArmeInconnue) // livraison 3 : arme hors du modèle → chemin du pack
	{
		return; // le modèle a envoyé lui-même le tir au serveur ; Resultat.Directions[0] = le vrai trait, Resultat.Recul = le recul
	}
	return;
}
```
Le trait que le pack dessine vient encore de sa propre précision (« CalculateAccuracy ») : pour que l'écran montre le vrai trait, la session Joueur règle la précision du pack à « parfaite » et dessine le trait et l'impact depuis `Resultat.Directions` (ou passe cette direction au graphe de tir du pack). Le recul : `UHotPointReculCamera` peut prendre `Resultat.Recul` tel quel. Le réticule : `Modele->ReticuleDeg()`.

4. **Chez le serveur**, dans `UHotPointTirPack` (en-tête) :
```cpp
/** Un tir refait par le modèle d'arme : une direction par plomb ; le modèle a déjà borné la visée (30°), donc pas de second contrôle à 30° */
void ServeurTirerDuModele(const FVector& Oeil, const FHotPointResultatTir& Resultat);
bool ServeurTirer(const FVector& DepartAnnonce, const FVector& DirectionAnnoncee, bool bDuModele = false, bool bPlombSuivant = false);
```
et dans `HotPointJoueurPack.cpp` :
```cpp
void UHotPointTirPack::ServeurTirerDuModele(const FVector& Oeil, const FHotPointResultatTir& Resultat)
{
	for (int32 I = 0; I < Resultat.Directions.Num(); ++I)
	{
		ServeurTirer(Oeil, Resultat.Directions[I], true, I > 0); // les plombs suivants ne recomptent ni la cadence ni une balle
	}
}
```
Dans `ServeurTirer` : le contrôle `if (Ecart > CVarTirAngleMax…)` devient `if (!bDuModele && Ecart > CVarTirAngleMax…)` (la dispersion de la course peut dépasser 30°) ; les blocs « cadence » et « munitions » sont entourés de `if (!bPlombSuivant) { … }`. Rien d'autre ne change : œil, compensation du retard, tracé, dégâts selon la distance.

5. Ancien chemin : sans `UHotPointTirModele` sur le pion, tout marche comme aujourd'hui (`Annoncer`, `ServeurAnnoncerTir`).

### Question pour le QG (tirs à la tête)

Nos tables n'ont **aucun multiplicateur de dégâts à la tête**. `Armes_Reglages.csv` n'a que `tir_tete_sous_sommet_cm`, une hauteur de zone de tête lue par nos anciennes armes. Le rapport propose tête ×1,75 (fusil), ×2 à 2,5 (pistolet), membres ×0,85. La règle doit être écrite dans `GAME_DESIGN.md` avant tout code (décision du chef, 16/11).

## Livraison 3 : aucun tir honnête perdu (16/11, demande du chef, 10 h 45)

### Méthode (écrite avant le code ; une seule mise en œuvre ; repères : Overwatch « favor the shooter » et Valorant : le serveur corrige, il ne jette pas un tir honnête ; Source/CS2 : numéro de commande strictement suivant)

1. **Numéro** : exactement `DernierNumeroServeur + 1`, sur l'appel fiable `ServerTirer` (Server, Reliable : tous arrivent, dans l'ordre) ; déjà vu → `NumeroDejaVu`, sauté → `NumeroSaute` (rien n'est consommé). Une fois le numéro bon, il est **consommé même si le tir est refusé plus bas** (sinon un seul refus bloquerait tous les tirs suivants de la vie), et le serveur compte ce tir refusé dans sa copie (chaleur, heure, recul, sans balle) : brûler un numéro coûte un vrai tir, on ne gagne rien à en brûler pour tomber sur une graine qui tire au centre.
2. **Visée** : `tolerance_visee_deg` = 30 pour toutes les armes (table, et 30 par défaut dans le code) ; une visée nulle ou non finie est refusée.
3. **Heure** : plus jamais un refus. Dans la fenêtre [maintenant − `tolerance_heure_s`, maintenant + un quart] et pas avant le tir précédent : celle du joueur. Sinon le serveur prend la sienne : l'heure annoncée bornée à la fenêtre ; si elle tombe trop près du tir précédent, « tir précédent + un intervalle de cadence » (la cadence reste tenable si les délais sont actifs), jamais avant le tir précédent ni après la fenêtre ; il refait le trait avec elle (son trait fait foi) et compte `NbHeuresCorrigees`.
4. **Délais** : `bDelaisActifs` sur le composant (faux par défaut, répliqué au propriétaire : le serveur décide). Faux : ni `TirerLocal` ni le serveur ne refusent pour cadence, sprint, course → tir (la cadence du pack reste seule). Vrai : comme avant.
5. **Arme** (ajouté en relisant, même règle) : le serveur voit un changement d'arme avec du retard ; l'arme d'avant reste acceptée pendant `tolerance_heure_s` (0,5 s) après le changement vu par le serveur (`IHotPointTireur::AvaitArmeRecemment`, réponse par défaut « non », remplie par `UHotPointTireurPersonnage` qui date chaque changement). Après 0,5 s : refusée.
6. **Sans sel** (début de vie, en pratique jamais : le sel part avec le composant) : `TirerLocal` tire quand même avec une graine provisoire, le serveur refait le tir avec la vraie et son trait fait foi. `TirerLocal` ne rend faux que sans tireur ou pour une arme absente de `ModeleArme.csv` (`ArmeInconnue` : le chemin du pack doit alors tirer), ou, délais actifs, pour un délai.

**Banc (16/11, 11 h 10)** : compilation verte, **47 essais HotPoint.TR1 verts sans image**, dont 15 du modèle d'arme : `Tricheur` (13 acceptés, 5 refusés, tous de tricheurs : rejoué, sauté, 40°, autre arme, visée illisible ; 20° accepté ; après un refus le tir suivant passe avec le même trait ; heure ±1 s acceptée et bornée), `Horloge` (joueur à +0,6 s puis −0,6 s : 10 sur 10, délais coupés ET actifs), `Delais` (les deux positions, chez le joueur et chez le serveur), `SansSel`, `ChangementArme`, `Reseau` (serveur dédié + 2 clients : 10 traits exacts, aucune heure corrigée, 40° et numéro sauté refusés, menteur corrigé).

### Fichiers CHANGÉS à recopier dans l'atelier A (tous dans le modèle d'arme ; rien d'autre)

| Fichier | Ce qui change |
|---|---|
| `Data/ModeleArme.csv` | `tolerance_visee_deg` = 30 pour les 8 armes (seule colonne changée) |
| `Source/HotPoint/ModeleArme/HotPointModeleArme.h` | refus `NumeroSaute` (ajouté en dernier) ; `IHotPointTireur::AvaitArmeRecemment` (réponse par défaut « non ») ; 30° par défaut |
| `Source/HotPoint/ModeleArme/HotPointModeleArme.cpp` | 30° par défaut si la colonne manque |
| `Source/HotPoint/ModeleArme/HotPointTirModele.h` / `.cpp` | numéro « précédent + 1 » consommé même refusé ; heure corrigée, jamais refusée (`GetNbHeuresCorrigees`) ; `SetDelaisActifs` / `GetDelaisActifs` (faux par défaut, répliqué au propriétaire) ; sans sel le tir part ; valeurs illisibles (NaN) traitées ; arme d'avant acceptée 0,5 s |
| `Source/HotPoint/ModeleArme/HotPointTireurPersonnage.h` / `.cpp` | date chaque changement d'arme (`AvaitArmeRecemment`) |
| `Source/HotPoint/ModeleArme/Tests/HotPointTR1ModeleArmeTest.cpp` | essais `Tricheur` réécrit, `Horloge`, `Delais`, `SansSel`, `ChangementArme` |
| `Source/HotPoint/ModeleArme/Tests/HotPointTR1ModeleArmeReseauTest.cpp` | tricheur réseau : numéros suivants, puis un numéro sauté refusé ; contrôle « aucune heure corrigée » |

**Pour la session Joueur** : la ligne d'appel devient `if (Modele->TirerLocal(Resultat, &Raison) || Raison != EHotPointRefusTir::ArmeInconnue) return;` (bloc 3 ci-dessus, déjà corrigé) : avec les délais coupés, `TirerLocal` ne rend faux que pour une arme hors du modèle, et ce tir passe alors par l'ancien chemin (le « filet par tir » du chef). Ne pas appeler `SetDelaisActifs(true)` ce soir.

**Ce que le serveur refuse encore** (aucun tir honnête dans la liste, sauf le dernier point) : numéro rejoué ou sauté ; arme ni en main ni quittée depuis moins de 0,5 s ; visée à plus de 30° ou illisible ; délais seulement s'ils sont actifs. **Risque restant, hors des 4 points** : l'œil annoncé (départ du tracé) est encore cru tel quel s'il est lisible ; en troisième personne il vaut la caméra, loin du corps, donc le serveur ne peut pas le borner sans connaître la caméra. À traiter côté tracé (`UHotPointTirPack` : borner l'œil autour de la tête que voit le serveur, longueur du bras de caméra comprise) ; je ne l'ai pas fait.

## Livraison 4 : l'œil annoncé borné (16/11, demande du chef ; sur la branche B seulement, entre dans A après l'essai de 18 h)

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Le problème** : l'œil annoncé (départ du tracé) est cru tel quel. Un tricheur peut l'annoncer à côté de sa cible ou derrière un mur, et tirer de là.

**Repères** :
- Epic, ShooterGame (`AShooterWeapon_Instant::ServerNotifyHit`) : le serveur ne prend pas l'origine du joueur, il la recalcule à partir de son propre pion.
- Counter-Strike, Valorant : l'origine est l'œil du serveur, recalé dans le temps.
- Jeux à la troisième personne (Fortnite, The Division) : le tracé part de la caméra, mais le serveur garde l'origine près du personnage.

Ici la caméra du pack est derrière le personnage. Le serveur ne peut donc pas imposer la tête : il **borne** l'œil autour d'elle, sans jamais refuser le tir (règle « aucun tir honnête perdu »).

1. **Référence** : la tête que voit le serveur (`IHotPointTireur::DonnerOeil()` chez le serveur, c'est-à-dire `GetPawnViewLocation`) et la visée du tir, déjà contrôlée à 30°.
2. **Zone permise**, dans le repère de la visée, chiffres dans la nouvelle table `Data/ModeleArmeOeil.csv` :
   - au plus `avant_max_cm` (50) devant la tête : la caméra n'est jamais loin devant ;
   - au plus `arriere_max_cm` (450) derrière : le bras de la caméra à la troisième personne, marge comprise ;
   - au plus `cote_max_cm` (150) de côté ou en hauteur : l'épaule de la caméra et la hauteur de son pivot.
3. **Mouvement pendant le retard** : chaque borne est élargie de vitesse × (retard + marge). La vitesse est celle que voit le serveur (`GetOwner()->GetVelocity()`). Le retard est le ping aller-retour du joueur (`APlayerState::GetPingInMilliseconds`), plafonné à `retard_max_s` (0,5). La marge `marge_s` (0,1 s) couvre l'image du joueur et l'envoi de son mouvement. Exemple : au sprint (600 cm/s) avec 100 ms, chaque borne gagne 1,2 m.
4. **Hors de la zone** : l'œil est ramené sur son bord, le long de la visée et de côté, et `NbOeilsCorriges` compte une correction. La direction ne change pas. Un œil illisible devient la tête.
5. **Essais** : fonction seule (`HotPointModeleArme::BornerOeil`) et composant (`HotPoint.TR1.ModeleArme.Oeil`) :
   - un œil de caméra honnête (3 m derrière, 60 cm sur le côté) reste tel quel ;
   - un œil 10 m devant est ramené à 50 cm ;
   - un œil à 4 m sur le côté est ramené à 150 cm ;
   - un coureur garde 1,5 m devant grâce à sa marge de mouvement.

**À confirmer par la session Joueur** : la longueur du bras de la caméra du pack et le décalage de son épaule. Les valeurs de la table sont des valeurs de départ prudentes.

**Fait (16/11, 11 h 22)** : 48 essais HotPoint.TR1 verts sans image, dont `ModeleArme.Oeil`. Pour l'atelier A après 18 h, fichiers changés depuis la livraison 3 :
- `Data/ModeleArmeOeil.csv` (neuf) ;
- `ModeleArme/HotPointModeleArme.h/.cpp` (bornes, `BornerOeil`) ;
- `ModeleArme/HotPointTirModele.h/.cpp` (œil borné, `GetNbOeilsCorriges`, `Vitesse` du tireur d'essai) ;
- `ModeleArme/Tests/HotPointTR1ModeleArmeTest.cpp`.

## Chose 10 — éliminé, fin de partie, interrupteur général (lot 01 n° 10 et 9, 16/11)

- `UHotPointFinPartie` (`Partie/HotPointFinPartie.h/.cpp`).
- **Éliminé** (4 vies perdues) : intention `AHotPointPartieJoueur::ServerApresElimination(bRegarder)`. « Retour au salon » envoie `OnRetourSalon` : le mode de jeu le renvoie, sans attente. « Regarder » : le serveur choisit un joueur de **son** camp encore en jeu (`GetCibleSpectateur()` sur son canal, pour la caméra), et `ServerRegarder(Cible)` est refusé pour l'autre camp ou un joueur hors jeu. Si celui qu'il regarde sort du jeu, il passe au suivant ; s'il n'y en a plus, il ne regarde personne. La radio d'équipe seulement : lot 08.
- **Fin** : juste avant le bilan, `OnVoleursNonSortis(Liste)` donne les voleurs encore dans la partie (libres, ou en attente de réapparition), ni partis ni éliminés. Le lot 05 leur retire ce qu'ils portent, sauf la poche sûre (M1), et saisit leur butin pour la police (`ServeurSignalerSaisie`, source `FinDePartie`, sans les 500 $). Le bouclage qui n'arrête que les voleurs (GD §19) est au lot 03 ; les vies le traitent déjà ainsi (`ecouter_bouclage` : voleurs seulement, hors partie sans vie perdue).
- **Interrupteur général** `regles_actives` (`Partie.csv`) : à 0, aucun des 9 services ni aucun acteur des règles n'est créé. Essai `HotPoint.TR1.Partie.Interrupteur`.
- Essais : `HotPoint.TR1.Fin.Elimine` (choix, spectateur de son camp, tricheur qui veut regarder un policier refusé, passage au suivant, plus personne, salon), `.NonSortis` (liste juste avant le bilan : le libre et celui qui attend sa réapparition ; ni le parti ni l'éliminé).
- **Pas fait** : la déconnexion avec place gardée 120 s (n° 14 : elle dépend de ce que fait le mode de jeu du pack de l'état d'un joueur qui se déconnecte, à lire chez la session Joueur) ; la mise en place avec les 3 recherchés présents (n° 12 : données de prime du lot 06).

## Chose 11 — déconnexion et retour (lot 01 n° 14, 16/11 ; règle B11, socle L10)

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** :
- Unreal lui-même : `AGameMode::AddInactivePlayer` / `FindInactivePlayer` (`GameMode.h`). Le joueur qui revient est reconnu par son identifiant en ligne et retrouve son état pendant `InactivePlayerStateLifeSpan`.
- DayZ et Rust : le personnage reste un moment sur place après la déconnexion, et on peut le prendre.
- GTA Online : la place est gardée un moment.

**Piège vérifié** (`WeakObjectPtr.h:166`) : deux références faibles vers des objets détruits sont **égales entre elles**. On ne peut donc pas retrouver les données d'un absent par son ancien `APlayerState`, détruit à sa sortie.

1. **Identité** : l'identifiant en ligne (`APlayerState::GetUniqueId()`), sinon le nom du joueur (essais, réseau local).
2. **Nouveau service `UHotPointDeconnexionPartie`** (`Partie/HotPointDeconnexionPartie.h/.cpp`).
   - Au départ d'un joueur pendant la partie jouée, avec un camp et encore en jeu (en jeu ou en attente de retour), la partie lui demande de **garder sa place**. Sinon, départ simple comme avant. Un éliminé ou un voleur parti avec le convoi n'a rien à garder.
   - **Tenu** au départ (plaqué, à terre, menotté) : arrestation confirmée d'abord (`UHotPointViesPartie::ServeurSignalerArrestationConfirmee`). Le crochet `FournisseurTenu` est posé par le lot 02 ; sans crochet, personne n'est tenu.
   - Puis, s'il lui reste une vie, il est **absent**. Pendant `deconnexion_sur_place_s` (30 s), `ServeurAbsentTenu(Identite)` (lot 02) compte une arrestation confirmée : une vie de moins ; à 0, la partie est finie pour lui.
3. **Événements, sur l'horloge de la partie** :
   - `OnAbsent(Joueur, Identite)` au départ (le joueur existe encore : son corps reste 30 s sur place, lot 08) ;
   - `OnDisparu(Identite)` à 30 s (le corps disparaît, le sac tombe : lots 05 et 08) ;
   - `OnRevenu(Joueur, Identite)` au retour ;
   - `OnAbsenceFinie(Identite, Camp, bElimine)` à `reconnexion_s` (120 s, compté depuis le départ), au bilan, ou à 0 vie : « partie quittée », comme « pas sorti » pour le lot 05.
4. **Chaque service range les données de l'absent sous son identité et les rend au nouveau joueur** :
   - vies : vies restantes et perdues ;
   - compteur : dollars, arrestations, extractions ;
   - expérience : le relevé ;
   - piste : sa chaleur et ses paliers (se déconnecter ne la lave pas) ;
   - présence : son arrivée déjà vue, donc accepté même après 15:00 ;
   - réapparition : son attente est annulée.

   Au retour, les canaux privés sont refaits. Les vies sont rendues en « attente de retour », puis il réapparaît aussitôt par la règle normale (point au hasard ou commissariat), **sans vie perdue ni écran de retour** (`UHotPointReapparitionPartie::ServeurReapparaitreSansEcran`).
5. **La place gardée** : `NbAbsents(Camp)`.
   - La présence compte les absents comme des places prises : personne ne prend sa place pendant 120 s.
   - La fin plus tôt les compte comme des voleurs encore en jeu ; elle est revue à la fin de leur absence.
   - Policier : l'IA prend sa place au bout de `remplacement_joueur_s` (90 s, comme un départ). S'il revient avant, le remplacement est annulé ; s'il revient après, `OnPlaceReprise` fait partir l'IA.
6. **Essais** `HotPoint.TR1.Deconnexion.*` (sans carte ni image) :
   - départ libre puis retour à 60 s : mêmes vies, même chaleur, même relevé, réapparu sans écran ;
   - après 15:00, un retour est accepté mais une arrivée nouvelle est refusée ;
   - place gardée : une arrivée dans le camp plein est refusée pendant l'absence ;
   - 120 s sans retour : partie quittée, place libérée ;
   - tenu au départ : une vie de moins ;
   - tenu pendant les 30 s : une vie de moins ;
   - policier : l'IA à 90 s, rendue au retour ;
   - fin plus tôt suspendue pendant l'absence du dernier voleur, puis décidée à la fin de l'absence.

## Chose 12 — la mise en place et les 3 plus recherchés (lot 01 n° 12, 16/11 ; fiche 01 ligne « Mise en place », lot 03 R8)

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** : *Hunt: Showdown* (la prime d'une cible connue, jamais sa position) et *GTA Online* (l'écran de départ montre les équipes).

1. **Le gel** : pendant la mise en place (−0:20 → 0:00), personne ne bouge. `UHotPointPartie::EstGele()` existe déjà (chose 1 : mise en place, bilan, fermeture). Elle vaut sur le serveur et chez les joueurs, puisque le moment est répliqué. Le personnage (session Joueur, lot 08) s'y tient : il ignore le mouvement et le tir tant qu'elle est vraie. Ici, seul l'essai le vérifie.
2. **Les 3 plus recherchés présents** : au début de la mise en place, le serveur classe les voleurs présents par **prime**. La prime vient du profil (lot 06), par le crochet `UHotPointRecherchesPartie::FournisseurPrime` ; sans crochet, toutes les primes valent 0 et personne n'est classé. Une prime nulle n'est jamais classée. À égalité, l'ordre d'inscription départage. Les 3 premiers deviennent n°1, n°2, n°3.
3. **Fixé pour la partie** : le rang est rangé sous l'**identité** du joueur, pour qu'un recherché qui se déconnecte et revient garde son rang. Un voleur arrivé après la mise en place n'est pas classé (« au départ », R8).
4. **Publié aux deux camps** : la liste (nom, prime, rang) passe dans l'état public répliqué (`AHotPointPartieEtat::Recherches`, `UHotPointPartie::OnRecherches` pour l'écran du lot 07 n° 19). L'annonce `RECHERCHES` part à tout le monde (« Les plus recherchés : … »), une seule fois par partie.
5. **Pour la prime (lot 03)** : `GetRang(Voleur)` (0 à 3) et `GetMajoration(Voleur)` (×1,5 pour le n°1, ×1,25 pour les n°2 et 3, ×1 sinon ; chiffres dans `Partie.csv`). Aucune position n'est jamais donnée.
6. **Essais** `HotPoint.TR1.Recherches.*` : classement par prime, rang gardé après une déconnexion, liste publiée et annonce dite, sans crochet aucune liste, gel vrai seulement pendant la mise en place.

## Chose 13 — les résultats envoyés et le serveur remis à neuf (lot 01 n° 16, 16/11 ; fiche 01 « Fermeture », B7, B8, socle L35)

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** : *Rust* et *DayZ* gardent un journal local par serveur. Le résultat d'une partie est un seul enregistrement, écrit une fois par le serveur, puis repris par le service des profils (Nakama plus tard, lot 08).

1. **Nouveau service `UHotPointResultatsPartie`** (`Partie/HotPointResultatsPartie.h/.cpp`). Il garde le bilan du compteur (`OnBilan` : gagnant, totaux, une ligne par joueur) et la liste des **parties quittées** (absences finies sans retour, chose 11). Il les assemble à la **fermeture** avec l'expérience de chacun (`UHotPointProgressionPartie::GetFeuille` : XP totale, niveau avant et après).
2. **Un enregistrement par partie** : date, heure de fin, camp gagnant, deux totaux, arrestations ; puis par joueur : identité, nom, camp, état final, vies perdues, dollars, arrestations, extractions, gagnant, XP, niveaux, « partie quittée ».
   - Un joueur parti est marqué « partie quittée » : ni bonus de victoire, ni XP de temps (B7).
   - L'enregistrement est envoyé une seule fois par `OnResultats` (serveur), pour le lot 06 (argent et XP au profil du salon) et le lot 08 (Nakama).
3. **En local tant que Nakama n'est pas là (L35)** : un fichier JSON `Saved/HotPoint/Resultats/partie_AAAAMMJJ_HHMMSS.json`, écrit par le serveur avec le module Json déjà présent (`Build.cs` inchangé). Réglage `ecrire_resultats` (`Partie.csv`, 1) pour le couper. Rien ne sort de la machine.
4. **Serveur remis à neuf** : après la fermeture, `ServeurDemarrer` relance une partie (« Rejouer » et la carte rechargée : lot 08). Chaque service se remet à zéro à la mise en place suivante : vies, compteur, absences, plus recherchés, relevés d'XP, en gardant l'XP de carrière. L'essai le vérifie sur deux parties de suite.
5. **Essais** `HotPoint.TR1.Resultats.*` :
   - une partie jusqu'à la fermeture : un seul envoi, une ligne par joueur, le joueur parti marqué « partie quittée » sans bonus, le fichier écrit et relu ;
   - deux parties de suite : la seconde repart de zéro.

## Chose 14 — l'extraction, tronc commun aux trois façons (lot 01 n° 7 et 8 en partie, 16/11 ; page 96 « Commun aux trois », fiche 01 B6, L31, M1, socle D)

Le créateur n'a pas encore choisi entre A (sorties fixes), B (appel au passeur) et C (sortie payante). **Rien de propre à une seule façon n'est codé.** Leurs réglages sont écrits en données dans `Extraction.csv`, et lus plus tard par la façon choisie.

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** :
- *Hunt: Showdown* et *Escape from Tarkov* : une sortie est un lieu fixe et une attente sur place.
- *The Division*, « Dark Zone » : l'attente annoncée et tenue sous le feu.
- *Tarkov* : sortir, c'est garder.

1. **Les points** : les lieux de type `EXTRACTION` de la carte en cours, lus dans la table des lieux (`HotPointLieuxGeometrie::LieuxDeLaCarte`). Aujourd'hui 3 dans `Lieux_VilleNeuve.csv`, 6 à placer (lot 08). Les essais posent les leurs (`ServeurDefinirPoints`).
2. **Ouvert ou fermé** : c'est ce qui diffère entre A, B et C. Le tronc commun n'ouvre rien seul : `ServeurOuvrir(Point, Groupe, JusquA)` et `ServeurFermer` seront appelés par la façon choisie (A : tout ouvert de 0:00 à 45:00 ; B : le rendez-vous du passeur ; C : un point payé). Un compteur lancé va jusqu'au bout, même si le point se ferme entre-temps (B6).
3. **Le cercle (commun)** :
   - un voleur en jeu à moins de `rayon_m` (10 m à plat, `hauteur_m` 3 m en hauteur) d'un point ouvert pour son groupe lance le compteur de `duree_s` (30 s) ;
   - le compteur appartient au **groupe** : les membres présents sortent ensemble ;
   - il se remet à zéro si plus aucun membre n'est dans le cercle depuis `sortie_remise_s` (3 s) ;
   - pendant le compteur, la traque du palier 4 s'arrête (`UHotPointPiste::ServeurDefinirPlanque`), puis reprend à la sortie du cercle.
4. **La pause (L31)** : le compteur s'arrête seulement tant qu'une force de l'ordre **debout** (ni à terre ni menottée) est à moins de `pause_forces_m` (30 m) du centre **et voit** le cercle (tracé de visibilité de son œil au centre, rehaussé de 1 m).
5. **La fin** (serveur) :
   - chaque membre présent **dépose** tout son butin, **automatiquement** (rien n'est perdu pour un oubli de touche), avec +25 % si la fin tombe après `bonus_convoi_s` (40:00 ; le pourcentage reste dans `Sac.csv`) ;
   - ce butin compte pour les voleurs (`UHotPointCompteurPartie::ServeurAjouterExtraction`, socle D) ;
   - **partir** : l'intention « je pars » (E maintenu `partir_maintien_s` = 2 s), reçue dans les 2 dernières secondes ou dans les `partir_fenetre_s` (10 s) après la fin, dans le cercle, à partir de `partir_des_s` (0 : à tout moment ; 2100 si C est choisie). Il quitte la partie avec tout ce qu'il porte (`UHotPointViesPartie::ServeurSignalerParti`, M1).
   - Le groupe ne relance pas de compteur au même point tant qu'il n'est pas sorti du cercle.
6. **Le reste du tronc** existe déjà et ne change pas :
   - le bouclage de 44:00, pour les voleurs seulement (chose 2 et forces) ;
   - qui n'est pas sorti à 45:00 perd tout sauf la poche sûre (chose 10, `OnVoleursNonSortis`) ;
   - le compteur de victoire (chose 3).

   Les lancements s'arrêtent à `fermeture_s` (45:00).
7. **Crochets** (comme pour les autres choses ; valeurs par défaut utiles en jeu) :
   - position du voleur : son pion ;
   - forces de l'ordre : les policiers joueurs en jeu et debout ; les IA viendront par le lot 03 ;
   - vue : tracé `ECC_Visibility` ;
   - groupe : chacun seul ; le lot 08 donnera les groupes (L37) ;
   - butin sorti : le `UHotPointSac` de son pion, `ServeurExtraire`.
8. **Ce que voit le joueur** : son canal privé (`AHotPointPartieJoueur::Extraction`) porte le point, le temps fait et à faire, la pause (« Pause : police en vue ») et « prêt à partir » (barre du lot 07). L'annonce à la police diffère selon la façon : le tronc ne fait qu'un événement `OnLancee` (point, groupe).
9. **Essais** `HotPoint.TR1.Extraction.*` :
   - 30 s dans le cercle : butin déposé et compté ;
   - un point fermé ne lance rien ;
   - pause par une force debout qui voit le cercle, pas par une force à terre, trop loin ou derrière un mur ;
   - remise à zéro après 3 s hors du cercle ;
   - un groupe sort ensemble ;
   - +25 % après 40:00 ;
   - partir dans la fenêtre, refusé hors cercle ou hors fenêtre ;
   - rien après 45:00 ;
   - le tracé de visibilité réel arrêté par un mur posé dans le monde d'essai.

## Chose 15 — la façon B, l'appel au passeur, écrite mais pas branchée (16/11, demande du chef ; page 96 « B »)

Le créateur n'a pas tranché. La façon B est écrite et essayée, mais **éteinte** : `Extraction.csv`, `facon` vide → le service ne fait rien. Aucune intention du joueur ni aucun écran n'y est relié. Pour l'allumer plus tard : `facon` = `B`, puis la session Joueur relie la touche du téléphone (2 s) à `ServeurAppeler`.

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** : *The Division*, « Dark Zone » (appel annoncé à tous, attente sous le feu) ; *Call of Duty DMZ* (exfiltration appelée à un point) ; page 96 B, chiffres de départ de sa table.

1. **L'appel** (`UHotPointPasseurExtraction::ServeurAppeler`, serveur) :
   - refusé si la façon est éteinte, la partie pas jouée, le joueur pas un voleur en jeu, à terre (compteur) ou tenu (crochet `FournisseurTenu`) ;
   - refusé aussi si son groupe a déjà un appel en cours, s'il est dans les `b_rappel_s` (120 s) après un passeur reparti à vide, ou après `b_dernier_appel_s` (44:00).
2. **Le rendez-vous**, choisi par le serveur : le point d'extraction le plus proche de l'appelant, à plus de `b_rdv_loin_forces_m` (150 m) de toute force de l'ordre et à `b_rdv_max_m` (600 m) au plus de lui ; s'il n'y en a aucun, le plus proche. Le groupe le connaît (`OnAppel`, annonce `PASSEUR_EN_ROUTE` à ses membres).
3. **La police**, à l'appel, sans délai du central : une zone de `b_zone_precision_m` (250 m), dont le centre est décalé au hasard autour du point (`OnAppel`, pour la carte du lot 03), et l'annonce `APPEL_EXTRACTION`. À l'arrivée : le point exact (`OnPasseurArrive`, annonce `PASSEUR_ARRIVE`).
4. **Le passeur** :
   - il arrive en `b_passeur_arrivee_s` (60 s ; `b_passeur_arrivee_convoi_s` = 30 s dès 40:00) ;
   - il ouvre alors le point **pour ce groupe seul** (tronc commun : 30 s dans le cercle, pause par une force debout qui voit) ;
   - il repart après `b_passeur_attente_max_s` (60 s) sur place, **avec ou sans eux** : un compteur pas fini est interrompu (`ServeurFermer(…, bInterrompre)`, ajouté au tronc commun) ;
   - reparti sans que personne du groupe ait déposé : nouvel appel permis seulement `b_rappel_s` plus tard.
5. **La commission**, prise sur les dollars déposés, jamais sur l'équipement : `b_commission_1_pct` (20 %) avant 15:00, `b_commission_2_pct` (10 %) jusqu'à 30:00, 0 ensuite. Elle passe par le crochet `Prelevement`, ajouté au tronc commun. Le +25 % du convoi après 40:00 reste, et la commission ne compte pour personne.
6. **Essais** `HotPoint.TR1.Passeur.*`, avec la façon forcée « allumée » :
   - rendez-vous choisi loin des forces et près de l'appelant, passeur en 60 s, dépôt avec 20 % de commission ;
   - un seul appel par groupe ;
   - reparti à vide, puis rappel refusé avant 2 min et accepté après ;
   - compteur interrompu au départ du passeur ;
   - 30 s dès 40:00, plus d'appel après 44:00, barème de la commission ;
   - refus : façon éteinte, joueur tenu.

## Chose 16 — la réserve de munitions tenue par notre serveur (16/11, demande du chef ; « suite obligatoire » de la fiche TJ1)

**Le problème mesuré par la session Joueur** (fiche TJ1, « le chargeur du serveur perdait une recharge ») : la recharge du pack passe par « AC Reload », qui exige des munitions du bon type dans son sac. Avec un sac presque vide (8 balles pour un chargeur de 30), le serveur du pack traite la demande deux fois ou pas du tout : 7 ratés sur 7, contre 0 sur 80 avec un sac garni. Le joueur, lui, reçoit ses balles. Les deux protections de ce soir ferment la panne, mais la seconde (« je recharge », annoncé par le joueur) laisse un tricheur remplir notre compte du chargeur **sans munitions**.

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** :
- *Counter-Strike* et *Valorant* : le serveur tient le chargeur et la réserve, et la recharge est un ordre qu'il exécute.
- *Call of Duty* et *Battlefield* : la recharge partielle transfère ce qui manque, dans la limite de la réserve ; tirer pendant une recharge l'abandonne s'il reste des balles.
- *Tarkov* : les munitions sont des objets du sac qui tombent à la mort.
- Unreal : `ShooterGame` (Epic) tient `CurrentAmmo` et `CurrentAmmoInClip` côté serveur, et le client n'envoie que « je recharge ».

1. **Un registre par joueur, chez le serveur seulement** (`FHotPointRegistreMunitions`, pur, sans monde, posé dans le composant `UHotPointMunitionsJoueur`) : le chargeur de chaque arme portée et la réserve par **calibre** (`Armes.csv` : `chargeur`, `rechargement_s`, `calibre` ; `Munitions.csv` : `depart`, `plafond` par calibre). Aucune nouvelle table.
2. **Ses seules entrées** :
   - **donner** : l'équipement de départ, le ramassage, l'achat hors partie ; la réserve est bornée au plafond, le reste n'est pas pris ;
   - **donner une arme** : avec son chargeur, plein par défaut ;
   - **recharger** : refusé proprement, sans aucun effet, si l'arme n'est pas en main chez le serveur, si le chargeur est plein, si la réserve de son calibre est vide, ou si cette recharge est déjà en cours (une demande doublée ne fait rien). Sinon la recharge commence, et elle finit au bout de `rechargement_s` moins `tolerance_recharge_pct` (10 %, nouvelle petite table `Data/Munitions/Registre.csv` : `Munitions.csv` est une table partagée, je n'y ajoute pas de colonne ; c'est la marge du retard du réseau). À la fin, le serveur transfère le plus petit de « ce qui manque au chargeur » et « ce qui reste en réserve » : **la recharge partielle du sac presque vide est un cas normal**. Changer d'arme coupe la recharge, sans rien transférer ;
   - **tirer** : une balle de moins. Refusé chargeur vide. Pendant une recharge : s'il reste des balles, la recharge est abandonnée et le tir part ; chargeur vide, il faut attendre sa fin ;
   - **perdre** : à la mort ou à l'arrestation confirmée, tout est retiré et rendu à l'appelant (`OnPerdues`) pour tomber au sol 4 min (`GAME_DESIGN.md` §19, lot 05).
3. **Qui fait foi** : **le registre du serveur**, toujours. Le sac du pack (chez le joueur) n'est qu'un affichage. Le composant envoie au joueur seul son état (chargeurs, réserve, recharge en cours, numéro de version), et la session Joueur recopie ces nombres dans le sac et le chargeur du pack à chaque changement (`OnEtatMunitions`). Le serveur corrige le joueur ; jamais l'inverse.
4. **Aucun tir honnête perdu** :
   - le joueur et le serveur font les mêmes opérations dans le même ordre : la demande de recharge et les tirs passent par des appels fiables, donc dans l'ordre ;
   - la tolérance de 10 % absorbe le retard : à 100 ms, le premier tir après une recharge arrive au serveur après la fin de **sa** recharge, même si la demande a pris 100 ms de plus que le tir ;
   - un tir qui arrive pendant une recharge, avec des balles au chargeur, part ;
   - la seule cause de refus d'un joueur honnête serait un affichage faux du pack : il est recopié depuis le serveur.
5. **Remplace dans `UHotPointTirPack`** (atelier A, note d'accroche plus bas) : `FHotPointChargeurTirPack` et ses deux protections. La recharge n'est plus « vue » dans l'état du pack : elle est **demandée** (`ServerRecharger`) et exécutée par le registre. Le tir demande sa balle au registre.

### Les trois questions (`createur-reflexion-par-decision`)

- **Abus** :
  - s'annoncer en recharge sans munitions : refusé, réserve vide ;
  - spammer la demande : sans effet, déjà en cours ;
  - tirer plus vite que la recharge : chargeur vide refusé, et la recharge garde son heure de début ;
  - changer d'arme pour garder une recharge à moitié faite : coupée, rien transféré ;
  - recharger 10 % plus vite que la table : c'est la seule marge laissée, pour le retard.
- **Vécu du joueur** : avec un sac presque vide, sa recharge prend ce qui reste, comme dans tous les jeux de tir, au lieu d'échouer en silence. Une balle qui part chez lui est comptée chez le serveur. À sa mort, ses munitions tombent avec son sac, et un autre peut les ramasser (§19).
- **Identité** : *POINT CHAUD* reste un jeu où le serveur décide de tout (règle du créateur). Les munitions deviennent une ressource qu'on vole, qu'on ramasse et qu'on perd, comme le butin.

### Ce qui est fait (chose 16)

- `Source/HotPoint/Munitions/HotPointMunitionsJoueur.h/.cpp` : le registre pur `FHotPointRegistreMunitions` et le composant `UHotPointMunitionsJoueur` (intention `ServerRecharger`, état envoyé au seul propriétaire, `OnEtatMunitions`, `OnPerdues`, `OnRefus`). L'arme en main se lit par `IHotPointTireur`, que le joueur du pack a déjà avec `UHotPointTireurPersonnage`.
- `Data/Munitions/Registre.csv` (neuf) : `tolerance_recharge_pct`. Le reste vient d'`Armes.csv` et de `Munitions.csv`, sans changement.
- Banc `HotPoint.TR1.Munitions.*` :
  - `Registre` : recharge pleine, partielle (8 balles pour 30), sans réserve refusée sans effet, chargeur plein, demande doublée sans effet, tir pendant la recharge, changement d'arme, plafond, perte ;
  - `Retard` : heures d'arrivée d'un joueur à 100 ms, avec 100 ms de gigue ; tricheur qui tire pendant sa recharge ;
  - `Composant` : arme pas en main refusée, tricheur sans réserve, état publié, recharge coupée par l'arme qui change, perte.
  - `Reseau` : serveur dédié + 2 clients, 100 ms et 1 % de pertes. Le joueur voit son registre ; sa demande de recharge doublée donne une seule recharge partielle (8), publiée chez lui ; sa demande sans munitions est refusée, et son tir aussi.

### Note d'accroche pour la session Joueur (`Source/HotPoint/Player/HotPointJoueurPack.cpp` de l'atelier A ; RIEN n'entre aujourd'hui)

**À copier** :
- `Source/HotPoint/Munitions/`, les 2 fichiers et `Tests/` ;
- `Data/Munitions/Registre.csv`.

Les fichiers du modèle d'arme y sont déjà (`IHotPointTireur`).

1. **Poser le composant**, juste après `UHotPointTirPack` (vers la ligne 3249), derrière un interrupteur, par exemple `HotPoint.JoueurPack.Munitions` (0 : tout reste comme aujourd'hui) :
```cpp
if (Pion && Pion->HasAuthority() && UHotPointPackJoueur::EstPionDeLaBase(Pion) && !UHotPointMunitionsJoueur::De(Pion))
{
	UHotPointMunitionsJoueur* Mu = NewObject<UHotPointMunitionsJoueur>(Pion, TEXT("HotPointMunitions"));
	Pion->AddInstanceComponent(Mu);
	Mu->RegisterComponent();
	Mu->ServeurDonnerDepart();                    // réserve de départ de Munitions.csv (ou ce que le salon donne : ServeurDonner)
	Mu->ServeurDonnerArme(TEXT("PISTOLET"));      // chaque arme du kit de départ, chargeur plein (liste : regler_pack_08_kit_depart.py)
}
```
2. **La recharge** (chez le joueur, vers la ligne 3101) : à la place de `Tir->AnnoncerRecharge(Arme)`, `if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(Pion)) { Mu->ServerRecharger(Arme); } else { Tir->AnnoncerRecharge(Arme); }`. C'est le même instant (l'état de recharge du joueur s'allume) et le même appel fiable. Le serveur ne regarde plus l'état de recharge du pack.
3. **Le tir** (serveur, `UHotPointTirPack::ServeurTirer`, vers les lignes 2709-2720) : si le composant est là, le bloc « les munitions, selon le compte du SERVEUR » devient :
```cpp
if (!bPlombSuivant)
{
	if (UHotPointMunitionsJoueur* Mu = UHotPointMunitionsJoueur::De(GetOwner()))
	{
		EHotPointRefusMunitions Raison;
		if (!Mu->ServeurTirer(NomArme, &Raison))
		{
			return Refuser(TEXT("munitions refusées par le registre du serveur"));
		}
	}
	else { /* l'ancien bloc FHotPointChargeurTirPack, inchangé */ }
}
```
   Dans `UHotPointTirPack::TickComponent` (lignes 2542-2566), le suivi de l'état de recharge du pack ne sert plus quand le composant est là : l'entourer de `if (!UHotPointMunitionsJoueur::De(GetOwner()))`. **Ce que cela remplace** : `FHotPointChargeurTirPack`, `EtatDeRechargeRetombe`, `AbandonnerRechargeSiBalles`, `ServeurRechargeAnnoncee`, et la faiblesse « recharge annoncée sans munitions ».
4. **L'affichage suit le serveur** (chez le joueur) :
   - `Mu->OnEtatMunitions` : à chaque nouvelle `Version`, recopier dans le pack le chargeur de l'arme en main et le nombre de munitions de son type dans le sac, en tenant la correspondance entre calibre (`LEGER`, `LOURD`) et objet de munitions du pack ;
   - le pack ne décide plus rien. Un pack qui croit son sac vide alors que le serveur a des balles refuserait « AC Reload » : la recopie l'en empêche ;
   - **non vérifié par moi** : le nom des objets de munitions du pack et la façon d'écrire son chargeur (je n'ai pas le pack dans l'atelier B).
5. **Mort et arrestation confirmée** (serveur) : `Mu->ServeurPerdre()`. `OnPerdues` rend ce qu'il portait, pour le sac au sol de 4 min (§19, lot 05). Le ramassage passe par `ServeurDonner` (bloqué au plafond, le reste reste au sol).
6. **Preuve à faire en A** : l'essai « chargeur » de la session Joueur (`controle_dedie_chargeur.py`), à 100 ms, avec le sac presque vide. Attendu : 0 recharge ratée et 0 tir refusé « chargeur vide » chez un joueur honnête ; la recharge à 8 balles donne 8 au chargeur.

## Chose 17 — le tir en trop : le différer au lieu de le refuser (16/11, demande du chef)

**Le problème mesuré par la session Joueur** (100 ms) : après un blocage du réseau de 0,37 s, 4 tirs arrivent dans la même image du serveur. Le seau à jetons (`FHotPointCadenceTirPack` : cadence + 5 %, 3 tirs) en refuse un. La tolérance en temps posée ce soir (0,5 s de tir, 5 balles au fusil) pardonne le réseau, mais laisse un tricheur lâcher 5 balles d'un coup en sortant d'un coin.

### Méthode (écrite avant le code ; une seule mise en œuvre)

**Repères** :
- *Overwatch* (GDC 2017, Tim Ford) : le serveur garde une file d'entrées par joueur et l'écoule à son rythme. Il ne jette pas une entrée arrivée en paquet ; il la traite à son tour.
- *Counter-Strike* : chaque tir est jugé à l'heure où il a été tiré, avec un plafond de remontée (`sv_maxunlag`).
- Notre remontée : 0,5 s (`Tir.csv`, `rembobinage_max_s`).

1. **Une file par tireur** (`FHotPointFileTirs`, pur, dans le modèle d'arme). Un tir qui arrive part tout de suite si son tour est venu. Sinon il **attend son tour**, au lieu d'être refusé.
2. **Le tour** : jamais deux tirs exécutés à moins d'un intervalle de cadence, `1 / cadence_par_s`, raccourci de `marge_cadence_pct` (10 %, nouvelle petite table `Data/ModeleArmeFile.csv`).
   - Chaque tir reçoit sa place : le plus tard de « place du tir précédent + un intervalle » et « son arrivée ».
   - Après un silence, il n'y a donc **aucun crédit accumulé** : un tir qui arrive part tout de suite, les suivants s'étalent à la cadence.
3. **La borne** : un tir n'est accepté que si sa place est à `file_max_s` (0,5 s) au plus de son arrivée, ce qui fait 0,5 s de tir en attente (4 tirs au fusil). Au-delà, refusé (`FilePleine`), et rien n'en est compté.
4. **Jugé à son heure** : chaque tir exécuté est jugé à **l'heure où il a été tiré**, bornée à `remontee_max_s` (0,5 s) avant l'exécution.
   - Chemin du modèle : l'heure du tir déjà bornée par le modèle (`FHotPointResultatTir::HeureTirS`, nouveau).
   - Chemin du pack : arrivée moins l'aller simple (moitié du retard aller-retour).
5. **Avec le modèle d'arme** : `UHotPointTirModele::bFileDeTirs` (faux par défaut : rien ne change dans A tant que la session Joueur ne l'allume pas).
   - Allumée : le modèle contrôle et refait le tir à la réception (numéro, visée, état, trait), puis met le résultat dans la file. `OnTirServeur` part à son tour, avec `HeureTirS` pour la remontée.
   - `bDelaisActifs` reste faux : la file **remplace** le contrôle de cadence par un refus. Les délais sprint et course → tir n'en dépendent pas.
6. **Avec la réserve de munitions** : la balle est retirée **à l'exécution**, par celui qui trace (`UHotPointMunitionsJoueur::ServeurTirer`, dans `UHotPointTirPack`). Un tir refusé par la file ne coûte donc rien. Un tir en file quand le chargeur se vide est refusé à son tour, chargeur vide : un honnête ne tire pas plus que son chargeur.
7. **Essais** `HotPoint.TR1.FileTirs.*` :
   - 4 tirs dans la même image après un silence : 4 comptés, étalés à la cadence, chacun jugé à son heure ;
   - tricheur qui envoie 10 tirs d'un coup : 1 tout de suite, 4 en file, 5 refusés, jamais deux à moins d'un intervalle ;
   - réseau simulé à 100 ms, avec gigue et 1 % de pertes (paquet perdu renvoyé un aller-retour plus tard), 50 chargeurs et leurs recharges : aucun tir honnête refusé, chacun jugé à son heure ;
   - le modèle avec la file : 4 annonces dans la même image, 4 `OnTirServeur` étalés, chacun avec l'heure de son tir.

### Note d'accroche pour la session Joueur (`UHotPointTirPack`, atelier A ; rien aujourd'hui)

**À copier** :
- `ModeleArme/HotPointFileTirs.h/.cpp` (neufs) ;
- `ModeleArme/HotPointModeleArme.h/.cpp` (`HeureTirS`, `FilePleine`) ;
- `ModeleArme/HotPointTirModele.h/.cpp` ;
- `ModeleArme/Tests/HotPointTR1FileTirsTest.cpp` ;
- `Data/ModeleArmeFile.csv`.

1. **Chemin du modèle** : juste après avoir posé `UHotPointTirModele`, `Modele->SetFileDeTirs(true)`.
   - Dans `ServeurTirerDuModele`, le contrôle de cadence de `UHotPointTirPack` ne s'applique plus aux tirs du modèle : la file les étale déjà.
   - La remontée des cibles se fait à `Resultat.HeureTirS` (heure commune, c'est-à-dire l'heure du serveur), au lieu de « maintenant moins le retard aller-retour ».
2. **Chemin du pack** (tirs annoncés sans le modèle) : un `FHotPointFileTirs` par composant remplace `FHotPointCadenceTirPack` et sa tolérance de 0,5 s de ce soir.
   - À la réception, `File.Recevoir(Id, Maintenant, Maintenant - AllerSimple, cadence_par_s)`, avec l'aller simple égal à la moitié du retard aller-retour mesuré par le moteur. Garder le départ et la direction sous `Id`.
   - Faux : refuser (« file pleine »).
   - À chaque image, `File.Traiter(Maintenant, …)` appelle le tracé de ce tir, jugé à l'heure rendue.
3. **Munitions** : la balle est retirée au moment du tracé (`UHotPointMunitionsJoueur::ServeurTirer`), jamais à la réception.
4. **Preuve à faire en A** : l'essai réseau de ce matin (blocage de 0,37 s) : les 4 tirs comptés, 0 refus « cadence ».

## Note courte : intégrer Partie, Pièges, Piste, Progression dans l'atelier A (après l'essai de 18 h)

**Dossiers** : `Source/HotPoint/Partie/` (dont `HotPointDeconnexionPartie` et `HotPointRecherchesPartie`, 16/11), `Piste/`, `Pieges/`, `Progression/` (avec leurs `Tests/`) ; tables `Data/Partie/Partie.csv`, `Data/Partie/PartieMoments.csv`, `Data/Partie/Extraction.csv` (nouvelle), `Data/Interface/Annonces.csv`, `Data/Piste.csv`, `Data/PisteReglages.csv`, `Data/Signalements.csv`, `Data/Dispositifs.csv`, `Data/Pieges.csv`, `Data/Progression.csv`, `Data/Experience.csv` ; carte d'essai `Content/Partie/Tests/L_TR1_Partie.umap` (refaite par l'essai si elle manque). Aucune ligne d'accroche dans le code existant.

**Ce qui se crée seul dans chaque monde de jeu** (serveur et clients ; jamais dans l'éditeur hors jeu) :
- 14 services du monde : `UHotPointPartie`, `UHotPointExtractionPartie` (chose 14), `UHotPointPasseurExtraction` (chose 15, éteint), `UHotPointViesPartie`, `UHotPointCompteurPartie`, `UHotPointReapparitionPartie`, `UHotPointPresencePartie`, `UHotPointFinPartie`, `UHotPointDeconnexionPartie` (chose 11), `UHotPointRecherchesPartie` (chose 12), `UHotPointResultatsPartie` (chose 13), `UHotPointPiste`, `UHotPointPieges`, `UHotPointProgressionPartie`.
- Chez le serveur : 1 acteur répliqué envoyé à tous (`AHotPointPartieEtat` : moment, horloge, compteur des camps ; 4 mises à jour par seconde au plus), et, par joueur inscrit, 3 acteurs envoyés à lui seul (`AHotPointPartieJoueur`, `AHotPointPisteJoueur`, `AHotPointProgressionJoueur`), qui ne bougent que sur un événement.
- Les pièges : rien tant qu'aucun `AHotPointPiege` n'est posé sur la carte.

**Ce que `Jouer.bat` verrait changer (carte `L_VilleNeuve`, mode de jeu du pack)** :
1. La partie démarre seule (`cartes_auto` = `L_VilleNeuve`) : horloge de -0:20 à 46:00. Au départ et à 0:00, elle recale l'état-major existant (`UHotPointForces::ServeurCaler`). Effet visible : ses heures (sirène 35:00, assaut 40:00, militaires 44:00, arrestations 45:00) arrivent environ 20 s plus tard qu'aujourd'hui (la mise en place compte).
2. Annonces, vies, compteur, bilan, XP : envoyés aux joueurs, mais **aucun écran ne les montre encore**. Rien de visible, seulement le journal (`LogHotPoint`).
3. Une arrestation confirmée de l'ancienne prison coûte une vie (`ecouter_prison`) ; à la 4e, le joueur est « éliminé » sans rien de visible (aucun renvoi). Aucune téléportation : aucun point de réapparition n'est posé sur la carte.
4. Piste : sous le joueur du pack, rien tant qu'un palier ne lui est pas donné. Si son état de joueur est un `AHotPointEtatJoueur` au palier 3 ou 4, les policiers IA reçoivent en plus une zone de 100 m toutes les 10 s (`diffuser_zone_core`), à côté de l'ancienne zone de la chaleur (`UHotPointChaleur::DonnerLaZone`).
5. Présence : un joueur arrivé après 15:00 est marqué hors jeu, sans renvoi ; l'inactivité ne retire personne tant que le pont n'envoie pas d'intentions.
6. Fin : à 45:00, bilan puis fermeture ; rien ne fige les joueurs (`EstGele` n'est lu par personne encore).
7. Déconnexion (chose 11) : un joueur qui quitte pendant la partie devient « absent » 120 s. Rien de visible : le mode du pack détruit son personnage à la sortie, donc pas de corps sur place tant que le lot 08 ne le garde pas. S'il revient à temps, il retrouve ses vies et réapparaît par la règle normale (téléporté seulement si des points de réapparition sont posés).
8. Plus recherchés (chose 12) : sans le crochet de prime du lot 06, personne n'est classé, et rien n'est annoncé ni affiché.
10. Extraction (chose 14) : les 3 points de `L_VilleNeuve` sont lus, mais **aucun ne s'ouvre** tant que la façon choisie par le créateur (A, B ou C) n'est pas codée ; rien ne change en jeu.
9. Résultats (chose 13) : à chaque fermeture (46:00), un fichier `Saved/HotPoint/Resultats/partie_….json` est écrit dans l'atelier A (`ecrire_resultats` = 0 pour le couper) ; aucun profil n'est encore crédité (lot 06).

**Comment le couper par un réglage (sans compiler)** :
- **Tout** : `Data/Partie/Partie.csv`, `regles_actives` = 0 → aucun des 14 services ni aucun acteur n'est créé (essai `HotPoint.TR1.Partie.Interrupteur`).
- **Garder les services au repos** : `cartes_auto` vide → la partie ne démarre jamais seule, et sans partie jouée rien ne bouge (ni vie, ni compteur, ni piste, ni présence). Pour essayer : commande `HotPoint.Partie.Demarrer`.
- **Par pièce** : `caler_forces` = 0 (l'état-major garde son horloge), `ecouter_prison` = 0, `ecouter_bouclage` = 0, `executer_reapparition` = 0, `ecrire_resultats` = 0 (`Partie.csv`) ; `diffuser_zone_core` = 0 (`PisteReglages.csv`).

**Ma recommandation pour la première intégration** : copier tel quel, avec `cartes_auto` vide. `Jouer.bat` ne change alors en rien, et les essais `HotPoint.TR1` tournent dans A. On remet `L_VilleNeuve` quand la session Joueur a branché la mort, l'arrestation et les écrans.

## Journal

- 15/11 23:05 — étape 0 : copie, branche, compilation, T04.
- 15/11 23:30 — chose 1 : chef d'orchestre, 7 essais verts.
- 15/11 23:36 — chose 2 : vies, 10 essais verts.
- 16/11 10:27 — livraisons 1 et 2 du modèle d'arme pour l'atelier A : banc autonome (11 essais), composant pour le personnage du pack, lignes d'accroche ; 40 essais verts.
- 16/11 09:44 — chose 9 : arrivée en cours et inactif ; 35 essais verts.
- 16/11 09:35 — chose 8 : modèle d'arme côté serveur ; 33 essais verts (branche des sessions fusionnée dans la copie, conflits de noms de la compilation groupée corrigés).
- 16/11 00:05 — choses 3 à 7 : compteur et victoire, réapparition, piste, pièges, expérience ; 27 essais verts. Entre 23:41 et 23:59, attente de la charge lourde de la session Joueur (un essai d'une minute lancé par erreur à 23:42, avant d'avoir lu sa ligne).
