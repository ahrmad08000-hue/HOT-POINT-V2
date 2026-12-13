---
name: chatgpt-codex-disponible
description: "07/11 — ChatGPT (Codex CLI) est sur le PC et le créateur l'offre pour générer ou chercher afin d'économiser les jetons de Claude"
metadata:
  node_type: memory
  type: reference
  originSessionId: 73d02a00-956d-4f05-955f-4bb9ac4d43e8
  modified: 2026-11-07T13:11:46.745Z
---

Le créateur (07/11) : « chat gpt reste à ta disposition pour générer ou faire des recherches afin d'optimiser les tokens ».

- Application ChatGPT/Codex ouverte en permanence ; ligne de commande : `codex.exe` dans `C:\Users\Ahramd\AppData\Local\OpenAI\Codex\bin\<dossier haché>\` (le dossier change avec les mises à jour : le retrouver avec `Get-Process codex | Select Path`). Version vue : codex-cli 0.167.
- Mode sans dialogue : `codex exec "consigne"` (options `-m`, `-c`, `--sandbox read-only` pour qu'il ne modifie rien).
- Usage prévu : recherches web longues, tri de textes, premiers jets ; vérifier ce qu'il rend (même exigence que pour un agent). Ne jamais lui donner les dossiers d'assets du créateur à fouiller (règles de [[createur-assets-fournis-integrer]] : pas de .rar, pas de provenance, pas de liens) : lui passer seulement des listes de noms préparées.

10/12 : le modèle réglé par défaut (`gpt-6-astra`) est refusé par `codex exec` ; passer `-m gpt-5.6-terra`. Génération d'images : fonctionne (`--sandbox workspace-write`, fond transparent).
