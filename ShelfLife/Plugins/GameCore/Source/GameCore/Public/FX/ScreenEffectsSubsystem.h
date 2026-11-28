#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ScreenEffectsSubsystem.generated.h"

class APostProcessVolume;
class UMaterialInstanceDynamic;

/**
 * One full-screen post-process grade shared by every gameplay system in a game world, plus camera shake and FOV kicks
 * (applied by UScreenEffectsCameraModifier). Sustained looks are requested every frame and blend in and out on their
 * own, so systems never fight over who turns an effect off.
 *
 * Material parameters (UGameCoreSettings::ScreenEffectsMaterial): Speed, Rewind, TimeLock, Alert, Gravity,
 * Shock, ShockRadius, ShockCenter, Flash, FlashColor.
 */
UCLASS()
class GAMECORE_API UScreenEffectsSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UScreenEffectsSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UScreenEffectsSubsystem, STATGROUP_Tickables); }

	// ---- Sustained looks: call every frame while active (0..1, the strongest request wins).
	void RequestSpeed(float Amount) { SpeedTarget = FMath::Max(SpeedTarget, Amount); }
	void RequestRewind(float Amount) { RewindTarget = FMath::Max(RewindTarget, Amount); }
	void RequestTimeLock(float Amount) { LockTarget = FMath::Max(LockTarget, Amount); }
	void RequestAlert(float Amount) { AlertTarget = FMath::Max(AlertTarget, Amount); }

	// ---- One-shots.
	/** Screen-space ripple centred on a world location (as seen by player 0). */
	void PulseShockwave(const FVector& WorldLocation, float Strength = 1.f);
	void PulseGravity(float Duration = .8f);
	void Flash(const FLinearColor& Color, float Amount = .3f);
	/** Amplitude in cm; a weaker shake never interrupts a stronger one. */
	void Shake(float Amplitude, float Duration = .3f);
	void KickFOV(float Degrees, float Duration = .35f);

	/** Turns the whole grade off (e.g. a clean capture), keeping camera shake. */
	void SetEnabled(bool bEnabled);

	/** View-space offset, read by UScreenEffectsCameraModifier. */
	FVector GetShakeOffset() const { return ShakeOffset; }
	float GetFOVOffset() const { return FOVOffset; }

private:
	void EnsureVolume();

	UPROPERTY()
	TObjectPtr<APostProcessVolume> Volume;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Speed = 0.f, SpeedTarget = 0.f;
	float Rewind = 0.f, RewindTarget = 0.f;
	float Lock = 0.f, LockTarget = 0.f;
	float Alert = 0.f, AlertTarget = 0.f;

	float ShockAge = 99.f, ShockStrength = 0.f;
	FVector ShockWorld = FVector::ZeroVector;
	float GravityAge = 99.f, GravityDuration = .8f;
	float FlashAmount = 0.f;
	FLinearColor FlashColor = FLinearColor::White;
	float ShakeAmplitude = 0.f, ShakeTime = 0.f, ShakeDuration = .3f, ShakeClock = 0.f;
	FVector ShakeOffset = FVector::ZeroVector;
	float FOVKick = 0.f, FOVAge = 99.f, FOVDuration = .35f, FOVOffset = 0.f;
};
