using UnrealBuildTool;

public class ShelfLifeEditorTarget : TargetRules
{
	public ShelfLifeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ShelfLife");
	}
}
