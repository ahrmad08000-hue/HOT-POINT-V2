# Tâche 4 — 1re ouverture de l'éditeur 5.9 (12/12/2026)

Moteur `5.9.0-61469031+++UE5+Release-5.9`, Python `3.13.17`. Serveur MCP `unreal-mcp` sur 18765 : répond (90 boîtes à outils, liste dans `toolsets.md`).

## Déroulé

1. 13 h 05 : ouverture sur la ville (carte de démarrage `L_VilleNeuve`). Shaders compilés (~17 min).
2. 13 h 23 : **plantage du moteur** pendant le dessin de la ville : `EXCEPTION_ACCESS_VIOLATION` dans `FReadOnlyMeshDrawSingleShaderBindings::SetShaderBindings` ← `Nanite::RecordShadingParameters` ← `Nanite::DispatchBasePass` (thread de fond). Au même moment, la 5.9 reconstruisait les maillages de la ville (`SM_VN_Batiments_12`, 44 Mo). Aucune ligne de notre code dans la pile. Journal : `ouverture_plantage_1212.log`.
3. Méthode : rouvrir sur une carte vide du moteur (`/Engine/Maps/Entry`), charger par Python les 217 maillages de `/Game/VilleNeuve` sans les dessiner (reconstruction 5.9 mise en cache), puis ouvrir la ville par MCP (`LevelToolset.LoadLevel`).
4. Résultat : ville ouverte, éditeur stable 2 min et plus, capture regardée (`ville_59_ouverture.png`) : rendu normal.

## Journal d'ouverture (comparé au dernier journal 5.8)

| Message | 5.8 | 5.9 | Avis |
|---|---|---|---|
| `LogAutomationTest: Error: Condition failed` au démarrage | 20 | 18 | déjà là ; à revoir en tâche 6 |
| `LogPython: Error` NarrativePro : `HasNativeMake/Break` vers `/Script/NarrativePro.NarrativeFunctionLibrary` (fonctions dans le module `NarrativeArsenal`) | 0 | 6 | nouveau : la 5.9 vérifie ces liens pour Python ; sans effet sur le jeu ; tâche 5 |
| `MapCheck` : `M_VoitureDetail` sans l'usage « InstancedStaticMeshes » | 0 | 1 | à cocher par MCP (fichier déjà modifié en local, non poussé) |
| `LogCoreRedirects` : `MatchSubstring=` périmé → `MatchWildcard=` | — | 1 | `Config/DefaultEngine.ini`, redirection `MAIN_CHARACTER_SYSTEM_V2` |
| `LogTextureGraph: serialize Var v-1: NOT FOUND` | 0 | 1 | moteur, sans suite |
| `EditorLevelLibrary.get_editor_world` périmé | — | 1 | nos outils Python : utiliser `UnrealEditorSubsystem` (tâche 7) |
| Plugins non chargés, `LogLinker` | 0 | 0 | — |

## Vide Git

`git status` identique avant/après (2086 lignes, toutes antérieures au 11/12 22 h 45 : contenu local en attente du quota LFS). Rien sauvegardé.

## Reste à faire

- Le plantage Nanite peut revenir à toute 1re ouverture d'une carte non mise en cache (PC d'Ibrahim, version jouable) : prévoir le même préchargement, ou un `DerivedDataCache -fill` avant l'essai à 2 PC.
