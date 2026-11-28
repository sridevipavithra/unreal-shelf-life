#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RetargetedVisualLibrary.generated.h"

class ACharacter;
class UAnimMontage;
class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;

/**
 * "Driver + visual" character setup: the character's own mesh keeps animating (motion matching, montages, root
 * motion) but is hidden, and a second, retargeted skeletal mesh renders in its place. This lets any stylised
 * character reuse a full locomotion set authored for a different skeleton.
 */
UCLASS()
class GAMECORE_API URetargetedVisualLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Component tag that marks the visible retargeted mesh. */
	static const FName VisualTag;

	/** The visible retargeted mesh if one was set up, otherwise the character's own mesh. */
	UFUNCTION(BlueprintPure, Category = "Game Core|Animation")
	static USkeletalMeshComponent* GetVisual(const ACharacter* Character);

	/**
	 * Scales the character (capsule + driver) to ActorScale, hides the driver and attaches Mesh, animated by
	 * URetargetPoseAnimInstance, at VisualScale of its authored size. Idempotent: returns the existing visual.
	 */
	UFUNCTION(BlueprintCallable, Category = "Game Core|Animation")
	static USkeletalMeshComponent* SetupRetargetedVisual(ACharacter* Character, USkeletalMesh* Mesh, float ActorScale, float VisualScale = 1.f);

	/** Finds a driver clip by asset name in UGameCoreSettings::DriverClipFolders. */
	UFUNCTION(BlueprintCallable, Category = "Game Core|Animation")
	static UAnimSequence* LoadDriverClip(FName Name);

	/** Plays a driver clip as a dynamic montage in UGameCoreSettings::DriverClipSlot. Null if it was not found. */
	UFUNCTION(BlueprintCallable, Category = "Game Core|Animation")
	static UAnimMontage* PlayDriverClip(ACharacter* Character, FName Name, float Rate = 1.f);
};
