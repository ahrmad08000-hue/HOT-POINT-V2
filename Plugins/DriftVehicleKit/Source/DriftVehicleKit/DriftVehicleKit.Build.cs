using UnrealBuildTool;

public class DriftVehicleKit : ModuleRules
{
	public DriftVehicleKit(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PhysicsCore"
		});
	}
}
