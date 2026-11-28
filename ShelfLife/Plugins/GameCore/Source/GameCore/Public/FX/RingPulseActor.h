#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RingPulseActor.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Look of a ring, passed to the ring material's Style parameter. */
UENUM(BlueprintType)
enum class ERingStyle : uint8
{
	/** Toothed gear ring that pulses. */
	Gear = 0,
	/** Clock face with a ticking hand (see ARingPulseActor::SetHand). */
	ClockFace = 1,
	/** Soft plain ring. */
	Plain = 2
};

/**
 * A ring drawn on a plane that expands from StartRadius to EndRadius over its life and fades out (impacts, pulses,
 * telegraphs). Can also be held at full size as a persistent marker that the caller moves every frame.
 */
UCLASS(NotBlueprintable)
class GAMECORE_API ARingPulseActor : public AActor
{
	GENERATED_BODY()

public:
	ARingPulseActor();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Spawns a ring lying on the plane with the given Normal.
	 * @param Thickness  Ring width as a fraction of its radius (0..1).
	 * @param Fill       Opacity of the disc inside the ring (0..1).
	 */
	static ARingPulseActor* Spawn(const UObject* WorldContext, const FVector& Location, const FVector& Normal, float StartRadius, float EndRadius,
		float Life, const FLinearColor& Color, float Intensity = 6.f, float Thickness = .05f, float Fill = .1f, ERingStyle Style = ERingStyle::Gear);

	/** Hold at full size until Release() (time lock face, telegraphs). */
	void SetHeld(bool bInHeld) { bHeld = bInHeld; }

	/** Fades a held (or running) ring out and destroys it. */
	void Release(float FadeTime = .2f);

	void SetColor(const FLinearColor& Color);

	/** ClockFace style: hand angle in turns (0..1). */
	void SetHand(float Turns);

	/** Persistent marker: move and resize a held ring every frame. */
	void Follow(const FVector& Location, const FVector& Normal, float Radius);

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plane;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Age = 0.f;
	float Life = .5f;
	float StartRadius = 0.f;
	float EndRadius = 100.f;
	float BaseIntensity = 6.f;
	/** Seconds the release fade lasts (<0 while not releasing). */
	float FadeOut = -1.f;
	float FadeAge = 0.f;
	bool bHeld = false;
};
