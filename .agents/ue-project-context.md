# Hot Point | Contexte Unreal Engine 5.9

Relevé initial au commit `d54e46963`. Actualiser après une migration ou un changement d'architecture. Les fichiers du projet et les en-têtes du moteur installé priment sur cette fiche.

## Vérifications avant intervention

- Lire `HotPoint.uproject` et le `Build.version` du moteur effectivement utilisé. Sur le PC du créateur, la version observée est 5.9.0, CL 61469031. Contrôler aussi le projet ouvert par MCP avant une opération dans l'éditeur.
- Cibles Win64 `HotPoint` et `HotPointEditor` sous `Source/`, réglages V8 et ordre des inclusions Unreal5_9. Modules `HotPoint` et `HotPointChargement`. Dépendances du jeu dans `Source/HotPoint/HotPoint.Build.cs`. RHI et RenderCore sont aussi utilisés en jeu pour le suivi du budget vidéo et des préparations graphiques DA7. MeshDescription sert uniquement dans l’éditeur pour le recalage des supports d’optiques TC1.
- Carte par défaut `/Game/VilleNeuve/L_VilleNeuve`, mode global `BP_ThirdPersonGameMode` dans `Config/DefaultEngine.ini`. Vérifier les substitutions du niveau testé.
- Le serveur décide. Pilote de jeu `UHotPointPiloteReseau`. Contrôler sur le serveur et deux clients ce que chacun voit. Aucune hypothèse sur l'activation d'Iris à partir d'un exemple externe.

## Points d'entrée du plan P1 à P5

| Axe | Où commencer | Vigilance |
|---|---|---|
| P1 | `HotPoint.Build.cs`, `Plugins/DriftVehicleKit`, `Plugins/DVKPresentation` | Vérifier les dépendances embarquées, notamment DVK_CarPresets.csv et DVK_CarGeometry.csv. Git seul peut manquer de contenu LFS local. |
| P2 | `Source/HotPoint/Vehicles/Voiture/HotPointVoiture.cpp`, `HotPointVoitureDVK.cpp`, `Data/ConduitePoursuite.csv`, `Data/CamerasVoitures.csv` | AHotPointVoiture dérive de APawn. Distinguer réglage par défaut, argument HotPointConduitePack et forçage des tests. |
| P3 | `Data/VoituresJouables.csv`, `Data/SonsVoitures.csv`, `Data/Carrosseries.csv` | Vérifier les associations en situation. La présence d'une banque dans le pack ne démontre pas son utilisation. |
| P4 | `Content/VilleNeuve`, `Data/VilleNeuve`, `Config/DefaultEngine.ini` | Noter le réglage Nanite réellement actif et garder la même configuration entre mesures. Verrouiller les binaires avant modification. |
| P5 | `Source/HotPoint/Circulation`, `Source/HotPoint/Police/HotPointPolicierIA.h` | Le policier à pied utilise des états en C++ côté serveur. Les modules StateTree activés ailleurs ne prescrivent aucune conversion. |

## Guides de travail

[Sources Quod Soler, révision examinée](https://github.com/quodsoler/unreal-engine-skills/tree/f3742d7b688690810df369802b90430324e380b9/skills). Les guides ciblent **5.8**. Pour chaque tâche, consulter uniquement le guide correspondant dans `.claude/skills/<nom>/SKILL.md` (suivis dans ce dépôt depuis le 27/12), sinon utiliser la source liée. Vérifier les signatures, options et dépendances dans la 5.9 avant application.

| Besoin | Guide |
|---|---|
| Mettre à jour cette fiche | ue-project-context |
| Réflexion, mémoire et durée de vie des objets | ue-cpp-foundations |
| Cycle de vie des composants et des acteurs | ue-actor-component-architecture |
| Cibles, compilation, plugins et dépendances | ue-module-build-system |
| Interfaces C++ exposées aux Blueprints | ue-blueprint-cpp-interop |
| Répartition des responsabilités entre classes de jeu | ue-gameplay-framework |
| Réplication et appels réseau | ue-networking-replication |
| Navigation, perception et contrôleurs IA | ue-ai-navigation |
| Prédiction des déplacements à pied avec CharacterMovement | ue-character-movement |
| Systèmes utilisant déjà StateTree | ue-state-trees |
