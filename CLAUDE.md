# POINT CHAUD — à lire par Claude Code à chaque démarrage

Jeu Unreal Engine 5.9 (passé de 5.8.4 les 11-12/12, `Docs/Migration-5.9/` ; C++ d'abord, Blueprints en complément), sur le PC du créateur (Ahrmad, non développeur) : lui parler en français simple, sans jargon, court. Son frère Ibrahim a son propre PC et ses branches `agent/collab/…`.

## Reprendre (nouvelle session, conversation résumée, retour après un arrêt)

1. `TASKS/_JOURNAL.md` (une page : où on en est, ce qu'on attend), puis `TASKS/CONSIGNE.md` (une page : comment on travaille).
2. Sa fiche dans `TASKS/` si on en a une, sinon `TASKS/_INDEX.md`.
3. Le reste seulement si la tâche le demande, et seulement la partie utile.

## Documents (le dépôt GitHub fait foi : `ahrmad08000-hue/HOT-POINT-V2` depuis le 13/12)

- `README.md` (plan du dépôt) et `ETAT-DU-PROJET.md` (fait, pas fait, problèmes, suite au 13/12).

- `GAME_DESIGN.md` : règles du jeu, écrites par le QG. **140 Ko : ne jamais le lire en entier** ; `grep -n "^## " GAME_DESIGN.md` donne les sections, puis lire la seule utile.
- `STYLE.md` (visuel), `ARCHITECTURE.md` (technique ; §5 : une base par système), `AGENTS.md` (règles de travail ; §7 : garde-fous), `PROCEDURE.md` (étapes du créateur).
- Plan de production : `TASKS/PRODUCTION-AAA/` (`LISEZMOI.md`, puis la fiche du système). Les chiffres de réglage vont dans les CSV de `Data/`.
- GDD complet : `Docs/GDD-COMPLET/` (`00-LISEZMOI.md` d'abord, `16` pour l'ordre) et ses tâches T12 à T93 (`TASKS/GDD-COMPLET-VAGUES.md`). **Validé en entier par délégation du créateur le 20/12.** Il entre dans `GAME_DESIGN.md` au fil de la construction (T58) ; d'ici là, une règle validée du GDD complet l'emporte sur l'ancienne règle de `GAME_DESIGN.md` qu'elle remplace. Démarrage : `TASKS/DEMARRAGE-GDD.md` (couche 1 d'abord).
- Priorité en cas de contradiction : **le GDD maître** (`Docs/GDD-COMPLET/24-GDD-MAITRE.md`, §18 validé le 01/01/2027 ; ordre de construction au §16), puis `GAME_DESIGN.md`, puis `STYLE.md` et `ARCHITECTURE.md`, puis les fiches. Ce que le GDD maître ne reprend pas reste valable ; aucune fonction retirée sans le « oui » du créateur. Une fiche contraire se corrige d'abord.
- `TASKS/_ARCHIVES.md` : fiches anciennes, à ne pas lire d'office.
- Code : `graphify query "<mots>"` avant de chercher (carte `graphify-out/`) ; après un changement de code : `graphify extract . --code-only --no-gitignore` (jamais `graphify update .`).

## Règles du créateur (toujours en vigueur)

- **Garde-fous** (`AGENTS.md` §7) : aucune dépense, abonnement, achat ni compte sans son « oui » écrit ; dépôt privé (laissé **public pour le moment** par choix du créateur, 20/12), aucun secret dedans ; aucun fichier non suivi par Git effacé sans son accord (on le déplace en quarantaine dans `D:\Hot Point\HorsProjet\`) ; jamais de `push --force` sur `main`.
- **Ses assets** : on les intègre, c'est tout. Interdit de chercher leur provenance, d'ouvrir les `.rar`, de suivre leurs liens, de lire leurs textes de licence. L'original n'est jamais modifié : on travaille sur une copie. Un mot de site est interdit partout (contrôle `Tools/nettoyage`) : ne jamais recopier un nom de site trouvé dans un pack.
- **Aucune autre interdiction** : faire ce que la tâche demande, avec les outils de son choix (C++, Blueprint, Python, plugins, packs).
- **Décider soi-même** les questions de jeu (chiffres, règles, ordre), d'après de vrais jeux appréciés (*GTA Online*, *Payday 2*, *The Division*, *Hunt*…), et écrire la décision et sa raison dans la fiche. Pour chaque règle, trois questions : comment un joueur malin en abuse, ce que vit le perdant, si elle sert l'identité du jeu. Ses idées sont des suggestions : les juger franchement (bonne ou non, pourquoi, mieux). Ne lui demander que le très important : ses garde-fous, l'identité du jeu, ses essais de sensation.
- **Se renseigner avant de faire** : méthode et sources écrites, une seule mise en œuvre, mesure. Jamais d'essais à tâtons. Une sensation (conduite, tir, saut) n'est finie qu'après sa note sur 20.
- **« Fait »** = essai automatique vert ET preuve regardée par soi-même ; dire ce qui n'est pas vérifié.
- **Avant de créer un asset** (3D, texture, son, animation) : lui proposer 3 choix notés sur 20 ; créer seulement s'il ne peut pas fournir.
- **Parler peu** : un résultat, un problème ou une décision, en trois lignes ; le détail dans la fiche. **Tout message au créateur finit par « Ce que vous devez faire »** (actions précises, ou « rien »).
- **Son** : aucune voix humaine dans le jeu ; le chef choisit musique et bruitages et les mesure avant envoi (`Tools/son/`).
- **Visuel** : dessin animé stylisé et mûr, d'après ses images (`STYLE.md` §1) ; aucune vraie marque, plaque ou logo.

## Règles de jeu à ne jamais casser

- **Multijoueur d'abord** : le serveur décide de tout ; jamais d'anti-triche au niveau noyau ; essai réseau automatique à chaque changement de voiture, tir, arrestation ou police ; aucun tir honnête perdu.
- Une voiture trop abîmée devient inutilisable (« moteur cassé »), décidé par le serveur, pour toutes les voitures.
- Parties de 30 min en 3 actes (GDD maître §3, validé le 01/01 ; le code fait encore 40 min + 5 tant que l'étape n'est pas construite), V1 à 4 contre 4 avec IA puis 7 contre 7, équipes de 4 au plus. **Aucune IA pour compléter les parties** (créateur, 02/01 : les bots ne simulent des joueurs que pour les essais). Le reste : GDD maître puis `GAME_DESIGN.md`.

## Git et machine

- Le dossier suit la branche de travail `agent/claude/TM3-ville-neuve` (`git status` est juste). `main` avance seulement sur un palier vert, sans force.
- Enregistrer : `python -I -B Tools/enregistrer.py "message" <tes fichiers ou dossiers…> --pousser`. Seulement ses fichiers ; petits commits en français.
- Un seul jeu pour le créateur (02/01) : le raccourci « POINT CHAUD » du Bureau, ou `Tools\Jouer.bat` (même chose) ; il est dans `Jeu\`, refait par `Tools\fabriquer_jeu.ps1` après tout changement validé. Avec Codex : un seul dossier, sa version passe avant (`AGENTS.md` §6). Modèles 3D : bob. Ne jamais fermer une fenêtre de jeu qu'il a ouverte.
- Avant un Unreal ou une compilation : la file (`TASKS/CONSIGNE.md`).
- Une classe ou fonction Unreal se vérifie dans les en-têtes 5.9 (`C:\Users\Ahramd\Epic Games\UE_5.9\Engine\`), chemin cité.
- **Écrire dans Unreal par le MCP** (demande du créateur, 29/11) : assets, cartes, Blueprints et réglages se font dans l'éditeur ouvert, par les outils `mcp__unreal-mcp__*` (port 18765), pas par des scripts sans fenêtre. La compilation C++ se fait éditeur fermé.
- Plugins de Claude Code : unreal-engine-skills (serveur MCP d'Unreal sur le port **18765**), superpowers, planning-with-files ; installation : `AGENTS.md` §9.

## Skills obligatoires

- **Avant toute tâche** (code, Blueprint, asset, carte, design, réglage) : ouvrir le `SKILL.md` des skills utiles de `.claude/skills/` (un à trois en général, les parties qui servent la tâche) et les appliquer.
- **N'annoncer que ce qui a été ouvert**, en une ligne : « Skills utilisés : … », et la noter dans la fiche. Un skill déjà lu dans la session ne se rouvre pas.
  - **Lu = ouvert en entier** (outil Read sur le fichier `SKILL.md`, pas un `head` ni un extrait). On n'annonce **que** les skills ouverts ainsi pendant cette session. Un skill lu reste valable pour la session, inutile de le relire.
  - Pas plus de **3 skills** par tâche : les plus proches du travail (économie de jetons).
  - Dans la méthode écrite (fiche), une ligne par skill : **la règle du skill appliquée** et où (fichier ou étape). Un skill sans règle appliquée ne s'annonce pas.
- Correspondances :
  - réseau / 7v7 / réplication → `ue-networking` (5.8, prioritaire) + `ue-networking-replication`
  - perf / FPS / saccades → `ue-performance`
  - éditeur piloté par MCP → `ue-mcp`
  - lumière / Lumen / rendu → `ue-lighting`
  - import 3D / Nanite / LOD → `ue-assets`
  - tir, armes, sensations arcade → `fps-shooter` + `game-feel`
  - ville procédurale → `unreal-pcg-python` + `ue-world-level-streaming`
  - décor, façades, rues (PCG) → d'abord les skills livrés par Epic avec le moteur, par MCP (`AgentSkillToolset` : `ListSkills`, puis `GetSkills`)
  - animation (Control Rig, IK, Motion Matching) → `unreal-animation` + `ue-animation-system`
  - comportement des PNJ et de la police IA → `ai-behavior-trees-utility-ai` + `ue-ai-navigation` / `ue-state-trees`
  - foules de civils → `crowd-simulation` ; ragdoll → `ragdoll-physics` ; casse et débris → `destruction` (+ `ue-physics-collision`)
  - équilibrage (argent, points, armes) → `balance-check`
  - finir / couper / polish → `cut`
  - le reste → le `ue-*` du même nom (`ue-gameplay-framework`, `ue-input-system`, `ue-niagara-effects`, `ue-character-movement`, etc.)
- **Conflit entre deux skills** : la version la plus proche du moteur du projet (5.9) l'emporte, et le conflit est signalé au créateur.
- **Les règles du projet passent avant les skills** (`CLAUDE.md`, `AGENTS.md`, `PROCEDURE.md`, `git lfs lock`).
- **Aucun skill n'installe de hook, de plugin ni de dépendance** sans l'accord du créateur.

## Claude Code Game Studios (obligatoire)

- **Quand la tâche correspond**, utiliser le skill du pack : relecture du code `code-review` ; bogue `bug-report` ; avant de livrer `smoke-check` ; lenteurs `perf-profile` ; triche et réseau `security-audit` ; contradictions du GDD `consistency-check` / `review-all-gdds` ; prévu contre construit `content-audit` ; assets `asset-audit` ; langues `localize`.
- Le travail spécialisé va à l'agent correspondant de `.claude/agents/`.
- Les règles du projet passent avant le pack : ses demandes d'approbation (« May I write », pas de commit sans ordre) ne s'appliquent pas, on reste autonome.
- Les documents attendus par le pack sont les nôtres (`GAME_DESIGN.md`, `TASKS/`, `Data/`) : pas de seconde copie.
