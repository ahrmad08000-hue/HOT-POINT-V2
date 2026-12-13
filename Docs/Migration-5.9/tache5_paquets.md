# Tâche 5 — Paquets tiers et pack du joueur (12/12/2026, éditeur 5.9.0, MCP 18765)

Skills utilisés : ue-mcp (règles : « read-only first », « commit before an agent-driven editing session » → copie de secours avant toute écriture, pas de PIE sur un éditeur partagé).

## Extensions
Actives et code chargé (journal `InternalLoadLibrary`) : NarrativePro (+ NarrativeArsenal), Mover, NetworkPrediction, Mutable (MutableRuntime, CustomizableObject), HairStrandsMutable, HairStrands, DriftVehicleKit, DVKPresentation, ChaosVehicles, Cascade, PoseSearch, Chooser, Mass (Gameplay, Crowd, AI), CommonUI, GameplayAbilities, GameplayCameras. NetworkPrediction, HairStrandsMutable et GameplayAbilities ne sont pas « montés » : normal, ils n'ont pas de contenu (`CanContainContent` absent).

## Pack du joueur RPG_Engine : 851 Blueprints compilés
- 1er passage : 846 OK, 5 échecs, tous dans la personnalisation Mutable : `BP_EP_Character`, `BP_EP_Visualizer_InGame`, `BP_EP_Visualizer_InMenu`, `WB_CC_ComboBox_Mutable`, `WB_CC_List_Mutable`.
- Importance : `BP_RPG_PlayerController` (contrôleur du mode de jeu du pack, utilisé par le jeu) dépend de `BP_EP_Visualizer_InGame`.
- Causes (API Mutable 5.9, en-têtes `Engine/Plugins/Mutable/Source/CustomizableObject/Public/MuCO/`) :
  1. `UCustomizableObject::FindParameter`, `GetIntParameterNumOptions`, `GetIntParameterAvailableOption` retirées → `ContainsParameter`, `GetEnumParameterNumValues(nom)`, `GetEnumParameterValue(nom, n)` (`CustomizableObject.h:294-310`).
  2. `GetParameterType(index)` retirée ; l'éditeur avait rattaché ces nœuds à `ChooserTableEditorLibrary.GetParameterType` (mauvaise fonction, cible perdue) → `GetParameterTypeByName(GetParameterName(index))`, cible retrouvée d'après la boucle `GetParameterCount` voisine.
  3. Champ `UCustomizableSkeletalComponent::CustomizableObjectInstance` devenu privé → `GetCustomizableObjectInstance()` (`CustomizableSkeletalComponent.h:72`).
  4. Broche renommée `InParameterName` → `ParameterName` sur `Get{Color,Enum,Float}ParameterDefaultValue`.
- Réparation par MCP (BlueprintToolset), nœud par nœud, branchements relus après chaque remplacement : 14 nœuds de fonctions retirées, 3 nœuds mal rattachés, 41 lectures du champ privé, 3 broches renommées, 1 conversion « enum → texte » parasite retirée.
- 2e passage : **851/851 OK**. Dépendants recompilés OK : `BP_RPG_PlayerController`, `BP_RPG_Character`, `BP_RPG_Gamemode`, `BP_PC_MenuMap`, `WB_Menu`, `WB_CustomizeCharacter`, `WB_CustomizePoint`, `WB_CC_Section`, `WB_DynamicallyGeneratedMutable`.
- Enregistrés : seulement ces 5 fichiers. Copie d'avant : `D:\Hot Point\HorsProjet\secours_mutable_1212\`.
- **`Content/RPG_Engine/` est ignoré par Git** : la réparation n'existe que sur ce PC. Ibrahim devra recevoir ces 5 fichiers (ou refaire la réparation) en passant en 5.9.

## Packs hors Git
| Pack | Éléments | Non chargés | Blueprints en échec |
|---|---|---|---|
| Modular_Police | 1349 | 0 | 0 |
| Soldier_03 | 472 | 0 | 0 |
| InfimaGames | 624 | 0 | 0 |
« More Assets » n'est plus dans `Content/`. Avertissements : poses de démonstration de Soldier_03 à rafraîchir, un acteur enfant d'exemple d'InfimaGames : sans effet sur le jeu.

## Non vérifié
- Le tour à la main (marche, saut, arme, inventaire, menus) : pas de PIE pendant que la session de la tâche 12 partage l'éditeur. À faire avec les essais de la tâche 6 et le lanceur `Tools\Jouer.bat`.
- La personnalisation Mutable réparée n'a pas été essayée en jeu (compile seulement).
