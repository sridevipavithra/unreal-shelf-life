#include "Characters/ShelfLifePipAbilityComponent.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/RetargetPoseAnimInstance.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "AnimationRuntime.h"
#include "Assets/SoundLibrary.h"
#include "CableComponent.h"
#include "Camera/CameraComponent.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Characters/ShelfLifeWindUpDecoy.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FX/AfterimageActor.h"
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsSubsystem.h"
#include "FX/ShelfLifeFX.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Puzzle/ShelfLifeGravityZone.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

UShelfLifePipAbilityComponent::UShelfLifePipAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UShelfLifePipAbilityComponent::BeginPlay()
{
	Super::BeginPlay();
	Character = Cast<ACharacter>(GetOwner());
	if (!Character.IsValid()) return;
	Character->LandedDelegate.AddUniqueDynamic(this, &UShelfLifePipAbilityComponent::OnLanded);
	MeshRest = Character->GetMesh()->GetRelativeRotation().Quaternion();
	// Scale speeds after the sample writes them (its pre-CMC component) and before movement runs.
	TArray<UActorComponent*> Components;
	Character->GetComponents(Components);
	for (UActorComponent* C : Components)
	{
		if (C->GetClass()->GetName().Contains(TEXT("PreCMCTick"))) AddTickPrerequisiteComponent(C);
	}
	// Movement must use the walk / sneak speed we write, so it ticks after us (playtest: "sneak doesn't work at all").
	// The sample's Blueprint also rewrites MaxWalkSpeed on its actor tick; ApplySpeedScale detects those fresh values
	// each frame instead of ticking after the actor, which would form a cycle (actor -> movement -> us -> actor)
	// that the engine rejects with a warning every frame.
	Character->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
}

void UShelfLifePipAbilityComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Character.IsValid())
	{
		Character->LandedDelegate.RemoveDynamic(this, &UShelfLifePipAbilityComponent::OnLanded);
		if (bGravityActive) SetGravity(OriginalGravity, false);
	}
	DropCarried(false);
	Super::EndPlay(Reason);
}

void UShelfLifePipAbilityComponent::ApplySpeedScale()
{
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	auto Scale = [](float& Field, FScaled& S, float K)
	{
		if (!FMath::IsNearlyEqual(Field, S.Last, .01f)) S.Base = Field;   // the sample wrote a fresh value
		Field = S.Base * K;
		S.Last = Field;
	};
	const float K = SpeedScale * (IsCarrying() ? CarrySpeed : 1.f);
	Scale(Move->MaxWalkSpeed, WalkSpeed, K);
	// Pip walks at Tock's pace (both 1.12 m/s); holding Shift sneaks at half speed (the tremor mat needs it).
	{
		const APlayerController* SPC = Cast<APlayerController>(Character->GetController());
		const bool bSneak = SPC && (SPC->IsInputKeyDown(EKeys::SpaceBar) || SPC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right));
		Move->MaxWalkSpeed = bSneak || AShelfLifeTremorMat::IsOnAnyMat(Character.Get()) ? 28.f : 112.f;   // sneak / on the mat: a quarter speed
		WalkSpeed.Last = Move->MaxWalkSpeed;
		// The template binds Shift to sprint, so a speed cap alone still looked and felt like sprinting (playtest:
		// "Shift to sneak doesn't work"). Sneaking crouches Pip - a real sneak pose - at the same 0.56 m/s.
		// (Crouching flickered on/off - the shrinking capsule left the ground for a frame - so sneak is just the slow
		// walk now that the sample's Shift-sprint is gone.)
		bSneaking = bSneak;
		// Belt and braces: whatever else writes the speed, a sneaking Pip never moves faster than the sneak pace.
		if ((bSneak || AShelfLifeTremorMat::IsOnAnyMat(Character.Get())) && Move->IsMovingOnGround() && Move->Velocity.Size2D() > 30.f)
		{
			const float Z = Move->Velocity.Z;
			Move->Velocity = Move->Velocity.GetClampedToMaxSize2D(28.f);
			Move->Velocity.Z = Z;
		}
	}
	Scale(Move->MaxWalkSpeedCrouched, CrouchSpeed, K);

	Scale(Move->JumpZVelocity, JumpZ, JumpScale * (IsCarrying() ? CarryJump : 1.f));
}

bool UShelfLifePipAbilityComponent::IsNearTock() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const ACharacter* Tock = W ? W->Tock.Get() : nullptr;
	if (!Tock || !Character.IsValid() || W->IsCarried(Tock)) return false;
	const FVector D = Tock->GetActorLocation() - Character->GetActorLocation();
	return D.Size2D() < 130.f && FMath::Abs(D.Z) < 110.f;
}

bool UShelfLifePipAbilityComponent::CanPickUpHere() const
{
	return true;   // playtest: Tock may hop onto Pip anywhere
}

bool UShelfLifePipAbilityComponent::TryCarryOrPlace()
{
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W || !Character.IsValid()) return false;
	if (IsCarrying())
	{
		DropCarried(true);
		W->AddMeter(.05f, TEXT("placed Tock"));
		return true;
	}
	AShelfLifeTockCharacter* Tock = Cast<AShelfLifeTockCharacter>(W->Tock.Get());
	if (!Tock || !IsNearTock() || bGravityActive) return false;
	if (!CanPickUpHere())
	{
		W->Message(LOCTEXT("WalkTock", "Tock walks on his own - carry him only up the purple wall."), ShelfLifeColors::Plum, 2.5f);
		return false;
	}
	Tock->SetCarried(Character.Get());
	Carried = Tock;
	USoundLibrary::PlayAt(this, TEXT("SFX_Carry_Pickup"), Character->GetActorLocation(), .55f);
	CarryTransLeft = .5f;      // Pip crouches to catch him
	bCarryReceive = true;
	QuadClip = nullptr;
	W->AddMeter(.08f, TEXT("picked up Tock"));
	FShelfLifeFX::Sparkle(this, Tock->GetActorLocation(), ShelfLifeColors::Mint, 16, 25);
	W->Message(LOCTEXT("Carry", "Pip carries Tock - slower, but Tock can still aim his chain from up here."), ShelfLifeColors::Mint, 3.f);
	return true;
}

void UShelfLifePipAbilityComponent::DropCarried(bool bPlaceInFront)
{
	AShelfLifeTockCharacter* Tock = Cast<AShelfLifeTockCharacter>(Carried.Get());
	Carried.Reset();
	if (!Tock) return;
	Tock->SetCarried(nullptr);
	if (bPlaceInFront && Character.IsValid())
	{
		FVector Spot = Character->GetActorLocation() + Character->GetActorForwardVector() * 80.f;
		FHitResult Floor;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(PlaceTock), false, Character.Get());
		Params.AddIgnoredActor(Tock);
		if (GetWorld()->LineTraceSingleByChannel(Floor, Spot + FVector(0, 0, 80), Spot - FVector(0, 0, 400), ECC_Visibility, Params))
		{
			Spot = Floor.ImpactPoint + FVector(0, 0, Tock->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2);
		}
		FRotator Facing(0, Character->GetActorRotation().Yaw, 0);
		GetWorld()->FindTeleportSpot(Tock, Spot, Facing);
		Tock->HopOffTo(Spot, Facing);   // he jumps down in an arc; dust when he lands
		USoundLibrary::PlayAt(this, TEXT("SFX_Tock_Hop"), Spot, .6f, 1.05f);
		CarryTransLeft = .45f;          // Pip braces and gives him a push
		bCarryReceive = false;
		QuadClip = nullptr;
	}
}

bool UShelfLifePipAbilityComponent::TryStomp()
{
	if (!Character.IsValid() || bStomping || Clock < StompReadyAt || bGravityActive || !Character->GetCharacterMovement()->IsFalling()) return false;
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StompHeight), false, GetOwner());
	if (!GetWorld()->LineTraceSingleByChannel(Ground, Character->GetActorLocation(), Character->GetActorLocation() - FVector(0, 0, 5000), ECC_Visibility, Params)) return false;
	if (Ground.Distance < Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 40) return false;
	bStomping = true;
	Character->GetCharacterMovement()->Velocity = FVector(0, 0, -1700);
	ARingPulseActor::Spawn(this, Ground.ImpactPoint, Ground.ImpactNormal, StompRadius * .85f, StompRadius, .35f, ShelfLifeColors::Gold, 4, .03f, .05f);
	if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->KickFOV(6, .35f);
	return true;
}

void UShelfLifePipAbilityComponent::OnLanded(const FHitResult& Hit)
{
	if (FlipMontage.IsValid() && Character.IsValid())
	{
		if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance()) Anim->Montage_Stop(.15f, FlipMontage.Get());
		FlipMontage.Reset();
	}
	if (bStomping)
	{
		bStomping = false;
		StompReadyAt = Clock + 1.2f;
		ApplyStomp(Hit.ImpactPoint);
		return;
	}
	if (bGravityActive && GravityVisualAge < FlipTime + .6f)
	{
		ARingPulseActor::Spawn(this, Hit.ImpactPoint, Hit.ImpactNormal, 10, 140, .5f, ShelfLifeColors::Plum, 8, .06f, .12f);
		FShelfLifeFX::Sparkle(this, Hit.ImpactPoint + Hit.ImpactNormal * 10, ShelfLifeColors::Fairy, 20, 30);
		if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->Shake(2, .15f);
		return;
	}
	// A heavy landing makes a little dust and wakes nearby tremor mats.
	if (Character.IsValid() && Character->GetVelocity().Z < -700.f)
	{
		FShelfLifeFX::Dust(this, Hit.ImpactPoint, 70, 8);
		for (TActorIterator<AShelfLifeTremorMat> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), Hit.ImpactPoint) < 500.f) It->AddVibration(.5f);
		}
	}
}

void UShelfLifePipAbilityComponent::ApplyStomp(FVector At)
{
	FShelfLifeFX::Stomp(this, At, StompRadius);
	TArray<FOverlapResult> Hits;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	GetWorld()->OverlapMultiByObjectType(Hits, At, FQuat::Identity, Objects, FCollisionShape::MakeSphere(StompRadius));
	for (const FOverlapResult& O : Hits)
	{
		UPrimitiveComponent* Body = O.GetComponent();
		if (Body && Body->IsSimulatingPhysics())
		{
			const FVector Off = Body->GetComponentLocation() - At;
			Body->AddImpulse((Off.GetSafeNormal() + FVector(0, 0, .6f)) * 700.f, NAME_None, true);
		}
	}
	for (TActorIterator<AShelfLifeTremorMat> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), At) < StompRadius * 2.f) It->AddVibration(1.5f);
	}
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->ReportStimulus(EShelfLifeStimulus::Vibration, At, .6f, TEXT("stomp"));
	USoundLibrary::PlayAt(this, TEXT("SFX_Stomp"), At, .8f);
	URetargetedVisualLibrary::PlayDriverClip(Character.Get(), TEXT("M_Neutral_Jump_F_Land_Stand_Heavy_Lfoot"), 1.1f);
}

bool UShelfLifePipAbilityComponent::TryDodge()
{
	if (!Character.IsValid() || IsBusy() || IsCarrying() || bGravityActive || Clock < DodgeReadyAt) return false;
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	if (!Move->IsMovingOnGround()) return false;
	FVector In = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (In.IsNearlyZero()) In = Character->GetActorForwardVector().GetSafeNormal2D();
	DodgeDir = In;
	DodgeLeft = DodgeTime;
	USoundLibrary::PlayAt(this, TEXT("SFX_Dodge"), Character->GetActorLocation(), .5f);
	DodgeReadyAt = Clock + .75f;
	// Pick the closest of the 8 directional dodge clips (copied from GameMechanics).
	const FVector Local = Character->GetActorTransform().InverseTransformVectorNoScale(DodgeDir);
	const float Ang = FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
	static const TCHAR* Dirs[] = { TEXT("F"), TEXT("FR"), TEXT("R"), TEXT("BR"), TEXT("B"), TEXT("BL"), TEXT("L"), TEXT("FL") };
	const int32 Index = (FMath::RoundToInt(Ang / 45.f) + 8) % 8;
	URetargetedVisualLibrary::PlayDriverClip(Character.Get(), *FString::Printf(TEXT("A_Dodge_%s"), Dirs[Index]), 1.25f);
	FShelfLifeFX::Dust(this, Character->GetActorLocation() - FVector(0, 0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), 50, 8);
	if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->KickFOV(4, .3f);
	return true;
}

bool UShelfLifePipAbilityComponent::TryDecoy()
{
	if (!Character.IsValid() || Clock < DecoyReadyAt || bGravityActive) return false;
	const FVector Fwd = Character->GetActorForwardVector().GetSafeNormal2D();
	const FVector Feet = Character->GetActorLocation() - FVector(0, 0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FActorSpawnParameters Spawn;
	Spawn.Owner = Character.Get();
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* Mouse = GetWorld()->SpawnActor<AShelfLifeWindUpDecoy>(Feet + Fwd * 50.f + FVector(0, 0, 2), Fwd.Rotation(), Spawn);
	if (!Mouse) return false;
	Mouse->Launch(Fwd, 520.f);
	Decoy = Mouse;
	DecoyReadyAt = Clock + DecoyCooldown;
	FShelfLifeFX::Sparkle(this, Mouse->GetActorLocation() + FVector(0, 0, 15), ShelfLifeColors::Gold, 20, 15);
	ARingPulseActor::Spawn(this, Feet, FVector::UpVector, 10, 120, .4f, ShelfLifeColors::Mint, 8, .06f, .1f);
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("Decoy", "Pip winds up a tin mouse - tick, tick, tick..."), ShelfLifeColors::Mint, 2.5f);
	return true;
}

void UShelfLifePipAbilityComponent::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	if (!Character.IsValid()) return;
	Clock += Dt;
	ApplySpeedScale();
	UpdateGravity(Dt);
	GroundVisual(Dt);
	if (Carried.IsValid() && Carried->GetAttachParentActor() != Character.Get()) Carried.Reset();
	UpdateCarryPose();

	if (DodgeLeft > 0)
	{
		DodgeLeft -= Dt;
		UCharacterMovementComponent* Move = Character->GetCharacterMovement();
		const float K = FMath::Clamp(DodgeLeft / DodgeTime, 0.f, 1.f);
		const FVector V = DodgeDir * DodgeSpeed * (.45f + .55f * K);
		Move->Velocity = FVector(V.X, V.Y, Move->Velocity.Z);
		GhostAt -= Dt;
		if (GhostAt <= 0)
		{
			GhostAt = .06f;
			AAfterimageActor::Spawn(this, URetargetedVisualLibrary::GetVisual(Character.Get()), ShelfLifeColors::Fairy, .35f, 3.f);
			FShelfLifeFX::Sparkle(this, Character->GetActorLocation(), ShelfLifeColors::Gold, 4, 15);
		}
		if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->RequestSpeed(.25f);
	}
	if (bStomping)
	{
		if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->RequestSpeed(.6f);
		FParticleBurstParams Trail;
		Trail.Shape = EParticleShape::Streak;
		Trail.Count = 2;
		Trail.Direction = FVector::UpVector;
		Trail.Spread = 15;
		Trail.Speed = FVector2D(100, 250);
		Trail.Life = FVector2D(.15f, .3f);
		Trail.Size = FVector2D(2.5f, 4.f);
		Trail.Stretch = .02f;
		AParticleBurstActor::Burst(this, Character->GetActorLocation(), Trail);
	}

	// Gravity flip: the body turns over during the jump onto the new floor (ported).
	if (GravityVisualAge < FlipTime)
	{
		GravityVisualAge += Dt * (Character->GetCharacterMovement()->IsMovingOnGround() ? 3.f : 1.f);
		const float T = FMath::Clamp(GravityVisualAge / FlipTime, 0.f, 1.f);
		const float Ease = T * T * (3 - 2 * T);
		Character->GetMesh()->SetRelativeRotation(T >= 1 ? MeshRest : FQuat(FlipAxis, FlipAngle * Ease) * GravityVisualStart);
	}
}

void UShelfLifePipAbilityComponent::React(bool bHappy)
{
	ReactLeft = .85f;
	bReactHappy = bHappy;
	QuadClip = nullptr;
}

void UShelfLifePipAbilityComponent::UpdateCarryPose()
{
	// The toy mesh normally follows the retargeted locomotion. Authored clips take over for: carrying Tock
	// (squash idle / waddle), reactions, and talk gestures while standing still.
	USkeletalMeshComponent* Visual = URetargetedVisualLibrary::GetVisual(Character.Get());
	if (!Visual || Visual == Character->GetMesh()) return;
	const float Dt = GetWorld()->GetDeltaSeconds();
	ReactLeft = FMath::Max(0.f, ReactLeft - Dt);
	CarryTransLeft = FMath::Max(0.f, CarryTransLeft - Dt);
	// Speed in the plane of whatever Pip stands on (walking up a wall is still walking - it used to play the idle).
	const float Speed = bTraverse ? 140.f : FVector::VectorPlaneProject(Character->GetVelocity(), Character->GetCharacterMovement()->GetGravityDirection()).Size();
	const bool bGround = Character->GetCharacterMovement()->IsMovingOnGround() || bTraverse;
	// Footsteps (the clip is a 4-step patter): paced by ground speed. Jump: leaving the ground going up.
	if (bGround && Speed > 30.f)
	{
		StepSoundClock -= Dt * Speed / 140.f;
		if (StepSoundClock <= 0.f) { StepSoundClock = 2.f; USoundLibrary::PlayAt(this, TEXT("SFX_Footstep_Pip"), Character->GetActorLocation(), .22f, FMath::FRandRange(.95f, 1.1f)); }
	}
	else StepSoundClock = FMath::Min(StepSoundClock, .2f);
	const FVector UpNow = -Character->GetCharacterMovement()->GetGravityDirection();
	if (bWasGrounded && !bGround && FVector::DotProduct(Character->GetVelocity(), UpNow) > 150.f) USoundLibrary::PlayAt(this, TEXT("SFX_Jump"), Character->GetActorLocation(), .4f);
	bWasGrounded = bGround;
	const TCHAR* Want = nullptr;
	bool bLoop = true;
	if (CarryTransLeft > 0 && bGround) { Want = bCarryReceive ? TEXT("A_Pip_CarryReceive") : TEXT("A_Pip_CarryRelease"); bLoop = false; }
	else if (IsCarrying()) Want = Speed > 15.f ? TEXT("A_Pip_CarryRun") : TEXT("A_Pip_CarryIdle");
	else if (ReactLeft > 0 && bGround) { Want = bReactHappy ? TEXT("A_Pip_React_Happy") : TEXT("A_Pip_React_Surprised"); bLoop = false; }
	else if (bTalking && bGround && Speed < 10.f) Want = TEXT("A_Pip_Talk");
	// The mushroom's stubby legs don't suit the retargeted mannequin locomotion: his own idle / waddle clips
	// play instead, the waddle speeding up with his ground speed.
	else Want = bGround && Speed > 15.f ? TEXT("A_Pip_Walk") : TEXT("A_Pip_Idle");
	const bool bOverride = Want != nullptr;
	if (bOverride != bQuadPose)
	{
		if (IsCarrying() != (bQuadPose && QuadClip && QuadClip->GetName().Contains(TEXT("Carry"))))
		{
			FShelfLifeFX::Dust(this, Character->GetActorLocation() - FVector(0, 0, Character->GetSimpleCollisionHalfHeight()), 35.f, 10);
		}
		bQuadPose = bOverride;
		if (bOverride)
		{
			RetargetClass = Visual->GetAnimClass();
			Visual->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		}
		else
		{
			Visual->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			Visual->SetAnimInstanceClass(RetargetClass ? RetargetClass.Get() : URetargetPoseAnimInstance::StaticClass());
		}
		QuadClip = nullptr;
	}
	if (!bOverride) return;
	const FString Path = FString::Printf(TEXT("/Game/Art/Characters/Pip/%s.%s"), Want, Want);
	UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Clip && Clip != QuadClip)
	{
		QuadClip = Clip;
		Visual->PlayAnimation(Clip, bLoop);
	}
	// Waddle cadence follows the actual ground speed.
	const bool bStride = Speed > 15.f && (IsCarrying() || FCString::Strcmp(Want, TEXT("A_Pip_Walk")) == 0);
	Visual->SetPlayRate(bStride ? FMath::Clamp(Speed / 70.f, .7f, 3.f) : 1.f);
}

void UShelfLifePipAbilityComponent::GroundVisual(float Dt)
{
	// The retargeted toy's feet are measured each frame and the visual is nudged so the lowest paw
	// rests on the floor (stubby legs vs. the mannequin's long ones leave them hovering otherwise).
	USkeletalMeshComponent* Visual = URetargetedVisualLibrary::GetVisual(Character.Get());
	if (!Visual || Visual == Character->GetMesh() || bGravityActive || bTraverse) return;
	if (!Character->GetCharacterMovement()->IsMovingOnGround()) return;
	FHitResult Floor;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PipGround), false, Character.Get());
	const FVector L = Character->GetActorLocation();
	if (!GetWorld()->LineTraceSingleByChannel(Floor, L, L - FVector(0, 0, 300.f), ECC_Visibility, Params)) return;
	float Lowest = TNumericLimits<float>::Max();
	for (const TCHAR* Bone : { TEXT("foot_l"), TEXT("foot_r"), TEXT("ball_l"), TEXT("ball_r") })
	{
		if (Visual->GetBoneIndex(Bone) != INDEX_NONE) Lowest = FMath::Min(Lowest, Visual->GetBoneLocation(Bone).Z);
	}
	if (Lowest == TNumericLimits<float>::Max()) return;
	// How far the paw sole sits below the lowest foot bone, measured once from the mesh's reference pose
	// (lowest vertex of the imported bounds vs. the lowest foot bone) instead of a guessed constant.
	if (SoleDepth < 0.f)
	{
		SoleDepth = 0.f;
		if (const USkeletalMesh* Asset = Visual->GetSkeletalMeshAsset())
		{
			const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
			float BoneZ = TNumericLimits<float>::Max();
			for (const TCHAR* Bone : { TEXT("foot_l"), TEXT("foot_r"), TEXT("ball_l"), TEXT("ball_r") })
			{
				const int32 Index = Ref.FindBoneIndex(Bone);
				if (Index != INDEX_NONE) BoneZ = FMath::Min(BoneZ, FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, Index).GetLocation().Z);
			}
			const FBoxSphereBounds B = Asset->GetImportedBounds();
			if (BoneZ < TNumericLimits<float>::Max()) SoleDepth = FMath::Clamp(BoneZ - (B.Origin.Z - B.BoxExtent.Z), 0.f, 20.f);
		}
	}
	const float Sole = SoleDepth * Visual->GetComponentScale().Z;
	// Authored clips (carry, talk, reactions) keep the feet at the mesh origin: ground the origin itself, and
	// snap when switching to/from them (the retargeted pose needs a different offset).
	LastFootGap = bQuadPose ? Visual->GetComponentLocation().Z - Floor.ImpactPoint.Z : Lowest - Sole - Floor.ImpactPoint.Z;
	const float ParentScale = FMath::Max(.01f, Character->GetMesh()->GetComponentScale().Z);
	const bool bSnap = bQuadPose != bWasQuadGrounded;
	bWasQuadGrounded = bQuadPose;
	FootFix = FMath::Clamp(FootFix - LastFootGap / ParentScale * (bSnap ? 1.f : FMath::Min(1.f, Dt * 12.f)), -400.f, 400.f);
	Visual->SetRelativeLocation(FVector(0, 0, FootFix));
}

void UShelfLifePipAbilityComponent::StartTraverse(const AShelfLifeGravityZone* Zone)
{
	// The purple wall: Pip turns onto it, walks up, steps over the cap and hops down the far side - scripted, so the
	// camera, facing and footing are always right (free gravity-walking floated, spun and stalled in playtests).
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector In = Zone->GravityDirection.GetSafeNormal();   // into the wall
	const FVector Away = -In;
	const float HalfH = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float R = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector L = Character->GetActorLocation();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(TraverseWall), false, Character.Get());
	for (TActorIterator<AShelfLifeTockCharacter> It(GetWorld()); It; ++It) Q.AddIgnoredActor(*It);
	FHitResult Face;
	const FVector FacePt = GetWorld()->LineTraceSingleByChannel(Face, L, L + In * 400.f, ECC_Visibility, Q) ? Face.ImpactPoint : L + In * 60.f;
	const float FloorZ = L.Z - HalfH;
	const float TopZ = Zone->GetTopZ();
	auto OnWall = [&](float Z) { return FVector(FacePt.X, FacePt.Y, Z) + Away * (HalfH + 2.f); };
	TravIn = In;
	TravStart = L;
	TravStartQ = Character->GetActorQuat();
	TravWallLow = OnWall(FloorZ + R + 25.f);
	TravWallHigh = OnWall(TopZ - R - 5.f);
	TravCap = FVector(FacePt.X, FacePt.Y, TopZ + HalfH + 4.f) + In * 15.f;   // centre of the 30 cm divider / 80 cm cap
	FVector Land = FacePt + In * 150.f;
	FHitResult Floor;
	if (GetWorld()->LineTraceSingleByChannel(Floor, Land + FVector(0, 0, 300.f), Land - FVector(0, 0, 2000.f), ECC_Visibility, Q)) Land.Z = Floor.ImpactPoint.Z;
	else Land.Z = FloorZ;
	TravLand = Land + FVector(0, 0, HalfH + 2.f);
	bTraverse = true;
	TravAge = 0.f;
	Move->StopMovementImmediately();
	Move->DisableMovement();
	Character->SetActorEnableCollision(false);
	if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetControlRotation(FRotator(12.f, In.Rotation().Yaw, 0));
	}
	FShelfLifeFX::Sparkle(this, L, ShelfLifeColors::Plum, 24, 40);
	if (auto* FX = UScreenEffectsSubsystem::Get(this)) { FX->PulseGravity(1.f); FX->Flash(ShelfLifeColors::Plum, .06f); }
}

void UShelfLifePipAbilityComponent::UpdateTraverse(float Dt)
{
	TravAge += Dt;
	const FVector Away = -TravIn;
	const FQuat WallQ = FRotationMatrix::MakeFromXZ(FVector::UpVector, Away).ToQuat();   // feet on the wall, facing up it
	const FQuat UpQ = FRotationMatrix::MakeFromXZ(TravIn, FVector::UpVector).ToQuat();     // upright, facing across
	auto Ease = [](float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3 - 2 * T); };
	const float A = .3f, B = A + 1.5f, C = B + .45f, D = C + .55f;   // onto the wall, climb, over the cap, hop down
	FVector At;
	FQuat Rot;
	float Look;
	if (TravAge < A)
	{
		const float T = Ease(TravAge / A);
		At = FMath::Lerp(TravStart, TravWallLow, T);
		Rot = FQuat::Slerp(TravStartQ, WallQ, T);
		Look = 12.f;
	}
	else if (TravAge < B)
	{
		const float T = (TravAge - A) / (B - A);
		At = FMath::Lerp(TravWallLow, TravWallHigh, T);
		Rot = WallQ;
		Look = FMath::Lerp(12.f, 20.f, T);
	}
	else if (TravAge < C)
	{
		const float T = Ease((TravAge - B) / (C - B));
		At = FMath::Lerp(TravWallHigh, TravCap, T) + FVector(0, 0, 25.f * FMath::Sin(PI * T));
		Rot = FQuat::Slerp(WallQ, UpQ, T);
		Look = FMath::Lerp(20.f, -25.f, T);
	}
	else
	{
		const float T = FMath::Clamp((TravAge - C) / (D - C), 0.f, 1.f);
		At = FMath::Lerp(TravCap, TravLand, T) + FVector(0, 0, 45.f * FMath::Sin(PI * T));
		Rot = UpQ;
		Look = -25.f;
	}
	Character->SetActorLocationAndRotation(At, Rot, false, nullptr, ETeleportType::TeleportPhysics);
	APlayerController* PC = Cast<APlayerController>(Character->GetController());
	if (PC) PC->SetControlRotation(FRotator(Look, TravIn.Rotation().Yaw, 0));
	if (FMath::Fmod(TravAge, .1f) < Dt) FShelfLifeFX::Sparkle(this, At - Rot.GetUpVector() * Character->GetSimpleCollisionHalfHeight(), ShelfLifeColors::Plum, 3, 10);
	if (TravAge >= D)
	{
		bTraverse = false;
		ZoneCooldown = 3.f;
		Character->SetActorRotation(FRotator(0, TravIn.Rotation().Yaw, 0));
		Character->SetActorEnableCollision(true);
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		if (PC) PC->SetIgnoreMoveInput(false);
		FShelfLifeFX::Dust(this, TravLand - FVector(0, 0, Character->GetSimpleCollisionHalfHeight()), 60, 8);
		if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("OverAndDown", "Up, over and down - into the clock hall!"), ShelfLifeColors::Plum, 2.5f);
	}
}

bool UShelfLifePipAbilityComponent::TryCrossWall()
{
	const AShelfLifeGravityZone* Z = PendingCross.Get();
	if (!Z || bTraverse || bGravityActive || !IsCarrying())
	{
		return false;
	}
	PendingCross.Reset();
	EnterWall(Z);
	return true;
}

bool UShelfLifePipAbilityComponent::TryLetGoWall()
{
	if (!bGravityActive) return false;
	LeaveWall(Character->GetActorLocation(), false);
	return true;
}

void UShelfLifePipAbilityComponent::EnterWall(const AShelfLifeGravityZone* Zone)
{
	// Player-driven wall walking. No launched somersault (that floated Pip and spun the camera): he's set flat on the
	// wall and walks straight away. The sample character's controller-facing is switched off on the wall (it turned
	// him toward the camera's world yaw); he faces where he walks, and starts facing UP the wall.
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	OriginalGravity = Move->GetGravityDirection();
	bSavedOrient = Move->bOrientRotationToMovement;
	bSavedDesired = Move->bUseControllerDesiredRotation;
	bSavedYaw = Character->bUseControllerRotationYaw;
	Move->bOrientRotationToMovement = true;
	Move->bUseControllerDesiredRotation = false;
	Character->bUseControllerRotationYaw = false;
	bStomping = false;
	{
		// Start at HALF the wall's height (playtest): the camera then has room around him straight away.
		const FVector L = Character->GetActorLocation();
		const float MidZ = (Zone->GetActorLocation().Z - Zone->Bounds->GetScaledBoxExtent().Z + Zone->GetTopZ()) * .5f;
		const FVector Off = -Zone->GravityDirection.GetSafeNormal() * 60.f;   // just off the wall; SetGravity seats him on it
		Character->SetActorLocation(FVector(L.X, L.Y, MidZ) + Off, false, nullptr, ETeleportType::TeleportPhysics);
	}
	SetGravity(Zone->GravityDirection, true);   // GameMechanics feel: a hop and a somersault onto the wall
	ActiveZone = const_cast<AShelfLifeGravityZone*>(Zone);
	bGravityActive = true;
	const FVector WallUp = -Zone->GravityDirection.GetSafeNormal();
	FVector Climb = FVector::VectorPlaneProject(FVector::UpVector, WallUp).GetSafeNormal();
	if (Climb.IsNearlyZero()) Climb = Character->GetActorForwardVector();
	Character->SetActorRotation(FRotationMatrix::MakeFromXZ(Climb, WallUp).Rotator());
	if (APlayerController* CPC = Cast<APlayerController>(Character->GetController()))
	{
		const FVector Local = FQuat::FindBetweenNormals(FVector::UpVector, WallUp).Inverse().RotateVector(Climb);
		CPC->SetControlRotation(FRotator(-15.f, Local.Rotation().Yaw, 0));
	}
	FShelfLifeFX::Sparkle(this, Character->GetActorLocation(), ShelfLifeColors::Plum, 28, 40);
	ARingPulseActor::Spawn(this, Character->GetActorLocation() + Zone->GravityDirection * 40.f, WallUp, 10, 160, .5f, ShelfLifeColors::Plum, 8, .07f, .12f);
	USoundLibrary::PlayAt(this, TEXT("SFX_Gravity_Shift"), Character->GetActorLocation(), .7f);
	USoundLibrary::PlayAt(this, TEXT("SFX_Jump"), Character->GetActorLocation(), .45f, .8f);
	if (auto* FX = UScreenEffectsSubsystem::Get(this)) { FX->PulseGravity(.6f); FX->Flash(ShelfLifeColors::Plum, .05f); }
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("OnWall", "On the wall! Walk up and over - E lets go."), ShelfLifeColors::Plum, 2.5f);
}

void UShelfLifePipAbilityComponent::UpdateGravity(float Dt)
{
	if (bTraverse) { UpdateTraverse(Dt); return; }
	PendingCross.Reset();   // re-offered below while Pip stands in the wall's zone with Tock
	ZoneCooldown = FMath::Max(0.f, ZoneCooldown - Dt);
	AShelfLifeGravityZone* Selected = nullptr;
	for (TActorIterator<AShelfLifeGravityZone> It(GetWorld()); It; ++It)
	{
		const bool bActive = *It == ActiveZone.Get();
		if (!bActive && ZoneCooldown > 0.f) continue;
		const float Margin = bActive ? 60.f : (It->bCrossing ? 90.f : 0.f);   // the wall offer: no need to hug the panel
		if (!It->Contains(Character->GetActorLocation(), Margin) || It->GravityDirection.IsNearlyZero()) continue;
		if (It->bCrossing && !IsCarrying() && !bActive)
		{
			// Climbing over without Tock would leave him behind: say so instead.
			if (GetWorld()->GetTimeSeconds() - NeedTockSaidAt > 4.f)
			{
				NeedTockSaidAt = GetWorld()->GetTimeSeconds();
				if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(W->bSolo ? LOCTEXT("NeedTockSolo", "Pick up Tock first (E) - you're going over together!")
					: LOCTEXT("NeedTock2", "Let Tock hop on first (his X) - you're going over together!"), ShelfLifeColors::Plum, 2.5f);
			}
			continue;
		}
		if (It->bCrossing && !bActive)
		{
			// Standing at the purple wall with Tock: offer the climb (E) - the player decides.
			PendingCross = *It;
			return;
		}
		if (!Selected || It->Priority > Selected->Priority) Selected = *It;
	}
	if (Selected != ActiveZone.Get())
	{
		if (Selected)
		{
			if (!bGravityActive) OriginalGravity = Character->GetCharacterMovement()->GetGravityDirection();
			bStomping = false;
			SetGravity(Selected->GravityDirection, true);
			{
				// Face UP the wall, camera behind (gravity-space yaw for the director's spring arm).
				const FVector WallUp = -Selected->GravityDirection.GetSafeNormal();
				FVector Climb = FVector::VectorPlaneProject(FVector::UpVector, WallUp).GetSafeNormal();
				if (Climb.IsNearlyZero()) Climb = Character->GetActorForwardVector();
				Character->SetActorRotation(FRotationMatrix::MakeFromXZ(Climb, WallUp).Rotator());
				if (APlayerController* CPC = Cast<APlayerController>(Character->GetController()))
				{
					const FVector Local = FQuat::FindBetweenNormals(FVector::UpVector, WallUp).Inverse().RotateVector(Climb);
					CPC->SetControlRotation(FRotator(-15.f, Local.Rotation().Yaw, 0));
				}
			}
			if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("Gravity", "Clockwork gravity! Pip can walk up the wall."), ShelfLifeColors::Plum, 2.5f);
		}
		else if (bGravityActive)
		{
			LeaveWall(Character->GetActorLocation(), false);
			return;
		}
		ActiveZone = Selected;
		bGravityActive = Selected != nullptr;
	}
	APlayerController* PC = Cast<APlayerController>(Character->GetController());
	if (bGravityActive && PC)
	{
		if (!bGravityInputLocked) { PC->SetIgnoreMoveInput(true); bGravityInputLocked = true; }
		const FVector Gravity = Character->GetCharacterMovement()->GetGravityDirection();
		FVector ViewLoc;
		FRotator ViewRot;
		PC->GetPlayerViewPoint(ViewLoc, ViewRot);
		FVector Forward = FVector::VectorPlaneProject(ViewRot.Vector(), Gravity).GetSafeNormal();
		if (Forward.IsNearlyZero()) Forward = Character->GetActorForwardVector();
		const FVector Right = FVector::CrossProduct(-Gravity, Forward).GetSafeNormal();
		float F = (PC->IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::S) ? 1.f : 0.f) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
		float R = (PC->IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::A) ? 1.f : 0.f) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		if (ScriptedForward != 0.f) { F = ScriptedForward; R = 0.f; }
		if (UCharacterMovementComponent* WM = Character->GetCharacterMovement())
		{
			// The sample character re-enables camera-facing every frame; on a wall that reads our gravity-space camera
			// as world yaw and spins Pip. Face the walking direction instead (the movement code does it in gravity space).
			WM->bOrientRotationToMovement = true;
			WM->bUseControllerDesiredRotation = false;
			Character->bUseControllerRotationYaw = false;
		}
		// Always a way off: Space lets go; walking back down to the floor steps off; on a crossing wall, reaching the
		// top steps onto the cap (normal gravity) so you can hop down the far side.
		{
			const FVector L = Character->GetActorLocation();
			const float Radius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
			const AShelfLifeGravityZone* Z = ActiveZone.Get();
			const bool bJump = PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);   // (Space is sneak now; E lets go)
			if (Z && Z->bCrossing && F > 0.f && L.Z + Radius > Z->GetTopZ() - 12.f)
			{
				LeaveWall(L, true);
				return;
			}
			if (bJump || (F < 0.f && L.Z < Radius + 20.f))
			{
				LeaveWall(L, false);
				return;
			}
		}
		Character->ConsumeMovementInputVector();
		Character->AddMovementInput(Forward, FMath::Clamp(F, -1.f, 1.f), true);
		Character->AddMovementInput(Right, FMath::Clamp(R, -1.f, 1.f), true);
		if (FMath::Fmod(Clock, .2f) < Dt) FShelfLifeFX::Sparkle(this, Character->GetActorLocation(), ShelfLifeColors::Plum, 2, 20);
	}
	else if (bGravityInputLocked)
	{
		if (PC) PC->SetIgnoreMoveInput(false);
		bGravityInputLocked = false;
	}
}

void UShelfLifePipAbilityComponent::LeaveWall(const FVector& At, bool bOntoTop)
{
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector G = Move->GetGravityDirection();
	const float HalfH = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const AShelfLifeGravityZone* Z = ActiveZone.Get();
	FVector To = At - G * 40.f;   // let go: step back off the wall
	if (bOntoTop && Z)
	{
		// Over the top: onto the middle of the divider's cap, facing across.
		FHitResult Face;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(CrossTop), false, Character.Get());
		for (TActorIterator<AShelfLifeTockCharacter> It(GetWorld()); It; ++It) Q.AddIgnoredActor(*It);
		const FVector FacePt = GetWorld()->LineTraceSingleByChannel(Face, At, At + G * 200.f, ECC_Visibility, Q) ? Face.ImpactPoint : At + G * 45.f;
		To = FacePt + G * 45.f;   // the far half of the 80 cm cap, so he never tips back onto the wall side
		To.Z = Z->GetTopZ() + HalfH + 20.f;
	}
	ActiveZone = nullptr;
	bGravityActive = false;
	ZoneCooldown = bOntoTop ? 4.f : 1.5f;
	if (UCharacterMovementComponent* RM = Character->GetCharacterMovement())
	{
		RM->bOrientRotationToMovement = bSavedOrient;
		RM->bUseControllerDesiredRotation = bSavedDesired;
	}
	Character->bUseControllerRotationYaw = bSavedYaw;
	Character->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	SetGravity(OriginalGravity, false);
	Character->SetActorRotation(FRotator(0, (bOntoTop ? G : -G).Rotation().Yaw, 0));
	if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetControlRotation(FRotator(-25.f, (bOntoTop ? G : -G).Rotation().Yaw, 0));
	}
	bGravityInputLocked = false;
	FShelfLifeFX::Sparkle(this, Character->GetActorLocation(), ShelfLifeColors::Plum, 18, 30);
	USoundLibrary::PlayAt(this, TEXT("SFX_Gravity_Shift"), Character->GetActorLocation(), .5f, 1.2f);
	if (bOntoTop)
	{
		if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("OverTop", "Over the top! Hop down the other side."), ShelfLifeColors::Plum, 2.5f);
	}
}

void UShelfLifePipAbilityComponent::SetGravity(FVector Direction, bool bAnimate)
{
	if (!Character.IsValid() || Direction.IsNearlyZero()) return;
	Direction.Normalize();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector OldUp = -Move->GetGravityDirection();
	const FQuat MeshWorld = Character->GetMesh()->GetComponentQuat();
	const FQuat Alignment = FQuat::FindBetweenNormals(OldUp, -Direction);
	const FVector Before = Character->GetActorLocation();
	const float HalfH = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FVector Seat = Before;
	{
		FHitResult Floor;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(GravitySeat), false, Character.Get());
		for (TActorIterator<AShelfLifeTockCharacter> It(GetWorld()); It; ++It) Q.AddIgnoredActor(*It);
		// The surface that becomes "down": stand on it exactly (capsule bottom + 2 cm), right where we are.
		if (GetWorld()->LineTraceSingleByChannel(Floor, Before, Before + Direction * (HalfH + 250.f), ECC_Visibility, Q))
		{
			Seat = Floor.ImpactPoint - Direction * (HalfH + 2.f);
		}
	}
	Character->SetActorLocationAndRotation(Seat, (Alignment * Character->GetActorQuat()).Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	Move->SetGravityDirection(Direction);
	Move->SetMovementMode(MOVE_Falling);
	GravityVisualStart = Character->GetActorQuat().Inverse() * MeshWorld;
	FQuat Delta = MeshRest * GravityVisualStart.Inverse();
	Delta.Normalize();
	Delta.ToAxisAndAngle(FlipAxis, FlipAngle);
	if (FlipAngle > PI) FlipAngle -= 2 * PI;
	if (bAnimate) FlipAngle += (FlipAngle >= 0 ? 1.f : -1.f) * 2 * PI;
	GravityVisualAge = 0;
	FlipTime = FMath::Max(.2f, GravityFlipDuration);
	Character->GetMesh()->SetRelativeRotation(GravityVisualStart);
	if (!bAnimate)
	{
		GravityVisualAge = 99;
		Character->GetMesh()->SetRelativeRotation(MeshRest);
		return;
	}
	const bool bRestoring = Direction.Equals(OriginalGravity.GetSafeNormal(), .01f);
	if (bRestoring && FlipAngle != 0) FlipAngle -= (FlipAngle >= 0 ? 1.f : -1.f) * 2 * PI;
	const float G = FMath::Max(100.f, FMath::Abs(Move->GetGravityZ()));
	const float Half = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	float Gap = 150;
	FHitResult Floor;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GravityGap), false, GetOwner());
	if (GetWorld()->LineTraceSingleByChannel(Floor, Character->GetActorLocation(), Character->GetActorLocation() + Direction * 4000, ECC_Visibility, Params))
	{
		Gap = FMath::Max(0.f, Floor.Distance - Half);
	}
	float Air = FMath::Max(.3f, GravityAirtime);
	float Away = (.5f * G * Air * Air - Gap) / Air;
	if (Away < 0)
	{
		Away = 0;
		Air = FMath::Sqrt(2 * Gap / G);
	}
	FlipTime = FMath::Clamp(Air * .95f, .35f, 1.1f);
	Character->LaunchCharacter(-Direction * Away + OldUp * (bRestoring ? 120.f : 180.f), true, true);
	FlipMontage = URetargetedVisualLibrary::PlayDriverClip(Character.Get(), bRestoring ? TEXT("M_Neutral_Jump_Loop_Fall") : TEXT("M_Neutral_Jump_F_Start_Stand_Lfoot"), bRestoring ? 1.f : 1.3f);
	const FVector Feet = Character->GetActorLocation() - OldUp * Half;
	ARingPulseActor::Spawn(this, Feet, OldUp, 10, 150, .5f, ShelfLifeColors::Plum, 8, .07f, .12f);
	FParticleBurstParams Swirl;
	Swirl.Count = 36;
	Swirl.Direction = -Direction;
	Swirl.Spread = 50;
	Swirl.Speed = FVector2D(150, 450);
	Swirl.Life = FVector2D(.35f, .8f);
	Swirl.Size = FVector2D(3.f, 6.f);
	Swirl.Color = ShelfLifeColors::Fairy;
	Swirl.EndColor = ShelfLifeColors::Plum;
	Swirl.Drag = 1.5f;
	Swirl.SpawnRadius = 40;
	AParticleBurstActor::Burst(this, Character->GetActorLocation(), Swirl);
	if (auto* FX = UScreenEffectsSubsystem::Get(this))
	{
		FX->PulseGravity(FlipTime + .15f);
		FX->KickFOV(bRestoring ? 4 : 7, FlipTime);
		FX->Flash(ShelfLifeColors::Plum, .06f);
	}
}

#undef LOCTEXT_NAMESPACE
