#include "Characters/ShelfLifeTockCharacter.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "AnimationRuntime.h"
#include "Assets/SoundLibrary.h"
#include "CableComponent.h"
#include "Camera/CameraComponent.h"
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
#include "FX/RingPulseActor.h"
#include "FX/ShelfLifeFX.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Interaction/ShelfLifeInteractorComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "Time/ShelfLifeRewindComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeTockCharacter::AShelfLifeTockCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	GetCapsuleComponent()->InitCapsuleSize(27.f, 43.f);
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 112.f;   // playtest: +25%, and Pip walks at the same speed
	Move->MaxAcceleration = 700.f;
	Move->BrakingDecelerationWalking = 900.f;
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0, 260, 0);
	Move->JumpZVelocity = 300.f;   // playtest: Tock can hop (A)
	Move->AirControl = .5f;
	Move->NavAgentProps.bCanJump = true;
	GetMesh()->SetRelativeLocation(FVector(0, 0, -43.f));
	GetMesh()->SetRelativeRotation(FRotator(0, -90.f, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(GetCapsuleComponent());
	// Third-person, over the shoulder at Tock's head height (not a high top-down boom).
	CameraArm->SetRelativeLocation(FVector(0, 0, 35.f));
	CameraArm->TargetArmLength = 230.f;
	CameraArm->SocketOffset = FVector(0, 28, 10);
	CameraArm->bUsePawnControlRotation = true;
	CameraArm->ProbeSize = 14.f;
	CameraArm->ProbeChannel = ECC_Visibility;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 12.f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm);
	CameraArm->PrimaryComponentTick.TickGroup = TG_PostPhysics;   // after Tock has moved / been seated this frame
	Camera->FieldOfView = 80.f;

	Interactor = CreateDefaultSubobject<UShelfLifeInteractorComponent>(TEXT("Interactor"));
	Interactor->bUsesChain = true;

	ChainCable = CreateDefaultSubobject<UCableComponent>(TEXT("ChainCable"));
	ChainCable->SetupAttachment(GetMesh());
	ChainCable->CableWidth = 2.4f;
	ChainCable->NumSegments = 24;
	ChainCable->NumSides = 6;
	ChainCable->SolverIterations = 12;
	ChainCable->bEnableStiffness = true;
	ChainCable->bEnableCollision = false;
	ChainCable->TileMaterial = 6.f;
	ChainCable->bAttachStart = true;
	ChainCable->bAttachEnd = true;
	ChainCable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ChainCable->SetCastShadow(true);
	ChainCable->SetVisibility(false);

	IdleAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_Idle.A_Tock_Idle")));
	ShuffleAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_Shuffle.A_Tock_Shuffle")));
	CarriedAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_CarriedAim.A_Tock_CarriedAim")));
	RideAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_Ride.A_Tock_Ride")));
	HopOnAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_HopOn.A_Tock_HopOn")));
	HopOffAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_HopOff.A_Tock_HopOff")));
	TalkAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_Talk.A_Tock_Talk")));
	HappyAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_React_Happy.A_Tock_React_Happy")));
	SurprisedAnim = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(TEXT("/Game/Art/Characters/Tock/A_Tock_React_Surprised.A_Tock_React_Surprised")));
}

void AShelfLifeTockCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (!GetMesh()->GetSkeletalMeshAsset())
	{
		GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Characters/Tock/SK_Tock.SK_Tock")));
	}
	// The rope look from GameMechanics: braided, lit, with an energy pulse running toward the hook.
	UMaterialInterface* Rope = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/FX/M_Rope.M_Rope"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Rope) Rope = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/FX/M_FX_Chain.M_FX_Chain"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Rope)
	{
		RopeGlow = UMaterialInstanceDynamic::Create(Rope, this);
		ChainCable->SetMaterial(0, RopeGlow);
	}
	if (GetMesh()->DoesSocketExist(TEXT("Chain_Origin"))) ChainCable->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("Chain_Origin"));
	else if (GetMesh()->DoesSocketExist(TEXT("hand_l"))) ChainCable->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_l"));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	if (!FindComponentByClass<UShelfLifeRewindComponent>())
	{
		auto* Rewind = NewObject<UShelfLifeRewindComponent>(this, TEXT("Rewind"));
		AddInstanceComponent(Rewind);
		Rewind->RegisterComponent();
	}
}

void AShelfLifeTockCharacter::Move(FVector2D Input)
{
	if (IsCarried() || bBraced || !Controller) return;
	const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Input.X);
}

void AShelfLifeTockCharacter::Look(FVector2D Input)
{
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(-Input.Y);
}

void AShelfLifeTockCharacter::ToggleBrace()
{
	bBraced = !bBraced;
	if (bBraced)
	{
		Tags.AddUnique(TEXT("Braced"));
		GetCharacterMovement()->StopMovementImmediately();
		ARingPulseActor::Spawn(this, GetActorLocation() - FVector(0, 0, 42), FVector::UpVector, 10, 90, .4f, ShelfLifeColors::Sky, 8, .07f, .1f);
		FShelfLifeFX::Dust(this, GetActorLocation() - FVector(0, 0, 42), 50, 6);
	}
	else
	{
		Tags.Remove(TEXT("Braced"));
	}
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this))
	{
		W->Message(bBraced ? LOCTEXT("Brace", "Tock braces - steadier chain holds, but he can't move.") : LOCTEXT("Unbrace", "Tock relaxes."), ShelfLifeColors::Sky, 2.f);
	}
}

void AShelfLifeTockCharacter::StartCapJump(float Apex)
{
	if (!CarriedBy.IsValid() || HopMode != 0 || CapJumpAge >= 0.f) return;
	CapJumpApex = Apex;
	CapJumpTime = 2.f * FMath::Sqrt(2.f * Apex / 1700.f);   // snappy gravity
	CapJumpAge = 0.f;
	USoundLibrary::PlayAt(this, TEXT("SFX_Tock_Hop"), GetActorLocation(), .6f, .85f);
}

void AShelfLifeTockCharacter::SetCarried(ACharacter* By)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (By)
	{
		CarriedBy = By;
		bBraced = false;
		Tags.Remove(TEXT("Braced"));
		Move->StopMovementImmediately();
		Move->DisableMovement();
		SetActorEnableCollision(false);
		// Attach to Pip himself, never to a bone: the carry clip animates bone scale (squash), which would
		// otherwise leak into Tock's size. Tick() keeps him seated on the Carry_Tock socket.
		if (RestScale.IsZero()) RestScale = GetActorScale3D();
		AddTickPrerequisiteActor(By);   // seat him after Pip has moved this frame (else he trails a frame and jitters)
		HopMode = 1;               // he springs up onto the cap (Tick arcs him there and shrinks him to RideScale)
		USoundLibrary::PlayAt(this, TEXT("SFX_Tock_Hop"), GetActorLocation(), .6f);
		HopAge = 0;
		HopFrom = GetActorLocation();
		Playing = nullptr;
		{
			// Initial placement on Pip; Tick() then seats him on the Carry_Tock socket every frame.
			const float PipHalf = By->GetSimpleCollisionHalfHeight();
			SetActorLocationAndRotation(By->GetActorLocation() - By->GetActorForwardVector() * 18.f + FVector(0, 0, PipHalf * .25f + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * .8f),
				FRotator(0, By->GetActorRotation().Yaw, 0));
			AttachToActor(By, FAttachmentTransformRules(EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false));
			SetActorLocation(HopFrom);   // the hop starts from the floor
		}
	}
	else
	{
		CarriedBy.Reset();
		HopMode = 0;
		DetachFromActor(FDetachmentTransformRules(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false));
		if (!RestScale.IsZero()) SetActorScale3D(RestScale);
		SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0));
		SetActorEnableCollision(true);
		Move->SetMovementMode(MOVE_Falling);
	}
}

void AShelfLifeTockCharacter::HopOffTo(const FVector& Spot, const FRotator& Facing)
{
	if (IsCarried()) SetCarried(nullptr);
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	HopMode = 2;
	HopAge = 0;
	HopFrom = GetActorLocation();
	HopTo = Spot;
	HopFacing = Facing;
	Playing = nullptr;
	if (!RestScale.IsZero()) SetActorScale3D(RestScale * RideScale);
}

void AShelfLifeTockCharacter::UpdateHop(float Dt)
{
	if (HopMode != 2) return;
	// Hop off: a jump down from the cap to the spot in front of Pip, growing back to full size; dust on landing.
	HopAge += Dt;
	const float T = FMath::Clamp(HopAge / HopOffSeconds, 0.f, 1.f);
	const float E = 1.f - (1.f - T) * (1.f - T);
	SetActorLocationAndRotation(FMath::Lerp(HopFrom, HopTo, E) + FVector(0, 0, 45.f * FMath::Sin(PI * T)), HopFacing);
	if (!RestScale.IsZero()) SetActorScale3D(RestScale * FMath::Lerp(RideScale, 1.f, E));
	if (T >= 1.f)
	{
		HopMode = 0;
		Playing = nullptr;
		if (!RestScale.IsZero()) SetActorScale3D(RestScale);
		SetActorEnableCollision(true);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		FShelfLifeFX::Dust(this, HopTo - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), 60, 8);
	}
}

void AShelfLifeTockCharacter::UpdateAnimation()
{
	const float Speed = GetVelocity().Size2D();
	const bool bAiming = Interactor && Interactor->IsFocusByChain();
	const bool bReact = (ReactLeft > 0 && !IsCarried()) || HopMode != 0;
	TSoftObjectPtr<UAnimSequence>& Want = HopMode == 1 ? HopOnAnim : HopMode == 2 ? HopOffAnim
		: bReact ? (bReactHappy ? HappyAnim : SurprisedAnim)
		: IsCarried() ? (bAiming || RideAnim.IsNull() ? CarriedAnim : RideAnim)
		: Speed > 20.f ? ShuffleAnim : (bTalking && !TalkAnim.IsNull() ? TalkAnim : IdleAnim);
	UAnimSequence* Clip = Want.LoadSynchronous();
	if (!Clip && IsCarried()) Clip = CarriedAnim.LoadSynchronous();
	if (!Clip) Clip = IdleAnim.LoadSynchronous();
	if (Clip && Clip != Playing)
	{
		Playing = Clip;
		GetMesh()->PlayAnimation(Clip, !bReact);
	}
}

void AShelfLifeTockCharacter::UpdateChain(float Dt)
{
	AShelfLifeInteractable* Target = Interactor ? Interactor->GetHeld() : nullptr;
	if (Target) ChainTarget = Target;
	ChainOut = FMath::FInterpTo(ChainOut, Target ? 1.f : 0.f, Dt, Target ? 9.f : 7.f);
	AShelfLifeInteractable* Hook = ChainTarget.Get();
	if (ChainOut < .02f || !Hook)
	{
		if (ChainCable->IsVisible()) ChainCable->SetVisibility(false);
		if (ChainOut < .02f) ChainTarget.Reset();
		return;
	}
	// The rope flies out to the hook (its end leads the throw), then hangs with a little sag while held.
	const FVector From = ChainCable->GetComponentLocation();
	const FVector End = Hook->GetFocusLocation();
	const float Span = FMath::Max(1.f, FVector::Dist(From, End));
	const FVector Tip = FMath::Lerp(From, End, FMath::Clamp(ChainOut * 1.15f, 0.f, 1.f));
	if (!ChainCable->IsVisible())
	{
		ChainCable->SetVisibility(true);
		USoundLibrary::PlayAt(this, TEXT("SFX_Chain_Throw"), From, .6f);
		bChainPullPlayed = false;
		FShelfLifeFX::Sparkle(this, From, ShelfLifeColors::Sky, 8, 10);
	}
	// With no end component set, UCableComponent places EndLocation relative to the OWNER'S ROOT (Tock's capsule),
	// not to the cable itself - measuring it in cable space sent the rope's end down to the floor.
	ChainCable->SetAttachEndTo(nullptr, NAME_None);
	ChainCable->EndLocation = GetRootComponent()->GetComponentTransform().InverseTransformPosition(Tip);
	const bool bHeld = Target && ChainOut > .9f;
	if (bHeld && !bChainPullPlayed) { bChainPullPlayed = true; USoundLibrary::PlayAt(this, TEXT("SFX_Chain_Pull"), End, .5f); }
	ChainCable->CableLength = FVector::Dist(From, Tip) * (bHeld ? 1.03f : .98f);
	ChainCable->CableGravityScale = bHeld ? .35f : .05f;
	if (RopeGlow) RopeGlow->SetScalarParameterValue(TEXT("Energy"), bHeld ? 8.f : 18.f);
	if (Target && FMath::Fmod(GetWorld()->GetTimeSeconds(), .4f) < Dt) FShelfLifeFX::Sparkle(this, End, ShelfLifeColors::Sky, 3, 6);
	if (Target && ChainOut > .97f && Span > 1.f && FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.2f) < Dt) FShelfLifeFX::Sparkle(this, End, ShelfLifeColors::Brass, 6, 10);
}

void AShelfLifeTockCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	// Riding: sit upright on the Carry_Tock socket whatever Pip's spine is doing (he's on all fours).
	if (ACharacter* By = CarriedBy.Get())
	{
		USkeletalMeshComponent* Visual = URetargetedVisualLibrary::GetVisual(By);
		if (Visual && Visual->DoesSocketExist(TEXT("Carry_Tock")))
		{
			const FVector PipUp = -By->GetCharacterMovement()->GetGravityDirection();
			const FVector Seat = Visual->GetSocketLocation(TEXT("Carry_Tock")) + PipUp * GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * .95f;
			FVector At = Seat;
			if (HopMode == 1)
			{
				// Hop on: crouch (first 30%), then an arc up onto the cap, shrinking to ride size on the way.
				HopAge += Dt;
				const float T = FMath::Clamp((HopAge / HopOnSeconds - .3f) / .7f, 0.f, 1.f);
				const float E = T * T * (3 - 2 * T);
				At = FMath::Lerp(HopFrom, Seat, E) + FVector(0, 0, 55.f * FMath::Sin(PI * E));
				if (!RestScale.IsZero()) SetActorScale3D(RestScale * FMath::Lerp(1.f, RideScale, E));
				if (HopAge >= HopOnSeconds)
				{
					HopMode = 0;
					Playing = nullptr;
					if (!RestScale.IsZero()) SetActorScale3D(RestScale * RideScale);   // smaller on the cap: Pip's camera sees past him
					FShelfLifeFX::Sparkle(this, Seat, ShelfLifeColors::Mint, 10, 20);
				}
			}
			// Cap jump: a clean parabola straight up off the cap and back down onto it, with a little squash on landing.
			CapJumpOffset = 0.f;
			if (CapJumpAge >= 0.f && HopMode == 0)
			{
				CapJumpAge += Dt;
				const float T = FMath::Clamp(CapJumpAge / CapJumpTime, 0.f, 1.f);
				CapJumpOffset = CapJumpApex * 4.f * T * (1.f - T);
				At += PipUp * CapJumpOffset;
				if (T >= 1.f)
				{
					CapJumpAge = -1.f;
					CapJumpOffset = 0.f;
					USoundLibrary::PlayAt(this, TEXT("SFX_Tock_Hop"), Seat, .45f, 1.15f);
					FShelfLifeFX::Sparkle(this, Seat, ShelfLifeColors::Mint, 8, 18);
					if (!RestScale.IsZero()) SetActorScale3D(RestScale * RideScale * FVector(1.12f, 1.12f, .85f));   // land squash
				}
			}
			else if (!RestScale.IsZero() && HopMode == 0)
			{
				SetActorScale3D(FMath::VInterpTo(GetActorScale3D(), RestScale * RideScale, Dt, 10.f));   // un-squash
			}
			// Face where Pip's BODY faces (his visible mesh - on a gravity wall the actor's yaw and the mesh can differ),
			// upright along Pip's up, so on a wall he rides facing up it with Pip. (Skeletal meshes face +Y.)
			FVector Facing = FVector::VectorPlaneProject(Visual->GetRightVector(), PipUp).GetSafeNormal();
			if (Facing.IsNearlyZero()) Facing = FVector::VectorPlaneProject(By->GetActorForwardVector(), PipUp).GetSafeNormal();
			SetActorLocationAndRotation(At, FRotationMatrix::MakeFromXZ(Facing, PipUp).Rotator());
		}
	}
	UpdateHop(Dt);
	ReactLeft = FMath::Max(0.f, ReactLeft - Dt);
	// Hold B (or Shift on a keyboard) to sneak at half speed.
	if (const APlayerController* SPC = Cast<APlayerController>(GetController()))
	{
		const bool bSneak = SPC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right) || SPC->IsInputKeyDown(EKeys::LeftShift);
		GetCharacterMovement()->MaxWalkSpeed = bSneak || AShelfLifeTremorMat::IsOnAnyMat(this) ? 28.f : 112.f;   // sneak / on the mat: 75% slower
	}
	// Wobble-roll sound while he shuffles about (silent when riding or still).
	{
		if (!WobbleLoop) WobbleLoop = USoundLibrary::PlayLoop(GetRootComponent(), TEXT("SFX_Tock_Wobble"), 0.f);
		if (WobbleLoop) WobbleLoop->SetVolumeMultiplier(IsCarried() ? 0.f : FMath::Clamp(GetVelocity().Size2D() / 120.f, 0.f, 1.f) * .45f);
	}
	// Player 2's camera: riding, it frames Pip and Tock together from behind and above (it used to stay a floor-level
	// robot camera and sat low against the walls); on foot it's the normal over-the-shoulder arm.
	{
		const float Ride = IsCarried() ? 1.f : 0.f;
		RideCam = FMath::FInterpTo(RideCam, Ride, Dt, 4.f);
		CameraArm->TargetArmLength = FMath::Lerp(260.f, 380.f, RideCam);
		CameraArm->SocketOffset = FMath::Lerp(FVector(0, 28, 10), FVector(0, 0, 45), RideCam);
		CameraArm->TargetOffset = FVector(0, 0, 40.f * RideCam);
		CameraArm->ProbeChannel = ECC_Camera;
	}
	UpdateAnimation();
	UpdateChain(Dt);
	// Procedural wobble on top of the clip: he rocks side to side more the faster he shuffles.
	const float Speed = IsCarried() ? 0.f : GetVelocity().Size2D();
	const float K = FMath::Clamp(Speed / 90.f, 0.f, 1.f);
	Wobble += Dt * (5.f + Speed / 15.f);
	const float Roll = FMath::Sin(Wobble) * (1.5f + 6.f * K);
	const float Lean = 5.f * K + (bBraced ? -4.f : 0.f);
	GetMesh()->SetRelativeRotation(FRotator(0, -90.f, 0).Quaternion() * FRotator(-Lean, 0, Roll).Quaternion());
	// Keep the wobble base on the floor whatever the capsule does (measured, not assumed).
	if (!IsCarried() && GetCharacterMovement()->IsMovingOnGround())
	{
		FHitResult Floor;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TockGround), false, this);
		const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (GetWorld()->LineTraceSingleByChannel(Floor, GetActorLocation(), GetActorLocation() - FVector(0, 0, Half + 60.f), ECC_Visibility, Params))
		{
			const float ScaleZ = FMath::Max(.01f, GetActorScale3D().Z);
			const float Want = FMath::Clamp((Floor.ImpactPoint.Z + .5f - GetActorLocation().Z) / ScaleZ + 43.f, -40.f, 40.f);
			GroundFix = FMath::FInterpTo(GroundFix, Want, Dt, 10.f);
		}
	}
	GetMesh()->SetRelativeLocation(FVector(0, 0, -43.f + GroundFix));
}

#undef LOCTEXT_NAMESPACE
