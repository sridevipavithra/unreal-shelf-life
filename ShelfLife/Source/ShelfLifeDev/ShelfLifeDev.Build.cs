using UnrealBuildTool;

/**
 * ShelfLifeDev: automation for the game (smoke test, demo autopilot, split-screen test). A DeveloperTool module,
 * so Shipping builds never contain it. Depends on the game module; the game never depends on it.
 */
public class ShelfLifeDev : ModuleRules
{
	public ShelfLifeDev(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"NavigationSystem",
			"GameCore",
			"ShelfLife",
		});
	}
}
