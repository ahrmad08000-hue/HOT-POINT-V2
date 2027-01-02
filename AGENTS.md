# POINT CHAUD — Équipe et règles de travail

> Qui fait quoi, comment on se parle, et les règles que tous les agents IA respectent (Claude, GPT Astra, DeepSeek…).

## 1. Les rôles

- **Ahrmad, le créateur** (humain, pas développeur) décide du jeu, répartit les tâches entre les deux frères et teste le ressenti. Il a le dernier mot. Travaille sur son PC (`D:\Hot Point\HotPoint`) avec son Claude Code.
- **Ibrahim, son frère et co-développeur** (50 % du développement), travaille sur **son propre ordinateur** avec son propre Claude Code, sur les tâches que la fiche lui attribue. Mêmes règles que tout le monde.
- **Claude Code, chef d'atelier** : un par ordinateur (celui d'Ahrmad, celui d'Ibrahim), dans l'application Claude desktop, onglet Code, session « Local » ouverte sur le dossier du projet, avec **Claude Opus 5.5**. Chacun découpe ses tâches, écrit le code, relit, fusionne ses propres branches, rend compte. Le **QG** (Projet claude.ai) conseille et tient les documents de règles pour les deux.
- **Sessions dédiées** (06/11 ; le créateur a demandé une session à part pour la carte, la session d'origine a fait de même pour les autres sujets) : sur l'ordinateur d'Ahrmad, plusieurs sessions Claude Code travaillent en même temps dans le même dossier, une par sujet (conduite, carrosseries, ville neuve, civils, casse, personnages joueurs, ressources, documents ; depuis le soir du 06/11, une par système de jeu : fouille, argent-sac, piste, arrestation, commissariat, commerces, distributeurs, banque, interieurs ; la session d'origine coordonne) ; le créateur parle directement à chacune. Qui possède quels dossiers, et comment chacune enregistre : `TASKS/_ENCHAINEMENT.md` §4.
- **Cycle complet** (règle du créateur, 06/11) : un système = une session ; chaque élément fait les 12 étapes de `TASKS/_CYCLE_COMPLET.md` avant d'être dit terminé, sans élément manquant ni remarque laissée sans suite, chaque chiffre tiré des jeux appréciés par les joueurs.
- **Agents de renfort** (GPT Astra, DeepSeek), plus tard et seulement avec l'accord du créateur. Aucun agent n'en recrute un autre ni ne demande de clé sans accord.

## 2. Les discussions du Projet

Les discussions ne se voient pas entre elles : ce qui les relie, c'est **le dépôt Git** (documents, fiches, journaux).

| N° | Discussion | Modèle | Rôle | Peut décider ? |
| --- | --- | --- | --- | --- |
| 01 | **QG** | Opus | Garder le cap ; tenir les documents à jour ; écrire ou valider les fiches de tâches ; relire les comptes rendus de Claude Code | **Oui** ; les sessions tranchent aussi leurs questions de jeu (règle du créateur du 07/11, « Décider soi-même », `TASKS/SESSIONS-SYSTEME.md`) |
| 02 | Liaison Claude Code | Opus | Messages pour Claude Code, relecture des rapports. **En pause** pendant le mode enchaîné | Non |
| 03 | Atelier Game design | Sonnet | Règles amusantes et équilibrées : niveaux, expérience, chaleur par acte, risque des lieux | Non |
| 04 | Atelier Univers | Sonnet | Identité : ville, bandes, ton, noms, style visuel | Non |
| 05 | Atelier Ressources | Sonnet | Modèles 3D, sons, textures gratuits **dans le style choisi** | Non |
| 06 | Atelier Objets | Sonnet | Chaque objet du jeu et sa fonction (armes, outils de police) | Non |

**Le circuit** : un atelier finit sa séance par une **fiche de sortie** de 5 à 10 lignes → le créateur la colle dans le QG → le QG décide et **corrige directement le document concerné dans le dépôt** → Claude Code le lit au prochain `git pull`.

**Règles des discussions** :
1. Une discussion = un rôle.
2. **Une décision n'existe que si elle est écrite** dans le bon document : règles du jeu → `GAME_DESIGN.md` ; plan et tâches → `PRODUCTION.md` ; technique → `ARCHITECTURE.md` ; visuel → `STYLE.md` ; travail en équipe → ce fichier. Pas de journal ni d'historique : on remplace la règle (Git garde les anciennes versions).
3. Une discussion trop longue : en ouvrir une nouvelle et pointer vers le dépôt.
4. Une **fiche de tâche** écrite hors du QG n'est exécutée qu'après validation du QG. **Exception, le mode enchaîné** : Claude Code écrit et exécute ses fiches ; le QG les relit à chaque arrêt.

## 3. Langue et rapports

- Français simple, sans jargon. Rapport de fin de tâche : **10 lignes maximum**.
- Chaque rapport dit : ce qui est fait, la preuve, ce qui reste, les risques, le **budget consommé**.
- Séparer **faits vérifiés**, **estimations** et **hypothèses**.
- **Pendant le travail, parler peu** (créateur, 05/11 : « limite la discussion ici ne parle pas trop ou que avec des mot clef ») : messages d'avancement en mots-clés, résumé final court ; le détail va dans la fiche et le journal.
- **Relecture indépendante** (créateur, nuit du 03 au 04/11 : « Fais examiner ton travaille et tes question avec un agent indépendant savoir si c'est logique ») : un agent neuf relit le travail et les questions avant de les présenter.

### Trouver la bonne méthode avant de faire (règle du créateur, 06/11)

Mot pour mot : « Petite note pour tous les démarches à l'avenir, ne pas essayer chercher à comprendre et ensuite faire tu ne dois pas essayer pour trouver mais trouver la bonne méthode avant on se renseigne ».

- Avant tout nouveau procédé (outil, chaîne de fabrication, réglage inconnu) : **se renseigner d'abord** (documentation officielle, retours de la communauté, comment font les studios ; plusieurs agents en parallèle si besoin), **choisir une méthode éprouvée**, l'**écrire dans la fiche** avec ses sources et ses risques, **puis** l'appliquer.
- Un essai sert à **vérifier** la méthode choisie (critère fixé à l'avance), jamais à la **découvrir** à tâtons. Exemple : `TASKS/TM2-methode-civils.md`.
- Pour le visuel (créateur, 04/11 : « propose dabord des croquis ») : montrer d'abord plusieurs croquis ou un premier essai, et construire ou lancer une série seulement après son choix.

## 4. Documents dans le dépôt

- `AGENTS.md`, `GAME_DESIGN.md`, `ARCHITECTURE.md`, `STYLE.md`, `PRODUCTION.md` et le dossier `TASKS/` (fiches actives, `_ENCHAINEMENT.md`, journaux de coordination et modèle `_MODELE_TACHE.md`) constituent les références de production en vigueur.
- `CLAUDE.md` : lu automatiquement par Claude Code à chaque démarrage ; il renvoie vers ces documents et rappelle comment reprendre le travail.
- **Tous les documents vivent dans le dépôt GitHub** (`ahrmad08000-hue/HOT-POINT-V2` depuis le 13/12/2026 ; avant : `ahrmad41-hub/hot-point`, quota de gros fichiers plein), source unique : suivi des tâches, fiches, journaux et instructions y passent. Le QG les y met à jour. Le Projet claude.ai ne garde que des copies, pour donner le contexte de départ à une nouvelle discussion : `PROCEDURE.md`, `CLAUDE.md`, `AGENTS.md` et `GAME_DESIGN.md` (ce dernier, trop long, en trois morceaux : `GAME_DESIGN.md`, `GAME_DESIGN-suite-1.md`, `GAME_DESIGN-suite-2.md`). En cas d'écart, le **dépôt** fait foi.
- **Priorité des règles** : 1) les règles actuelles validées par le créateur et écrites dans `GAME_DESIGN.md` (jeu), `STYLE.md` (visuel) et `ARCHITECTURE.md` (technique) ; 2) le plan de production complet `PRODUCTION.md` ; 3) les fiches `TASKS/`, qui décrivent la réalisation sans contredire les documents centraux ; 4) les autres documents et conseils d'outils. Une fiche ancienne ou une décision historique ne peut pas annuler une règle centrale plus récente. Si une contradiction est découverte, la session la signale et harmonise la fiche avec la règle centrale avant de poursuivre ; une session ne peut pas inventer une exception qui change une décision du créateur.
- Les agents échangent par les fichiers du dépôt (fiches, journaux) : c'est leur mémoire commune.
- Une tâche = un fichier `TASKS/Txx-nom.md` ; l'agent y met le statut et son rapport.
- **Tous les documents peuvent être modifiés** par Claude Code (d'Ahrmad ou d'Ibrahim) comme par le QG, quand la tâche ou le créateur le demande (décision du 03/11) : `git pull` avant (sessions dédiées : `git fetch`, §5), petit commit en français qui dit pourquoi, une ligne dans le journal.

**Tableau de bord** (02/01) : quand une chose du plan commence ou finit, changer sa ligne dans `TASKS/AVANCEMENT.md` et l'envoyer avec le travail.

## 5. Git

- Un seul dépôt, **GitHub privé**. La branche `main` **compile toujours**.
- Une branche par agent et par tâche : `agent/<nom>/<Txx-nom>`. **Claude Code d'Ahrmad : `agent/claude/Txx-nom`. Ibrahim et son Claude Code : `agent/collab/Txx-nom`.**
- **Deux ordinateurs, un seul `main`** : le chef d'atelier de chaque ordinateur fait `git pull` avant chaque tâche pour partir de la dernière version de `main`. Une tâche appartient à une seule personne à la fois (la fiche dit laquelle). Jamais de `git push --force` sur `main`.
- **Depuis le 29/11** : le dossier d'Ahrmad suit la branche de travail `agent/claude/TM3-ville-neuve` (`git status` juste) ; on enregistre ses seuls fichiers par `python -I -B Tools/enregistrer.py "message" <fichiers…> --pousser` ; le chef fait avancer `main` sur un palier vert. Les deux points ci-dessous décrivent l'organisation d'avant (archivée), gardés pour l'histoire :
- **Sessions dédiées** (dossier d'Ahrmad, du 06/11 au 16/11) : plusieurs sessions Claude Code travaillaient en parallèle dans le même dossier. Elles faisaient `git fetch` à la place de `git pull`. Règles d'alors dans `_ENCHAINEMENT.md` §4 (archivé) :
  - **chacune n'enregistre que ses fichiers** : pas de `checkout`, `reset`, `stash`, `git pull` ni `git add -A` ; les sessions conduite et carrosseries font `git add <leurs chemins>` sur la branche du dossier ; les sessions ville neuve, civils, casse, personnages joueurs, documents, la coordinatrice et les sessions de système passent par `python -I -B Tools/ville_neuve/enregistrer.py "message" --seulement=<leurs chemins> --pousser` (branche `agent/claude/TM3-ville-neuve` ; depuis le 06/11, fusion d194f68f, elle contient tout et compile seule : les sessions de système y enregistrent aussi leur code ; la coordinatrice la fusionne dans `main` après compilation et essais) ;
  - **plus de limite « un seul Unreal / une seule tâche sur la carte graphique à la fois »** (décision du créateur, 12/11), **sauf TRELLIS.2 : une seule génération à la fois, obligatoire** (créateur, 12/11). On ne ferme quand même pas l'éditeur d'une autre session.
- **Petits commits**, message en français qui dit pourquoi. `git push` après chaque tâche (sessions dédiées : par le script d'enregistrement).
- **Fusion dans `main`**, une branche à la fois, après compilation et tests réussis : le chef d'atelier de chaque ordinateur fusionne les branches de **son** ordinateur (après `git pull`) ; dans le dossier partagé d'Ahrmad, c'est la coordinatrice (après `git fetch`, `TASKS/_ENCHAINEMENT.md` §4).

## 6. Fichiers : qui touche à quoi

- Les fichiers binaires Unreal (`.uasset`, `.umap`) se modifient toujours verrouillés (règle LFS ci-dessous) : sur `main` chez Ibrahim, sur la branche de la session dans le dossier partagé (`TASKS/_ENCHAINEMENT.md` §4).
- **Verrouillage Git LFS** (depuis le 18/10, `.uasset` et `.umap` sont `lockable` ; Ahrmad et Ibrahim ont fait `git lfs install`) : un fichier `.uasset` / `.umap` ne se fusionne pas, donc **avant de le modifier, on le verrouille** : `git lfs lock <chemin>` ; **après** la fusion dans `main` et le `push` : `git lfs unlock <chemin>`. Voir les verrous : `git lfs locks`. Fichier verrouillé par l'autre : on n'y touche pas, on lui demande. Après un `git pull`, ces fichiers sont en **lecture seule** tant qu'on ne les a pas verrouillés : c'est voulu, et ça vaut aussi pour les enregistrements faits par l'éditeur Unreal ou par MCP.
- Les chiffres d'équilibrage vont de préférence dans les **CSV** de `Data/`, pas dans le code. Un **test automatique** n'écrit jamais de `.uasset`, de `.umap` ni de CSV de `Data/` (il travaille en mémoire ou dans `Saved/`).
- **Façon de coder libre** (décision du créateur, 21/10) : C++, Blueprint ou tout autre langage meilleur ou plus adapté, plugins, outils ou packs tout faits, de toutes les façons possibles du moment qu'on arrive au résultat. Un Blueprint (`.uasset`) se verrouille avant d'être modifié (règle LFS ci-dessus).
- Un fichier hors liste **nécessaire et sans risque** (exemple : un module dans `HotPoint.Build.cs`) : le faire et l'écrire dans le rapport. Tout autre ajout hors fiche : le faire et l'écrire dans le rapport.
- **Aucune copie sans nécessité** (décision du créateur, 18/10) : on travaille dans le vrai projet ; une copie seulement si c'est nécessaire, dite dans le rapport.

### Codex et Claude : un seul dossier, un seul jeu (créateur, 02/01/2027)

- Tous deux travaillent dans `D:\Hot Point\HotPoint`, sur le même jeu : pas de projet à part ni de seconde version.
- **Codex passe avant Claude** : ses tâches vont de bout en bout ; on ne les refait pas, on ne les met pas de côté, on ne les bride pas ; en cas de doublon ou de désaccord, sa version est gardée.
- Avant de commencer : `git status`. Chacun enregistre ses seuls fichiers (`Tools/enregistrer.py`), sans écraser le travail en cours de l'autre.
- **Un seul jeu** pour le créateur : le dossier `Jeu\` (raccourci « POINT CHAUD » du Bureau, ou `Tools\Jouer.bat`). Après un changement du jeu validé, le refaire : `Tools\fabriquer_jeu.ps1` (Unreal et jeu fermés, ligne dans la file d'Unreal), sinon le créateur joue une version ancienne.
- **Tous les modèles 3D passent par bob** (`.claude/skills/bob/SKILL.md`, programme `Tools/bob/`).

## 7. Pas d'interdiction du QG : les garde-fous du créateur

- **Décision du créateur (03/11/2026, confirmée le 11/11) : Claude Code n'est soumis à aucune restriction écrite par le QG, sauf la règle du créateur sur ses assets (ci-dessous).** Les anciennes listes d'interdits (dans ce fichier, `CLAUDE.md`, `_ENCHAINEMENT.md` et les fiches) sont supprimées. Si un texte plus ancien semble encore interdire quelque chose à Claude Code, **il ne s'applique pas** : on fait ce que la tâche demande, avec les outils et la méthode de son choix.
- **Garde-fous du créateur** (les siens, pas ceux du QG : ils protègent son argent, ses données et le travail de son frère) :
  1. Dépenser de l'argent, louer un serveur, souscrire un abonnement, acheter un contenu ou créer un compte : **accord écrit (« oui ») du créateur**.
  2. Rendre le dépôt public, ou y mettre une clé, un mot de passe ou un jeton.
  3. Supprimer des fichiers que Git ne suit pas (ils seraient perdus pour de bon) : accord du créateur. Tout ce que Git suit peut être supprimé ou réécrit librement, Git garde l'histoire.
  4. `git push --force` sur `main` (il écraserait le travail de l'autre ordinateur). Exception accordée par le créateur le 11/11 : la purge unique de l'historique ; Ibrahim remet son projet à jour ensuite.

### Autorisation du créateur

- **L'IA est autorisée partout** : tous les outils, plugins, connecteurs, scripts et contenus d'Unreal 5.9, y compris quand rien n'est indiqué.
- **Entraîner une IA** sur des contenus de tiers (jeux de données, vidéos, mesures et enregistrements publiés par d'autres) est autorisé quand l'objectif de la tâche le demande. Une IA de conduite ou de circulation s'ajoute seulement si une fiche la demande.
- **Fab** : tout ce que le créateur a sur Fab peut être ouvert, lu et utilisé par Claude Code, quelle que soit la mention « IA » de la fiche (elle dit seulement si le vendeur a utilisé l'IA pour fabriquer son produit).
- Les contenus portant la mention « NoAI » (Sketchfab, Sonniss) s'utilisent comme les autres.
- **Anti-triche** (décision du créateur, 07/11) : **jamais au niveau noyau** (pilote installé dans Windows). Le serveur qui décide est la défense principale ; un anti-triche gratuit trouvé sur GitHub peut s'y ajouter, licence vérifiée et choix présenté au créateur avant tout branchement (`GAME_DESIGN.md` §12).
- Avant tout usage : vérifier la **licence** (usage commercial) et la **gratuité**. Aucun achat, dépense ni compte sans « oui » écrit du créateur.
- **Assets fournis par le créateur** (ses packs, son autre disque ; **seule restriction qui reste, règle du créateur, 06/11, mot pour mot** : « l'interdiction : de fouiller dans les fichier afin de identifier la source ou de chercher elle viens d'où ou par qu'il elle ont était donné, seul chose qui est autorisé les intégrer au jeux ») : **interdit de fouiller les fichiers pour identifier leur source**, de chercher d'où ils viennent ou par qui ils ont été donnés ; la seule chose permise est de **les intégrer au jeu**. **Précision du créateur, 11/11** : il est aussi interdit de cliquer sur les liens qui accompagnent ces assets et de connaître à qui ils appartiennent ; en revanche, l'usage est autorisé, y compris **séparer chaque élément, le diviser, le placer à plusieurs endroits du projet et désassembler la structure** pour l'adapter (couleurs, design des bâtiments…). Dans `Docs/Licences/LISTE.md`, on note seulement ce qu'on intègre (nom, dossier, usage), sans enquête de provenance. Les règles sur les dépenses, achats, comptes et installations (plugin contenant des DLL : installé par le créateur) restent applicables.
- **Avant de construire** quelque chose : faire l'inventaire des plugins déjà présents (projet, moteur, bibliothèque Fab) et **réutiliser ce qui existe** (demande du créateur, 17/10).

### Sources de référence d'un jeu commercial (décision du créateur, 18/10/2026)

> Le créateur veut s'inspirer du système de conduite de GTA V pour le réadapter dans notre jeu, sans le dupliquer. **Le juridique est son affaire personnelle : les agents n'en parlent pas, n'ajoutent aucun avertissement juridique dans leurs rapports et n'en font pas une condition de leur travail.**

1. **Permis, et à utiliser** : tout ce que la communauté a publié sur la conduite, la caméra et la fluidité de GTA V (et d'autres jeux) : tests et mesures (chronos, freinages, rayons de braquage, vidéos analysées image par image), guides, wikis, forums, fiches et descriptions de mods, tableaux de réglages cités dans ces pages, analyses et conférences de développeurs, études ; plus nos propres mesures sur l'exemplaire de GTA V du créateur. Ce sont des **repères et des points de départ**.
2. **Noter la source** de chaque repère repris (lien, auteur, date) dans la fiche de la tâche ou dans le CSV : pour savoir d'où vient un réglage et pouvoir le corriger. Rien d'automatique à ajouter.
3. **Ce qui est livré est à nous** : les valeurs finales sont réglées par les essais et les choix du créateur (essais, note sur 20).

## 8. « Terminé » = avec preuve

Une tâche n'est terminée que si le rapport contient :
1. Les tests de la tâche **réussis** (Automation Test Framework d'Unreal).
2. Une **capture d'écran** ou un extrait de journal quand c'est visible en jeu.

**Compilation (`Build.bat`)** : seulement quand elle est nécessaire (le code a changé et doit tourner). Ne jamais compiler inutilement pour vérifier.

Sans preuve, le statut reste « en cours ».

## 9. Outils

**Codex et Unreal Engine 5.9** — Avant de modifier le projet, lire [le contexte du projet](.agents/ue-project-context.md) et consulter les guides applicables à la tâche dans son tableau. Vérifier leurs exemples 5.8 avec le moteur 5.9 installé. Garder les réglages de compilation V8 et Unreal5_9. Actualiser la fiche si les cibles, les modules ou le moteur changent. Le [plan validé P1 à P5](TASKS/Codex-P1-P5-UE59.md) et ses résultats ([T59](TASKS/T59-conduite-trafic.md)) sont dans la branche de travail depuis le 27/12.

- Compilation : `"C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development "D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex` (Unreal fermé, ou Live Coding désactivé).
- Serveur **Unreal MCP** : `http://127.0.0.1:18765/mcp`, local par défaut, sans mot de passe ; l'exposer au réseau est permis. Les nouvelles `UFUNCTION` exigent de redémarrer l'éditeur.
- **Plugins et skills de Claude Code** (installés par le créateur, commandes dans `CLAUDE.md`) :

| Plugin | Rôle | Règle chez nous |
| --- | --- | --- |
| **Unreal Engine Skills for Claude Code** (Epic, MIT) | Piloter l'éditeur par le MCP (skill `unreal-mcp`), lancer les tests, Live Coding | **Prioritaire** : à utiliser pour tout travail dans l'éditeur. Port **18765** (pas le 8000 par défaut). Ses exemples (Blueprint, GAS…) sont utilisables si c'est le meilleur chemin (façon de coder libre, §6) ; le serveur décide et les chiffres restent dans les CSV |
| **superpowers** (MIT) | Réfléchir avant de coder, plan, débogage méthodique, relecture | Ses plans vont dans la fiche de la tâche. Tests d'abord seulement pour la logique (chaleur, statut, munitions…) ; la sensation (conduite, tir) se juge à l'essai noté du créateur. Télémétrie coupée : `SUPERPOWERS_DISABLE_TELEMETRY=1` |
| **planning-with-files** (MIT) | Garder le plan d'une tâche longue malgré les pertes de mémoire | Fichiers de travail dans `.planning/` (ignoré par Git). **`TASKS/_JOURNAL.md` reste la seule mémoire officielle**. Porte d'arrêt (« stop gate ») désactivée |

- **Autres outils branchés (04-06/11)** : Blender 5.2 (et son serveur MCP) ; **TRELLIS.2** (`D:\Maestro\_outils\trellis2`), **seul générateur de modèles 3D** (décision du créateur, 05/11 ; partagé entre sessions, une génération à la fois) ; ChatGPT dans le Chrome du créateur (images de départ, retouche de captures) ; BlendSwap (serveur MCP, clé du créateur gardée hors du dépôt) ; ComfyUI si utile. Ce qu'on en tire : `STYLE.md` §8 et `Docs/Licences/LISTE.md`.
- **Non installés, sources d'idées seulement** : Claude-Code-Game-Studios (ses 5 agents Unreal et sa liste de commandes interdites) et BMAD-METHOD. Ils imposent leur propre organisation, concurrente de la nôtre.
- Sorties de vérification dans `Saved/Claude/` (jamais dans Git) ; scripts dans `Tools/`.
- À l'étape V1-A : moteur compilé depuis le code source pour le serveur dédié ; ses chemins seront ajoutés ici à ce moment-là.

## 10. Budget et modèles

- Chaque session indique ce qu'elle a consommé.
- Dans Claude Code : **Opus 5.5 par défaut** (décision du créateur du 16/10, après l'échec de T02b). Sonnet seulement pour les petites tâches répétitives (renommer, recopier, relancer des tests), et si la limite d'usage d'Opus est atteinte (le noter dans le journal).
- **Les sensations (conduite, armes) se jugent à l'essai du créateur** : essais courts, note sur 20 et trois phrases ; Claude Code peut régler les CSV, les paramètres et les panneaux d'après la note et la télémétrie.
- Une tâche par session ; on ne relit pas les gros journaux en entier, on filtre les erreurs.
- Les serveurs loués à l'heure sont **éteints dès la fin du test**.

## 11. Méthode de production (suggestions du créateur, 11/11)

- **Langage principal : C++. Complémentaire : Blueprints.** Agent développeur : Claude Code. Les outils s'atteignent **uniquement par les connexions MCP** (Unreal, Blender ou autres).
- **Modèles 3D : TRELLIS.2**, qualité maximale ; **une seule génération à la fois, obligatoire** (créateur, 12/11).
- **Barre de qualité : 18/20 au minimum**, jugée contre un jeu triple A comparable. Pour chaque élément créé, on se demande si la qualité est acceptable à ce niveau. On ne crée pas « pour essayer » : on **apprend d'abord** et on réunit toutes les informations et combinaisons possibles dans de vraies sources, avec de vraies méthodes (voir §3).
- **Outil, logiciel ou abonnement nécessaire** pour atteindre ce niveau : le demander clairement au créateur (garde-fou 1 du §7). On crée seulement pour un rendu proche d'un vrai jeu jouable.
- **Une seule session Claude Code** qui crée elle-même des sous-sessions et répartit les tâches de façon équitable, chacune concentrée sur ce qui lui est dédié. La charge d'Ibrahim, indisponible, est reprise par Ahrmad. À chaque tâche précise, la session rappelle à l'agent **toutes** les demandes du créateur qui la touchent, pour que rien ne soit oublié.
- **Langues** : 5 au plus pour le moment.
- **Assets** : **Demander avant de créer** (règle du créateur, 12/11) : avant toute création (modèle 3D, texture, son, animation, intérieur…), la session demande au créateur **3 assets** pour ce besoin (trois choix, même payants, chacun noté sur 20, avec lien ou nom du pack). Elle crée elle-même **seulement si le créateur ne peut pas les fournir**. Sources d'assets libres : Patch (`Docs/Recherche/Patch-gg.md`).
- **À ne pas oublier** (liste du créateur, à compléter) : écrans de chargement, écrans de lancement, cinématiques, sons (très importants ; génération possible avec Higgsfield par MCP), interface de vie et de bouclier (§GAME_DESIGN 17).
- **Compilation** : seulement quand elle est nécessaire (§8). Chaque compilation précédente réussissait ; compiler pour vérifier ne sert à rien.
- **Les idées sont à la session** : elle les crée et les développe chacune au maximum (règle du Projet : 10 jeux regardés avant chaque décision).
