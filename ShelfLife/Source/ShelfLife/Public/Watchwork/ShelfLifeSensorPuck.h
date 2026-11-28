#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "ShelfLifeSensorPuck.generated.h"

class ACharacter;
class ARingPulseActor;
class UAlertBubbleComponent;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;
class UVisionConeComponent;

/**
 * Watchwork sensor puck (Docs/04): a small brass-and-porcelain floor unit - the shop's patrolling "guard".
 * Rolls a patrol loop on the navmesh, turns its periscope eye, rolls toward the last sound (decoys, stomps,
 * the tremor mat), pauses to scan, then goes back. Short sight cone on the floor; feeds the Watchwork's
 * shared suspicion. Rigid device: animated in code (no skeleton).
 */
UCLASS()
class SHELFLIFE_API AShelfLifeSensorPuck : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeSensorPuck();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, Category = "Puck") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Puck") TObjectPtr<UStaticMeshComponent> Eye;
	UPROPERTY(VisibleAnywhere, Category = "Puck") TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY(VisibleAnywhere, Category = "Puck") TObjectPtr<UVisionConeComponent> Cone;
	UPROPERTY(VisibleAnywhere, Category = "Puck") TObjectPtr<UAlertBubbleComponent> Alert;
	/** World-space patrol loop (set by the level script). */
	UPROPERTY(EditAnywhere, Category = "Puck") TArray<FVector> Patrol;
	UPROPERTY(EditAnywhere, Category = "Puck") float Speed = 75.f;
	UPROPERTY(EditAnywhere, Category = "Puck") float ChaseSpeed = 115.f;
	UPROPERTY(EditAnywhere, Category = "Puck") float ViewDistance = 825.f;   // playtest: 5.5 m +50%
	UPROPERTY(EditAnywhere, Category = "Puck") float ViewHalfAngle = 30.f;
	UPROPERTY(EditAnywhere, Category = "Puck") float HearingRange = 2200.f;
	/** Footsteps closer than this (not sneaking) make it turn and come to look. */
	UPROPERTY(EditAnywhere, Category = "Puck") float FootstepHearing = 250.f;   // playtest: 4 m caught them too easily
	float HeardAt = -10.f;
	/** Sounds further than this from its post (or behind a wall) don't draw it away. */
	UPROPERTY(EditAnywhere, Category = "Puck") float LeashRadius = 900.f;
	/** Sleeps on its charging dock (eye dark, blind) until the director wakes it - its wake-up is its introduction. */
	UPROPERTY(EditAnywhere, Category = "Puck") bool bStartAsleep = false;
	/** Parks at its spot facing its start yaw and watches (no patrol): too sharp to sneak past - freeze it. */
	UPROPERTY(EditAnywhere, Category = "Puck") bool bSentry = false;
	/** Sleeps beside a tremor mat: running on the mat wakes it (it rushes the noise); it dozes off again back home. */
	UPROPERTY(EditAnywhere, Category = "Puck") bool bWakeOnMat = false;
	EShelfLifeDeviceState GetState() const { return State; }
	bool CanSee(const ACharacter* Toy) const;
	bool IsAsleep() const { return bAsleep; }
	void Wake();
	/** Turn (body and eye) to look straight at a point - for its introduction shot. */
	void FaceToward(const FVector& At);
	/** Retry: back to its post, calm (the mat sleeper nods off again). */
	void ResetToPost();
private:
	bool bAsleep = false;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> RollLoop;
	FVector Home = FVector::ZeroVector;
	float HomeYaw = 0;
	EShelfLifeDeviceState State = EShelfLifeDeviceState::Scanning;
	TArray<FVector> Path;
	int32 PathIndex = 0, PatrolIndex = 0;
	FVector Target = FVector::ZeroVector;
	double LastClueTime = -100;
	bool bDirect = false;
	float StuckClock = 0, SteerBias = 0;
	FVector StuckFrom = FVector::ZeroVector;
	float StateAge = 0, EyeYaw = 0, Clock = 0, Bob = 0;
	TWeakObjectPtr<ARingPulseActor> GazeSpot;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LensGlow;
	void SetState(EShelfLifeDeviceState NewState);
	void GoTo(FVector Where);
	bool Advance(float Dt, float MoveSpeed);
	FVector EyeDirection() const;
};
