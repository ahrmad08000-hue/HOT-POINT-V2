// 07.24 (07/12, session Développement) : l'écran du lancement pendant le chargement du moteur et de la carte (phase PreLoadingScreen).
using UnrealBuildTool;

public class HotPointChargement : ModuleRules
{
	public HotPointChargement(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CoreUObject", "ApplicationCore", "Slate", "SlateCore", "PreLoadScreen", "ImageWrapper", "Projects" });
	}
}
