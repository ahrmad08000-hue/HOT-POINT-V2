# T00d — Tableau de bord du projet (avancement en direct)

> Fiche écrite par Claude Code (session web d'Ahrmad) le 19/10/2026, à la demande directe du créateur : « voir un visuel du projet en temps réel : ce qui reste à accomplir, ce qui a été fait, la vision ; chaque modification d'Ibrahim visible de mon côté, et pareil de mon côté, avec un graphique, une barre, un pourcentage ». Tâche **hors** `PROTOTYPE.md` §5 (outil de suivi, rien dans le jeu) : le QG l'ajoute au plan s'il le souhaite. Conception validée par le créateur dans la conversation du 19/10 : une page sur le PC, ouverte d'un double-clic (graphify écarté : il dessine la carte du code, pas l'avancement).

| Champ | Valeur |
| --- | --- |
| Statut | **remis en marche le 12/11, côté code** : retiré de `main` le 10/11 (« outils obsolètes », `PROTOTYPE.md` supprimé), rebranché sur `PROCEDURE.md` et `TASKS/_INDEX.md` à la demande du créateur (« vérifie le script ; s'il ne fonctionne pas, améliore-le et refais-le fonctionner ») ; 115 tests verts, page vérifiée avec Chromium sur l'état réel du 12/11 ; à essayer par le créateur sous Windows (`git pull`, double-clic sur `Tools\Tableau_de_bord.bat`) |
| Agent | Claude Code d'Ahrmad, session web (dépôt cloné dans le nuage : ni Unreal ni Windows) |
| Modèle | Opus 5.5 |
| Réseau | Sans objet : outil hors du jeu ; aucun code du jeu, aucune règle multijoueur touchée |
| Branche | `claude/vibrant-curie-duc044` (imposée par la session web) ; fusion dans `main` par le créateur ou son Claude Code |
| Dépend de | — |
| Taille | M (2 à 3 séances) |
| Budget prévu | Aucune dépense : rien à acheter ni à louer, aucun compte, aucun service en ligne |

## Objectif

Sur chaque PC (Ahrmad, Ibrahim), un **double-clic sur `Tools\Tableau_de_bord.bat`** ouvre dans le navigateur une page en couleurs, **mise à jour toute seule chaque minute**. Elle montre ce qui est fait, ce qui reste, qui fait quoi en ce moment, les questions sans réponse, les derniers envois sur GitHub et la vision du projet, avec un grand pourcentage et des barres par personne et par jalon. Ce qu'Ibrahim envoie sur GitHub apparaît chez Ahrmad en une à deux minutes, et inversement.

## À lire avant

- `PROTOTYPE.md` §1 (étapes du projet), §2 (où on en est), §5 (tâches par jalon : N°, Qui, Dépend de, Taille ; « Déjà faits » ; arrêts de fin de jalon).
- `TASKS/_ENCHAINEMENT.md` §1 (la boucle : fiche, rapport, ligne au journal), §2 (qui fait quoi), §4 (deux sessions sur `main`, Git sans `checkout`, `reset` ni `stash`).
- `TASKS/_MODELE_TACHE.md` (le champ « Statut » et ses mots).
- Les trois journaux : `TASKS/_JOURNAL.md` (Ahrmad, conduite), `_JOURNAL_CARTE.md` (Ahrmad, carte), `_JOURNAL_COLLAB.md` (Ibrahim) : sections « Tâche en cours », « Tâches terminées », « En attente du créateur… ».
- `GAME_DESIGN.md` §1 (le jeu en une phrase).

## Situation de départ (19/10, commit 73bf319)

- Le suivi existe déjà, en texte : le statut dans chaque fiche, une ligne par tâche finie dans les journaux, le plan dans `PROTOTYPE.md`. Les fiches terminées sont supprimées (Git garde l'histoire).
- Dépôt GitHub **privé** ; aucune action GitHub, pas de site GitHub Pages (il faudrait un dépôt public ou un abonnement payant : exclu).
- Ahrmad : Python et Git Bash, Git absent du chemin de PowerShell. Ibrahim : Git Bash, **pas de Python**. Les deux ont Git Bash (Claude Code en a besoin sous Windows).
- Les anciennes branches du 16/10 (T02b, T02c, T03, T04, TS1) n'ont aucun ancêtre commun avec `main` (l'histoire de `main` repart du 17/10).

## Conception (validée par le créateur le 19/10)

### 1. La page

De haut en bas :

1. **En-tête** : titre et voyant de fraîcheur. Vert : GitHub vérifié il y a moins de 5 minutes (3 au départ, changé le 20/10). Orange : GitHub injoignable, dernières données de telle heure. Rouge : la mise à jour automatique est arrêtée, relancer le `.bat`. Plus l'avertissement « N modifications de ce PC pas encore envoyées sur GitHub » quand c'est le cas. Depuis le 20/10 : le dernier envoi de chacun (« il y a … »), et le bandeau « Nouveau depuis ta dernière visite » quand quelque chose a changé depuis qu'on a quitté la page.
2. **Avancement** : un anneau avec le pourcentage du prototype (points faits sur points prévus) ; une barre par personne (Ahrmad, Ibrahim : leurs tâches du plan) ; une barre par jalon (J0 à J4) avec l'arrêt qui le termine (par exemple « ARRÊT J1 »). Une couleur par état : fait, à valider, en cours, en pause, à faire.
3. **En ce moment** : une carte par poste (Ahrmad conduite, Ahrmad carte, Ibrahim). Elle montre la tâche en cours recopiée du journal (titre en gras, suite repliée), la date de la dernière modification du journal, et la branche en cours du poste s'il y en a une.
4. **Prochaine étape** (ajoutée le 20/10) : le prochain arrêt pas encore atteint, les tâches qui y mènent encore, la plus longue chaîne parmi elles, et les tâches prêtes à démarrer de chacun.
5. **Ce qu'on attend de toi** : les questions des tableaux « En attente… » des journaux encore sans réponse (case vide ou entre parenthèses), avec « bloquant » oui / non.
6. **Toutes les tâches**, par jalon : état (et, pour une tâche à faire, « prête », « prête si : … » ou « attend … »), N°, titre, qui, dépend de, taille, et la phrase d'origine qui a donné l'état, avec sa source (plan, fiche, journal ou branche).
7. **Dernières modifications** : les 15 dernières modifications envoyées sur GitHub (heure, personne, message), et « pas encore dans `main` » pour celles d'une branche.
8. **La vision** : le jeu en une phrase ; les étapes (prototype, version 1 test public, version 1 complète, version 2) avec « vous êtes ici » ; « Où on en est » du QG (replié).

Pas de panneau de réglage, rien à cliquer pour mettre à jour. Les parties repliées restent comme on les a laissées (mémoire du navigateur). Depuis le 20/10, des pastilles « nouveau » marquent ce qui a changé depuis le dernier départ de la page (envois, états des tâches avec l'ancien état, cartes « En ce moment », questions), et l'onglet caché affiche « (N) » quand N envois arrivent.

### 2. D'où viennent les chiffres

Uniquement des documents existants, **tels qu'ils sont sur GitHub** : les deux PC voient la même chose.

- **Liste des tâches** : les tableaux de `PROTOTYPE.md` §5, une ligne par tâche. Dans « Déjà faits », ✅ veut dire fait et ❌ abandonnée (hors du compte).
- **État de chaque tâche**, du signe le plus sûr au moins sûr :
  1. `PROTOTYPE.md` « Déjà faits » ✅ : le QG fait foi ;
  2. une ligne « Tâches terminées » d'un journal ;
  3. le « Statut » de la fiche `TASKS/<N°>-*.md`, d'après son premier mot d'état (terminée ; en cours ou reprise ; en pause ou bloquée ; à faire, validée ou proposée). La fiche T02g vaut pour T02g1 et T02g2 ;
  4. une branche en cours qui porte le numéro (`agent/collab/T07b-…`) ;
  5. le premier point de « Tâche en cours » d'un journal. La tâche qu'il nomme est « en cours ». Elle est « à valider » si son titre dit « faite… à essayer », et « prochaine » s'il commence par « Prochaine tâche ».

  Une tâche faite reste « à valider » quand son texte dit « côté code », « à relire », « à essayer », « à valider », « sauf… » ou « essai… en attente ». Sans aucun de ces signes, elle est « à faire ».
- **Tâche en morceaux** (TM1 → TM1a, TM1b, nommés dans sa ligne du plan) : chaque morceau compte pour sa part.
- **Points**, d'après la taille dans le plan : S = 1, M = 2, L = 3, « M + M » = 4, autre (« séances ») = 2 ; « Déjà faits » = 1 point par numéro. « Fait » et « à valider » comptent dans le pourcentage ; « à valider » est dessiné plus clair.
- **Personnes** : la colonne « Qui » (A = Ahrmad, I = Ibrahim, « les deux » compte pour les deux). Pour les envois, l'auteur donne Ahrmad, Ibrahim, ou sinon « QG / Claude ». Aucune adresse mail n'est affichée.
- **Branches pas encore fusionnées** : leurs fiches et journaux modifiés remplacent ceux de `main` quand ils sont plus récents. On voit ainsi le travail d'Ibrahim avant sa fusion. *Précision après la relecture finale (19/10)* : seulement si `main` n'a pas changé ce document depuis le départ de la branche ; sinon la version de `main` reste jusqu'à la fusion (une branche partie trop tôt aurait effacé des lignes plus récentes).

### 3. La mise à jour chaque minute

- `Tools\Tableau_de_bord.bat` trouve Git Bash, fait une première lecture et ouvre la page. Il laisse ensuite une petite fenêtre réduite qui relit GitHub chaque minute. Fermer cette fenêtre arrête la mise à jour ; un 2e double-clic rouvre la page sans lancer une 2e fenêtre.
- La lecture (`Tools/tableau/collecter.sh`) fait un `git fetch` **en lecture seule**, rangé dans un coin à part de Git (`refs/tableau/*`, sans toucher `origin/*`, sans `FETCH_HEAD`, sans rangement automatique). Rien ne change pour `main`, les branches, l'index ou les fichiers, et le `git pull` de Claude Code n'est pas gêné. Aucun fichier LFS n'est téléchargé. Elle écrit ensuite `Saved/Tableau/donnees.js` (hors Git) : le texte des documents (encodé, pour garder les accents), la liste des branches et les derniers envois.
- La page (`Tools/tableau/tableau.html`) relit ces données chaque minute sans se recharger, donc on garde sa place dans la page, puis elle refait ses calculs.

### 4. Pièces

| Fichier | Rôle |
| --- | --- |
| `Tools/Tableau_de_bord.bat` | Le double-clic (Windows) |
| `Tools/tableau/collecter.sh` | Lit GitHub, écrit `Saved/Tableau/donnees.js` (Git Bash) |
| `Tools/tableau/analyse.js` | Lit les documents et calcule (aucun dessin, testable seul) |
| `Tools/tableau/affichage.js` | Dessine la page (anneau et barres en SVG, sans bibliothèque extérieure) |
| `Tools/tableau/tableau.html` | La page |
| `Tools/tableau/tests/` | Tests automatiques |
| `Tools/tableau/LISEZMOI.md` | Mode d'emploi pour les Claude Code (formats lus, tests) |
| `.gitattributes` | Une ligne `*.sh text eol=lf`, sinon Git Bash refuse le script sous Windows |

### 5. Cas difficiles

- Pas d'internet, ou GitHub refuse : la page garde les dernières données et le dit (voyant orange). Aucune fenêtre de mot de passe ne s'ouvre.
- Données trop vieilles (fenêtre fermée, PC en veille) : voyant rouge.
- Format d'un document qui change : seule la partie concernée affiche « partie illisible », le reste s'affiche.
- Chemins avec des espaces (`D:\Hot Point\HotPoint`), Git absent du chemin de PowerShell, accents : prévus.
- Anciennes branches sans ancêtre commun avec `main`, ou sans envoi depuis 14 jours : ignorées.

### 6. Tests

- Tests automatiques des règles de lecture (`analyse.js`), sur des morceaux de documents et sur l'état réel du dépôt au commit 73bf319 (19/10). Attendu : T00b et T07n faites ; T05a et T07a à valider ; TM1 en cours (TM1a à valider, TM1b à faire) ; T07b prochaine ; T02h à faire ; 4 questions en attente (1 dans le journal de la conduite, 3 dans celui d'Ibrahim). Commande : `node --test "Tools/tableau/tests/*.test.js"` (avec Node.js : dans le nuage, ou sur un PC qui l'a).
- `collecter.sh` essayé sur une vraie copie du dépôt, lecture de GitHub comprise. Image de la page faite avec Chromium (navigateur sans écran).
- Sous Windows : essai du créateur (double-clic, page, mise à jour après un envoi d'Ibrahim).

## Fichiers autorisés

- `Tools/Tableau_de_bord.bat` et le nouveau dossier `Tools/tableau/`.
- `.gitattributes` : une seule ligne ajoutée (`*.sh text eol=lf`).
- Cette fiche, et une ligne dans « Tâches terminées » de `TASKS/_JOURNAL.md`.

## Fichiers interdits

- Les documents de règles (`CLAUDE.md`, `AGENTS.md`, `GAME_DESIGN.md`, `PROTOTYPE.md`, `ARCHITECTURE.md`, `STYLE.md`, `TASKS/_ENCHAINEMENT.md`) et les autres journaux : lus, jamais écrits.
- `Source/`, `Data/`, `Content/`, `Config/`, tout `.uasset` ou `.umap`.
- Aucune action GitHub, aucun réglage du dépôt, aucune autre branche que celle de cette fiche.

## Hypothèses à valider par le QG

1. Le tableau lit les formats d'aujourd'hui : le champ « Statut » des fiches ; les sections « Tâche en cours », « Tâches terminées » et « En attente… » des journaux ; les tableaux de `PROTOTYPE.md` §1 et §5. Si le QG les change, la partie concernée s'affiche « illisible », et `Tools/tableau/LISEZMOI.md` dit quoi adapter.
2. Les points : S = 1, M = 2, L = 3, « M + M » = 4, « séances » = 2 ; « Déjà faits » = 1 point par numéro.
3. « À valider » compte comme fait dans le pourcentage.
4. Suggestion : que le premier point de « Tâche en cours » de chaque journal commence par le numéro du plan. Aujourd'hui la conduite écrit « T02e + T02f », donc T00c reste « à faire » sur la page tant qu'elle n'est pas dans « Tâches terminées ».
5. Chaque PC garde un coin local de Git, `refs/tableau/*`, invisible dans la liste des branches et jamais envoyé.
6. Un document changé à la fois sur `main` et sur une branche pas encore fusionnée : la page montre celui de `main` jusqu'à la fusion.

## Terminé quand

- [x] Compilation `Build.bat` : sans objet (aucun code du jeu modifié).
- [x] Tests automatiques verts : `node --test "Tools/tableau/tests/*.test.js"`.
- [x] `collecter.sh` lit GitHub et écrit `Saved/Tableau/donnees.js` ; la page est dessinée avec ces données (image jointe au rapport).
- [x] Les états affichés au 19/10 correspondent aux journaux (vérifié à la main, tâche par tâche).
- [ ] Le créateur double-clique sur `Tools\Tableau_de_bord.bat` sur son PC, voit la page, puis voit apparaître un envoi d'Ibrahim sans rien faire (Ibrahim pareil). Note sur 20 et une phrase.
- [x] Fusionné dans `main` et poussé (20/10, commit d1edf7d) ; une ligne au journal.

## Plan de Claude Code (écrit avant le code, 19/10)

> Pour les agents : exécuter tâche par tâche (superpowers:executing-plans ou superpowers:subagent-driven-development), en cochant les cases.

**But** : la page `Tools/tableau/tableau.html`, nourrie chaque minute par `Tools/tableau/collecter.sh`, et lancée par `Tools/Tableau_de_bord.bat`.

**Architecture** : trois pièces reliées par un fichier de données. `collecter.sh` (Git Bash) lit Git et écrit `Saved/Tableau/donnees.js` (les textes bruts, en base64). `analyse.js`, qui ne dessine rien, en tire un « modèle » : états, points, cartes. `affichage.js` dessine ce modèle. Seul `analyse.js` connaît le format des documents.

**Outils** : Bash et Git (Git Bash sous Windows) ; JavaScript du navigateur sans bibliothèque (scripts classiques, page ouverte depuis le disque) ; pour les tests, Node.js 22 (`node:test`) et Playwright avec Chromium, dans le nuage.

**Conception** : les sections ci-dessus de cette fiche.

### Contraintes communes

- Aucune bibliothèque ni CDN ; scripts classiques (un module JavaScript ne se charge pas depuis le disque). La page marche ouverte depuis le disque (`file://`), y compris dans un chemin avec des espaces.
- `collecter.sh` tourne avec le bash de Git pour Windows et celui de Linux. Il n'utilise que `git`, `base64`, `tr`, `date`, `sleep`, `mv`, `mkdir`, `cat`, `kill`, et `timeout` s'il existe.
- Git : le seul accès au réseau est `git -c gc.auto=0 -c maintenance.auto=false fetch --quiet --prune --no-tags --no-write-fetch-head origin '+refs/heads/*:refs/tableau/*'`, avec `GIT_TERMINAL_PROMPT=0` et `GCM_INTERACTIVE=never`. Tout le reste est en lecture seule : `for-each-ref`, `rev-list`, `merge-base`, `diff` entre deux arbres, `ls-tree`, `show`, `log`. Jamais `checkout`, `reset`, `stash`, `pull`, `push`, `status`, `lfs`, ni rien qui touche l'index.
- Les sorties vont seulement dans `Saved/Tableau/` (hors Git).
- Textes de la page en français ; aucune adresse mail. Le texte des documents est inséré comme texte (`textContent`), jamais comme HTML.
- `.bat` : ASCII seulement (pas d'accents) ; les fins de ligne Windows sont déjà réglées dans `.gitattributes`.
- Constantes réglables en tête d'`analyse.js` : points par taille (S 1, M 2, L 3, « M + M » 4, autre 2, « Déjà faits » 1 par numéro), postes des journaux, personnes, branches ignorées après 14 jours sans envoi, données « vieilles » après 180 s.

### Points de vigilance

Ce que les tests unitaires ne couvrent pas ; un essai est ajouté à la tâche indiquée.

1. Chemin avec espace (`D:\Hot Point\HotPoint`), du `.bat` jusqu'à Git : tâche 3, essai dans un dossier « Hot Point ».
2. Premier lancement sans `refs/tableau/*` et sans réseau : repli sur `origin/*` (source « copie-locale », voyant orange). Tâche 3.
3. Deux boucles (deux double-clics) : la 2e s'arrête tout de suite, et la lecture unique ne tourne pas pendant la boucle. Tâche 3.
4. Fichier de données absent ou en cours d'écriture : écriture « tout ou rien » (`mv`) ; la page garde son dernier modèle, et sans aucune donnée elle affiche « Pas encore de données ». Tâche 4.
5. Texte d'un document contenant `<b>`, `&` ou `<script>` : affiché tel quel. Tâche 4.

### Données (`Saved/Tableau/donnees.js`, version 1)

```js
window.TABLEAU_DONNEES = {
  "version": 1, "collecte": 1760904195, "source": "github",          // ou "copie-locale", "fige"
  "github": { "ok": true, "message": "<b64>" },
  "principale": { "nom": "main", "sha": "<sha>", "date": 1760900000 },
  "branches": [ { "nom": "agent/collab/T07b-x", "sha": "<sha>", "date": 1760900000, "auteur": "<b64>", "avance": 3 } ],
  "fichiers": { "main": { "<chemin>": "<b64>" }, "agent/collab/T07b-x": { "<chemin>": "<b64>" } },  // null = supprimé
  "dates":    { "main": "<b64 : git log --format=@%ct --name-only>", "agent/collab/T07b-x": "<b64>" },
  "commits":  { "main": "<b64 : git log --format=%H%x09%ct%x09%an%x09%s>", "agent/collab/T07b-x": "<b64>" },
  "non_envoyes": 0
};
```

- `fichiers.main` contient `PROTOTYPE.md`, `GAME_DESIGN.md` et `TASKS/*.md`.
- Une branche figure ici seulement si elle a des envois absents de `main`, un ancêtre commun avec `main`, et un envoi de moins de 14 jours. Ses fichiers sont les `TASKS/*.md` modifiés depuis l'ancêtre commun.

### Modèle (ce que rend `TableauAnalyse.analyser`)

```
{ fraicheur: { collecte, ageS, niveau: 'vert'|'orange'|'rouge', message, source, nonEnvoyes },
  avancement: { global: Compte, personnes: [{ nom, compte }], jalons: [{ code, titre, periode, arrets: [texte], compte }] },
  taches: [ Tache + { etat, prochaine, source, phrase, parts: [{ id, etat, points }] } ],
  maintenant: [{ poste, titre, texte, date, ref }],  branches: [{ nom, personne, avance, date }],
  attentes: [{ poste, quand, bloquant, question }],
  modifications: [{ sha, date, personne, message, branche }],      // 15 au plus, la plus récente d'abord
  vision: { phrase, etapes: [{ etape, contenu, quand, ici }], ouEnEst: [texte] },
  erreurs: [{ partie, message }] }
Compte = { points: { fait, a_valider, en_cours, pause, a_faire }, total, pourcentage, taches: { même découpage } }
Tache  = { cle, ids, titre, description, qui, personnes, dependDe, taille, points, morceaux, jalon, marque }
États  : 'fait' | 'a_valider' | 'en_cours' | 'pause' | 'a_faire' | 'abandonnee'
pourcentage = arrondi(100 × (fait + a_valider) / total)
```

### Tâche 1 — Lire les documents (`analyse.js`, première moitié)

**Fichiers** : créer `Tools/tableau/analyse.js` et `Tools/tableau/tests/lecture.test.js`.

**Produit** (sur `window.TableauAnalyse` dans le navigateur, `module.exports` sous Node) :
- `decoderBase64(b64) → texte` (UTF-8).
- `normaliser(texte) → texte` : minuscules, sans accents, sans `**` ni `` ` ``, espaces simples.
- `nettoyer(texte) → texte` : sans marques Markdown ; un lien `[x](y)` devient `x`.
- `extraireIds(texte) → [id]` : motif `/\bT[MSV]?\d{1,2}(?:[a-z]\d?)?(?:-(?:r|fin))?\b/g`, dans l'ordre, sans doublon.
- `lireSections(md, niveau) → [{ titre, corps }]`.
- `lireTableau(corps) → [{ <en-tête nettoyé>: cellule }]` : le premier tableau du texte.
- `classerTexte(texte) → état | null` : garde le premier groupe trouvé dans le texte.
  - fait : `\b(terminee?s?|faite?s?|finie?s?)\b` ;
  - en_cours : `\b(en cours|reprise|commencee?)\b` ;
  - pause : `\b(en pause|bloquee?s?|arret bloquant|en attente)\b` ;
  - a_faire : `\b(a faire|proposee|validee)\b`.

  « fait » devient « a_valider » si `aDesReserves`.
- `aDesReserves(texte) → bool` : `cote code|a relire|a essayer|a valider|sauf|en attente|essai a la main|a faire`.
- `lirePlan(md) → { jalons, dejaFaits, etapes, ouEnEst }` : le tableau du §1, les points du §2, et au §5 les sous-sections « Déjà faits » et « Jx — titre (période) », avec leur tableau et leurs paragraphes « **ARRÊT** ».
  - Points par taille : `s` 1, `m + m` 4, `m` 2, commence par `l` 3, sinon 2. « Déjà faits » : 1 par numéro, `marque` ✅ ou ❌.
  - `morceaux` : les numéros de la cellule « Tâche » égaux au numéro de la ligne suivi d'une lettre.
  - `personnes` : « les deux » → [Ahrmad, Ibrahim] ; commence par « i » → [Ibrahim] ; par « a » → [Ahrmad].
- `lireJournal(md, chemin) → { chemin, poste, enCours, terminees, attentes }`.
  - `enCours` vient du 1er point de « Tâche en cours » : `{ titre, texte, ids, etat }`. Le titre est le 1er passage en gras, sinon les 120 premiers caractères ; les `ids` sont pris dans le titre. `etat` vaut « prochaine » si le point commence par « Prochaine » ; sinon « a_valider » si `classerTexte(titre)` donne fait ou a_valider ; sinon « en_cours ».
  - `terminees` : lignes de « Tâches terminées », `{ ids, texte, date, reserves }` ; les ids sont pris avant la 1re parenthèse de la colonne « Tâche ».
  - `attentes` : lignes des sections « En attente… », `{ quand, bloquant, question, reponse, ouverte }`. `quand` est la 1re colonne ; `bloquant` vaut oui ou non ; `ouverte` est vrai si la réponse est vide ou entre parenthèses.
- `lireFiche(md, chemin) → { chemin, id, statut, etat }` : l'id est le début du nom (`T05a-…` → `T05a`) ; le statut est la ligne « Statut » du tableau, sinon la ligne « > Statut : » des 20 premières lignes.

- [ ] Écrire `lecture.test.js` (`node:test`, `node:assert/strict`) :
  - `extraireIds` : `'T02e-r + T02f-r'` → `['T02e-r','T02f-r']` ; `'T01, T01b, T02'` → 3 numéros ; `'agent/collab/T07b-policier'` → `['T07b']` ; `'TM1-fin'` ; `'T02g1'` ; `'coupée en **TM1a** et **TM1b**'` → `['TM1a','TM1b']`.
  - `classerTexte` :
    - statut de T05a (« **terminée côté code (19/10)** : … à relire par le QG ») → `'a_valider'` ;
    - « à faire (validée par le créateur le 19/10) » → `'a_faire'` ;
    - « validée (QG, 18/10) ; **en pause (18/10)** » → `'a_faire'` ;
    - « en cours depuis le 19/10 » → `'en_cours'` ;
    - « terminée (19/10) » → `'fait'` ;
    - « bloquée : compilation » → `'pause'` ;
    - « rien » et « parfaite » → `null`.
  - `lirePlan`, sur un extrait (Déjà faits ✅ et ❌ ; J0 avec la ligne TM1 « M + M » et ses morceaux ; J1 avec « **ARRÊT J1 (bloquant)** » ; J3 avec « L → à couper » et « séances ») :
    - points 4, 3 et 2 ;
    - morceaux `['TM1a','TM1b']` ;
    - arrêt rattaché à J1, période « semaines 2 à 5 » ;
    - personnes de « I (code), A (essai) » = `['Ibrahim']`.
  - `lireJournal` :
    - 3 cas de « Tâche en cours » : « Prochaine tâche … **T07b — …** » → prochaine ; « **TM1a — … Faite côté carte, à essayer** » → a_valider ; « Tâche : **T02e + T02f — …** » → en_cours, ids `['T02e','T02f']` ;
    - la ligne terminée « T02c (code ; essai à la main à faire) » → ids `['T02c']`, réserves vrai ;
    - attentes : réponse vide → ouverte ; « (à essayer …) » → ouverte ; « **Répondu …** » → fermée.
  - `lireFiche` : la forme tableau (`| Statut | à faire |`) et la forme « > Statut : **terminée** » ; l'id de `TASKS/T02g-dix-voitures.md` est `T02g`.
- [ ] `node --test "Tools/tableau/tests/*.test.js"` : échec (fichier absent).
- [ ] Écrire les fonctions dans `analyse.js`.
- [ ] Relancer : tout vert.
- [ ] Commit « T00d : lecture des documents du projet (plan, journaux, fiches) et ses tests ».

### Tâche 2 — États, points et modèle (`analyse.js`, seconde moitié)

**Fichiers** : modifier `Tools/tableau/analyse.js` ; créer `Tools/tableau/tests/modele.test.js`.

**Utilise** les fonctions de la tâche 1. **Produit** :
- `choisirDocuments(donnees) → { <chemin>: { texte, ref, date } }` : la version de `main`, remplacée par celle d'une branche quand la date de la branche (dans `dates`) est plus récente. `null` = supprimé.
- `etatsDesTaches(plan, journaux, fiches, branches) → [Tache avec etat, prochaine, source, phrase, parts]`.
  - Ordre de confiance de la conception §2 : ✅ ou ❌ du plan ; « Tâches terminées » ; fiche (même numéro, ou numéro suivi d'un chiffre) ; branche (`idDeBranche`) ; `enCours` des journaux.
  - Combinaison : s'il y a un signe fait ou a_valider, l'état est a_valider si un seul signe l'est, sinon fait. À défaut : en_cours, puis pause, puis a_faire (avec `prochaine` si un journal l'annonce).
  - Morceaux : chacun a son état et sa part des points. La ligne est fait (tous faits), a_valider (tous faits, dont un à valider), en_cours (au moins un commencé), sinon son propre état.
- `calculerAvancement(taches) → { global, personnes, jalons }` : un `Compte` du modèle ; « abandonnee » est hors du compte ; « prochaine » compte en a_faire.
- `idDeBranche(nom) → id | null` : d'après le dernier segment (`T07b-…` → `T07b`).
- `personneDeAuteur(nom)` : `/ibrahim/i` → Ibrahim ; `/ahrmad/i` → Ahrmad ; `/\bqg\b|claude/i` → « QG / Claude » ; sinon le nom tel quel.
- `personneDeBranche(nom)` : `agent/collab/` → Ibrahim ; `agent/claude/` → Ahrmad ; sinon « QG / Claude ».
- `analyser(donnees, maintenant) → Modèle` : chaque partie passe par `essayer(partie, fn, defaut)`, qui range l'erreur dans `erreurs`. Fraîcheur : rouge si `ageS > 180`, orange si `github.ok` est faux, sinon vert.

- [ ] Écrire `modele.test.js` :
  - priorités :
    - ✅ du plan avec une fiche « à relire » → fait ;
    - « Tâches terminées » et fiche « terminée côté code » → a_valider ;
    - branche `agent/collab/T07b-x` → en_cours ;
    - la fiche `T02g` « à faire » vaut pour `T02g1` ;
    - ❌ → abandonnee, absente des comptes ;
    - journal « Prochaine tâche … T07b » → a_faire, avec prochaine ;
  - morceaux : TM1 (4 points), TM1a a_valider, TM1b sans signe → ligne en_cours, parts 2 a_valider et 2 a_faire ;
  - points : S fait, M a_valider, M en_cours, L a_faire → total 8, pourcentage 38 ;
  - `choisirDocuments` : une branche plus récente remplace ; une plus ancienne est ignorée ; `null` retire le fichier ;
  - `analyser` :
    - un `PROTOTYPE.md` illisible (vide) → `erreurs` contient « plan », et `maintenant` reste rempli ;
    - âge de 200 s → rouge ; `github.ok` faux → orange ;
    - `personneDeAuteur` de `'IbrahimTO'`, `'Ahrmad08'` et `'QG (Claude)'`.
- [ ] `node --test "Tools/tableau/tests/*.test.js"` : échec.
- [ ] Écrire les fonctions.
- [ ] Relancer : tout vert.
- [ ] Commit « T00d : états des tâches, points et modèle du tableau de bord ».

### Tâche 3 — Lire GitHub (`collecter.sh`), essai sur l'état du 19/10

**Fichiers** : créer `Tools/tableau/collecter.sh` et `Tools/tableau/tests/etat_19_10.test.js` ; ajouter `*.sh text eol=lf` à `.gitattributes`.

**Produit** : `bash Tools/tableau/collecter.sh [--une-fois | --boucle <s>] [--sans-reseau] [--figer <commit>] [--sortie <fichier>]`.
- Écrit le fichier de données (par défaut `Saved/Tableau/donnees.js`) dans `…tmp`, puis `mv -f`. La racine du dépôt est deux dossiers au-dessus du script.
- `--figer` : pas de réseau, `main` = ce commit, aucune branche, source « fige ».
- Sans `refs/tableau/*`, repli sur `refs/remotes/origin/*` (source « copie-locale »).
- `--boucle` : verrou `Saved/Tableau/boucle.pid` (vérifié par `kill -0`) ; une ligne par tour (« 22:03:15  GitHub lu, tableau à jour » ou « GitHub injoignable : … »). `--une-fois` ne fait rien si la boucle tourne.
- `non_envoyes` = `git rev-list --count --since=14.days --branches --not --glob=refs/tableau/*`.

- [ ] Écrire `etat_19_10.test.js`, sauté si `git cat-file -e 73bf319` échoue. Il lance `collecter.sh --figer 73bf319 --sortie <dossier temporaire>/donnees.js`, charge le fichier avec `vm`, puis appelle `analyser(donnees, donnees.collecte)`. Attendu :
  - T00b, T07n et T01 fait ; T05a, T07a et T02c a_valider ;
  - TM1 en_cours (TM1a a_valider, TM1b a_faire) ; T07b a_faire, avec prochaine ; T02h et T00c a_faire ;
  - la ligne « T02b, T02d, TS1 » abandonnee ;
  - global 22 % (15 points sur 67), J0 50 %, J1 38 %, Ahrmad 7 %, Ibrahim 24 % ;
  - 4 attentes (1 de `_JOURNAL.md`, 3 de `_JOURNAL_COLLAB.md`) ;
  - 3 cartes « En ce moment », dont les titres contiennent « T02e + T02f », « TM1a » et « T07b » ;
  - 1re modification : 73bf319, personne Ibrahim ;
  - `erreurs` vide.
- [ ] `node --test "Tools/tableau/tests/*.test.js"` : échec (script absent).
- [ ] Écrire `collecter.sh` et la ligne de `.gitattributes`.
- [ ] Relancer : tout vert.
- [ ] Essais à la main :
  - (a) `--une-fois` sur ce dépôt, avec lecture de GitHub : source github ; branches = celles d'aujourd'hui, sans les anciennes ; `git branch -a` et `git status` inchangés ;
  - (b) un clone dans un dossier `…/Hot Point/HotPoint`, sans `refs/tableau`, avec `--sans-reseau` : source « copie-locale » ;
  - (c) deux `--boucle` : la 2e s'arrête ;
  - (d) `git ls-files --eol Tools/tableau/collecter.sh` donne `attr/text eol=lf`.
- [ ] Commit « T00d : lecture de GitHub chaque minute (collecter.sh), essai sur l'état du 19/10 ».

### Tâche 4 — La page (`tableau.html`, `affichage.js`)

**Fichiers** : créer `Tools/tableau/tableau.html`, `Tools/tableau/affichage.js` et `Tools/tableau/tests/capture_page.js` (outil d'essai, que `node --test` ne lance pas).

**Utilise** `TableauAnalyse.analyser` et le modèle. **Produit** `TableauAffichage.demarrer({ donnees: '../../Saved/Tableau/donnees.js', intervalleS: 60 })` :
- Charge le fichier par une nouvelle balise `<script>` (`?t=<heure>`), analyse et dessine. Recommence toutes les 60 s sans recharger la page. Garde le dernier modèle si un chargement échoue. Met l'âge des données à jour toutes les 10 s.
- Garde les parties repliées (`<details data-cle>`) d'un dessin à l'autre, et dans la mémoire du navigateur (protégée par `try`).
- Sections et libellés de la conception §1. États affichés : Fait, À valider, En cours, En pause, À faire, Prochaine, Abandonnée.
- Voyant : « À jour — GitHub vérifié il y a … » ; « GitHub injoignable — données de … » ; « Mise à jour arrêtée depuis … — relance Tools\Tableau_de_bord.bat ». Sans données : « Pas encore de données : double-clique sur Tools\Tableau_de_bord.bat ».
- Anneau et barres en SVG ; couleurs en variables CSS, en clair et en sombre (lire le skill dataviz avant).
- Une partie citée dans `erreurs` (noms : plan, journaux, fiches, taches, avancement, maintenant, attentes, modifications, vision) affiche « Partie illisible » et le message ; les autres parties s'affichent normalement.

- [ ] Lire le skill dataviz ; choisir les couleurs des 5 états et des 2 personnes.
- [ ] Écrire `tableau.html` et `affichage.js`.
- [ ] Écrire `capture_page.js` : ouvre la page avec Chromium (Playwright), attend le dessin, échoue à la moindre erreur de la page, enregistre une image. Option : le fichier de données à utiliser (copié à côté de la page).
- [ ] Essais :
  - (a) données réelles de la tâche 3 → images en clair et en sombre, relues à l'œil (chiffres = ceux du test du 19/10) ;
  - (b) sans fichier de données → « Pas encore de données » ;
  - (c) un journal contenant `<b>x</b> & <script>` → texte affiché tel quel, aucune erreur ;
  - (d) fichier de données réécrit, page ouverte → nouveau dessin en moins de 70 s, sans rechargement (la position dans la page est gardée).
- [ ] Commit « T00d : la page du tableau de bord (avancement, en ce moment, attentes, tâches, modifications, vision) ».

### Tâche 5 — Le double-clic, le mode d'emploi, le rapport

**Fichiers** : créer `Tools/Tableau_de_bord.bat` et `Tools/tableau/LISEZMOI.md` ; modifier cette fiche (statut, rapport) et `TASKS/_JOURNAL.md` (une ligne dans « Tâches terminées »).

**Produit** :
- Le `.bat` cherche `bash.exe` dans `%CLAUDE_CODE_GIT_BASH_PATH%`, `%ProgramFiles%\Git\bin`, `%ProgramW6432%\Git\bin`, `%ProgramFiles(x86)%\Git\bin`, `%LocalAppData%\Programs\Git\bin` et `%UserProfile%\scoop\apps\git\current\bin`. Jamais le `bash.exe` de `System32`, qui est WSL. S'il n'en trouve aucun : un message, puis `pause`.
- Ensuite : chemin du script écrit avec des `/`, `collecter.sh --une-fois`, `start "" tableau.html`, `start "Tableau de bord - mise a jour" /min … --boucle 60`.

- [ ] Écrire le `.bat` et `LISEZMOI.md` (ce que lit la page, formats à garder, tests, `refs/tableau/*`, constantes).
- [ ] Vérifier :
  - `git ls-files --eol Tools/Tableau_de_bord.bat` donne crlf ;
  - aucun caractère non ASCII dans le `.bat` ;
  - syntaxe cmd relue ligne à ligne (pas de Windows ici).
- [ ] Tous les tests : `node --test "Tools/tableau/tests/*.test.js"` vert ; `capture_page.js` sur les données du jour.
- [ ] Rapport de 10 lignes dans la fiche, statut « terminée côté code, à essayer par le créateur », ligne au journal ; commit ; `git push -u origin claude/vibrant-curie-duc044`.
- [ ] Relecture finale de toute la branche par un relecteur neuf.

## Suite du 20/10 : corrections et améliorations (demande du créateur)

> Demande du créateur (20/10) : « corrige les défauts et cherche des améliorations ». Il a choisi 2 améliorations sur 4 proposées : « prêtes ou bloquées » et « nouveautés » (écartées : liens vers GitHub, courbe d'avancement). Chaque point est écrit d'abord comme un test qui échoue.

**Les 6 défauts laissés après la relecture du 19/10**
1. Titre d'un point « Tâche en cours » : seuls les numéros placés avant le premier tiret (« — ») comptent. Sans tiret, seul le premier numéro compte. « T09a — … (attend T08a) » ne met plus T08a en cours.
2. Fraîcheur :
   - l'heure des données est prise après la lecture de GitHub ;
   - le voyant passe au rouge après 5 minutes sans nouvelles, et non plus 3 (60 s d'attente + 60 s de délai de GitHub + 60 s de relecture de la page) ;
   - si une commande Git échoue pendant l'écriture, l'ancien fichier de données reste (« lecture incomplète »).
3. Renommages : `--no-renames` dans `git diff` et `git log`. Une fiche renommée sur une branche n'apparaît plus en double.
4. La carte « En ce moment » montre la branche en cours de son poste : une branche de la même personne qui porte un numéro de la carte, ou toutes ses branches si elle n'a qu'une carte.
5. Pas de 2e fenêtre : `collecter.sh --boucle-active` répond « oui » (code 0) si la boucle tourne. Le `.bat` ne relance la fenêtre réduite que si elle ne tourne pas.
6. Coût sous Windows : une « signature » (branches de GitHub et de ce PC, jour, version du script) est gardée dans `Saved/Tableau/`. Si elle n'a pas changé, seules l'heure et l'état de GitHub sont réécrits (environ 25 programmes par lecture au lieu d'environ 250).

**Amélioration 1 — prêtes ou bloquées**
- La colonne « Dépend de » du plan est lue morceau par morceau :
  - un numéro de tâche ou de morceau (TM1a) est fait s'il est fait ou à valider ;
  - « J2 » est fait quand toutes les tâches du jalon le sont ; « ARRÊT J1 » aussi (la page ne peut pas savoir si l'essai est passé) ;
  - « — » ne dépend de rien ;
  - un autre texte (« images d'Ahrmad », « pack Fab dans le projet ») est une condition que la page ne peut pas vérifier.
- Chaque tâche à faire est « prête », « prête si : <condition> » ou « attend <numéros> ».
- Nouvelle partie « Prochaine étape », entre « En ce moment » et « Ce qu'on attend de toi » :
  - pour le prochain arrêt pas encore atteint, les tâches qui restent ;
  - la plus longue chaîne de tâches non faites qui y mène (aujourd'hui T00c → T06a → T08a → T07b → T09a) ;
  - les tâches prêtes à démarrer, par personne.

**Amélioration 2 — nouveautés**
- À chaque départ de la page, le navigateur garde ce qu'on a vu : les envois, l'état des tâches, les cartes « En ce moment » et les questions.
- À la visite suivante, une pastille « nouveau » marque :
  - un envoi pas encore vu ;
  - une tâche qui a changé d'état (avec l'ancien état) ;
  - une carte dont le titre a changé ;
  - une nouvelle question.
- Quand un envoi arrive pendant qu'on regarde ailleurs, l'onglet affiche « (N) » jusqu'au retour sur la page.
- En haut de la page, le dernier envoi de chacun (Ahrmad, Ibrahim, QG / Claude), avec « il y a … ».

**Tests** : un test par défaut et par règle :
- `lecture.test.js`, `modele.test.js` ;
- `collecte.test.js`, avec un faux `git` qui ralentit ou fait échouer une commande et compte les appels ;
- l'état réel du 19/10 : prêtes T00c, T05b et TS2 (si « images d'Ahrmad ») ; chaîne vers l'ARRÊT J1 T00c → T06a → T08a → T07b → T09a.

Puis captures Chromium, relecture par un relecteur neuf, et `LISEZMOI.md` à jour.

**Fait le 20/10** : tout ce qui précède, plus les corrections de la relecture (voir « Décisions » et le rapport) ; fusionné dans `main` et poussé (commit f7deb4d).

## Suite du 20/10 (2) : graphiques et barres en temps réel (demande du créateur)

> Demande du créateur (20/10) : « Ça serait aussi possible d'ajouter des beaux design de graphique et deux barres de progression en temps réel ? »
>
> Ses choix :
> - les deux barres : « les deux à la fois », c'est-à-dire sa part du prototype et, juste dessous, sa tâche en cours ;
> - les graphiques : « anneau et barres animés » et « courbe d'avancement » (écartés : activité jour par jour, mur des tâches) ;
> - la façon : « tout fait main » (écartées : la bibliothèque Chart.js, une courbe exacte rejouée sur l'historique).
>
> Compréhension et conception validées par le créateur sur maquettes (vraies données du 20/10).

**1. Les barres de chacun et leurs tâches en cours** (partie « Avancement »)
- La barre de chaque personne (sa part du prototype) ne change pas.
- Juste dessous, une petite barre par carte « En ce moment » de cette personne : Ahrmad en a deux (conduite, carte), Ibrahim une.
- **Libellé**, par exemple « ↳ Conduite · T02e + T02f » :
  - pour une personne qui a deux cartes, le nom du poste après le tiret (« Conduite », « Carte ») ;
  - sinon « En cours », ou « Prochaine » si la carte annonce la prochaine tâche.
- **Ce qu'elle compte** : les cases à cocher (`- [ ]`, `- [x]`, `- [X]`) de la section « Terminé quand » ou « Critères de fin » de la fiche de chaque numéro de la carte. Les cases ailleurs dans la fiche ne comptent pas.
  - Un morceau (TM1a) prend la fiche de sa ligne (TM1) ; une fiche vaut aussi pour son numéro suivi d'un chiffre (T02g pour T02g1).
  - Plusieurs fiches : leurs cases s'additionnent (T02e + T02f : 7 sur 11 le 20/10).
  - La fiche lue est celle que la page choisit déjà : la plus récente, branche comprise. Une case cochée sur une branche et envoyée fait donc avancer la barre avant la fusion.
- **Dessin** :
  - barre de 8 px, remplie du bleu du « fait » sur la piste du « à faire », bout arrondi de 4 px, « 7 / 11 cases » à droite ;
  - au survol, une bulle par fiche : « T02e : 4 sur 7 · T02f : 3 sur 4 ».
- **Cas particuliers** :
  - sans fiche : « pas encore de fiche : la barre apparaîtra quand elle sera écrite » ;
  - si seuls certains numéros ont une fiche, la barre compte celles-là et la bulle nomme les autres ;
  - fiche sans liste : « pas de liste « Terminé quand » dans la fiche ».

**2. Les animations**
- **Quand un chiffre change entre deux lectures**, le dessin glisse de l'ancienne à la nouvelle valeur en 0,8 s (départ rapide, arrivée douce), et le chiffre défile en même temps.
  - Ce qui glisse : l'anneau, les barres des personnes et des jalons, les petites barres.
  - Une étiquette « +5 % », « −2 % » ou « +1 case » reste 10 s à côté du chiffre.
- **À l'ouverture de la page**, les barres et l'anneau se remplissent depuis zéro, sans étiquette.
- **La référence** est ce qui a été affiché pendant que la page était visible : un changement arrivé onglet caché s'anime au retour.
- **Rien ne bouge** si rien ne change. Si l'ordinateur est réglé pour réduire les animations (`prefers-reduced-motion`), il n'y a ni glissement ni défilement ; l'étiquette reste.

**3. La courbe « Avancement au fil des jours »** (nouvelle partie, sous « Avancement »)
- **Un point par jour**, du jour de la première tâche finie au jour des données. Valeur : les points faits ou à valider à la fin de ce jour, sur le total actuel du plan (abandonnées non comptées).
- **Date de chaque numéro fait ou à valider**, dans cet ordre :
  1. la ligne « Tâches terminées » d'un journal qui le nomme (la plus ancienne s'il y en a plusieurs) : la première date jj/mm de la colonne Date. L'année est celle des données, ou la précédente si la date tomberait plus d'un jour après les données (changé le 20/10 sur décision du créateur : une date jusqu'à 31 jours dans l'avenir est une faute de frappe, comptée au jour des données ; voir « Décisions ») ;
  2. sinon, s'il est coché ✅ dans « Déjà faits » : le premier jour de la courbe ;
  3. sinon : le jour de la dernière modification du document qui l'a dit fait (fiche ou journal).
- Une ligne à plusieurs numéros compte chaque numéro pour sa part, chacun à sa date ; un morceau fait ou à valider (TM1a) compte sa part.
- **Le 20/10, la courbe donne** :

  | Jour | 14/10 | 15/10 | 16/10 | 17/10 | 18/10 | 19/10 | 20/10 |
  | --- | --- | --- | --- | --- | --- | --- | --- |
  | Avancement | 1,5 % | 4,5 % | 9 % | 9 % | 12 % | 22 % | 22 % |
- **Objectifs en pointillés** : pour chaque jalon qui a un arrêt (J1, J2), les points de « Déjà faits » et de tous les jalons jusqu'à lui, sur le total. Le 20/10 : « ARRÊT J1 · 39 % », « ARRÊT J2 · 60 % ».
- **Dessin** :
  - une seule série, donc pas de légende ; trait de 2 px du bleu du « fait », aire du même bleu à 10 % ;
  - point de fin de rayon 5 entouré de la couleur du fond, avec la valeur à droite ;
  - grille fine et pleine, tous les 20 % (tous les 10 % si l'échelle s'arrête à 40 % ou moins) ; échelle de 0 à 10 % au-dessus de l'objectif le plus haut ou de la valeur du jour, la plus grande des deux ;
  - dates en bas : une sur deux, sur trois… quand il y en a plus de 10.
- **Survol ou clavier** : un trait vertical suit le jour le plus proche, avec la bulle « 22 % · 19/10 · finies ce jour : TM1a, T05a, T07n, T07a ». Au clavier, la courbe se sélectionne avec Tab, puis les flèches gauche et droite changent de jour.
- « Les chiffres en tableau » (replié) donne, pour chaque jour, le pourcentage et les tâches finies ce jour-là.
- Moins de 2 jours de données : une phrase à la place de la courbe.

**4. Technique et essais**
- **`analyse.js`** :
  - `lireCriteres(md)` : les cases de la section (`coches`, `total`), ou null sans liste ; rangé dans le résultat de `lireFiche` ;
  - `tachesEnCours` : par personne, ses cartes, avec le libellé, les numéros, les cases de chaque fiche et leur somme ;
  - `courbeAvancement` : les jours, la valeur et les numéros finis de chaque jour, et les objectifs ;
  - tout entre dans le modèle d'`analyser`, protégé comme les autres parties (« Partie illisible »).
- **`affichage.js`** : les petites barres sous les personnes, la partie « Avancement au fil des jours », et un petit moteur d'animation. Il garde en mémoire les valeurs affichées, fait glisser les largeurs et les arcs (transitions CSS), fait défiler les chiffres (`requestAnimationFrame`) et pose les étiquettes de différence.
- **`tableau.html`** : les styles, clairs et sombres.
- **Rien d'autre ne change** : pas de lecture de GitHub en plus, pas de bibliothèque, pas de nouveau fichier de données.
- **Essais**, chacun écrit d'abord en échec :
  - `lecture.test.js` : les cases d'une fiche (les deux noms de section, `[x]`/`[X]`/`[ ]`, cases hors de la section ignorées, fiche sans liste) et les dates jj/mm ;
  - `graphiques.test.js` (nouveau) :
    - petites barres : deux cartes, fiches additionnées, morceau, sans fiche, version de la branche ;
    - courbe : dates des journaux, ✅ sans date, document daté, ligne à plusieurs numéros, parts, cumul, objectifs, changement d'année ;
  - `etat_19_10.test.js` : les valeurs réelles au commit 73bf319 ;
  - dans Chromium, `tests/essai_animations.js` :
    - une barre part de l'ancienne valeur et finit à la nouvelle ;
    - l'étiquette apparaît puis s'en va ;
    - rien ne bouge sans changement ;
    - aucun glissement avec « réduire les animations » ;
    - l'animation se joue au retour d'un onglet caché ;
  - captures claire, sombre et à 390 px.

**Hypothèses (à relire par le QG)**
- La courbe est approximative : un numéro sans date de journal prend celle de son document, ce qui peut le placer trop tard (une fiche retouchée après coup).
- Le total est celui du plan du jour : si le plan change, toute la courbe change d'échelle.
- Un arrêt demande toutes les tâches des jalons d'avant. J3, mené en parallèle de J2, n'entre pas dans l'objectif de l'ARRÊT J2.

**Fait le 20/10** : tout ce qui précède, plus les finitions de la relecture finale et la règle des dates choisie par le créateur (voir « Décisions » et le rapport) ; fusionné dans `main` et poussé (commit a15a1f9).

## Plan des graphiques (écrit avant le code, 20/10)

> **Pour l'agent qui construit** : suivre les tâches dans l'ordre, test d'abord (superpowers:executing-plans ou subagent-driven-development), cases `- [ ]` à cocher au fur et à mesure.

**But** : les barres de chacun avec leurs tâches en cours, l'anneau et les barres animés, et la courbe « Avancement au fil des jours », comme décrit dans la conception juste au-dessus.

**Architecture** :
- `analyse.js` calcule les tâches en cours par personne et la courbe, à partir des données déjà lues : fiches, journaux, dates des documents.
- Un nouveau fichier, `graphiques.js`, contient le moteur d'animation et le dessin de la courbe. Ses petites fonctions de calcul sont exportées pour Node.
- `affichage.js` assemble la page.

**Outils** : JavaScript sans bibliothèque, SVG, transitions CSS, `node:test`, Playwright et Chromium pour les essais en navigateur.

**Conception** : la section « Suite du 20/10 (2) » ci-dessus.

### Contraintes communes
- Ni bibliothèque, ni réseau, ni nouveau fichier de données ; la page marche en `file://`. Tout texte venu des documents est inséré comme texte (`textContent`), jamais comme HTML.
- **Petites barres** : 8 px de haut, bout arrondi de 4 px, `--fait` sur la piste `--afaire`.
- **Courbe** :
  - trait de 2 px `--fait`, aire `--fait` à 10 % ;
  - point de fin de rayon 5, entouré de 2 px de `--surface` ;
  - grille pleine de 1 px `--grille`, tous les 20 % (tous les 10 % si l'échelle s'arrête à 40 % ou moins) ;
  - objectifs en pointillés `4 4` ;
  - échelle : la plus grande valeur entre l'objectif le plus haut et la valeur du jour, plus 10 %, arrondie à la dizaine au-dessus.
- **Animation** : 0,8 s, `cubic-bezier(.2, .8, .2, 1)` ; étiquettes de différence pendant 10 s ; rien sans changement ; avec `prefers-reduced-motion: reduce`, ni glissement ni défilement, mais les étiquettes restent.
- **Textes exacts** :
  - « ↳ Conduite · T02e + T02f » ; « 7 / 11 cases » ;
  - « pas encore de fiche : la barre apparaîtra quand elle sera écrite » ; « pas de liste « Terminé quand » dans la fiche » ;
  - « Avancement au fil des jours » ; « ARRÊT J1 · 39 % » ; « Les chiffres en tableau » ;
  - bulle de la courbe : « 22 % · 19/10 · finies ce jour : TM1a, T05a, T07n, T07a ».
- **Jours** : jours du calendrier à l'heure locale. Le jour suivant se calcule avec `new Date(a, m, j + 1)`, jamais en ajoutant 86 400 s (changement d'heure le 25/10). Les essais de dates fixent `process.env.TZ = 'Europe/Paris'`.
- **Essais** : `TMPDIR=<dossier de travail> node --test "Tools/tableau/tests/*.test.js"`. Commits en français avec les deux lignes d'attribution, sur la branche `claude/vibrant-curie-duc044` ; fusion dans `main` seulement sur accord du créateur.

### Points à surveiller (ce qu'un utilisateur rencontrera sans qu'un essai le montre de lui-même)
1. **Le passage à l'heure d'hiver du 25/10** : la courbe garde exactement un point par jour de calendrier (essai à la tâche 2).
2. **Une longue histoire** (plusieurs mois) : les dates en bas ne se chevauchent pas. La fonction qui choisit une date sur 2, sur 3… est essayée seule (tâche 3).
3. **Un retour sur l'onglet juste après un dessin**, ou deux dessins rapprochés : aucune barre ne revient en arrière, et l'animation part de ce qui a été vu (essai en navigateur, tâche 4).
4. **Une liste « Terminé quand » sans case**, ou avec des sous-cases : pas de barre fantôme, sous-cases comptées (essai à la tâche 1).
5. **Aucune tâche finie**, ou un seul jour de données : une phrase, pas de courbe vide ni d'erreur (essai à la tâche 2, capture à la tâche 3).

### Tâche 1 — Les cases des fiches et les tâches en cours de chacun (`analyse.js`)

**Fichiers** : modifier `Tools/tableau/analyse.js` ; essais dans `Tools/tableau/tests/lecture.test.js` et `Tools/tableau/tests/graphiques.test.js` (nouveau).

**Interfaces** :
- **Produit** :
  - `lireCriteres(md: string) -> { coches: number, total: number } | null`. Les cases de la section de niveau 2 dont le titre (normalisé) commence par « termine quand » ou « criteres de fin », sous-cases comprises ; `null` sans section ou sans case. Rangé dans `lireFiche(...).criteres`.
  - Chaque carte de `cartesDuMoment` reçoit `etat` (`en_cours`, `prochaine` ou `a_valider`, pris dans `enCours.etat`).
  - `tachesEnCours(cartes, fiches, plan) -> [{ personne, lignes: [{ poste, libelle, ids, fiches: [{ id, coches, total }], manquantes: [id], sansListe: [id], coches, total }] }]`, une entrée par personne de `PERSONNES`, dans l'ordre.
  - Le modèle d'`analyser` reçoit `tachesEnCours`, calculé dans la partie `'maintenant'` de `essayer`.
- **Utilise** : `ficheVautPour`, `cartesDuMoment`, `lirePlan` (les `morceaux` de chaque ligne).

- [x] **Essai** dans `lecture.test.js`, « lireCriteres compte les cases de « Terminé quand » ou « Critères de fin », pas les autres » :
  ```js
  const md = '## Plan\n\n- [x] étape hors liste\n\n## Terminé quand\n\n- [x] Build\n- [X] Tests\n- [ ] Essai du créateur\n  - [ ] sous-case\n\n## Rapport\n\n- [ ] autre\n';
  assert.deepEqual(A.lireCriteres(md), { coches: 2, total: 4 });
  assert.deepEqual(A.lireCriteres('## Critères de fin (tous obligatoires)\n\n- [ ] a\n- [x] b\n'), { coches: 1, total: 2 });
  assert.equal(A.lireCriteres('## Objectif\n\nRien.\n'), null);
  assert.equal(A.lireCriteres('## Terminé quand\n\nQuand c\'est fini.\n'), null);
  ```
  L'essai existant `lireFiche lit le statut…` attend désormais `criteres: null` dans l'objet de T02g.
- [x] **Essai** dans `graphiques.test.js` (nouveau), données communes aux tâches 1 et 2. Le plan, les journaux, les fiches et les dates sont décrits ci-dessous. `donnees(fichiers, dates, branches)` construit le `TABLEAU_DONNEES` avec `collecte` = 20/10/2026 à 10:00, heure de Paris.
  - **Plan** :
    - Déjà faits : `T01, T02` ✅ (2 points), `T03` ✅ (1), `T04` ❌ ;
    - J1 avec ARRÊT J1 : `T05a` I M, `T07a` I M, `TM1` A « M + M », coupé en TM1a et TM1b ;
    - J2 avec ARRÊT J2 : `T02e + T02f` A M, `T07b` I M ;
    - J3 sans arrêt : `TS2` A L.
    - Total : 18 points.
  - **Journaux** :
    - `_JOURNAL.md` : en cours « **T02e + T02f — conduite** » ; terminées 14/10 T01 et 15/10 T02 ;
    - `_JOURNAL_CARTE.md` : en cours « **19/10 : TM1a — la carte. Faite côté carte, à essayer par le créateur.** » ; aucune terminée ;
    - `_JOURNAL_COLLAB.md` : « Prochaine tâche de cet ordinateur : **T07b — poursuite** » ; terminée 18/10 T07a.
  - **Fiches** :
    - `T05a-sante.md` « terminée (19/10) » avec 2 cases sur 2 ;
    - `T02e-conduite.md` « en cours » avec 4 sur 7 ;
    - `T02f-son.md` « en cours » avec 3 sur 4 ;
    - `TM1-carte.md` « en cours » avec 0 sur 2 (« Critères de fin »).
  - **Dates des documents** : `_JOURNAL.md` 20/10 09:00, `_JOURNAL_CARTE.md` 19/10 20:22, `T05a-sante.md` 19/10 10:00, `_JOURNAL_COLLAB.md` 18/10 12:00, les autres 17/10 12:00.
  - « tâches en cours : une ligne par carte, cases additionnées, morceau, sans fiche » :
    ```js
    assert.deepEqual(m.tachesEnCours.map((p) => [p.personne, p.lignes.map((l) => [l.libelle, l.ids, l.coches, l.total, l.manquantes])]),
      [['Ahrmad', [['Conduite', ['T02e', 'T02f'], 7, 11, []], ['Carte', ['TM1a'], 0, 2, []]]],
       ['Ibrahim', [['Prochaine', ['T07b'], 0, 0, ['T07b']]]]]);
    assert.deepEqual(m.tachesEnCours[0].lignes[0].fiches, [{ id: 'T02e', coches: 4, total: 7 }, { id: 'T02f', coches: 3, total: 4 }]);
    ```
  - « une seule carte : « En cours » ; fiche sans liste : sansListe » : le journal d'Ibrahim est passé à « **T07b — poursuite** » et une fiche `T07b-poursuite.md` sans section de cases est ajoutée. On attend `['En cours', ['T07b'], 0, 0, []]` et `sansListe` `['T07b']`.
  - « la fiche cochée sur une branche plus récente compte » : une branche `agent/claude/T02e-x` porte `T02e-conduite.md` avec 5 cases sur 7, datée du 20/10 09:30. On attend la ligne Conduite à `8` sur `11`.
- [x] **Lancer** `node --test Tools/tableau/tests/lecture.test.js Tools/tableau/tests/graphiques.test.js` : les nouveaux essais échouent (`A.lireCriteres is not a function`, `tachesEnCours` absent).
- [x] **Écrire** `lireCriteres`, `etat` sur les cartes, `tachesEnCours` et son entrée dans `analyser` et dans l'export.
  - **Recherche de la fiche d'un numéro** : d'abord `ficheVautPour` ; sinon la ligne du plan dont `morceaux` contient le numéro, puis la fiche de son premier numéro. Une même fiche n'est comptée qu'une fois.
  - **Libellé** : si la personne a deux cartes ou plus, le poste après « — », première lettre en majuscule ; sinon `Prochaine` pour une carte `prochaine`, et `En cours` dans les autres cas.
- [x] **Relancer** : tout est vert, les 67 essais d'avant compris.
- [x] **Commit** « T00d : cases des fiches et tâches en cours de chacun (analyse) ».

### Tâche 2 — La courbe d'avancement (`analyse.js`)

**Fichiers** : modifier `Tools/tableau/analyse.js` ; essais dans `lecture.test.js`, `graphiques.test.js` et `etat_19_10.test.js`.

**Interfaces** :
- **Produit** :
  - `lireDateJour(texte: string, reference: number) -> number | null`. Minuit à l'heure locale, en secondes, de la première date jj/mm du texte. L'année est celle de `reference`, ou la précédente si la date tomberait plus d'un jour après `reference`.
  - `courbeAvancement({ taches, journaux, fiches, docs, avancement, plan, collecte }) -> { jours: [{ jour, etiquette: 'jj/mm', valeur, finies: [id] }], objectifs: [{ nom: 'ARRÊT J1', valeur }] } | null`. `valeur` est en pourcentage, arrondi au dixième ; `null` quand rien n'est fini.
  - Les signes de `signesPour` portent `chemin`, le document d'où ils viennent (journal ou fiche).
  - Le modèle d'`analyser` reçoit `courbe`, calculée dans la partie `'courbe'` de `essayer`.
- **Utilise** : `taches` (`parts`, `marque`, `ids`, `points`), `journaux[].terminees[].date`, `choisirDocuments` (`date` de chaque document), `avancement.jalons` (`compte.total`), `plan.jalons[].arrets`.

- [x] **Essai** dans `lecture.test.js`, « lireDateJour : jj/mm au jour local, année des données ou la précédente » (avec `process.env.TZ = 'Europe/Paris'`) :
  ```js
  const ref = Date.parse('2026-10-20T08:00:00+02:00') / 1000;
  assert.equal(A.lireDateJour('19/10', ref), Date.parse('2026-10-19T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('18/10 (soir)', ref), Date.parse('2026-10-18T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('21/10', ref), Date.parse('2026-10-21T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('28/12', ref), Date.parse('2025-12-28T00:00:00+01:00') / 1000);
  assert.equal(A.lireDateJour('Arrêt 1', ref), null);
  ```
- [x] **Essais** dans `graphiques.test.js`, avec les données de la tâche 1 :
  - « courbe : un point par jour, cumul sur le total, dates des journaux, ✅ sans date au premier jour, document daté » :
    ```js
    assert.deepEqual(m.courbe.jours.map((j) => [j.etiquette, j.valeur, j.finies]), [
      ['14/10', 11.1, ['T01', 'T03']], ['15/10', 16.7, ['T02']], ['16/10', 16.7, []], ['17/10', 16.7, []],
      ['18/10', 27.8, ['T07a']], ['19/10', 50, ['T05a', 'TM1a']], ['20/10', 50, []]]);
    ```
  - « courbe : objectifs des arrêts » : `[['ARRÊT J1', 61.1], ['ARRÊT J2', 83.3]]` (J3 sans arrêt n'en donne pas).
  - « courbe : un point par jour au changement d'heure » : `collecte` le 27/10/2026 à 10:00 et une ligne terminée datée du 24/10. On attend les étiquettes `['24/10', '25/10', '26/10', '27/10']`, et des `jour` qui sont chacun minuit à Paris.
  - « courbe : rien de fini → null ; un seul jour → un point » : le plan sans tâche cochée ni journal donne `m.courbe === null`. Une seule tâche finie le jour même donne `jours.length === 1`.
- [x] **Essai** dans `etat_19_10.test.js` : au commit 73bf319, `m.courbe.jours.map((j) => [j.etiquette, j.valeur])` vaut `[['14/10', 1.5], ['15/10', 4.5], ['16/10', 9], ['17/10', 9], ['18/10', 11.9], ['19/10', 22.4]]`. Les objectifs valent `[['ARRÊT J1', 38.8], ['ARRÊT J2', 59.7]]`. Les tâches en cours valent `[['Ahrmad', [['Conduite', 7, 11], ['Carte', 0, 8]]], ['Ibrahim', [['Prochaine', 0, 0]]]]`.
- [x] **Lancer** : les nouveaux essais échouent (`lireDateJour` et `courbe` absents).
- [x] **Écrire** `lireDateJour`, `chemin` sur les signes et `courbeAvancement`, branchés dans `analyser` et dans l'export.
  - **Unités finies** : les parts finies d'une ligne coupée (morceaux, ou ligne à plusieurs numéros pas toute finie) ; sinon, si la ligne est finie, ses numéros à parts égales.
  - **Date de chaque unité** : la plus ancienne date des lignes terminées qui la nomment ; sinon le premier jour si la ligne est ✅ ; sinon le jour de `docs[signe.chemin].date`, avec `signe = combiner(signesPour(id, journaux, fiches, [])).signe` ; à défaut, le jour des données.
  - **Ordre de `finies`** : celui du plan.
- [x] **Relancer** : tout est vert.
- [x] **Commit** « T00d : courbe d'avancement au fil des jours (analyse) ».

### Tâche 3 — Les petites barres et la courbe dans la page (`graphiques.js`, `affichage.js`, `tableau.html`)

**Fichiers** :
- créer `Tools/tableau/graphiques.js` ;
- modifier `affichage.js`, `tableau.html` (styles et `<script src="graphiques.js">` avant `affichage.js`), `tests/capture_page.js` (copier `graphiques.js` ; option `--largeur <px>`, qui fait échouer l'outil si la page déborde à droite de plus d'un pixel) et `tests/essai_nouveautes.js` (copier `graphiques.js`) ;
- essais dans `graphiques.test.js`.

**Interfaces** :
- **Produit**, dans `graphiques.js`, exporté en `window.TableauGraphiques` et en `module.exports` :
  - `pasDesEtiquettes(nombreDeJours: number) -> number` : 1 jusqu'à 10 jours, puis le plus petit pas qui laisse au plus 10 étiquettes ;
  - `echelleDe(valeurs: number[]) -> number` : le maximum plus 10, arrondi à la dizaine au-dessus, au plus 100 ;
  - `dessinerCourbe(courbe, outils: { el, svg, repliable }) -> HTMLElement` : la figure SVG, sa bulle, le clavier et le tableau des chiffres.
- **Utilise** : `m.tachesEnCours` (tâche 1), `m.courbe` (tâche 2).

- [x] **Essai** dans `graphiques.test.js`, « pas des étiquettes et échelle de la courbe » :
  ```js
  assert.deepEqual([7, 10, 11, 20, 21, 90].map(G.pasDesEtiquettes), [1, 1, 2, 2, 3, 9]);
  assert.equal(G.echelleDe([22.4, 38.8, 59.7]), 70);
  assert.equal(G.echelleDe([12, 25]), 40);
  assert.equal(G.echelleDe([95, 99]), 100);
  ```
- [x] **Lancer** : l'essai échoue (fichier absent).
- [x] **Écrire `graphiques.js`**.
  - **Fonctions de calcul et `dessinerCourbe`** :
    - grille, axes, objectifs, aire, trait et point de fin, comme dans les contraintes communes ; libellé « ARRÊT J1 · 39 % » à droite de chaque objectif ;
    - au survol, un viseur suit le jour le plus proche ;
    - une bulle propre à la figure (pas la bulle de la page) montre « 22 % · 19/10 · finies ce jour : … » ;
    - au clavier, `tabindex="0"` sur le SVG ; les flèches ← et → changent de jour ;
    - « Les chiffres en tableau » est repliable, avec les colonnes Jour, Avancement, Finies ce jour-là ;
    - avec un seul jour, la phrase « La courbe apparaîtra dès le deuxième jour de travail. » ; sans tâche finie (`m.courbe === null`), « Aucune tâche finie pour l'instant : la courbe partira de la première. ».
  - **Dans `affichage.js`** :
    - sous chaque ligne de personne, ses lignes de `tachesEnCours` : libellé, petite barre et « n / N cases ». La bulle détaille les fiches et nomme les numéros sans fiche. Les textes « pas encore de fiche… » et « pas de liste… » s'affichent sur deux colonnes ;
    - la partie « Avancement au fil des jours » vient juste après « Avancement », dans `partieSure`, avec l'avis « Partie illisible » des parties `plan` et `courbe`.
- [x] **Relancer** les essais Node : tout est vert.
- [x] **Captures** avec `capture_page.js` sur les données réelles (`collecter.sh --figer HEAD --sortie …`) :
  - claire : `--contient "Avancement au fil des jours" --contient "cases" --contient "ARRÊT J1 · 39 %"` ;
  - sombre ;
  - `--largeur 390` sans débordement ;
  - des données sans aucune tâche finie : la phrase s'affiche, sans erreur de la page.
- [x] **Commit** « T00d : tâches en cours sous chaque personne et courbe d'avancement (page) ».

### Tâche 4 — Les animations (`graphiques.js`, `affichage.js`, `tableau.html`)

**Fichiers** : modifier `graphiques.js`, `affichage.js` et `tableau.html` ; créer `Tools/tableau/tests/essai_animations.js`.

**Interfaces** :
- **Produit**, dans `graphiques.js`, `creerAnimateur({ reduire: () => boolean })`, qui renvoie :
  - `commencer(visible: boolean)` : au début de chaque dessin ;
  - `segments(elements: HTMLElement[], cle: string, valeurs: number[])` : pour les `flex-grow` des barres et des petites barres ;
  - `arcs(cercles: SVGElement[], cle: string, longueurs: number[], tour: number)` : pour l'anneau ;
  - `nombre(element: HTMLElement, cle: string, valeur: number, ecrire: (v: number) => string)` : pour faire défiler un chiffre ;
  - `ecart(cle: string, valeur: number) -> number | null` : pour les étiquettes de différence ;
  - `terminer()` : en fin de dessin.
- **Clés** : `anneau`, `personne:<nom>`, `jalon:<code>`, `tache:<poste>`, et pour les chiffres `pct:global`, `pct:personne:<nom>`, `pct:jalon:<code>`, `cases:<poste>`.
- **Utilise** : les dessins de la tâche 3.

- [x] **Essai en navigateur** `essai_animations.js --donnees <donnees.js>`. Il fabrique lui-même trois versions des données :
  - v1, la même avec `collecte` à maintenant ;
  - v2 = v1, plus une ligne « 20/10 | T05b (essai) » dans les terminées de `_JOURNAL_COLLAB.md`, et la première case vide de la liste de `T02e-conduite-gta5.md` cochée ;
  - v3 = v2 avec une autre `collecte`.

  Il vérifie dans Chromium, avec une relecture toutes les 2 s :
  1. à l'ouverture, une barre d'Ibrahim est à moins de 90 % de sa largeur finale après 150 ms, et à sa largeur finale (à 1 px près) après 1,2 s ;
  2. avec v2, la barre d'Ibrahim est entre l'ancienne et la nouvelle largeur 150 ms après le dessin, et à la nouvelle après 1,2 s ; les étiquettes « +1 case » (Conduite) et « +… % » (Ibrahim) sont là, puis parties après 10,5 s ;
  3. avec v3, rien ne change : pas d'étiquette, et la largeur est finale dès 50 ms ;
  4. si l'onglet est caché pendant qu'arrive v1, l'animation se joue au retour : entre les deux largeurs 150 ms après, finale après 1,2 s ;
  5. avec `reducedMotion: 'reduce'`, largeur finale dès 50 ms, aussi bien à l'ouverture qu'avec v2, et l'étiquette est là.

  Il échoue sur toute erreur de la page.
- [x] **Lancer** sur les données réelles : l'essai échoue (rien ne glisse).
- [x] **Écrire `creerAnimateur`** et le brancher dans `barre`, `anneau`, les petites barres et les chiffres.
  - Les valeurs vues sont gardées en mémoire, sans `localStorage`. Elles ne sont mises à jour que par un dessin fait page visible. À la première fois, on part de zéro, sans étiquette.
  - Une barre glisse grâce à une classe `anime` (transition sur `flex-grow` ; `stroke-dasharray` et `stroke-dashoffset` pour les arcs), posée après un premier dessin à l'ancienne valeur. Les chiffres défilent par `requestAnimationFrame`.
  - L'étiquette `.delta` dit « +5 % », « −2 % », « +1 case » ou « +2 cases ».
  - Dans `tableau.html`, `@media (prefers-reduced-motion: reduce)` coupe aussi les transitions.
- [x] **Relancer** `essai_animations.js`, `essai_nouveautes.js`, les captures et les essais Node : tout est vert.
- [x] **Commit** « T00d : barres, anneau et chiffres animés ».

### Tâche 5 — Mode d'emploi, relecture, rapport
- [x] **`LISEZMOI.md`** : les tâches en cours (ce que comptent les cases), la courbe (d'où viennent les dates, ses limites), les animations (quand elles jouent, « réduire les animations »), les nouveaux essais (`graphiques.test.js`, `essai_animations.js`, `capture_page.js --largeur`) et le nouveau fichier `graphiques.js`.
- [x] **Relecture** par un relecteur neuf (Opus) sur toute la branche depuis `b6fea92` ; corrections, chacune avec un essai vu rouge puis vert.
- [x] **Fiche** (statut, décisions, rapport) et ligne au `_JOURNAL.md` ; captures envoyées au créateur.
- [x] **Push** de la branche ; fusion dans `main` seulement si le créateur la demande.

## Suite du 12/11 : remise en marche (demande du créateur)

> « Peux-tu vérifier le script s'il fonctionne ; sinon, peux-tu l'améliorer et le refaire fonctionner. »

**Constat** : le tableau avait été retiré de `main` le 10/11 (commit « Harmoniser les règles de véhicules et retirer les outils obsolètes »), et il ne marchait plus : `PROTOTYPE.md`, d'où venaient l'avancement, les jalons, la prochaine étape et la courbe, a été remplacé par `PRODUCTION.md`, `PROCEDURE.md` et `TASKS/_INDEX.md`. Lancé sur l'état du 12/11 : « Partie illisible » pour le plan, plus de courbe.

**Fait** (les fichiers d'avant remis tels quels, puis adaptés) :
- `analyse.js` : le plan vient des étapes 0 à 9 de `PROCEDURE.md` §3 (cochées ou non, « Toi : », « Terminé quand : ») et des groupes A à E de `TASKS/_INDEX.md` (A à valider, B en cours ou en pause, C et D à faire, E fait), une fiche = 1 point, la personne d'après le champ « Agent » de la fiche ; prochaine étape = la première étape non cochée, avec ses fiches à essayer et leur lanceur ; objectifs de la courbe = fin des deux prochaines étapes qui ont des fiches ; numéros en lettres (TBE, TSA, TIA) et TB1, TC1, TP1 reconnus ; avec un ancien état, `PROTOTYPE.md` est encore lu.
- `collecter.sh` : lit `PROCEDURE.md` ; dates des documents sur 2 000 envois (300 ne couvraient plus que quelques jours) ; version des données 3 (lecture complète au premier lancement).
- Page : « Par étape (PROCEDURE.md) », « du jeu (fiches) », liste des fiches à finir de l'étape ; `LISEZMOI.md` à jour.
- Essais : `procedure.test.js` (12, chacun vu rouge d'abord) et `etat_12_11.test.js` (état réel, commit 4f164e5a) ; un essai de `collecte.test.js` (PROCEDURE.md et l'index lus).

**Décisions (12/11)**, chacune avec ce qu'elle coûte si elle est fausse :
- l'index fait foi (comme le dit `CLAUDE.md`) ; seule une branche envoyée au nom d'une fiche « à faire » la met en cours (coût : une fiche commencée sans branche ni mise à jour de l'index reste « à faire ») ;
- une fiche = 1 point : les tailles des fiches ne sont pas comparables (« M à L », « L, découpée en 8 tâches ») (coût : une grosse fiche pèse comme une petite) ;
- une fiche « à essayer » (groupe A) compte comme faite dans le pourcentage, comme « à valider » avant ; l'étape, elle, n'est finie que cochée dans `PROCEDURE.md` (coût : l'étape 0 affiche 88 % alors qu'il reste tous tes essais) ;
- la personne vient du champ « Agent » ; une « Proposition du QG : … d'Ibrahim » va à Ahrmad, qui a repris sa charge (`AGENTS.md` §11) (coût : T02h et T02i comptées chez Ahrmad) ;
- `_JOURNAL.md` s'appelle « Ahrmad — chef » ; `_JOURNAL_TM3.md` n'a pas de « Tâche en cours » et ne donne pas de carte (coût : les sessions dédiées n'apparaissent pas dans « En ce moment ») ;
- la courbe date une fiche finie par une ligne « Tâches terminées » qui la nomme, sinon par le dernier changement de sa fiche (coût : une fiche retouchée après coup est datée trop tard).

## Décisions prises en construisant (à relire par le QG)

Chacune avec ce qu'elle coûte si elle est fausse.

- **Lecture** :
  - le titre d'un point « Tâche en cours » est son 1er passage en gras s'il commence dans les 150 premiers caractères (sinon un titre moins précis) ;
  - « à relire » compte comme fait, donc « à valider » (une fiche « à relire » ne serait plus inconnue) ;
  - un numéro qui a sa propre ligne n'est pas un morceau (T10 cite T10a) ;
  - J5, sans tableau de tâches, n'est pas compté (aucun coût).
- **États** :
  - le ✅ du plan l'emporte sur une fiche « à relire » (une tâche validée par le QG resterait sinon « à valider ») ;
  - un morceau en pause ne met pas sa ligne en pause (« à faire » au lieu de « en pause ») ;
  - une ligne à plusieurs numéros n'est faite que quand chacun l'est ;
  - un auteur inconnu s'affiche « QG / Claude », comme le dit la conception.
- **GitHub** :
  - `--refmap=` : la lecture ne touche plus `origin/*` (défaut trouvé par la relecture) ;
  - une branche ne remplace pas un document que `main` a changé depuis son départ (hypothèse 6 ; le travail de la branche sur ce document n'apparaît qu'à la fusion) ;
  - voyant orange dès que la lecture de GitHub n'est pas confirmée ;
  - `--figer` (essais) compte comme réussi, `--sans-reseau` non.
- **Page** :
  - anneau = jauge du fait (pas un camembert des états) ;
  - barres en HTML et non en SVG (même rendu) ;
  - une seule teinte bleue du plus fait au moins fait ; orange pour Ahrmad, vert d'eau pour Ibrahim, toujours avec le prénom ; couleurs vérifiées avec l'outil de la règle dataviz ;
  - colonne « Qui » avec les prénoms ;
  - les bulles montrent les points, pas le nombre de tâches.
- **Double-clic** :
  - la fenêtre de mise à jour est le même `.bat` relancé en mode « boucle », ce qui garde les accents lisibles (sinon une fenêtre de plus à fermer) ;
  - `collecter.sh` complète le chemin des outils de Git Bash.
- **Suite du 20/10** :
  - « prêtes ou bloquées » : une dépendance faite, à valider ou abandonnée ne retient plus rien ; « ARRÊT J1 » est réglé quand toutes les tâches de J1 le sont, car la page ne peut pas savoir si l'essai a eu lieu (coût si faux : J2 paraît prête un peu tôt) ; un numéro ou un jalon absent du plan devient une condition « (absent du plan) » ;
  - « Prochaine étape » : le premier jalon pas fini qui a un arrêt, sinon le premier jalon pas fini ; « Prêtes à démarrer » montre les tâches prêtes de tous les jalons ;
  - nouveautés : quitter la page, c'est cacher l'onglet, le fermer ou le recharger ; un aller-retour rapide remet donc les pastilles à zéro (coût si faux : une nouveauté aperçue une seconde n'est plus marquée) ; « (N) » ne compte que les envois ; le dernier envoi de chacun est daté à l'heure de la modification, pas de l'envoi ;
  - un titre « Tâche en cours » qui dit « en cours » reste en cours même s'il contient « faits » (défaut trouvé en essayant les nouveautés) ;
  - l'empreinte de lecture rapide contient le jour : l'âge des branches (14 jours) et les envois pas partis sont recalculés au moins une fois par jour, sinon à chaque envoi ;
  - pastilles « vous êtes ici » et « nouveau » en bleu foncé (contraste 8,1 au lieu de 4,4) ; page sans débordement à 390 px de large, pourcentage à côté de son nom en fenêtre étroite ;
  - après la relecture du 20/10 : l'empreinte de la lecture rapide est rangée dans `donnees.js` (un `--figer` ou une autre version ne peut plus faire garder de vieilles données) ; une panne de Git à n'importe quelle étape de la lecture garde l'ancien fichier, et la suivante relit tout ; un verrou qui porte le numéro du programme qui demande n'est pas une boucle ; « aucune » dans « Dépend de » ne dépend de rien, et une tâche citée comme sa propre dépendance est ignorée ; une partie illisible ajoute ce qu'on voit à ce qu'on en avait vu ; un 2e onglet relit la mémoire au retour ; une partie de la page qui plante n'empêche plus les autres ; voyant rouge : un message dit d'aller lire la fenêtre de mise à jour.
- **Graphiques et barres en temps réel (20/10)** :
  - petites barres : une carte « En ce moment » sans numéro de tâche n'a pas de barre, car il n'y a rien à compter (coût si faux : une ligne absente) ; un numéro qui a sa propre fiche (T02g1) la prend avant celle de son préfixe (T02g) (coût : aucun en pratique) ; la bulle nomme la fiche vraiment comptée (TM1 pour la carte TM1a) et le libellé garde les numéros de la carte, « Carte · TM1a » (coût : un mot) ;
  - courbe : une ligne coupée et toute finie garde la date de chacune de ses parts, pour qu'un jour passé ne baisse jamais ; une date après le jour des données est ramenée à ce jour ; sans heure de lecture, la partie dit « Partie illisible » (coût : aucun) ;
  - courbe : « Partie illisible » aussi quand les tâches ou l'avancement sont illisibles, et la phrase « Aucune tâche finie… » seulement sans erreur, pour qu'une erreur de calcul ne se lise pas « rien de fini » (coût : un avis un peu plus large, dans des cas rares) ;
  - ajouts pris de la maquette validée : une ligne d'aide sous le titre de la courbe, les pourcentages à la française (« 1,5 % »), les dates du bas espacées selon la largeur sur écran étroit (coût : aucun) ;
  - animations : la mémoire de chaque petite barre porte ses numéros, pour qu'un journal qui passe à une autre tâche ne montre pas un faux « −7 cases » ; l'étiquette part à 10 s même si la page est redessinée entre-temps ; les chiffres partent avec les barres, à une image près (limite des transitions du navigateur) (coût : aucun) ;
  - mise en page : une place est gardée à droite des chiffres pour les étiquettes (44 px pour les personnes, 68 px pour les petites barres), donc rien ne saute quand une étiquette apparaît ; les barres sont environ 13 px plus courtes (coût : quelques pixels) ; la mise en page étroite commence à 840 px au lieu de 780 px, car en dessous d'environ 832 px les chiffres sortaient de la carte (coût : la mise en page étroite arrive un peu plus tôt) ;
  - courbe au clavier : elle garde le focus et le jour choisi au redessin de chaque minute, même quand la fenêtre perd le focus ; Alt, Ctrl ou Méta + flèche restent au navigateur (coût : aucun) ;
  - essais : `etat_19_10.test.js` calcule la courbe à la date du commit 73bf319, sinon chaque jour écoulé ajouterait un point ; l'essai du changement d'heure a ses propres petites données ; l'essai des deux onglets attend que l'onglet 1 voie la mémoire écrite par l'onglet 2 (il échouait une fois sur deux) ; `capture_page.js` attend 1 s après un dessin pour ne pas photographier une barre en plein glissement (coût : 1 s par capture) ;
  - façon de travailler : un agent par étape, chaque étape relue, puis une relecture finale de toute la branche et un seul lot de finitions avant fusion (coût : environ 30 min de travail).
- **Laissés pour plus tard le 20/10 (graphiques)** (petits défauts relevés par les relectures ; aucun ne gêne l'usage) :
  - deux lectures à moins d'une seconde d'écart pourraient faire reculer un instant une barre en plein glissement (théorique avec une lecture par minute) ; au départ d'un glissement, les chiffres ont une image d'avance sur les barres (rattrapée en 0,1 s) ; un glissement vers zéro saute de 2 px au départ ;
  - lecteurs d'écran : l'étiquette « +9 % » est lue telle quelle, et le détail par fiche des petites barres n'est pas lu ;
  - quand une fiche n'a pas de liste et qu'un autre numéro de la carte n'a pas de fiche, ce numéro n'est nommé nulle part ;
  - les autres éléments qu'on sélectionne au clavier (résumés repliables, segments) perdent le focus à chaque redessin, et la page déborde sous 340 px de large (comme avant) ;
  - `essai_animations.js` suppose la fiche T02e et la carte « Conduite » : quand la liste de T02e sera toute cochée, le lancer sur les données figées à 73bf319 (écrit dans le mode d'emploi) ;
  - deux phrases à reprendre : `LISEZMOI.md` (le focus de la courbe quand son jour disparaît) et « deuxième jour de travail » dans `graphiques.js` (texte imposé par le plan, alors que la courbe a un point par jour du calendrier).
- **Date de journal dans l'avenir (décision du créateur, 20/10)** : la conception lisait une date tapée plus d'un jour dans l'avenir (« 22/10 » écrit le 20/10) comme une date de l'an dernier, ce qui étirait la courbe sur un an. Le créateur a choisi « la date la plus proche ». Appliqué ainsi : une date `jj/mm` est le jour le plus récent qui tombe au plus 31 jours après le jour des données (`AVANCE_MAX_JOURS`), et la courbe la compte au jour des données ; « 02/01 » lu le 30/12 est donc le 02/01 qui vient. La date la plus proche au sens strict aurait lu de travers toute ligne de plus de 6 mois, alors que le prototype dure environ 7 mois (coût si faux : une faute de plus de 31 jours dans l'avenir étire encore la courbe ; une ligne de journal vieille de plus de 11 mois environ serait lue comme une date de l'année en cours, alors que l'ancienne règle ne se trompait qu'au-delà d'un an).
- **Laissés pour plus tard le 19/10, tous corrigés le 20/10** (petits défauts relevés par la relecture) :
  - un numéro cité comme dépendance dans le titre en gras d'un journal compte « en cours » ;
  - réseau très lent : voyant rouge alors que la boucle tourne ;
  - fiche renommée sur une branche ;
  - branche du poste montrée sous les cartes plutôt que dans la carte ;
  - un 2e double-clic ouvre une seconde fenêtre réduite qui se ferme aussitôt ;
  - environ 250 petits programmes lancés par minute sous Windows.
- **Écarté après examen** :
  - comptes SSH : le dépôt d'Ibrahim est à vérifier à son essai ;
  - branches aux noms accentués ;
  - différences d'horloge entre les PC ;
  - sélection de texte perdue à chaque mise à jour.

## Rapport de l'agent (10 lignes maximum)

- Fait (19/10) : `Tools\Tableau_de_bord.bat` (double-clic), `Tools/tableau/` : lecture de GitHub chaque minute en lecture seule (`collecter.sh`, branches rangées dans `refs/tableau/*`), calculs (`analyse.js`), page (`tableau.html`, `affichage.js`), mode d'emploi (`LISEZMOI.md`) ; `.gitattributes` : `*.sh` en fins de ligne Unix.
- Fait (20/10, « corrige les défauts et cherche des améliorations ») : les 6 défauts laissés le 19/10 ; « prêtes ou bloquées » et partie « Prochaine étape » ; nouveautés depuis la dernière visite, « (N) » dans l'onglet caché, dernier envoi de chacun ; page lisible en fenêtre étroite ; essai Chromium `tests/essai_nouveautes.js`.
- Fait (20/10, « graphiques et barres en temps réel ») : sous chaque personne, une petite barre par tâche en cours (cases de « Terminé quand », branche comprise) ; anneau, barres et chiffres qui glissent quand un chiffre change, avec « +5 % » ou « +1 case » pendant 10 s ; courbe « Avancement au fil des jours » (objectifs des arrêts, bulle, clavier, tableau) ; nouveau fichier `graphiques.js`, sans bibliothèque.
- Preuve : 101 tests verts (`node --test "Tools/tableau/tests/*.test.js"`), dont l'état réel du 19/10 (commit 73bf319 : 22 %, J0 50 %, J1 38 %, Ahrmad 7 %, Ibrahim 24 %, 4 questions ; prêtes T00c, T05b, TS2 ; chemin T00c → T06a → T08a → T07b → T09a ; courbe de 1,5 à 22,4 %, objectifs 38,8 et 59,7 % ; conduite 7 / 11 cases, carte 0 / 8) et un faux GitHub local (lecture seule, branches, verrou, lecture rapide, pannes de Git).
- Preuve (essais Chromium) : deux PC simulés (faux GitHub, branche d'Ibrahim) ; page claire, sombre, 390 px sans débordement, plan illisible, données vieilles ; départ, « (2) » dans l'onglet, 6 pastilles au retour, deux onglets ; redessinée en 60 s sans rechargement ; `essai_animations.js` : remplissage à l'ouverture, glissement et étiquettes, rien sans changement, retour d'un onglet caché, « réduire les animations ».
- Relectures (relecteur neuf) : « avec corrections » le 19/10 et le 20/10, tout corrigé avec un test vu rouge puis vert (le 20/10 : un `--figer` ou une panne de Git avant l'écriture pouvaient garder des données fausses sous un voyant vert ; démontré, corrigé). Graphiques : chaque étape relue, puis relecture finale « prêt à fusionner : oui » et finitions.
- Reste : essai du créateur sous Windows (`git pull`, double-clic, un envoi d'Ibrahim qui apparaît seul avec sa pastille « nouveau », une case cochée et envoyée qui fait avancer une petite barre), puis chez Ibrahim. Fusionnées dans `main` le 20/10, à la demande du créateur : les corrections (f7deb4d), puis les graphiques (a15a1f9).
- Risques : le `.bat` n'a pas pu tourner ici (pas de Windows ; relu) ; T00c reste « à faire » tant qu'aucun journal ne la nomme ; un navigateur qui efface sa mémoire à chaque fermeture ne montre jamais de nouveautés ; la courbe est approximative (dates des journaux) ; une date de journal tapée plus de 31 jours dans l'avenir l'étirerait sur des mois (jusqu'à 31 jours, elle compte au jour même : décision du créateur du 20/10).
- Budget consommé : session web, Opus 5.5 et des relecteurs Opus, environ 3 h le 19/10, puis 2 h 30 et 7 h le 20/10 (graphiques : maquettes, conception, plan, agents de construction et de relecture) ; aucune dépense.
