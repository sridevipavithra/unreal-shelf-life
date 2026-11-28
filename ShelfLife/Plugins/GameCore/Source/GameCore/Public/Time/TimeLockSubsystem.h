#pragma once

#include "CoreMinimal.h"
#include "FX/MeshOverlay.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimeLockSubsystem.generated.h"

/**
 * Time Lock: freezes one actor in place for a while (CustomTimeDilation ~0, physics paused and restored with its
 * velocity) while the rest of the world keeps running. A frozen sensor keeps its state, so it "remembers".
 *
 * Abstract: a game derives from it (the engine creates only the concrete subclass) and overrides the hooks to add
 * its own rules (costs, unlocks), feedback and extra candidates.
 */
UCLASS(Abstract)
class GAMECORE_API UTimeLockSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UTimeLockSubsystem, STATGROUP_Tickables); }

	/**
	 * Best lockable target in view: within MaxLockDistance and inside a cone of LockConeDegrees (widened by the
	 * target's apparent size), preferring the most centred, then the nearest. Null when nothing qualifies.
	 */
	AActor* FindLockTarget(const FVector& ViewLocation, const FVector& ViewDirection, const AActor* Instigator) const;

	/** Freezes Target for LockDuration, replacing any current lock. False if Target is null. */
	bool LockActor(AActor* Target);

	/** Unfreezes the current target (if any). */
	void ReleaseLock();

	AActor* GetLocked() const { return Locked.Get(); }
	float GetLockRemaining() const { return Locked.IsValid() ? LockLeft : 0.f; }
	float GetLockDuration() const { return LockDuration; }

protected:
	/** Adds every candidate target. Default: actors implementing ITimeLockable plus actors tagged "TimeLockable". */
	virtual void GatherLockCandidates(TArray<AActor*>& OutCandidates) const;

	/** Called right after Target froze. */
	virtual void OnLockStarted(AActor* Target) {}

	/** Called right after Target unfroze (also when the lock times out). */
	virtual void OnLockReleased(AActor* Target) {}

	/** Called every frame while locked; Progress runs 0 -> 1 over the lock. */
	virtual void OnLockTick(AActor* Target, float Progress, float DeltaTime) {}

	/** World bounds of an actor; falls back to non-colliding components for actors with no collision. */
	static void GetVisualBounds(const AActor* Actor, FVector& OutOrigin, FVector& OutExtent);

	/** Seconds a lock lasts. */
	float LockDuration = 12.f;
	/** Furthest target distance (cm). */
	float MaxLockDistance = 4500.f;
	/** Base half-angle of the aim cone (degrees). */
	float LockConeDegrees = 18.f;

	/** Glow left on the frozen target (subclasses choose its colour in OnLockStarted). */
	FMeshOverlay LockGlow;

private:
	TWeakObjectPtr<AActor> Locked;
	float LockLeft = 0.f;
	float OriginalDilation = 1.f;
	bool bLockedPhysics = false;
	FVector SavedLinearVelocity = FVector::ZeroVector;
	FVector SavedAngularVelocity = FVector::ZeroVector;
};
