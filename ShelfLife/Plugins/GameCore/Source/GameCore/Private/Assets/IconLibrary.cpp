#include "Assets/IconLibrary.h"

#include "Engine/Texture2D.h"
#include "GameCoreSettings.h"

UTexture2D* UIconLibrary::GetIcon(const FString& Name)
{
	if (Name.IsEmpty())
	{
		return nullptr;
	}
	const UGameCoreSettings& Settings = UGameCoreSettings::Get();
	const FString Asset = Settings.IconTexturePrefix + Name;
	const FString Path = FString::Printf(TEXT("%s/%s.%s"), *Settings.IconFolder, *Asset, *Asset);
	return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}
