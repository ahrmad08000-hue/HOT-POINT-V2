# TG5 — Herbe en volume (26/12)

> Suite de `TG2` (« la pelouse est un aplat »), ligne 2 de `REPRISE-2612.md`. **Fait ; attend la note du créateur.** Éteindre : `HotPoint.Ville.Herbe 0`.

Skills utilisés : `ue-performance` (un budget et une mesure avant/après, à faire) ; `ue-assets` (instances, distances d'affichage).

## Méthode

- `Source/HotPoint/VilleNeuve/HotPointHerbe.*` : chaque machine sème sa propre herbe à 38 m autour de sa caméra, par cases de 6 m, une par image. Rien en réseau, aucune collision. Touffes de 25 cm environ : un joueur couché reste visible.
- **Piège trouvé** : le sable, la roche et la terre ont la même matière physique que l'herbe. Le code lit donc la matière du triangle touché (« Herbe » dans son nom).
- Modèle : la touffe `SM_GrassClump02` d'un pack du créateur, copiée (482 triangles, 3 niveaux de détail).

## Fait (26/12, 23 h 20) : allumée par défaut

- Couleur mesurée et accordée à la pelouse. Réglage retenu : 26 m, 60 touffes par case de 6 m. Photos regardées : marina, campagne, colline sous la pluie.
- Vitesse, 3440 × 1440, sans puis avec : marina 91 → 74, campagne 86 → 75, colline sous la pluie 55 → 54 images/s. La colline sous la pluie, déjà sous 60 sans l'herbe, est réglée le 27/12 (72, fiche `TG6`). Le rayon ne coûte presque rien, l'herbe toute proche coûte presque tout. Mesure : `Tools/graphismes/mesurer_herbe.py`.
- Pas vérifié : partie par `Jouer.bat`, conduite rapide dans l'herbe, nuit.

## Attendu du créateur

- **Route** (vues 79 et 81 du 26/12) : de grandes traînées sombres et floues serpentent sur l'asphalte. Matière dessinée par Claude, posée par Codex : corriger ou non ? Conseil : corriger.
