#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeSmokeTestComponent.generated.h"

class ACameraActor;
class AShelfLifeCoopDirector;

/**
 * Smoke test (-ShelfLifeSmoke): drives every mechanic in order (carry, time lock, rewind, stomp, decoy, dodge,
 * chain, puzzle, key, escape, gravity wall, lanes, split screen), logs one "[Smoke]" line per check, saves
 * screenshots to Saved/Smoke and quits. Scripts/Run-SmokeTest.ps1 compares the log with a baseline.
 * Lives in the ShelfLifeDev module (never in Shipping); attached to the co-op director when its switch is on the
 * command line. Ticks after the director, through the director's private state (friend).
 */
UCLASS(ClassGroup = (ShelfLifeDev))
class UShelfLifeSmokeTestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeSmokeTestComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SmokeLog(const FString& Line) const;
	void Shot(const FString& Name, FVector CameraAt, FVector LookAt);
	void ShotFromPlayer(const FString& Name);
	void TickSmoke(float Dt);

	UPROPERTY(Transient)
	TObjectPtr<AShelfLifeCoopDirector> Director;

	bool bShotUI = false;
	float SmokeClock = 0;
	int32 SmokeStep = 0;
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> SmokeCamera;
};
