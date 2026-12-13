---
name: file-unreal-lire-a-la-main
description: "Lire la file d'Unreal (D:\\Hot Point\\HorsProjet\\FILE-UNREAL.md) à la main AVANT chaque Unreal, dans un appel séparé, et s'arrêter si un créneau est ouvert"
metadata:
  node_type: memory
  type: feedback
  originSessionId: f1733ee5-012d-4c6b-b3ad-317690cdc958
  modified: 2026-12-03T22:48:56.783Z
---

Avant chaque lancement d'Unreal ou compilation : lire les dernières lignes de `D:\Hot Point\HorsProjet\FILE-UNREAL.md` ET `tasklist` dans un appel À PART, regarder le résultat, et ne lancer que si la dernière ligne de chaque session est « FILE LIBRE » et qu'aucun UnrealEditor ne tourne.

**Why:** le 03/12 à 23 h 41, j'ai mis la lecture de la file et l'import dans la même commande : la file montrait le créneau de Développement (23:22, ~60 min) et un UnrealEditor-Cmd ouvert, mais l'import est parti quand même (428 s au lieu de 60) et a pu fausser leurs mesures de banc.

**How to apply:** jamais « lire la file ; lancer » dans une seule commande ; si occupé, attendre leur « FILE LIBRE » (boucle d'attente en arrière-plan), puis écrire sa ligne de début. Voir [[hotpoint-outillage-pieges]].
