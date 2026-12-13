---
name: createur-mcp-unreal
description: "29/11 — le créateur veut qu'on écrive directement dans Unreal par la connexion MCP (port 18765), pas par des scripts sans fenêtre"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 60f81ebf-ffc9-4c52-9668-65361eff6f31
  modified: 2026-11-29T21:00:34.499Z
---

Le 29/11/2026 le créateur a dit : « à l'avenir utilise la connexion MCP pour écrire directement dans Unreal ».

**Why:** il veut voir le travail se faire dans l'éditeur et éviter les détours (scripts Python sans fenêtre, commandlets) qui sont plus lents et moins sûrs.

**How to apply:** pour créer ou modifier un asset, une carte, un Blueprint ou un réglage dans Unreal : ouvrir l'éditeur sur `HotPoint.uproject` (après la file d'Unreal, voir [[file-unreal-lire-a-la-main]]), attendre le serveur MCP du plugin unreal-engine-skills sur le port 18765, puis passer par les outils `mcp__unreal-mcp__*` (skill `unreal-engine-skills-for-claude-code:unreal-mcp`). La compilation C++ reste hors éditeur, éditeur fermé. Les essais automatiques restent en ligne de commande. Pièges connus : [[hotpoint-outillage-pieges]].
