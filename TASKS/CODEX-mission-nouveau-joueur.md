# Mission de Codex : remplacer le joueur à pied (tir, armes, déplacement) par le nouveau système du créateur

> Décision du créateur, 13/12/2026 : le pack `RPG_Engine` (base actuelle du joueur à pied) est remplacé par un nouveau système qu'il fournit, qui contient déjà le multijoueur. Codex fait ce remplacement. Fiche écrite par la session Claude Code de la migration 5.9, d'après l'état du dépôt au 13/12 ; elle ne crée aucune règle : celles qui s'appliquent sont citées avec leur source.

## 1. Le but

Le joueur à pied du jeu (déplacement, saut, visée, armes, tir, rechargement) passe du pack `RPG_Engine` au **nouveau système du créateur**. À la fin :
- le jeu se lance par `Tools\Jouer.bat` avec le nouveau joueur, sur la Ville Neuve ;
- **toutes les règles déjà faites marchent encore avec lui** (liste au §3) ;
- le serveur décide toujours de tout (règle « Multijoueur d'abord », `CLAUDE.md`) ;
- le créateur note la sensation sur 20 (tir, déplacement, saut).

**Hors mission** : la conduite (`Plugins/DriftVehicleKit`, notée 20/20 et gelée), la ville, les voitures, l'interface en dehors des écrans du joueur.

## 2. Ce qui existe aujourd'hui (à lire avant de toucher)

- **Le pack actuel** : `Content/RPG_Engine/` (3,9 Go, sur le PC du créateur, **hors dépôt**). Son animation vient du motion matching d'Epic (`ABP_SandboxCharacter`).
- **Notre code branché dessus** : 28 fichiers de `Source/HotPoint/`, surtout `Player/HotPointJoueurPack.cpp` / `.h` (5 208 lignes). Les autres : `Player/` (ATerrePack, Touches, BancJoueur, CorpsEssai), `ModeleArme/`, `Weapons/HotPointSante.cpp`, `Equipement/HotPointPriseGilet.cpp`, `Sac/HotPointSac.cpp`, `Prison/HotPointSoins.cpp`, `Reseau/HotPointPiloteReseau.*`, `Personnages/HotPointApparenceEtat.cpp`, `UI/` (InterfaceJeu, MenuPause, MenusPack, essai TU1), essais `Tests/HotPointL02*`, `Player/Tests/HotPointTJ1ChaleurTest.cpp`, `ModeleArme/Tests/HotPointTR1ModeleArmeTest.cpp`. Liste exacte : `grep -rl "JoueurPack\|RPG_Engine\|BP_RPG" Source`.
- **Les chiffres** : `Data/Armes*.csv`, `Tir.csv`, `TirTete*.csv`, `Sante.csv`, `ModeleArme*.csv`, `Indices_Armes.csv`, `PortesServeurPack.csv` (liste blanche des appels « - Server » du pack actuel).
- **L'historique du joueur** : `TASKS/TJ1-joueur-rpg-engine.md`, `TASKS/GRILLE-arme-visee-deplacement.md` (65 paramètres), `TASKS/RECHERCHE-arme-fps-1511.md`, `TASKS/AUDIT-joueur-etat-1511.md`, fiche 02 de `TASKS/PRODUCTION-AAA/`. Notes du créateur : `Docs/Passation/memoire-claude/createur-verdict-conduite-style.md`, `hotpoint-joueur-vue-arme-1511.md`, `hotpoint-joueur-reseau-1511.md`.

## 3. Ce qui doit marcher encore à la fin (tout est vert aujourd'hui)

Tir décidé par le serveur (dégâts, chargeur, recharge, dispersion, file de tirs, retard compensé, tête ×1,25) ; client tricheur refusé ; une seule vie, à terre 2 min 30, relever, abandonner, mort, réanimation chez les médecins ; armure (gilet pris à un policier), soins ; plaquage, menottes, délivrance, se rendre, arrestation ; sac et perte de tout à la mort (poche sûre gardée) ; vol d'une voiture garée (la police ne vole pas), monter et descendre des voitures ; écrans d'état (à terre, menotté…), vies, réapparition et écran « Retour en jeu ».

**Les essais qui le prouvent** :
- automatiques : `Tools/lancer_tests.ps1 -Filtre <filtre> -Dossier <d>` avec `HotPoint.L02`, `HotPoint.JoueurPack`, `HotPoint.TL1`, `HotPoint.TR1`, `HotPoint.T06a`, `HotPoint.L03`, `HotPoint.TU1` (relevé de référence 5.9 : `Docs/Migration-5.9/tache6_essais.md`, 368 verts sur 373, rouges expliqués) ;
- réseau (serveur dédié + 2 clients, 100 ms / 1 %) : `Tools/joueur/essai_serveur_dedie.ps1 -Deroule <x> -Retard 100 -Pertes 1 -Port 17777`, bilan `python -I -B Tools/joueur/bilan_<x>.py <dossier>`, pour `tir`, `chargeur`, `rafales`, `dispersion`, `degats`, `tete`, `tricheur`, `unevie`, `aterre`, `perte`, `menottes`, `plaquage`, `reanimation`, `gilet`, `soins`, `sac`, `vol`, `reception` (réglages par déroulé : `tache6_essais.md`). La règle du créateur, toujours en vigueur : essai réseau automatique à chaque changement de tir, d'arrestation ou de police (`CLAUDE.md`).

## 4. Comment travailler (règles existantes, avec leur source)

- **Lire d'abord** : `README.md`, `ETAT-DU-PROJET.md`, `CLAUDE.md`, `AGENTS.md`, `TASKS/CONSIGNE.md`.
- **Le pack du créateur** : on l'intègre, c'est tout ; interdit de chercher sa provenance, d'ouvrir ses `.rar`, de suivre ses liens, de lire ses licences ; l'original n'est jamais modifié, on travaille sur une copie ; dossier ajouté à `.gitignore` ; contrôle du mot interdit `python -I -B Tools/nettoyage/nettoyer_pack.py <dossier>` (`CLAUDE.md`, `TASKS/CONSIGNE.md`). Un pack nouveau arrive d'abord dans `D:\Hot Point\A_trier\` (`TASKS/CONSIGNE.md`).
- **Se renseigner avant de faire** : méthode et sources écrites dans la fiche, une seule mise en œuvre, mesure ; pas d'essais à tâtons (`CLAUDE.md`). Une base par système (`ARCHITECTURE.md` §5) : à la fin, un seul joueur à pied dans le jeu.
- **« Fait »** = essai automatique vert ET preuve regardée ; dire ce qui n'est pas vérifié (`AGENTS.md` §8).
- **Unreal 5.9** (`C:\Users\Ahramd\Epic Games\UE_5.9`) : un seul Unreal à la fois, file `D:\Hot Point\HorsProjet\FILE-UNREAL.md` (ligne de début et de fin) ; compilation éditeur fermé ; une classe Unreal se vérifie dans les en-têtes 5.9, chemin cité (`CLAUDE.md`).
- **Git** : dépôt `ahrmad08000-hue/HOT-POINT-V2`. Travailler sur une branche à soi partie de `origin/main` (par exemple `agent/codex/nouveau-joueur`) ; la copie de travail `D:\Hot Point\Codex-P1-P5-59` porte encore l'ancien historique (repartir du nouveau dépôt). Petits commits en français ; jamais de `push --force` sur `main` ; aucun fichier non suivi par Git effacé : on le déplace en quarantaine dans `D:\Hot Point\HorsProjet\` (`AGENTS.md` §7). Le pack `RPG_Engine` n'est retiré du projet qu'une fois le nouveau joueur vert partout, et par la quarantaine.
- **Parler au créateur** : français simple, court, chaque message finit par « Ce que vous devez faire » (`CLAUDE.md`).

## 5. Ordre proposé

1. Lire le nouveau système : ce qu'il fait en réseau (qui décide des tirs, des dégâts, du déplacement : serveur ou client ?), ses classes, ses entrées. Écrire dans cette fiche le tableau « fonction de notre jeu → où elle se branche dans le nouveau système ».
2. Faire la liste des points où le nouveau système laisse le client décider, et dire comment le serveur reprendra la main (comme `PortesServeurPack.csv` pour l'ancien).
3. Brancher le nouveau personnage et rebrancher nos règles (§3), une famille à la fois, essais du §3 à chaque étape.
4. Faire jouer le créateur : note sur 20 du tir, du déplacement et du saut.
5. Retirer l'ancien pack par la quarantaine ; mettre à jour `ETAT-DU-PROJET.md` et `TASKS/_JOURNAL.md`.

## 6. Journal de la mission

*(À tenir par Codex : date, ce qui est fait, preuve, ce qui reste.)*
