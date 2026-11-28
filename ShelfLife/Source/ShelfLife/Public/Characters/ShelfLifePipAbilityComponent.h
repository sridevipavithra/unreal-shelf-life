#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifePipAbilityComponent.generated.h"

class ACharacter;
class AShelfLifeGravityZone;
class AShelfLifeWindUpDecoy;
class UAnimMontage;
class UAnimSequence;
class UClass;

UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifePipAbilityComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UShelfLifePipAbilityComponent();
	virtual void BeginPlay() override;
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Multipliers on the sample's locomotion speeds (the shop is 4x scale; Pip is a small toy). */
	UPROPERTY(EditAnywhere, Category = "Pip") float SpeedScale = .7f;
	UPROPERTY(EditAnywhere, Category = "Pip") float JumpScale = .85f;
	UPROPERTY(EditAnywhere, Category = "Pip|Carry") float CarrySpeed = .75f;
	UPROPERTY(EditAnywhere, Category = "Pip|Carry") float CarryJump = .6f;
	UPROPERTY(EditAnywhere, Category = "Pip|Stomp") float StompRadius = 380.f;
	UPROPERTY(EditAnywhere, Category = "Pip|Dodge") float DodgeSpeed = 620.f;
	UPROPERTY(EditAnywhere, Category = "Pip|Dodge") float DodgeTime = .32f;
	UPROPERTY(EditAnywhere, Category = "Pip|Decoy") float DecoyCooldown = 8.f;
	UPROPERTY(EditAnywhere, Category = "Pip|Gravity") float GravityFlipDuration = .8f;
	UPROPERTY(EditAnywhere, Category = "Pip|Gravity") float GravityAirtime = .55f;

	// ---- actions
	bool TryCarryOrPlace();
	bool TryStomp();
	bool TryDodge();
	bool TryDecoy();
	bool IsCarrying() const { return Carried.IsValid(); }
	/** Set by the director while Pip's voice line plays (talk gestures when standing still). */
	bool bTalking = false;
	/** One-shot reaction clip on the toy mesh (bHappy: hop; else surprised jolt). */
	void React(bool bHappy);
	ACharacter* GetCarried() const { return Carried.Get(); }
	void DropCarried(bool bPlaceInFront);
	bool IsNearTock() const;
	/** Two players: Tock walks; Pip may pick him up only at the purple wall (it's for the wall walk). */
	bool CanPickUpHere() const;
	float GetDecoyCooldown() const { return FMath::Max(0.f, DecoyReadyAt - Clock); }
	bool IsGravityShifted() const { return bGravityActive; }
	/** Autopilot: overrides the W/S axis while wall-walking (0 = use the keys). */
	float ScriptedForward = 0.f;
	/** Walking up and over a crossing wall (a context traversal: always smooth, never stuck). */
	bool IsTraversing() const { return bTraverse; }
	/** At the purple wall with Tock aboard: E climbs it (never automatic). */
	bool CanCrossWall() const { return PendingCross.IsValid() && !bTraverse; }
	bool TryCrossWall();
	/** On the wall: let go (E / Space). */
	bool TryLetGoWall();
	bool IsBusy() const { return bStomping || DodgeLeft > 0; }

private:
	TWeakObjectPtr<ACharacter> Character;
	TWeakObjectPtr<ACharacter> Carried;
	TWeakObjectPtr<AShelfLifeWindUpDecoy> Decoy;
	float Clock = 0, DecoyReadyAt = 0, DodgeReadyAt = 0, StompReadyAt = 0, DodgeLeft = 0, GhostAt = 0;
	FVector DodgeDir = FVector::ForwardVector;
	bool bStomping = false;
	struct FScaled { float Last = -1.f; float Base = 0.f; };
	FScaled WalkSpeed, CrouchSpeed, JumpZ;
	bool bSneaking = false;
	float FootFix = 0;
	void GroundVisual(float Dt);
public:
	float GetFootGap() const { return LastFootGap; }
private:
	float LastFootGap = 0;
	/** Carrying Tock, Pip drops onto all fours: his toy mesh plays the quadruped clips instead of the retarget. */
	void UpdateCarryPose();
	bool bQuadPose = false, bWasQuadGrounded = false;
	float ReactLeft = 0;
	bool bReactHappy = false;
	/** Crouch-to-catch (pick up) / brace-and-push (put down) one-shots. */
	float CarryTransLeft = 0;
	bool bCarryReceive = false;
	UPROPERTY(Transient) TObjectPtr<class UAnimSequence> QuadClip;
	UPROPERTY(Transient) TObjectPtr<UClass> RetargetClass;
	float SoleDepth = -1.f;
	void ApplySpeedScale();
	void ApplyStomp(FVector At);
	UFUNCTION() void OnLanded(const FHitResult& Hit);

	// gravity zones (port of the Mechanics Lab wall-walk)
	TWeakObjectPtr<AShelfLifeGravityZone> ActiveZone;
	FVector OriginalGravity = FVector(0, 0, -1);
	bool bGravityActive = false, bGravityInputLocked = false;
	float ZoneCooldown = 0.f, NeedTockSaidAt = -100.f;
	bool bTraverse = false;
	float StepSoundClock = 0.f;
	bool bWasGrounded = true;
	TWeakObjectPtr<const class AShelfLifeGravityZone> PendingCross;
	bool bSavedOrient = false, bSavedDesired = false, bSavedYaw = false;
	void EnterWall(const class AShelfLifeGravityZone* Zone);
	float TravAge = 0.f;
	FVector TravStart = FVector::ZeroVector, TravWallLow = FVector::ZeroVector, TravWallHigh = FVector::ZeroVector,
		TravCap = FVector::ZeroVector, TravLand = FVector::ZeroVector, TravIn = FVector::ZeroVector;
	FQuat TravStartQ = FQuat::Identity;
	void StartTraverse(const class AShelfLifeGravityZone* Zone);
	void UpdateTraverse(float Dt);
	void LeaveWall(const FVector& At, bool bOntoTop);
	FQuat MeshRest = FQuat::Identity, GravityVisualStart = FQuat::Identity;
	FVector FlipAxis = FVector::RightVector;
	float FlipAngle = 0, GravityVisualAge = 99, FlipTime = .8f;
	TWeakObjectPtr<UAnimMontage> FlipMontage;
	void UpdateGravity(float Dt);
	void SetGravity(FVector Direction, bool bAnimate);
};
