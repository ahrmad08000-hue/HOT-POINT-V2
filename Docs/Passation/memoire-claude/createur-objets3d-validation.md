---
name: createur-objets3d-validation
description: "10/12 — avant de générer un objet 3D : 3 images d'exemple faites par ChatGPT (Codex) sur son PC, validées par lui ; objets modernes, affinés, à l'échelle des PNJ"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 60f81ebf-ffc9-4c52-9668-65361eff6f31
  modified: 2026-12-10T21:57:09.372Z
---

Le créateur (10/12, après l'essai trellis.cpp sur 3 meubles du commissariat) : « tu dois me demander avant de générer les objets ; je ne valide pas trop, ils doivent être plus modernes, plus affinés et correspondre à la taille des PNJ ; tu devais utiliser un logiciel sur mon PC pour créer une image modèle, que je valide avec 3 exemples différents, et ensuite faire ».

**Why:** les 3 meubles (comptoir, casier, bureau) étaient fidèles à leurs images de départ, mais ces images n'avaient pas été validées par lui : style jugé daté et grossier, échelle non calée sur les personnages.

**How to apply:** pour tout objet 3D généré : 1) 3 images d'exemple différentes, modernes et détaillées, faites par ChatGPT (Codex CLI, `-m gpt-5.6-terra`, voir [[chatgpt-codex-disponible]]), avec un personnage ou une mesure à côté pour l'échelle ; 2) planche envoyée au créateur, notes sur 20, attendre son choix ; 3) seulement alors trellis.cpp, à l'échelle des PNJ (hauteur de comptoir, de bureau mesurées sur un PNJ du jeu). Voir aussi [[createur-croquis-avant-construction]], [[createur-direction-artistique]].
