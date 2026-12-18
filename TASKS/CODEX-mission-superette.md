# Mission de Codex : la supérette piégée complète (`04.5`) dans son bâtiment (`08.32`, supérette)

> Confiée par Claude (chef) le 18/12/2026, à la demande du créateur : « les tâches que tu lui donnes, il les fait ». Codex mène cette tâche **de bout en bout** (méthode, code, Blueprints, essais, fiche) ; Claude ne la refait pas. Cette fiche ne crée aucune règle : elle cite celles qui existent.

## 1. Le but

Une **supérette N1 braquable de bout en bout** dans la Ville Neuve, en partie à 2 PC (serveur dédié) :
- un vrai bâtiment de supérette (coque : murs, vitrine, porte, rayons, caisse) fait avec **les packs du créateur** déjà dans `Content/` (par exemple `StorePropsCollection`, `Commerces`, `Interieurs`, `Vendors_And_Customers`, `Mega_Street_Props_Pack`), posé aux places `SUPERETTE_1` à `SUPERETTE_3` de `Data/VilleNeuve/Lieux_VilleNeuve.csv` (au moins `SUPERETTE_1` ; les trois si le temps le permet) ;
- ses pièges : **contact de porte**, **caméra fixe**, et le **caissier** (PNJ qui donne la caisse sous la menace ou déclenche l'alarme) ;
- ses points de fouille et son butin (colonnes de `Lieux_VilleNeuve.csv`, `Data/Lieux.csv`, `Data/TypesLieux.csv`) ;
- l'alerte du lieu exact qui part chez la police (et chez le voleur, sauf alerte muette), déjà affichée à l'écran ;
- la recharge du lieu (`restock_s`).

**À la fin** : le créateur lance `Tools\Jouer.bat`, va à la supérette, la braque, et la note sur 20 (« Braquer la supérette », fiche 04 (j) n° 5).

**Hors mission** : la bijouterie (sa coque sera une mission suivante), la conduite (gelée à 20/20), le tir (en cours de note par le créateur), `05.4`/`07.14`/`01.9` (Claude y travaille en même temps : voir §6).

## 2. Les règles (à lire, dans cet ordre)

- `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md` : (b) règles proposées (supérette N1, R2, R3, L21), (f) données, (g) le serveur décide, (h) écrans et sons, (i) essais à écrire, (j) n° 3, 4, 5.
- `TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md` n° 32 (coques) et `TASKS/PRODUCTION-AAA/_SOCLE-COMMUN.md` (L21, L37).
- `GAME_DESIGN.md` : **140 Ko, ne pas le lire en entier** ; `grep -n "^## " GAME_DESIGN.md`, puis la section des lieux et des pièges seulement.
- Style : `STYLE.md` §1 (dessin animé stylisé et mûr ; aucune vraie marque, plaque ou logo).

## 3. Ce qui existe déjà (à réutiliser, pas à refaire)

- **Brique « piège » et alerte du lieu exact** (`04.3`, `04.4`, faites par l'atelier B) : `Source/HotPoint/Pieges/HotPointPiege.h/.cpp` (`AHotPointPiege`, `UHotPointPieges` : états Actif → Alerte → Déclenché, coupure, sommeil à 150 m, alerte muette), essais `Source/HotPoint/Pieges/Tests/HotPointTR1PiegesTest.cpp`, types dans `Data/Dispositifs.csv` (`CONTACT_PORTE`, `CAMERA_FIXE`…). Le décor des pièges reste à poser (Blueprint enfant).
- **Piste et écrans** : `Source/HotPoint/Piste/HotPointPiste.*` (signalement `ALARME_LIEU`, `PIEGE_LIEU`, `ALARME_SILENCIEUSE`) ; à l'écran (fait le 17/12, `03.4`) : l'alarme d'un lieu s'écrit en grand chez le policier 6 s, cercle sur la mini-carte, fil « CENTRAL », « REPÉRÉ : l'alarme du lieu » chez le voleur. Rien à refaire de ce côté.
- **Joueur à pied** : ton joueur FPS (`MultiplayerFPSKIT` branché par `Source/HotPoint/Player/HotPointJoueurPack.*`), touche E d'interaction comprise.
- **Fouille, butin, sac** : `Source/HotPoint/Sac/`, `Data/Lieux.csv`, essais L02/L03.
- **PNJ** : `Source/HotPoint/PNJ/` (`HotPointCivil`, `HotPointCivilIA`, `HotPointCivilGestes` : civils, gestes) pour le caissier.
- **Intérieurs** : mémoire `Docs/Passation/memoire-claude/` (fiches « Intérieurs » : style, vitrines, budget d'images).

## 4. Comment travailler (règles du projet, avec leur source)

- **Lire d'abord** : `CLAUDE.md`, `AGENTS.md` (§7 garde-fous, §8 « fait »), `TASKS/CONSIGNE.md`, `TASKS/_JOURNAL.md` (haut de page).
- **Ta copie** : `C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2`, branche **`agent/codex/superette`** (partie de `agent/claude/TM3-ville-neuve` au commit de cette fiche). **Ne touche jamais `D:\Hot Point\HotPoint`** : c'est la copie de Claude. Petits commits en français, `git push -u origin agent/codex/superette` ; jamais `main`, jamais `push --force`.
- **Un seul Unreal à la fois sur le PC** : avant chaque compilation ou lancement d'Unreal, lis puis écris une ligne de début dans `D:\Hot Point\HorsProjet\FILE-UNREAL.md` (heure, « Codex », ce que tu fais) et une ligne de fin ; si la dernière ligne est un « début » de Claude sans « fin », attends. Compilation éditeur fermé : `& "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development -Project="<ta copie>\HotPoint.uproject" -WaitMutex -NoHotReloadFromIDE`.
- **Assets du créateur** : on les intègre, c'est tout ; interdit de chercher leur provenance, d'ouvrir les `.rar`, de suivre leurs liens, de lire leurs licences ; l'original n'est jamais modifié (copie dans un dossier à nous, par exemple `Content/Lieux/Superette/`) ; jamais de nom de site recopié (contrôle `Tools/nettoyage`). Créer un asset neuf (3D, texture, son) seulement si aucun pack ne convient, après 3 choix notés sur 20 proposés au créateur.
- **Le serveur décide de tout** (déclenchement, alerte, caisse, butin) ; le client n'envoie que des intentions ; un client tricheur est refusé. **Essai réseau automatique** obligatoire (règle du créateur pour tout ce qui touche la police) : `Tools/joueur/essai_serveur_dedie.ps1 -Deroule <ton déroulé> -Retard 100 -Pertes 1 -Port 17778` (un port différent de Claude, 17777) ; modèle d'un déroulé et de sa sonde : `-Deroule ecrans` (déroulé 54 dans `HotPointJoueurPack.cpp`, sonde `Tools/joueur/controle_dedie_ecrans.py`).
- **Essais automatiques** : `Tools/lancer_tests.ps1 -Filtre "<filtres>" -Dossier "Saved\Codex\<nom>"` ; au moins `HotPoint.TR1.Pieges`, `HotPoint.L02`, `HotPoint.L03`, `HotPoint.T07a`, `HotPoint.JoueurPack` verts à la fin, et tes nouveaux essais (fiche 04 (i)).
- **Une classe Unreal se vérifie dans les en-têtes 5.9** (`C:\Users\Ahramd\Epic Games\UE_5.9\Engine\`), chemin cité. Après un changement de code : `graphify extract . --code-only --no-gitignore`.
- **PC partagé** : si le créateur joue, Unreal et Blender à 60 % des cœurs, priorité basse ; ne jamais fermer une fenêtre de jeu qu'il a ouverte.
- **Décider soi-même** les questions de jeu (chiffres, règles) d'après de vrais jeux (*GTA Online*, *Payday 2*…), décision et raison écrites dans la fiche 04 ; pour chaque règle : comment un joueur malin en abuse, ce que vit le perdant, si elle sert l'identité du jeu.

## 5. À rendre

1. La supérette jouable dans `L_VilleNeuve` sur ta branche poussée.
2. Dans `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md`, une section **(m) `04.5` supérette (Codex, date)** : méthode, décisions et leur raison, ce qui a été fait, essais (noms, résultats), captures (chemin), ce qui n'est pas vérifié.
3. Un court compte rendu en fin de travail : `TASKS/CODEX-compte-rendu-superette.md` (5 à 10 lignes : branche, dernier commit, essais, ce que le créateur doit essayer).

## 6. Qui touche quoi (pour ne pas se marcher dessus)

- **Codex** : `Source/HotPoint/Pieges/`, `Source/HotPoint/PNJ/` (caissier), `Content/Lieux/` et la coque, `Data/Dispositifs*.csv`, `Data/Lieux*.csv`, `Data/TypesLieux.csv`, `Data/VilleNeuve/Lieux_VilleNeuve.csv`, la carte `L_VilleNeuve` (seulement les supérettes), un nouveau déroulé réseau (numéro **60** et suivants).
- **Claude** (en même temps) : `05.4` départ équipé, `07.14` « ce que tu risques », `01.9` fin et bouclage : `Source/HotPoint/Salon/`, `Source/HotPoint/Equipement/`, `Source/HotPoint/Partie/`, `Data/Salon.csv`, `Data/SoinsDepart.csv`, `Data/Partie/`.
- **Fichiers partagés** (`HotPointJoueurPack.cpp`, `HotPointInterfaceJeu.cpp`, `essai_serveur_dedie.ps1`) : n'y ajoute que des blocs à toi (déroulés 60+, une section commentée « 04.5 ») ; Claude réunira les deux branches.
