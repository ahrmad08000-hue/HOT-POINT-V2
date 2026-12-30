// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class HotPoint : ModuleRules
{
	public HotPoint(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "HotPointChargement",
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"ApplicationCore", // attribution de la souris au joueur local
			"CascadeRuntime", // 5.9 : les particules Cascade (UParticleSystem) sont dans le plugin Cascade
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"ImageCore", // UI1 : photos des articles du marché (HotPointPresentoir)
			"PhysicsCore",
			"Chaos",
			// conduite V2 (T02z, 30/10) : le plugin de conduite du pack (Plugins/DriftVehicleKit)
			"DriftVehicleKit",
			// T02s : le plugin de présentation du PluginPackage (vibrations, rig de caméra, écran ; code seul)
			"DVKPresentation",
			// le son de la voiture calculé par notre code (USynthComponent)
			"AudioMixer",
			"NarrativeArsenal", "GameplayAbilities", "GameplayTags", "GameplayTasks",   // S16 (12/11) : tir de Narrative Pro (Arsenal, capacites : S8)
			"NarrativeSaveSystem",   // S14 (12/11) : sauvegarde du salon (UNarrativeSaveSubsystem, INarrativeSavableComponent)
			// effets du pack refaits par notre code (T02q) : fumée, étincelles et flamme du turbo (plugin Niagara du moteur)…
			"Niagara",
			// … et les traces au sol (maillage procédural, plugin du moteur)
			"ProceduralMeshComponent",
			// TM4 circulation (11/11) : lecture du plan des routes Data/VilleNeuve/Graphe_VilleNeuve.json (FJsonObject, TJsonReader)
			"Json",
			// 02.2 bis (30/11) : notre pilote réseau (UHotPointPiloteReseau) hérite de celui du moteur (UIpNetDriver) pour fermer les portes « - Server » du pack
			"OnlineSubsystemUtils",
			// jeu à deux : l'adresse locale de l'hôte (HotPointLanceur)
			"Sockets",
			// 07.24 (07/12) : écran d'entrée en partie dessiné pendant le chargement de la carte (lecteur de chargement du moteur)
			"MoviePlayer"
		});

		// 08.19 (06/12) : le jeu empaqueté lit les deux tableaux de la conduite V2 (HotPointVoitureDVK.cpp, LireTableau) ; sans cette ligne ils
		// ne sont pas copiés dans le paquet et aucune voiture ne se construit (« DVK_CarPresets.csv ne se lit pas »). Modèle du moteur :
		// Engine/Plugins/Compression/OodleNetwork/Source/OodleNetworkHandlerComponent.Build.cs:36
		RuntimeDependencies.Add("$(ProjectDir)/Plugins/DriftVehicleKit/DVK_CarPresets.csv", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Plugins/DriftVehicleKit/DVK_CarGeometry.csv", StagedFileType.UFS);

		// Tests automatiques (Source/HotPoint/Tests) : lancer et arrêter une partie dans l'éditeur
		if (Target.bBuildEditor)
		{
			// RHI (02/12, fiche TC1) : HotPoint.TC1.PlancheJeu mesure le temps du processeur graphique et la mémoire vidéo (RHIGetGPUFrameCycles, RHIGetMemoryStats)
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetTools", "RHI", "MeshDescription" });
			// HotPoint.cpp : les essais automatiques gardent le GameInstance du moteur (UGameMapsSettings)
			PrivateDependencyModuleNames.Add("EngineSettings");
		}

		PublicIncludePaths.AddRange(new string[] {
			"HotPoint"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
