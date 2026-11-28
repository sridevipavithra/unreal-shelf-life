#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShelfLifeTockCharacter.generated.h"

class AShelfLifeInteractable;
class UAnimSequence;
class UAudioComponent;
class UCableComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UShelfLifeInteractorComponent;
class USpringArmComponent;

UCLASS()
class SHELFLIFE_API AShelfLifeTockCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AShelfLifeTockCharacter(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanJumpInternal_Implementation() const override { return !IsCarried() && Super::CanJumpInternal_Implementation(); }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tock") TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tock") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tock") TObjectPtr<UShelfLifeInteractorComponent> Interactor;
	/** Tock's chain: a verlet-simulated glowing rope (the GameMechanics grapple look) from his hand to the target. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tock") TObjectPtr<UCableComponent> ChainCable;
	/** Tock rides on Pip's cap at this fraction of his size, so he doesn't fill Pip's camera. */
	UPROPERTY(EditAnywhere, Category = "Tock") float RideScale = .72f;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> IdleAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> ShuffleAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> CarriedAnim;
	/** Riding on Pip's back (holding on, bobbing with his trot); CarriedAnim is used while aiming the chain. */
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> RideAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> TalkAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> HappyAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> SurprisedAnim;
	/** Getting on / off Pip's cap (the hop arc itself is procedural; these clips pose the body through it). */
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> HopOnAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") TSoftObjectPtr<UAnimSequence> HopOffAnim;
	UPROPERTY(EditAnywhere, Category = "Tock") float HopOnSeconds = .5f;
	/** Pip's mushroom cap bounces him straight up and back onto it (he stays carried - no hop-off / hop-on). */
	void StartCapJump(float Apex);
	bool IsCapJumping() const { return CapJumpAge >= 0.f; }
	float GetCapJumpOffset() const { return CapJumpOffset; }
	float CapJumpAge = -1.f, CapJumpTime = .8f, CapJumpApex = 90.f, CapJumpOffset = 0.f;
	UPROPERTY(EditAnywhere, Category = "Tock") float HopOffSeconds = .45f;
	/** Set by the director while Tock's voice line plays. */
	bool bTalking = false;
	void React(bool bHappy) { ReactLeft = .85f; bReactHappy = bHappy; Playing = nullptr; }

	void Move(FVector2D Input);
	void Look(FVector2D Input);
	void ToggleBrace();
	bool IsBraced() const { return bBraced; }
	void SetCarried(ACharacter* By);
	bool IsCarried() const { return CarriedBy.IsValid(); }
	/** Put down: hop off the cap in an arc to Spot (collision / movement come back on landing). */
	void HopOffTo(const FVector& Spot, const FRotator& Facing);
	bool IsHopping() const { return HopMode != 0; }

private:
	uint8 HopMode = 0;   // 0 none, 1 getting on, 2 getting off
	float RideCam = 0.f;
	bool bChainPullPlayed = false;
	float WobbleSoundAt = 0.f;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> WobbleLoop;
	float HopAge = 0;
	FVector HopFrom = FVector::ZeroVector, HopTo = FVector::ZeroVector;
	FRotator HopFacing = FRotator::ZeroRotator;
	void UpdateHop(float Dt);
	TWeakObjectPtr<ACharacter> CarriedBy;
	bool bBraced = false;
	float Wobble = 0, ChainOut = 0, GroundFix = 0, ReactLeft = 0;
	FVector RestScale = FVector::ZeroVector;
	bool bReactHappy = false;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RopeGlow;
	TWeakObjectPtr<AShelfLifeInteractable> ChainTarget;
	UPROPERTY() TObjectPtr<UAnimSequence> Playing;
	void UpdateAnimation();
	void UpdateChain(float Dt);
};
