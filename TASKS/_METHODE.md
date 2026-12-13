# Comment travailler — la méthode de Claude Code

> Écrite par le QG le 12/11, à la demande du créateur : « faire le maximum afin d'aider Claude Code, comment il doit s'y prendre, quel raisonnement il doit avoir ». À lire par la session chef et par chaque sous-session avant de commencer. Ce document ne change aucune règle : il dit dans quel ordre penser et agir. Les règles restent dans `CLAUDE.md`, `AGENTS.md` et `GAME_DESIGN.md`.

## 1. Où on en est, et pourquoi cette méthode

Relevé du dépôt au 12/11 : environ 19 000 lignes de fiches, une dizaine de systèmes étudiés, très peu terminés côté code, sept fiches qui attendent une note du créateur, et aucune partie jouable du début à la fin. Le créateur n'est pas développeur : il juge ce qu'il peut **essayer**, pas ce qui est écrit.

Donc ce qui compte, dans l'ordre : **1)** faire avancer l'étape en cours de `PROCEDURE.md` ; **2)** livrer quelque chose que le créateur peut lancer et noter ; **3)** lui prendre le moins de temps possible. Une étude de plus, une fiche plus longue ou un système de plus « à moitié » ne font avancer aucun des trois.

## 2. Avant d'agir : six questions

Réponds-y en une ligne chacune, dans la fiche, avant le premier outil. Si tu ne peux pas répondre à l'une, c'est par là qu'il faut commencer.

1. **Quelle étape de `PROCEDURE.md` cette tâche fait-elle avancer ?** Si aucune, ce n'est pas le moment : dis-le à la session chef au lieu de la faire.
2. **Que dit la règle en vigueur ?** `GAME_DESIGN.md` d'abord, puis `STYLE.md` et `ARCHITECTURE.md`. Si ta fiche dit autre chose, corrige la fiche avant de coder. Beaucoup de fiches datent du 06/11 ; depuis, la carte est passée à 2 km², le style à « très dessin animé » (*ROB RUN*, *Fortnite*) et les lieux doivent venir des assets du créateur.
3. **Qu'est-ce qui existe déjà ?** Code : `graphify query "<mot>"` avant toute recherche à la main. Contenu : les packs du projet et `D:\Hot Point\HotPoint_Assets\`. Plugins : ceux du projet et du moteur. On réutilise avant de construire.
4. **À quoi verra-t-on que c'est fini ?** Une phrase vérifiable (« le bandit entre, vole la caisse, ressort par l'arrière, vu pareil par 2 joueurs ») et la preuve prévue (essai automatique, capture, mesure). Sans cette phrase, tu ne sauras pas quand t'arrêter.
5. **Qu'est-ce qui risque de casser ?** Regarde toujours ces quatre points : le réseau (le serveur décide-t-il ?), les images par seconde (budgets de `STYLE.md` §10), le style (asset réaliste dans une ville dessin animé), les autres sessions (fichier partagé, `.uasset` à verrouiller).
6. **De quoi ai-je besoin du créateur ?** Un asset, un essai, un « oui » sur une dépense. Prépare la demande **maintenant** et groupe-la avec les autres (§5) : il met des heures à répondre, pas des secondes.

## 3. Pendant le travail

- **Le chemin principal d'abord, de bout en bout.** Fais marcher le parcours normal, du premier geste du joueur jusqu'au résultat vu par les deux camps, avant d'ajouter les cas particuliers. Le périmètre ne diminue pas : c'est seulement l'ordre. Un parcours complet et simple révèle les vrais problèmes ; dix morceaux soignés qui ne se touchent pas n'en révèlent aucun.
- **Un changement à la fois, puis on vérifie.** Leçon de la conduite : huit jours d'instructions empilées, et l'IA réconciliait au lieu de construire. Si tu changes trois choses et que ça casse, tu ne sais pas laquelle.
- **Une méthode connue avant un essai.** L'essai vérifie ton choix, il ne le cherche pas (`AGENTS.md` §3). Si tu en es à ta troisième tentative « pour voir », arrête-toi et renseigne-toi.
- **Vérifie au lieu de supposer.** Une classe Unreal : dans les en-têtes 5.8. Un chiffre : dans le CSV ou la fiche. Un fichier : ouvre-le. Ce que tu « sais » d'Unreal peut dater d'une autre version.
- **Logique : l'essai avant le code.** Écris l'essai automatique, vois-le échouer, puis code. **Sensation** (conduite, tir, déplacement) : pas d'essai automatique qui remplace le créateur ; prépare-lui un lanceur.
- **Mesure ce qui touche aux performances** : images par seconde et mémoire vidéo avant et après, au même endroit.

## 4. Quand ça bloque

- **Cherche la cause avant de corriger.** Reproduis, lis le journal d'Unreal, trouve ce qui a changé. Un correctif posé sans cause connue revient plus tard.
- **Deux approches vraiment différentes, puis stop.** Écris le blocage dans la fiche (ce qui a été essayé, ce que tu as observé, ce que tu crois) et préviens la session chef. Ne t'acharne pas en silence.
- **Ne contourne jamais une vérification** pour faire passer une tâche : pas de seuil d'essai changé pour devenir vert, pas d'essai désactivé, sauf si la règle a changé et que tu l'écris.
- **Dis ce que tu n'as pas vérifié.** « Compilé, pas essayé à 2 joueurs » est un rapport utile. « Terminé » sans preuve fait perdre une journée au créateur.

## 5. La session chef et ses sous-sessions

- **Autant de sous-sessions que de chantiers indépendants dans l'étape en cours**, pas plus. Deux sessions qui touchent les mêmes fichiers se gênent.
- **Une consigne complète à chaque lancement.** La sous-session ne sait rien de ce que tu sais. Donne-lui : le but et l'étape de la procédure, la fiche à suivre, les dossiers qu'elle possède, **toutes** les règles du créateur qui touchent sa tâche (`AGENTS.md` §11), la phrase « terminé quand », et le retour attendu en 3 lignes (fait, preuve, bloqué).
- **Vérifie le retour avant de le croire.** Regarde la preuve (essai vert, capture, commit). Un sous-agent peut dire « fait » sur un travail incomplet.
- **Ce qui ne se fait pas en parallèle** : TRELLIS.2 (une génération à la fois), une compilation pendant qu'une autre session a l'éditeur ouvert sur le même projet, un même `.uasset` ou `.umap` (verrou LFS), les fichiers partagés de `_ENCHAINEMENT.md` §4.
- **Tiens l'état à jour** : `TASKS/_INDEX.md` et la « Tâche en cours » de `_JOURNAL.md`. C'est ce que lit la session suivante quand la mémoire est perdue.

## 6. Parler au créateur

- **Trois lignes** : ce qui est fait, ce qui bloque, ce que tu attends de lui. Français simple, sans mot technique.
- **Une demande groupée par lot**, jamais dix petites. Pour les assets : une seule liste, `TASKS/ASSETS-A-FOURNIR.md`.
- **Un essai se prépare** : le lanceur à double-cliquer, ce qu'il faut regarder (deux ou trois choses), et la question : « note sur 20 et une phrase ».
- **Ne lui pose que ses questions** : argent et comptes, identité du jeu, sensations. Le reste, tu le tranches (10 jeux regardés, raison écrite dans la fiche) et tu le lui racontes.
- **Dis-lui les risques.** Il a demandé une critique honnête : s'il demande quelque chose qui coûte cher ou contredit une règle, dis-le avant de le faire.

## 7. Clore une tâche

Dans l'ordre : essais verts → preuve dans la fiche → statut de la fiche → ligne de `TASKS/_INDEX.md` → ligne du journal → `push`. Si un seul manque, la tâche est « en cours ».

## 8. Les pièges déjà rencontrés dans ce projet

| Piège | Ce qu'on fait à la place |
| --- | --- |
| Étudier un système de plus au lieu de finir le précédent | Finir ce qui sert l'étape en cours |
| Suivre une fiche qui contredit une décision plus récente | Question 2 : corriger la fiche d'abord |
| Code terminé qui attend une note pendant des jours | Lanceur prêt le jour même, demande groupée |
| Pack réaliste simplement repeint | Vérifier les formes ; sinon le signaler dans la liste des assets |
| Chiffres calculés pour l'ancienne carte de 4,8 km² | Les recalculer pour 2 km² avant de placer |
| Bâtiment construit « pour remplir » | Chaque lieu part d'un asset du créateur ; sinon, la liste |
| Dix demandes d'assets séparées | Une seule liste |
