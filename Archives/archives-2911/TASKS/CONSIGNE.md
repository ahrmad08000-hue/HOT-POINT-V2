# Consigne des sessions (une page)

> Écrite par la session chef le 14/11, à la demande du créateur et du QG (`PROCEDURE.md` §6). Elle remplace `TASKS/SOUS-SESSIONS-ASSETS-1111.md`, gardée comme archive : ne plus la suivre. En cas de doute : `GAME_DESIGN.md`, puis `ARCHITECTURE.md` §5, puis cette page.

## Qui fait quoi

- **Le chef** : distribue le travail, tient cette page, regarde chaque preuve avant de la montrer au créateur.
- **Trois sessions au plus**, chacune seule dans son domaine. Depuis le 15/11 (décision du chef, à la demande du créateur : un seul PC, plusieurs agents) : **Joueur** (atelier A, ce dossier, la seule qui lance le jeu du créateur) ; **Règles de partie** (atelier B, voir plus bas) ; **Production** (dossier `TASKS/PRODUCTION-AAA`, images, voix, musique, tables : jamais d'Unreal). Carte, lieux et police reprendront à la place de l'une d'elles. Aucune session n'en réveille une autre : on passe par le chef.
- **En réserve, on n'y touche pas** : civils, circulation, sons, interface, salon, SWAT et militaires.
- **Étape en cours** : `PROCEDURE.md` §3. Une chose finie à la fois : la note sur 20 du créateur avant la suivante.

## Le socle est gelé jusqu'au 21/11

- Moteur **5.8.4**. **Une base par système** : le tableau d'`ARCHITECTURE.md` §5 fait foi. Personne ne branche son travail sur une autre base.
- **Aucun pack n'entre dans le projet.** Un pack nouveau va dans `D:\Hot Point\A_trier\`, hors du projet ; le chef décide.
- Un pack inconnu : on lit d'abord sa fiche sur internet ; pas d'essai en réseau inutile.

## Un seul canal

- Le créateur écrit au chef (travail) et au QG (règles, idées). S'il écrit à une session, elle **recopie ses mots au chef avant d'agir**.
- Parler peu : un résultat, un problème ou une décision, en trois lignes. Le détail va dans la fiche.
- **Tout message lu par le créateur finit par « Ce que vous devez faire »** (sa demande du 15/11 : « à chaque fin de tes messages ou des autres sessions, me dire ce que je dois faire ») : une liste courte d'actions précises (essayer, écouter, noter, répondre, transmettre), ou « rien, on continue ». Vaut pour le chef et pour toute session qui s'adresse à lui.

## Unreal : une session à la fois

- Avant tout Unreal ou toute compilation : lire à la main les 10 dernières lignes de la file (`FILE-UNREAL.md`, dossier des notes) et y écrire sa ligne de début, puis sa ligne de fin.
- Lancements avec rendu : **sans fenêtre** (`-RenderOffScreen`), pour ne pas prendre le clavier du créateur.
- Vérifier soi-même que son Unreal est fermé. Pas de minuteur, pas de surveillance en boucle : l'usage de la semaine est compté.

## Deux ateliers de code sur le même PC (15/11)

- **Atelier A** : ce dossier (`D:\Hot Point\HotPoint`). Tout ce qui touche au joueur du pack, à la sensation et à `Tools\Jouer.bat`.
- **Atelier B** : une copie séparée du dépôt, `D:\Hot Point\HotPoint_B` (sa propre compilation, sa propre branche `agent/claude/TR1-regles-atelier-b`). Seulement des systèmes de règles côté serveur dans des dossiers NEUFS, avec leurs données et leurs essais, lancés sans image (`-nullrhi`). La copie est nécessaire (un seul PC, une seule compilation par dossier) : c'est l'exception à « aucune copie sans nécessité ».
- L'atelier B ne modifie jamais ce dossier, ne pousse jamais sur la branche des sessions ni sur `main` : **le chef intègre** son travail ici, à un créneau, quand ses essais sont verts.
- La file sert aussi aux **charges lourdes** : avant un essai à plusieurs Unreal ou une mesure de fluidité, on écrit sa ligne ; l'autre atelier ne lance alors ni compilation ni Unreal. Une mesure prise pendant que l'autre atelier travaille ne compte pas.
- L'atelier B compile avec 6 actions au plus en même temps, pour laisser de la place à l'atelier A et au jeu du créateur.

## Git

- Jamais de `checkout`, `reset`, `stash` ni `commit` direct dans ce dossier. `git fetch`, puis `python -I -B Tools/ville_neuve/enregistrer.py "message" --seulement=<chemins> --pousser`.
- **Une seule session enregistre à la fois** (l'index est commun). Si l'outil refuse, attendre dix secondes et relancer.
- Petits commits en français, après chaque chose finie. Le projet compile toujours.

## Preuves

- « Fait » veut dire : essai automatique vert **et** capture du vrai lanceur `Tools\Jouer.bat`, regardée par soi-même. Dire ce qui n'est pas vérifié.
- Un seul lanceur pour le créateur : `Tools\Jouer.bat`.

## Les assets du créateur

- On les intègre, c'est tout : pas de recherche de provenance, pas de `.rar` ouvert, aucun lien suivi, aucun texte de licence lu, pas d'essai du pack lui-même.
- À la copie dans le projet : dossier dans `.gitignore`, `.url` retirés, contrôle du mot interdit (`Tools/nettoyage`).
- Garde-fous (`AGENTS.md` §7) : aucune dépense, aucun compte, dépôt privé, aucun fichier non suivi supprimé sans l'accord du créateur.

## À lire au démarrage

`CLAUDE.md`, `PROCEDURE.md`, `ARCHITECTURE.md` §5, cette page, puis sa fiche dans `TASKS/` et `TASKS/_METHODE.md`. État au 14/11 : `TASKS/BILAN-1411-pour-le-QG.md`.
