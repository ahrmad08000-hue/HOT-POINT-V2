---
name: outils-graphify-patch
description: "11/11 — Graphify (carte du code, graphify-out/) et Patch (CLI pch, assets libres) installés ; pièges de mise à jour et de recherche"
metadata:
  node_type: memory
  type: reference
  originSessionId: 54657648-f691-4995-bd3f-68d191d3442d
  modified: 2026-11-11T17:58:56.833Z
---

- **Graphify** : `uv tool install graphifyy` (exe dans `%USERPROFILE%\.local\bin`). Carte : `graphify extract . --code-only --no-gitignore` (30 s, sans IA ; `.graphifyignore` écarte Content, Saved, binaires). **Piège** : `graphify update .` suit `.git/info/exclude` et oublie les dossiers des sessions TM3 (Prison, Sac, Crime…) → ne jamais l'utiliser. Questions : `graphify query "<mot>"` (mots exacts, pas de phrase en français), `explain`, `path`. Installé en projet (`graphify install --project`) : crochets PreToolUse dans `.claude/settings.json` (non suivi par Git), partie « Graphify » de `CLAUDE.md`.
- **Patch** : `npm install -g @patchgg/cli` (pch 0.5.1). Recherche sans compte : `pch assets search "<un nom>" --type model|material|hdri|audio|music|sprite|effect` (le type des sons est `audio`, pas `sound` ; chaque mot doit correspondre). Riche : matériaux Poly Haven CC0, modèles, musiques ; pauvre en sons (659). Compte : le créateur se connecte lui-même (`pch login` donne un lien) — Claude ne crée jamais de compte. Fait le 11/11 : connecté en @nimppo ; `pch agent install claude` a ajouté le MCP « patch » (cmd /c pch mcp, sans clé) et la compétence ~/.claude/skills/patch ; outils MCP actifs au redémarrage des sessions. On ne publie rien sur Patch. Voir [[createur-assets-fournis-integrer]].
