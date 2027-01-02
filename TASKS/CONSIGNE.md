# Consigne des sessions (une page, 29/11)

> Tenue par la session chef. Elle complète `CLAUDE.md`. En cas de doute : `GAME_DESIGN.md`, puis `ARCHITECTURE.md` §5, puis cette page.

## Qui fait quoi

- **Le chef** distribue le travail, tient `TASKS/_JOURNAL.md` et cette page, regarde chaque preuve avant de la montrer au créateur, intègre le travail de l'atelier B.
- **Trois sessions au plus**, chacune seule dans son domaine et ses fichiers : **Joueur** (atelier A, ce dossier ; la seule qui touche `Tools\Jouer.bat`), **Règles de partie** (atelier B), **Production** (`TASKS/PRODUCTION-AAA`, images, tables : jamais d'Unreal). Aucune session n'en réveille une autre : on passe par le chef.
- **Une chose finie à la fois** : la note sur 20 du créateur avant la suivante.
- **Une base par système** (`ARCHITECTURE.md` §5). Un pack nouveau va dans `D:\Hot Point\A_trier\`, hors du projet ; le chef décide.

## Un seul canal, peu de mots

- Le créateur écrit au chef (travail) et au QG (règles). S'il écrit à une session, elle recopie ses mots au chef avant d'agir.
- Un message = un résultat, un problème ou une décision, en trois lignes ; le détail dans la fiche. Tout message lu par le créateur finit par « Ce que vous devez faire ».
- **Économiser l'usage** : lire seulement ce qui sert (sa fiche, la section utile de `GAME_DESIGN.md`), pas de surveillance en boucle, pas de minuteur, un agent seulement pour un travail qui le mérite. Une fiche reste courte (état, preuves, reste à faire) : l'historique va dans Git, pas dans la fiche.

## Skills

- Le chef **nomme les skills utiles** dans chaque consigne et chaque relance (correspondances : `CLAUDE.md`, « Skills obligatoires »).
- À chaque relance, il contrôle : `python -I -B Tools/skills_lus.py` ; un skill annoncé sans être ouvert est signalé à la session.

## Unreal : une charge à la fois

- **Un seul Unreal avec image sur tout le PC, toutes sessions et copies confondues** (26/12 : le PC s'est coupé à 15 h 35, deux jeux ouverts ensemble, moins de 1 Go de mémoire libre). Jamais deux jeux, ni un jeu et un éditeur. Avant de lancer : 14 Go libres au moins, et **aucun autre jeu du créateur ouvert, sinon attendre, même s'il dit de continuer** : le PC s'est encore coupé à 16 h 52 (ROB RUN et un seul Unreal bridé, 4,7 Go libres au dernier relevé). Coupure nette sans écran bleu (journal de Windows : 41, code 0), 5 fois en 60 jours : le manque de mémoire ne l'explique sans doute pas ; charge électrique ou matériel à soupçonner, non prouvé. Les essais sans image : deux groupes au plus, jamais pendant un jeu. Cette règle remplace « en même temps tant qu'il reste 8 Go ».

- Avant tout Unreal ou toute compilation : lire les 10 dernières lignes de la file (`D:\Hot Point\HorsProjet\FILE-UNREAL.md`, hors dépôt : le dossier de notes de la session chef est effacé quand le PC s'éteint), y écrire sa ligne de début puis sa ligne de fin.
- Lancements avec rendu : sans fenêtre (`-RenderOffScreen`). Vérifier soi-même que son Unreal est fermé. Ne jamais fermer une fenêtre de jeu du créateur.

## Deux ateliers de code

- **Atelier A** : ce dossier (`D:\Hot Point\HotPoint`), branche `agent/claude/TM3-ville-neuve`.
- **Atelier B** (arrêté : le dossier `HotPoint_B` n'existe plus depuis le 11/12 ; sa fiche : `TASKS/TR1-regles-atelier-b.md`) : copie séparée `D:\Hot Point\HotPoint_B`, branche `agent/claude/TR1-regles-atelier-b`. Seulement des règles côté serveur, dans des dossiers neufs, essais sans image (`-nullrhi`), 6 actions de compilation au plus. Il ne touche jamais l'atelier A ni `main` : le chef intègre.
- Une mesure prise pendant que l'autre atelier compile ne compte pas : charge lourde = ligne dans la file.

## Git

- `git status` est juste dans ce dossier. Enregistrer : `python -I -B Tools/enregistrer.py "message" <tes fichiers…> --pousser` (seulement tes fichiers ; jamais `git add -A` sur tout le dossier, jamais `checkout`, `reset --hard` ni `stash`).
- **Quota LFS** : l'ancien dépôt était plein (29/11) ; depuis le 13/12, nouveau dépôt `ahrmad08000-hue/HOT-POINT-V2` (10 Go), où tout le contenu du jeu est enregistré.
- `main` avance sur un palier vert, par le chef, sans force.

## Preuves

- « Fait » = essai automatique vert ET capture du vrai lanceur `Tools\Jouer.bat`, regardée par soi-même. Dire ce qui n'est pas vérifié.

## Tableau de bord

- Quand une chose du plan commence ou finit, changer sa ligne dans `TASKS/AVANCEMENT.md` et l'envoyer avec le travail (02/01 : le tableau de bord ne lit que lui).

## Les assets du créateur

- On les intègre, c'est tout (règle complète : `CLAUDE.md`). À la copie : dossier dans `.gitignore`, `.url` retirés, contrôle du mot interdit (`Tools/nettoyage`).
- Rien d'effacé hors de Git sans son accord : on déplace en quarantaine (`D:\Hot Point\HorsProjet\quarantaine_<date>\` avec sa `LISTE.md`).
