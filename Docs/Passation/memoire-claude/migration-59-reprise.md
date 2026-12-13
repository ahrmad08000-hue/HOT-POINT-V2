---
name: migration-59-reprise
description: "Migration UE 5.9 en cours (11/12/2026) — moteur, pièges, point de reprise"
metadata:
  node_type: memory
  type: project
  originSessionId: a9e6fd49-421a-4bb7-b4cc-41979f19b44d
  modified: 2026-12-12T14:59:55.578Z
---

Migration vers Unreal 5.9 lancée le 11/12/2026 ; arrêtée à la tâche 4 (1re ouverture de l'éditeur) sur demande du créateur.
Plan : `git show origin/agent/claude/T-migration-5.9:Docs/Migration-5.9/MIGRATION-5.9.md` (+ AUDIT-UE-5.9.md) ; état : `TASKS/_JOURNAL.md` (ligne du 11/12, 23 h 30).

- Moteur 5.9 : `C:\Users\Ahramd\Epic Games\UE_5.9` (pas Program Files) ; le 5.8 n'existe plus.
- Compiler avec `-NoHotReloadFromIDE` si un autre Unreal 5.9 est ouvert (sinon UBT refuse : « Live Coding is active »). Script : `Saved/Claude/Migration59/compiler.ps1`.
- 5.9 n'exporte pas `FStartPIEForAutomationCommand` → nos essais utilisent `Source/HotPoint/Tests/HotPointDemarrerPIE.h`.
- Repère Git `avant-5.9` ; secours du contenu local non poussé : `D:\Hot Point\HorsProjet\secours_avant59_1112\`.

- 12/12 : T4 verte. 1re ouverture d'une carte non mise en cache = plantage Nanite du moteur ; parade : ouvrir `/Engine/Maps/Entry` (argument après le .uproject), précharger les StaticMesh de la carte par `execute_python`, puis `LevelToolset.LoadLevel`. MCP : `call_tool(toolset_name=…, tool_name=…)`, le nom complet seul est refusé.
- 12/12 : T5 verte sauf le tour à la main. 5 Blueprints Mutable de `Content/RPG_Engine` réparés pour l'API 5.9 ; ce dossier est HORS Git → les passer à Ibrahim. Détail : `Saved/Claude/Migration59/tache5_paquets.md`. Un agent Codex (`D:\Hot Point\Codex-P1-P5-59`, branche `agent/codex/P1-P5-UE59`) peut lancer son propre Unreal 5.9 sans passer par la file.

**Why:** le créateur veut reprendre au même point le lendemain.
**How to apply:** reprendre à la tâche 6 (essais automatiques, éditeur fermé) ; faire le tour à la main du joueur pendant la tâche 6. Voir [[hotpoint-outillage-pieges]].

**12/12 soir — T6 faite** : 373 essais, 368 verts (rouges expliqués sauf TM3.Vitres.Reseau, à diagnostiquer) ; réseau perte/menottes/agonie(unevie)/réanimation verts SEULEMENT avec `-ExtraServeur "HotPoint.Vies.VoleurEssai 4"` (unevie : + `HotPoint.Sante.AgonieS 8`), port 17777 ; bilans `Tools/joueur/bilan_<deroule>.py <dossier>`. Essai aterre périmé (finit avant l'écran de retour 10-20 s). Plantage client 5.9 corrigé : ABP_SandboxCharacter sur le fil du jeu (trajectoire PoseSearch 5.9 lit la caméra depuis une tâche). A/B perf : `a.ForceParallelAnimUpdate 1` rend l'ancien comportement. execute_python du MCP : argument `script: {language: "Python", content: ...}`. Reprise : tâche 7.
- 12/12 20 h 55 : T7 verte (Python 3.13). Reprise : tâche 8.
