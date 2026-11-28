#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IconLibrary.generated.h"

class UTexture2D;

/** Looks up UI icon textures by short name in UGameCoreSettings::IconFolder (e.g. "Al_Alarm" -> T_Al_Alarm). */
UCLASS()
class GAMECORE_API UIconLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Null when no such icon exists (no warning: optional icons are common). */
	UFUNCTION(BlueprintPure, Category = "Game Core|Icons")
	static UTexture2D* GetIcon(const FString& Name);
};
