using UnrealBuildTool;

public class ShelfLifeTarget : TargetRules
{
	public ShelfLifeTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ShelfLife");
	}
}
