using UnrealBuildTool;

/** GameCoreEditor: editor-only helpers for content pipelines (Python / Editor Utility scripts). */
public class GameCoreEditor : ModuleRules
{
	public GameCoreEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
		});
	}
}
