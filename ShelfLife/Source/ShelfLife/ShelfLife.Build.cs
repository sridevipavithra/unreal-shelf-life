using UnrealBuildTool;

public class ShelfLife : ModuleRules
{
	public ShelfLife(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Slate",
			"SlateCore",
			"IKRig",
			"AnimGraphRuntime",
			"NavigationSystem",
			"CableComponent",
			"GameCore",
		});
	}
}
