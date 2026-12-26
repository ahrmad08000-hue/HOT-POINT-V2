# TG5 — Herbe en volume (26/12)

> Suite de `TG2` (« la pelouse est un aplat »), ligne 2 de `REPRISE-2612.md`. **Commencé, jamais vu en jeu, éteint par défaut.**

Skills utilisés : `ue-performance` (un budget et une mesure avant/après, à faire) ; `ue-assets` (instances, distances d'affichage).

## Méthode

- `Source/HotPoint/VilleNeuve/HotPointHerbe.*` : chaque machine sème sa propre herbe à 38 m autour de sa caméra, par cases de 6 m, une par image. Rien en réseau, aucune collision. Touffes de 25 cm environ : un joueur couché reste visible.
- **Piège trouvé** : le sable, la roche et la terre ont la même matière physique que l'herbe. Le code lit donc la matière du triangle touché (« Herbe » dans son nom).
- Modèle : la touffe `SM_GrassClump02` d'un pack du créateur, copiée (482 triangles, 3 niveaux de détail).

## Reprendre (quand le créateur ne joue plus)

1. Remettre `Saved/Claude/TG5/Herbe_a_remettre` à la place `Content/HotPoint/Style/Herbe` (ôté pour que rien de non vérifié ne paraisse dans son jeu).
2. Compiler (l'interrupteur éteint par défaut a été écrit après la dernière compilation, finie à 21 h 45). Essai : `HotPoint.TG5.Calcul` (vert sur la version d'avant).
3. Photos `photos_jeu.py 71,81` avec `TM3_VERSIONS` (`HotPoint.Ville.Herbe 0` puis `1`) ; accorder la couleur à la pelouse ; mesurer la vitesse (jamais sous 60 images/s en 3440 × 1440).
4. Vert et regardé : passer `HotPoint.Ville.Herbe` à 1.

## Attendu du créateur

- **Route** (vues 79 et 81 du 26/12) : de grandes traînées sombres et floues serpentent sur l'asphalte. Matière dessinée par Claude, posée par Codex : corriger ou non ? Conseil : corriger.
