# POINT CHAUD — Ta procédure (créateur)

> **29/11 : où on en est et ce qu'on attend de toi : `TASKS/_JOURNAL.md`.** Les fiches citées plus bas (TM3, TSA, TBE, `_ENCHAINEMENT.md`) sont archivées (`TASKS/_ARCHIVES.md`) ; le plan détaillé est `TASKS/PRODUCTION-AAA/`.
> Écrite par le QG le 12/11 à ta demande. Tu suis les étapes dans l'ordre, une à la fois. L'ordre vient de `PRODUCTION.md` et des fiches ; tu peux le changer quand tu veux.

## 1. Le jeu en 5 lignes

- **Jeu de tir à extraction, police contre bandits** : 7 contre 7, parties de 40 min + 5.
- **Carte de 1,5 km²** (1,35 à 1,65), la ville des 8 images du créateur (`STYLE.md` §1) : basse, sans tours. Ruelles faites pour les poursuites.
- **On entre dans tous les bâtiments** : on y vole et on s'y cache.
- **Lieux** : boulangeries, armureries, poste de police, pharmacie, magasins, supermarché… **Grands coups** : banque centrale, un musée, yacht et les autres.
- **Style** : très dessin animé et coloré, comme *ROB RUN* ou *Fortnite* ; projet le plus léger possible.
- **De vrais lieux** : chacun vient d'un asset que tu fournis, adapté à la carte et au style. Pas de lieu de remplissage.

Toutes les règles : `GAME_DESIGN.md`. Où en est chaque tâche : `TASKS/_INDEX.md`.

## 2. Ta routine (chaque jour, 30 minutes)

1. **Ouvre la session chef** de Claude Code et écris : `Reprends. Dis-moi en 3 lignes : fait, bloqué, ce que tu attends de moi.`
2. **Fais les essais demandés** (un lanceur `.bat`, quelques minutes). Réponds : une **note sur 20** et **une phrase**.
3. **Réponds aux questions bloquantes** par « oui », « non » ou une lettre.
4. **Demandes d'assets** : pour chaque besoin, tu reçois 3 choix notés. Tu en fournis un, ou tu réponds « crée-le ».
5. **Nouvelle idée ?** Tu l'écris **au QG** (cette discussion), pas à une sous-session. Le QG l'écrit dans `GAME_DESIGN.md`, puis tout le monde la lit. Une idée qui n'est pas écrite là n'existe pas.

Règle d'or : **tu ne parles qu'à deux endroits**, la session chef (travail) et le QG (règles et idées).

## 3. Les étapes du projet, dans l'ordre

Coche une étape quand sa ligne « Terminé quand » est vraie. Ne saute pas d'étape.

- [ ] **Étape 0 — Remise en ordre et base du joueur.** Claude Code retire le plugin en double et supprime l'ancien système du joueur ; le travail en attente enregistré, `main` remis à jour, la consigne des sessions réduite à une page, les packs triés. Puis le joueur à pied sur le pack `RPG_Engine` fourni par le créateur (`ARCHITECTURE.md` §5) : lancé tel quel dans la ville, noté, puis branché à la voiture, à l'arrestation et au sac.
  - Toi : fournir le pack ; essayer le joueur dans `Tools\Jouer.bat`, note sur 20.
  - Terminé quand : le projet compile, `main` est à jour, et tu as noté le joueur.
- [ ] **Étape 1 — La carte à 1,5 km², celle des images du créateur** (fiche `TM3-ville-neuve`). La ville est construite : finir la rue témoin jusqu'à ta note, puis la bijouterie, la supérette et le relevé de la carte.
  - Toi : un tour en voiture et à pied, note sur 20. Puis répondre à **la liste unique des assets manquants** (`TASKS/ASSETS-A-FOURNIR.md`) : pour chaque ligne, 1, 2, 3, le nom d'un asset que tu as, ou « crée-le ».
  - Terminé quand : la carte fait 1,35 à 1,65 km², ressemble aux images, et tu as noté.
- [ ] **Étape 2 — Le style** (fiche `TSA-style-allege`). Peut se faire en même temps que l'étape 1. Mesure de départ, puis **3 versions du style**.
  - Toi : **choisir une des 3 versions** (arrêt bloquant), puis dire « oui » avant le rangement des assets inutiles.
  - Terminé quand : tout le projet est converti et les budgets de `STYLE.md` §10 sont verts.
- [ ] **Étape 3 — Le bâtiment pilote** (fiche `TBE-batiments-exploitables`, vague 0). Une supérette complète : on entre, on vole, on se cache, on ressort.
  - Toi : l'essayer, note sur 20.
  - Terminé quand : note de 18 ou plus. Sinon on corrige avant de copier le procédé.
- [ ] **Étape 4 — Les lieux à braquer et leurs systèmes** (TBE vague 1 + fiches fouille, sac, piste, arrestation, commissariat). Supérettes, maisons, armureries, bijouteries, entrepôts, banque, pharmacie, poste de police.
  - Toi : fournir les assets demandés, répondre aux questions.
  - Terminé quand : chaque système a ses tests verts et sa ligne « fait » dans l'index.
- [ ] **Étape 5 — La première partie complète.** Deux camps, vol, poursuite, arrestation, extraction, sur la vraie carte (point « Boucle de partie », `_ENCHAINEMENT.md` §6).
  - Toi : jouer une partie à 2 joueurs ou plus, note sur 20.
  - Terminé quand : une partie se joue du début à la fin sans blocage.
- [ ] **Étape 6 — Commerces et grands coups** (TBE vague 2 + fiches commerces, distributeurs, banque). Boulangeries, bars-tabacs, supermarchés, puis banque centrale, musée, yacht.
- [ ] **Étape 7 — Tout le reste de la ville** (TBE vagues 3 et 4, civils, circulation). Immeubles, appartements, bureaux : plus aucune façade vide.
- [ ] **Étape 8 — Autour de la partie.** Profil, progression, menus, sons, matchmaking, serveurs.
- [ ] **Étape 9 — Stabilisation et sortie.** Tests de charge à 14 joueurs, sécurité, corrections.

## 4. Les phrases à donner à la session chef

- Démarrer une étape : `Lis PROCEDURE.md, TASKS/_INDEX.md et TASKS/_METHODE.md. Lance l'étape N. Répartis entre tes sous-sessions. Dis-moi seulement ce que tu attends de moi.`
- Après un essai : `Essai de <fiche> : <note>/20. <une phrase>.`
- Demander la liste des assets : `Remplis TASKS/ASSETS-A-FOURNIR.md pour l'étape en cours et envoie-la-moi en une fois.`
- Si tu es perdu : `Où en est-on dans PROCEDURE.md ? Réponds en 5 lignes.`

## 5. Si quelque chose bloque

- Une session attend ta réponse : réponds d'abord, c'est toi qui débloques le plus de travail.
- Deux documents se contredisent : `GAME_DESIGN.md` gagne. Dis-le au QG, qui corrige.
- Tu veux changer une règle : dis-le au QG **avant** de le dire aux sessions.

## 6. Organisation des sessions (validée par le créateur, 14/11)

- **Socle gelé 7 jours** (jusqu'au 21/11) : moteur 5.8.4, une base par système (`ARCHITECTURE.md` §5). Aucun pack ajouté au projet, aucune mise à jour du moteur. Un nouveau pack va dans un dossier « à trier », hors du projet.
- **3 sessions et le chef** : joueur ; carte, bâtiments et lumière ; lieux et police.
- **Un seul canal** : tu écris au chef (travail) et au QG (idées), pas aux sous-sessions.
- **Une consigne d'une page** pour les sessions ; les fiches périmées sont archivées.
- **Une chose finie à la fois** : ta note sur 20 avant de passer à la suivante.
- **`main` à jour** ; l'historique Git n'est pas purgé.
- **Un pack inconnu** : on lit d'abord sa fiche sur internet ; pas d'essai en réseau inutile.
- **En réserve** : civils, circulation, sons, interface, salon, SWAT et militaires.
