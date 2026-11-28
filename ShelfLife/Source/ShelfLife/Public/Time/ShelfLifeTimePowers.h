#pragma once

#include "CoreMinimal.h"
#include "Time/TimeLockSubsystem.h"
#include "ShelfLifeTimePowers.generated.h"

class AActor;
class UObject;
class UShelfLifeRewindComponent;

/**
 * Tock's Time Lock and the shared Rewind. Adds Shelf Life's rules to GameCore's time lock: the lock unlocks with the
 * time spring, Watchwork devices are valid targets, and rewinding costs time meter and leaves a "time echo" clue.
 */
UCLASS()
class SHELFLIFE_API UShelfLifeTimePowers : public UTimeLockSubsystem
{
	GENERATED_BODY()

public:
	UShelfLifeTimePowers();

	static UShelfLifeTimePowers* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UShelfLifeTimePowers, STATGROUP_Tickables); }

	/** Freeze the device or prop the instigator is looking at, or release the current lock. */
	bool TryTimeLock(const FVector& ViewLocation, const FVector& ViewDirection, AActor* Instigator);

	/** Rewinds every toy and prop with a UShelfLifeRewindComponent by RewindSeconds. */
	bool TryRewind(AActor* Instigator);

	bool IsRewinding() const { return RewindLeft > 0.f; }
	float GetRewindCost() const { return RewindCost; }

protected:
	virtual void GatherLockCandidates(TArray<AActor*>& OutCandidates) const override;
	virtual void OnLockStarted(AActor* Target) override;
	virtual void OnLockReleased(AActor* Target) override;
	virtual void OnLockTick(AActor* Target, float Progress, float DeltaTime) override;

private:
	/** Time meter spent per rewind (0..1). */
	float RewindCost = .45f;
	float RewindSeconds = 3.f;
	float RewindLeft = 0.f;
	/** Countdown to the next tick sparkle on the frozen target (12 per lock). */
	float SparkleIn = 0.f;
};
