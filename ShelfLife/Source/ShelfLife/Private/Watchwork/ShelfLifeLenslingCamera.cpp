#include "Watchwork/ShelfLifeLenslingCamera.h"
#include "FX/RingPulseActor.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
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
#include "FX/AlertBubbleComponent.h"
#include "FX/ShelfLifeFX.h"
#include "FX/VisionConeComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Puzzle/ShelfLifePendulumBrake.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeLenslingCamera::AShelfLifeLenslingCamera()
{
	bPipCanUse = false;
	bChainTarget = true;
	UseRange = 120.f;
	HeadPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HeadPivot"));
	HeadPivot->SetupAttachment(Root);
	HeadPivot->SetRelativeLocation(FVector(0, 70, 0));
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(HeadPivot);
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Head);
	Beam->SetRelativeLocation(FVector(0, 30, 0));
	Beam->SetRelativeRotation(FRotator(0, 90, 0));   // spotlights shine along +X; the head looks along +Y
	Beam->SetIntensity(6000.f);
	Beam->SetCastShadows(false);
	Beam->SetVolumetricScatteringIntensity(5.f);   // a visible light cone in the fog
	Cone = CreateDefaultSubobject<UVisionConeComponent>(TEXT("Cone"));
	Cone->SetupAttachment(Head);
	Cone->SetRelativeLocation(FVector(0, 28, 0));
	Alert = CreateDefaultSubobject<UAlertBubbleComponent>(TEXT("Alert"));
	Alert->SetupAttachment(Root);
	Alert->SetRelativeLocation(FVector(0, 70, 75));
	Alert->Size = 110.f;
	FocusOffset = FVector(0, 70, 0);
}

void AShelfLifeLenslingCamera::BeginPlay()
{
	Super::BeginPlay();
	Beam->SetOuterConeAngle(ViewHalfAngle);
	Beam->SetInnerConeAngle(ViewHalfAngle * .7f);
	Beam->SetAttenuationRadius(ViewDistance);
	if (UShelfLifeWatchwork* W = Watchwork()) W->RegisterDevice(this);
	// Iris glow: the head's mint/berry slot gets a dynamic material we recolour with the state.
	for (int32 I = 0; I < Head->GetNumMaterials(); ++I)
	{
		const UMaterialInterface* M = Head->GetMaterial(I);
		if (M && (M->GetName().Contains(TEXT("Mint")) || M->GetName().Contains(TEXT("Berry"))))
		{
			IrisGlow = Head->CreateDynamicMaterialInstance(I);
		}
	}
	Clock = FMath::FRand() * SweepPeriod;
}

float AShelfLifeLenslingCamera::SweepYaw() const
{
	const UShelfLifeWatchwork* W = Watchwork();
	const float Hold = (W && W->bKeyTaken) ? EndHold * .4f : EndHold;   // post-key: shorter pause
	const float Cycle = FMath::Fmod(Clock, SweepPeriod) / SweepPeriod;
	return SweepDegrees * FMath::Clamp(FMath::Sin(Cycle * 2.f * PI) / FMath::Max(.1f, 1.f - Hold), -1.f, 1.f);
}

float AShelfLifeLenslingCamera::YawToward(FVector Point) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Point) - HeadPivot->GetRelativeLocation();
	// Head front is local +Y; yaw is measured from it.
	const float Deg = FMath::RadiansToDegrees(FMath::Atan2(-Local.X, Local.Y));
	return FMath::Clamp(Deg, -70.f, 70.f);
}

FVector AShelfLifeLenslingCamera::GetLookDirection() const
{
	return HeadPivot->GetComponentTransform().TransformVectorNoScale(FVector(0, 1, 0));
}

bool AShelfLifeLenslingCamera::CanSee(const ACharacter* Toy) const
{
	const UShelfLifeWatchwork* W = Watchwork();
	if (!Toy || !W || W->IsCarried(Toy) || IsDozing() || CustomTimeDilation < .01f) return false;
	const FVector Eye = Head->GetComponentLocation();
	const FVector Look = GetLookDirection();
	const float Cos = FMath::Cos(FMath::DegreesToRadians(ViewHalfAngle));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LenslingSight), false, this);
	Params.AddIgnoredActor(Toy);
	for (const AActor* Child : W->GetToys()) Params.AddIgnoredActor(Child);
	TArray<AActor*> Attached;
	Toy->GetAttachedActors(Attached);
	Params.AddIgnoredActors(Attached);
	for (const float Up : { 0.f, .8f })
	{
		const FVector Point = Toy->GetActorLocation() + FVector(0, 0, Toy->GetSimpleCollisionHalfHeight() * Up);
		const FVector To = Point - Eye;
		const float Dist = To.Size();
		if (Dist > ViewDistance || FVector::DotProduct(To / FMath::Max(Dist, 1.f), Look) < Cos) continue;
		if (W->IsInGazeShadow(Point)) continue;
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye + Look * 40.f, Point, ECC_Visibility, Params)) return true;
	}
	return false;
}

void AShelfLifeLenslingCamera::SetState(EShelfLifeDeviceState NewState)
{
	if (State == NewState) return;
	State = NewState;
	StateAge = 0;
	if (NewState == EShelfLifeDeviceState::Notice)
	{
		USoundLibrary::PlayAt(this, TEXT("SFX_Lensling_Notice"), GetFocusLocation(), .8f);
		// Iris click tell.
		FShelfLifeFX::Click(this, Head->GetComponentLocation() + GetLookDirection() * 30, GetLookDirection(), ShelfLifeColors::Gold);
	}
}

FText AShelfLifeLenslingCamera::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return IsHeldBy(User) ? LOCTEXT("ReleaseLens", "Release the Lensling") : LOCTEXT("HoldLens", "Chain: hold the Lensling's housing");
}

void AShelfLifeLenslingCamera::Interact(ACharacter* User, bool bByChain)
{
	if (IsHeldBy(User))
	{
		ReleaseInteract(User);
		return;
	}
	Holder = User;
	HeldFor = 0;
	if (UShelfLifeWatchwork* W = Watchwork()) W->Message(LOCTEXT("HoldingLens", "Tock grips the camera housing - it can't sweep (for now)."), ShelfLifeColors::Mint);
}

void AShelfLifeLenslingCamera::ReleaseInteract(ACharacter* User)
{
	if (User && Holder.Get() != User) return;
	Holder.Reset();
}

void AShelfLifeLenslingCamera::Tick(float Dt)
{
	Super::Tick(Dt);
	UShelfLifeWatchwork* W = Watchwork();
	if (!W) return;
	StateAge += Dt;

	// --- chain hold (Tock): pauses the sweep until the housing tugs free
	if (Holder.IsValid())
	{
		HeldFor += Dt;
		const float Limit = HoldBreakSeconds * (Holder->ActorHasTag(TEXT("Braced")) ? 2.f : 1.f);
		if (FMath::Fmod(HeldFor, .5f) < Dt) FShelfLifeFX::Sparkle(this, GetFocusLocation(), ShelfLifeColors::Brass, 5, 8);
		if (HeldFor > Limit)
		{
			Holder.Reset();
			FShelfLifeFX::Click(this, GetFocusLocation(), GetLookDirection(), ShelfLifeColors::Berry);
			W->Message(LOCTEXT("TugFree", "The Lensling tugs free of the chain!"), ShelfLifeColors::Berry, 2.5f);
			W->ReportStimulus(EShelfLifeStimulus::Sound, GetActorLocation(), .4f, TEXT("chain tension"));
		}
	}
	else
	{
		Clock += Dt;
	}

	// --- sight / suspicion per toy
	ACharacter* Spotted = nullptr;
	float Highest = 0;
	for (ACharacter* Toy : W->GetToys())
	{
		if (CanSee(Toy))
		{
			const float Speed = Toy->GetVelocity().Size();
			const float Rate = StillRate + MoveRate * FMath::Clamp(Speed / 300.f, 0.f, 1.f);
			W->Notice(Toy, Dt * Rate * (State == EShelfLifeDeviceState::Investigate || State == EShelfLifeDeviceState::Notice ? 1.3f : 1.f), TEXT("The Lensling"), this);
			const float S = W->GetSuspicion(Toy);
			if (S >= Highest) { Highest = S; Spotted = Toy; }
		}
	}

	// --- state machine (Docs/04): Scanning -> Notice -> Investigate -> Search -> Reset
	FShelfLifeClue Clue;
	switch (State)
	{
	case EShelfLifeDeviceState::Scanning:
	case EShelfLifeDeviceState::Dormant:
		TargetYaw = SweepYaw();
		if (Spotted && Highest > .3f)
		{
			InvestigateAt = Spotted->GetActorLocation();
			SetState(EShelfLifeDeviceState::Notice);
		}
		else if (W->GetBestClue(GetActorLocation(), ViewDistance * 1.3f, Clue) && W->Now() - Clue.Time < 1.f)
		{
			InvestigateAt = Clue.Location;
			SetState(EShelfLifeDeviceState::Notice);
		}
		break;
	case EShelfLifeDeviceState::Notice:   // head pauses before it turns (the tell)
		if (Spotted) InvestigateAt = Spotted->GetActorLocation();
		if (StateAge > .6f) SetState(EShelfLifeDeviceState::Investigate);
		break;
	case EShelfLifeDeviceState::Investigate:
	{
		if (Spotted) { InvestigateAt = Spotted->GetActorLocation(); StateAge = FMath::Min(StateAge, 1.5f); }
		TargetYaw = YawToward(InvestigateAt);
		const bool bRepeatDecoy = W->CountRecentDecoysNear(InvestigateAt, 400.f, 30.f) >= 3;
		if (StateAge > (bRepeatDecoy ? 1.2f : 3.f)) SetState(EShelfLifeDeviceState::Search);
		if (W->GetBestClue(GetActorLocation(), ViewDistance * 1.3f, Clue) && Clue.Type == EShelfLifeStimulus::Decoy && W->Now() - Clue.Time < .6f)
		{
			InvestigateAt = Clue.Location;   // the ticking toy keeps pulling its gaze
			StateAge = FMath::Min(StateAge, 1.f);
		}
		break;
	}
	case EShelfLifeDeviceState::Search:
		TargetYaw = YawToward(InvestigateAt) + 15.f * FMath::Sin(StateAge * 2.5f);
		if (StateAge > 2.5f) SetState(EShelfLifeDeviceState::Reset);
		break;
	case EShelfLifeDeviceState::Reset:
		TargetYaw = SweepYaw();
		if (StateAge > 1.f) SetState(EShelfLifeDeviceState::Scanning);
		break;
	}

	if (!Holder.IsValid())
	{
		const float TurnSpeed = State == EShelfLifeDeviceState::Scanning ? 12.f : (State == EShelfLifeDeviceState::Notice ? 1.f : 3.f);
		Yaw = FMath::FInterpTo(Yaw, TargetYaw, Dt, TurnSpeed);
	}
	HeadPivot->SetRelativeRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-PitchDown)));

	// --- the clock's pendulum stopped (brake chained): the Lensling nods off - eye dims, head droops, light fades.
	bool bStopped = false;
	for (TActorIterator<AShelfLifePendulumBrake> It(GetWorld()); It; ++It) if (It->IsHeld()) bStopped = true;
	const float DozeBefore = Doze;
	Doze = FMath::FInterpConstantTo(Doze, bStopped ? 1.f : 0.f, Dt, bStopped ? .8f : 2.f);
	if (DozeBefore <= .5f && Doze > .5f)
	{
		W->Message(LOCTEXT("LensDoze", "The clock stopped - the Lensling dozes off. Its side of the hall is safe!"), ShelfLifeColors::Mint, 3.f);
		USoundLibrary::PlayAt(this, TEXT("SFX_Lensling_Doze"), GetFocusLocation(), 1.f);
		FShelfLifeFX::Sparkle(this, GetFocusLocation(), ShelfLifeColors::Plum, 14, 30);
	}
	if (DozeBefore > .5f && Doze <= .5f) FShelfLifeFX::Click(this, Head->GetComponentLocation(), GetLookDirection(), ShelfLifeColors::Gold);
	if (Doze > 0.f)
	{
		HeadPivot->SetRelativeRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-PitchDown - 30.f * Doze)));
	}

	// --- tells: iris + beam colour by state and suspicion
	FLinearColor Tell = ShelfLifeColors::Mint;
	if (State == EShelfLifeDeviceState::Notice || State == EShelfLifeDeviceState::Search) Tell = ShelfLifeColors::Gold;
	if (State == EShelfLifeDeviceState::Investigate || Highest > .6f) Tell = ShelfLifeColors::Berry;
	Beam->SetLightColor(Tell);
	Beam->SetIntensity((5000.f + 9000.f * Highest) * (1.f - Doze));
	if (IrisGlow)
	{
		IrisGlow->SetVectorParameterValue(TEXT("BaseColor"), Tell);
		IrisGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), (6.f + 10.f * Highest) * (1.f - .95f * Doze));
	}
	Cone->SetVisibility(Doze < .98f);
	if (!ScanLoop) ScanLoop = USoundLibrary::PlayLoop(Head, TEXT("SFX_Lensling_Scan_Loop"), .3f);
	if (ScanLoop) ScanLoop->SetVolumeMultiplier(.3f * (1.f - Doze));
	// Searchlight cone from the lens to where it lands: you can see exactly what the Lensling sees.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LenslingGaze), false, this);
	for (ACharacter* Toy : W->GetToys()) Params.AddIgnoredActor(Toy);
	const FVector Eye = Cone->GetComponentLocation();
	const float Reach = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + GetLookDirection() * ViewDistance, ECC_Visibility, Params) ? Hit.Distance + 40.f : ViewDistance;
	Cone->UpdateCone(Reach, ViewHalfAngle, Tell, 3.f + 6.f * Highest);
	ShelfLife::ShowAlert(Alert, State, this);
	W->ReportState(State, TEXT("LENSLING"));
}

float AShelfLifeLenslingCamera::GetHoldFraction() const
{
	if (!Holder.IsValid())
	{
		return -1.f;
	}
	// A braced holder (Tock bracing) keeps the camera pinned twice as long.
	const float Limit = HoldBreakSeconds * (Holder->ActorHasTag(TEXT("Braced")) ? 2.f : 1.f);
	return FMath::Clamp(1.f - HeldFor / FMath::Max(Limit, .01f), 0.f, 1.f);
}

#undef LOCTEXT_NAMESPACE
