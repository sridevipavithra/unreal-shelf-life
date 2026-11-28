#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "ShelfLifeLenslingCamera.generated.h"

class ACharacter;
class ARingPulseActor;
class UAlertBubbleComponent;
class UAudioComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UVisionConeComponent;

/**
 * Lensling camera (Docs/03-04). Sweeps west<->east with a pause at each end, sees toys in a cone with line
 * of sight, raises suspicion faster for movement, turns to investigate clues, and returns a fully suspected
 * toy to a safe display. Tells: iris colour (mint -> amber -> berry), beam light, head pause before lock.
 * Tock can chain-hold the housing; time lock freezes it (it keeps its memory).
 */
UCLASS()
class SHELFLIFE_API AShelfLifeLenslingCamera : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeLenslingCamera();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "Lensling") TObjectPtr<USceneComponent> HeadPivot;
	UPROPERTY(VisibleAnywhere, Category = "Lensling") TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere, Category = "Lensling") TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY(VisibleAnywhere, Category = "Lensling") TObjectPtr<UVisionConeComponent> Cone;
	UPROPERTY(VisibleAnywhere, Category = "Lensling") TObjectPtr<UAlertBubbleComponent> Alert;

	UPROPERTY(EditAnywhere, Category = "Lensling") float SweepDegrees = 40.f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float SweepPeriod = 8.f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float EndHold = .3f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float PitchDown = 28.f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float ViewDistance = 2600.f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float ViewHalfAngle = 24.f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float StillRate = .05f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float MoveRate = .5f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float DecayRate = .3f;
	UPROPERTY(EditAnywhere, Category = "Lensling") float HoldBreakSeconds = 4.f;

	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	virtual void ReleaseInteract(ACharacter* User) override;
	virtual bool IsHeldBy(const ACharacter* User) const override { return Holder.Get() == User; }

	EShelfLifeDeviceState GetState() const { return State; }
	/** True if the toy is in the cone with line of sight right now. */
	bool CanSee(const ACharacter* Toy) const;
	FVector GetLookDirection() const;
	/** Retry: calm again, sweeping. */
	void ResetAlert() { SetState(EShelfLifeDeviceState::Scanning); }
	/** It runs on the grandfather clock's tick: while the pendulum is stopped it dozes (eye shut, no light, blind). */
	bool IsDozing() const { return Doze > .5f; }
	float GetDoze() const { return Doze; }

private:
	EShelfLifeDeviceState State = EShelfLifeDeviceState::Scanning;
	TWeakObjectPtr<ARingPulseActor> GazeSpot;
	float Clock = 0, StateAge = 0, Yaw = 0, TargetYaw = 0;
	FVector InvestigateAt = FVector::ZeroVector;
	TWeakObjectPtr<ACharacter> Holder;
	float HeldFor = 0, Doze = 0;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> ScanLoop;
public:
	/** Remaining share of a chain hold (1 -> 0), or -1 when nobody holds it. */
	float GetHoldFraction() const;
private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> IrisGlow;
	void SetState(EShelfLifeDeviceState NewState);
	float SweepYaw() const;
	float YawToward(FVector Point) const;
};
