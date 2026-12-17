# POINT CHAUD : état du projet au 15/12/2026

> Écrit le 13/12 par la session Claude Code de la migration 5.9, mis à jour le 15/12 par la session chef (nouveau joueur de Codex ; point pour le QG : `TASKS/QG-POINT-15-12.md`), d'après `TASKS/_JOURNAL.md`, les fiches et les comptes rendus cités. « Fait » veut dire essai automatique vert et preuve regardée (`AGENTS.md` §8) ; ce qui n'est pas vérifié est écrit tel quel. Le détail de chaque ligne est dans le journal ou la fiche citée.

## 1. L'objectif

- **Le jeu** (`TASKS/PRODUCTION-AAA/00_VISION.md`) : jeu de tir à extraction, police contre voleurs, 7 contre 7 (places vides tenues par des policiers IA), parties de 40 min + 5, serveur dédié qui décide de tout. Ville française stylisée de 1,5 km² où chaque bâtiment s'ouvre ; le voleur prépare son coup au salon, cambriole des lieux piégés et ne garde que ce qu'il extrait ; chaque délit laisse une piste que suit la police. Style : dessin animé stylisé et mûr (`STYLE.md`).
- **La barre** : « triple A » en 10 critères mesurables (`00_VISION.md`). Chaque sensation (conduite, tir, saut…) n'est finie qu'avec la note sur 20 du créateur.
- **Le chemin** (`TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md`) : J1 un joueur complet → **J2 première partie complète à 2 PC** (jalon en cours) → J3 partie 7 contre 7 avec IA → J4 salon habillé → J5 version montrable. Estimation : environ 830 h jusqu'à J2 compris, marge comprise ; aucune n'est mesurée.

## 2. Ce qui est fait

**Moteur et outillage**
- Projet passé sous **Unreal 5.9** (`HotPoint.uproject` : 5.9), tâches 0 à 7 et 12 de la migration vertes (`Docs/Migration-5.9/`) : compilation éditeur et jeu, éditeur et serveur MCP (port 18765), 851/851 Blueprints du pack joueur compilés après réparation de 5 Blueprints Mutable, 373 essais rejoués (368 verts, rouges expliqués au §4), scripts Python passés à Python 3.13.
- Plantage d'animation de la 5.9 corrigé le 12/12 (`ABP_SandboxCharacter` calcule son animation sur le fil du jeu).

**J1 — un joueur complet** (tout vert en réseau, serveur dédié + 2 clients à 100 ms / 1 %)
- Tir décidé par le serveur (dégâts, chargeur, recharge, dispersion, file de tirs, retard compensé), client tricheur refusé (`HotPoint.L02.Tricheur`, 264 portes du pack fermées sauf une liste blanche).
- Une seule vie, armure (gilet volé à un policier), soins, tirs à la tête, à terre / relever / abandonner / mort, plaquage, menottes, délivrance, se rendre, arrestation, perte de tout à la mort (poche sûre gardée).
- Voitures : vol d'une voiture garée (la police ne vole pas), points de vie, états, balles, **moteur cassé** ; client tricheur des voitures refusé (61/61).
- Écrans d'état (à terre, plaqué, menotté) et interface noir et or.
- **Conduite : 20/20, drift 20/20 (créateur, 30/11), réglages gelés.** Tir et saut : « tout marche super bien » (créateur, 29/11, sans note chiffrée ; dernière note du joueur : 15,9/20 le 15/11).

**J2 — première partie à 2 PC** (étapes 1 à 3 faites, 4 commencée)
- Carte : la **Ville Neuve** (1,5 km², faite par programme) est la seule carte ; casse de la carte verte.
- Partie qui démarre seule, horloge du serveur, bandeau des camps, 4 vies à l'écran, réapparition sur points sûrs, écran « Retour en jeu » avec choix dans la réserve.
- Lanceur et écran titre (titre à 10,4 s), écrans de chargement avec astuces.
- Compteur des camps, barre de balance, « flash info » écrit (aucune voix).
- Commissariat creux et meublé (bleu police, néons, 62 meubles).
- Police : ne vole rien ; piste du délit (nom du lieu sur l'alarme, vu par un policier, planque longue).
- Réanimation chez 8 médecins clandestins, 2 vies pour le policier, bonus RENFORT au camp en sous-nombre ; équilibrage des prix, butins et XP posé le 10/12.

**Nouveau joueur à pied (Codex, 13-14/12) — validé par le créateur et réuni au projet principal le 17/12**
- Pack FPS multijoueur du créateur (`MultiplayerFPSKIT`, copie nettoyée hors Git) branché à la place de `RPG_Engine` : corps, gestes, effets et sons du pack ; tir, munitions, dégâts, vies et équipement restent ceux de POINT CHAUD, décidés par le serveur. Les 37 appels du pack vers le serveur sont bloqués (le pack laissait le client choisir cible et dégâts).
- Marche 410, course 500, glissade, saut, visée, fusil et pistolet ; vue subjective et vue de dos (C). 118/118 essais automatiques (14/12) ; série réseau serveur dédié + 2 clients à 100 ms / 1 % verte (tir, chargeur, rafales, dispersion, tête, tricheur, vie, à terre, perte, réanimation, gilet, soins, sac, menottes, plaquage, vol, dégâts des voitures), preuves cumulées sur plusieurs compilations. Détail : `TASKS/CODEX-mission-nouveau-joueur.md` (§14 : réunion du 17/12).
- 17/12 : créateur « Codex a fait du bon travail […] faut continuer celui qu'il a créé » ; branche réunie, pack copié dans `Content/MultiplayerFPSKIT` (hors Git), 138/138 essais, réseau 100 ms / 1 % vert, garage vert.
- **Pas fait** : note sur 20 du créateur ; preuve sans l'ancien pack ; retrait de `RPG_Engine`.

**Autour du code**
- 64 voitures importées, fiche `TASKS/TC1-voitures.md`.
- 24 sons validés (`Docs/Sons/valides/`), direction sonore écrite ; **aucun son branché dans le jeu**.
- Plan de production complet (8 fiches, tables, simulateur de l'économie, 105 pictogrammes) dans `TASKS/PRODUCTION-AAA/`.

## 3. Ce qui n'est pas fait

**Migration 5.9 (`Docs/Migration-5.9/MIGRATION-5.9.md`)** : tâches 8 (rendu et performance), 9 (jeu à deux et version jouable), 10 (Ibrahim), 11 (documents ; en partie fait le 13/12) et 13 (rapport). Personne n'a encore joué en 5.9 : le tour du joueur à la main et la personnalisation du personnage (Mutable) en jeu ne sont pas vérifiés.

**J1** : `08.19` banc 14 joueurs + 7 IA **non tenu**. Ce PC fait tourner 5 clients empaquetés au plus ; serveur à 9,5–10,4 ms à 5 joueurs, environ 18 ms estimés à 14, non mesuré.

**J2, dans l'ordre du plan** : `03.4`, `03.5` (ce que voient la police et le voleur) ; `04.3` à `04.5` (pièges, alerte au lieu exact, supérette piégée) et `08.32` (coques de la supérette et de la bijouterie) ; `05.4` départ équipé, `08.11` voiture de départ, `01.7` extraction et `01.8` convoi (règle à revoir : `96_EXTRACTION-A-TOUT-MOMENT.md`), `07.14` ; fin de partie, bouclage, éliminé, victoire et bilan, XP du serveur, mini-carte, voiture de police, voiture saisie, feu et explosion ; essai privé à 2 PC ; **partie entière de 45 min jouée par le créateur**.

**J3, J4, J5** : pas commencés (forces SWAT et armée, lieux à braquer, circulation, police IA en voiture, radar, salon et ses 12 écrans, receleur, grands coups, langues, Nakama, mise en relation…).

**Joueur à pied : nouveau joueur en service** (décision du créateur, 13/12, validé le 17/12) : réuni et vert dans le projet principal (§2) ; restent la note sur 20, le déménagement de nos fichiers rangés dans `Content/RPG_Engine/` (mini-carte, barres, touches), puis le retrait de l'ancien pack par la quarantaine. `ARCHITECTURE.md` (ligne du joueur à pied) et `README.md` nomment encore `RPG_Engine` : à corriger (demandé au QG).

**Autres** : sons à brancher ; règles de partie de l'atelier B copiées mais pas toutes branchées (`TASKS/TR1-regles-atelier-b.md`) ; objets 3D du commissariat (3 meubles générés non validés : nouvelle méthode dans `TASKS/TM2-methode-civils.md` §8).

## 4. Problèmes connus

| Problème | Où en est-on | Source |
|---|---|---|
| `TM3.Vitres.Reseau` rouge : chez l'invité, son personnage est 12 à 19 m à côté de celui du serveur après le déplacement d'office de l'essai | cause non trouvée ; peut venir de la 5.9 | `Docs/Migration-5.9/tache6_essais.md` |
| Plantage d'animation en 5.9 | corrigé, vu vert sur 4 parties d'essai ; non prouvé à 100 % (une fois sur deux avant), non mesuré à 14 joueurs | idem, §4 |
| Essai réseau « à terre » rouge sur le seul retour : il s'arrête 13 s après la mort, l'écran de retour dure 10 à 20 s | essai à rallonger | idem |
| `TSA.Calcul`, `TSA.Donnees` cherchent des lieux de l'ancien plan de ville | essais à mettre à jour | idem |
| `TP1.Donnees.Armes` rouge depuis le 14/11 | ancien, non traité | idem |
| `S13.Charge14` rouge en passage complet, vert seul | charge du PC | idem |
| À-coups du serveur (une image de 0,2 à 0,6 s), présents avant la 5.9 | non traité | journal |
| Erreurs Python de NarrativePro au démarrage (sans effet en jeu), `MatchSubstring` périmé dans `DefaultEngine.ini` | non traité | `Docs/Migration-5.9/ouverture.md` |
| `UMGToolSet` absent en 5.9 : 8 scripts de menus de novembre l'utilisent en second recours | sans effet tant que le premier chemin marche | `Docs/Migration-5.9/tache7_python.md` |

## 5. Ce qui attend le créateur

- Ses choix : extraction à tout moment (`96`, B conseillé : l'appel au passeur) ; gestes de l'arrestation (Mixamo oui ou non, `97`) ; lustre de la bijouterie (1, 2 ou 3) ; « oui niveau 5 » (policier débloqué plus tôt) ou non ; sa note des voitures (planche TC1) ; son choix parmi 3 images pour les objets du commissariat ; les ambiances sonores où l'on comprend des mots.
- « GO effacement » des quarantaines (`D:\Hot Point\HorsProjet\quarantaine_*`) ; sans lui, rien n'est effacé.
- Passer à Ibrahim les 6 fichiers du pack `RPG_Engine` réparés en 5.9 (hors dépôt) : 5 Blueprints Mutable et `ABP_SandboxCharacter`.
- Jouer le nouveau joueur avec `Tools\Jouer.bat` (sur D, il appelle la copie de Codex) et le noter sur 20 : tir, déplacement, saut.

## 6. Comment on travaille (rappel des faits ; les règles sont dans `CLAUDE.md` et `AGENTS.md`)

- **Branches** : `main` = état du 13/12. Nouveau joueur : `agent/codex/nouveau-joueur` (copie de travail `C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2`). Branche de travail des sessions Claude Code : `agent/claude/TM3-ville-neuve` ; enregistrer avec `python -I -B Tools/enregistrer.py "message" <fichiers> --pousser`. Travail de Codex : `agent/codex/P1-P5-UE59` (plan P1 à P5 dans `TASKS/Codex-P1-P5-UE59.md` sur cette branche, non fusionné).
- **Unreal** : un seul à la fois. Avant tout Unreal ou compilation, lire puis écrire dans la file `D:\Hot Point\HorsProjet\FILE-UNREAL.md`. Compilation éditeur fermé : `Build.bat HotPointEditor Win64 Development -Project="D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex` (moteur `C:\Users\Ahramd\Epic Games\UE_5.9`). Écrire dans Unreal par le MCP (port 18765).
- **Essais** : `Tools/lancer_tests.ps1 -Filtre <HotPoint.X> -Dossier <d>` ; réseau : `Tools/joueur/essai_serveur_dedie.ps1 -Deroule <perte|menottes|unevie|reanimation|tir|…> -Retard 100 -Pertes 1 -Port 17777` (réglages par essai : `Docs/Migration-5.9/tache6_essais.md`).
- **Pièges connus de l'outillage** : `Docs/Passation/memoire-claude/hotpoint-outillage-pieges.md`.
