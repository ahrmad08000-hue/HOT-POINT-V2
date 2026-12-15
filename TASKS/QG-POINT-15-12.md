# Point d'étape pour le QG — 15/12/2026

> Écrit par la session chef Claude Code (PC d'Ahrmad), à la demande du créateur : que le QG assimile l'état actuel du jeu, donne son avis et corrige la mission en cours. Sources : `ETAT-DU-PROJET.md` (mis à jour le 15/12), `TASKS/_JOURNAL.md`, la fiche `TASKS/CODEX-mission-nouveau-joueur.md` **telle qu'elle est sur la branche `agent/codex/nouveau-joueur`** (25 enregistrements des 13 et 14/12, non fusionnés). Rien n'est inventé : ce qui n'est pas vérifié est écrit tel quel.

## 1. Le jeu en une minute

POINT CHAUD : Unreal 5.9, 7 voleurs contre 7 policiers (places vides tenues par des policiers IA), parties de 40 min + 5, serveur dédié qui décide de tout, Ville Neuve française stylisée de 1,5 km². Jalon en cours : **J2, première partie complète à 2 PC** (plan : `TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md`).

| Domaine | État | Preuve |
|---|---|---|
| Moteur | Passé en 5.9 (tâches 0 à 7 et 12 vertes) ; 8 à 11 et 13 pas faites | `Docs/Migration-5.9/` |
| Conduite | 20/20 et drift 20/20 (créateur, 30/11), gelée | mémoire `hotpoint-conduite-v2-pack.md` |
| Joueur à pied (ancien, RPG_Engine) | J1 complet, vert en réseau ; **remplacé** (décision du créateur, 13/12) | `ETAT-DU-PROJET.md` §2 |
| Joueur à pied (nouveau, pack FPS du créateur) | **Branché par Codex sur sa branche, 118/118 essais, parcours réseau vert ; pas encore noté par le créateur** | §2 ci-dessous |
| Règles de partie (vies, réanimation, arrestation, sac, piste, RENFORT) | Faites et vertes en réseau avec l'ancien joueur ; rejouées avec le nouveau (série V1 à V7) | `ETAT-DU-PROJET.md` §2, fiche Codex §10-11 |
| Carte | Ville Neuve seule ; commissariat creux et meublé ; 8 médecins clandestins placés | fiche 08 |
| Son | 24 sons validés ; seuls les sons du pack FPS (tir, pas, saut, glissade) jouent en jeu | fiche Codex §13 |
| Partie entière de 45 min | **jamais jouée** | — |

## 2. Ce qui a changé depuis le 13/12 : le nouveau joueur (Codex)

- **Décision du créateur (13/12)** : le joueur à pied (déplacement, visée, armes, tir) quitte `RPG_Engine` pour un pack FPS multijoueur qu'il fournit (`MultiplayerFPSKIT`, 1 439 fichiers, copie nettoyée hors Git). L'essai de Lyra / du système d'Epic est abandonné.
- **Constat de Codex (étape 1)** : dans ce pack, **le serveur ne décide pas de tout** — le PC du tireur choisit sa cible et ses dégâts (`ROS_ApplyDamage`), et 37 appels vers le serveur laissent le client placer, déplacer, créer des objets ou choisir son camp.
- **Correction (étape 2)** : les 37 appels sont bloqués à l'entrée du serveur ; le pack ne garde que le corps, les gestes, les effets et les sons. Tir, dégâts, munitions, vies, équipement restent ceux de POINT CHAUD, jugés par le serveur. Client tricheur : 12 appels différents refusés, sans effet.
- **Branchement (étape 3)** : marche 410 cm/s, course 500, glissade (Ctrl en course, fin décidée par le serveur), saut, visée, deux armes (fusil, pistolet) avec effets et sons du pack ; vue subjective et vue de dos (touche C).
- **Preuves** : 118/118 essais automatiques (7 filtres) le 14/12 ; série réseau serveur dédié + 2 clients à 100 ms / 1 % : tir, chargeur, rafales (150/150), dispersion (130 au sol + 30 en l'air), tête, tricheur, réception, vie unique, à terre, perte, réanimation, gilet, soins, sac, menottes, plaquage, vol, dégâts des voitures. **Limite écrite par Codex** : ces preuves sont cumulées sur plusieurs compilations ; le dernier parcours réseau du 14/12 ne rejoue pas à lui seul les 18 scénarios.
- **Pas fait** : la note sur 20 du créateur (tir, déplacement, saut) ; la preuve que le jeu tourne **sans** l'ancien pack (des essais le chargent encore) ; retrait de `RPG_Engine` (par la quarantaine) ; fusion dans la branche de travail.

## 3. Ce que le créateur doit encore trancher (rien n'avance sans lui)

1. Jouer le nouveau joueur (`Tools\Jouer.bat` sur D) et le noter sur 20 : tir, déplacement, saut.
2. Extraction à tout moment : B conseillé (appel au passeur), `TASKS/PRODUCTION-AAA/96_EXTRACTION-A-TOUT-MOMENT.md`.
3. Gestes d'arrestation : Mixamo oui ou non (`TASKS/PRODUCTION-AAA/97_ARRESTATION-ET-BIJOUTERIE.md`).
4. Lustre de la bijouterie 1, 2 ou 3 ; « oui niveau 5 » (policier débloqué plus tôt) ou non ; note des voitures (planche TC1) ; une image sur 3 pour les meubles du commissariat.
5. « GO effacement » des quarantaines (`D:\Hot Point\HorsProjet\quarantaine_*`).

## 4. Ce qu'on demande au QG

**A. Avis sur la mission de Codex** (`TASKS/CODEX-mission-nouveau-joueur.md`)
- Le choix « couper les 37 appels et ne garder du pack que corps, gestes, effets et sons » est-il le bon, ou trop lourd à tenir à chaque mise à jour du pack ?
- Les vitesses du pack (marche 410, course 500, saut 510 cm/s, gravité ×1,9) remplacent celles de l'ancien joueur (saut de 1 m en 0,68 s). Elles sont dans `Data/Joueur.csv` de la branche de Codex. Conviennent-elles à une poursuite police-voleur avec endurance (`GAME_DESIGN.md` §3, `Arrestation.csv`) ? La glissade est nouvelle : utile ou abus (un voleur qui glisse pour échapper au plaquage) ?
- Ordre de la suite : note du créateur → preuve sans l'ancien pack → retrait de `RPG_Engine` → fusion. À garder ou à changer ?

**B. Documents à corriger** (contredisent la décision du 13/12)
- `ARCHITECTURE.md` ligne 107 : « Joueur à pied … pack `RPG_Engine` » → nouveau pack FPS du créateur, avec la règle « le pack ne décide de rien en réseau ».
- `README.md` : `Content/RPG_Engine` présenté comme « base du joueur ».
- `GAME_DESIGN.md` : vérifier qu'aucune règle ne dépend de gestes du seul ancien pack (ramper à terre, plaquage).

**C. Avis sur la suite du plan J2** (après le nouveau joueur)
Ordre prévu : `03.4`-`03.5` (ce que voient police et voleur) → `04.3`-`04.5` (pièges, alerte, supérette) → départ équipé, voiture de départ, extraction, convoi → fin de partie et bilan → **partie entière de 45 min jouée par le créateur**. Faut-il avancer la partie de 45 min (même incomplète) pour juger le jeu plus tôt ?

## 5. Risques connus

- Une seule copie du projet (choix du créateur) ; packs (49 Go) hors GitHub : une panne du disque D perd les packs.
- Le nouveau joueur tourne dans une copie séparée (`C:\Users\Ahramd\.codex\worktrees\nouveau-joueur\HOT-POINT-V2`) reliée au dossier D ; la branche principale ne l'a pas encore.
- Banc 14 joueurs + 7 IA jamais tenu (ce PC : 5 clients au plus).
- Problèmes ouverts : `ETAT-DU-PROJET.md` §4.

## 6. Avis du QG (à remplir par le QG)

*(Date, décision, raison. Une correction de règle va directement dans le document concerné ; une correction de la mission va dans `TASKS/CODEX-mission-nouveau-joueur.md` §4-5 et dans une ligne ici. Claude Code la lit au prochain `git pull` et la transmet à Codex.)*
