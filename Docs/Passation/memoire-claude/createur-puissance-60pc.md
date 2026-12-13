---
name: createur-puissance-60pc
description: "Le créateur autorise ~60 % de la puissance du PC pendant qu'il joue (jeu léger) — ne plus tout arrêter"
metadata:
  node_type: memory
  type: feedback
  originSessionId: f1733ee5-012d-4c6b-b3ad-317690cdc958
  modified: 2026-12-09T21:42:16.456Z
---

Le créateur (09/12, 22 h 45) : « tu peux utiliser 60 % de la puissance de mon PC, le jeu est léger ».

**Why:** avant, toutes les sessions s'arrêtaient dès qu'il jouait (note d'Équilibrage du 09/12) ; il préfère que le travail continue.
**How to apply:** pendant qu'il joue, on continue, mais chaque Unreal/Blender lancé est bridé : affinité processeur à 60 % des cœurs et priorité « En dessous de la normale » (PowerShell `$p.ProcessorAffinity` / `$p.PriorityClass`). Toujours la file d'Unreal ([[file-unreal-lire-a-la-main]]) ; ne jamais fermer son jeu.
