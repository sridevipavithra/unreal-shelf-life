#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SoundLibrary.generated.h"

class UAudioComponent;
class USceneComponent;
class USoundAttenuation;
class USoundBase;

/**
 * Plays sound effects and music by asset name from the folders in UGameCoreSettings. Positional sounds share one
 * soft-falloff attenuation, so in split screen each player mostly hears what is near their own character.
 * Missing assets are skipped silently, which lets gameplay call sounds that have not been made yet.
 */
UCLASS()
class GAMECORE_API USoundLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Game Core|Audio", meta = (WorldContext = "WorldContext"))
	static void PlayAt(const UObject* WorldContext, FName Name, FVector Location, float Volume = 1.f, float Pitch = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Game Core|Audio", meta = (WorldContext = "WorldContext"))
	static void Play2D(const UObject* WorldContext, FName Name, float Volume = 1.f, float Pitch = 1.f);

	/** A looping positional sound attached to a component; drive its volume with SetVolumeMultiplier. */
	UFUNCTION(BlueprintCallable, Category = "Game Core|Audio")
	static UAudioComponent* PlayLoop(USceneComponent* AttachTo, FName Name, float Volume = 1.f);

	/** Cached sound-effect lookup; null when the asset does not exist. */
	UFUNCTION(BlueprintPure, Category = "Game Core|Audio")
	static USoundBase* GetSound(FName Name);

	/** Music lookup. Tracks named *_Loop are set to loop. */
	UFUNCTION(BlueprintPure, Category = "Game Core|Audio")
	static USoundBase* GetMusic(FName Name);

private:
	static USoundAttenuation* GetSharedAttenuation();
};
