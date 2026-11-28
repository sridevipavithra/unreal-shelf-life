#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeMusicComponent.generated.h"

class UAudioComponent;

/** What the score should be doing this frame (filled in by the co-op director). */
struct FShelfLifeMusicState
{
	/** Start menu or intro cutscene. */
	bool bTitle = false;
	/** A cutscene beat or the caught screen: the voice lines carry the moment, music ducks. */
	bool bDucked = false;
	bool bGameOver = false;
	bool bEscaped = false;
	/** Highest suspicion any guard has of any toy (0..1). */
	float WorstSuspicion = 0.f;
};

/**
 * Score and room tone for the Clock Gallery: the shop's ticking ambience under everything, an intro theme, a sneak
 * loop that ducks under cutscenes, an alert sting when a guard is about to spot someone, and a win cue.
 * Driven once per frame by the director (UpdateMusic) so it follows the game's own phase.
 */
UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifeMusicComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeMusicComponent();

	void UpdateMusic(const FShelfLifeMusicState& State);

	/** Minimum seconds between alert stings. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0"))
	float AlertStingCooldown = 10.f;

	/** Suspicion at which the alert sting plays. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", ClampMax = "1"))
	float AlertStingSuspicion = .55f;

private:
	/** Cross-fades to a track (no-op if it is already playing). */
	void SetTrack(FName Track, float Volume);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Ambience;

	FName CurrentTrack;
	double AlertStingAt = -100.0;
	bool bWinPlayed = false;
};
