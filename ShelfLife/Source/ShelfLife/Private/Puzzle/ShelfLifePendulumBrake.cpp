#include "Puzzle/ShelfLifePendulumBrake.h"
#include "FX/RingPulseActor.h"
#include "Interaction/ShelfLifeInteractable.h"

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
#include "Props/SwingingPropActor.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

void AShelfLifePendulumBrake::BeginPlay()
{
	Super::BeginPlay();
	// Mount it on the clock case: from where it was placed, find the case surface toward the pendulum and sit on it,
	// facing out (playtest: it floated next to the clock, so grappling it didn't read as stopping the pendulum).
	if (Pendulum)
	{
		const FVector From = GetActorLocation();
		const FVector To(Pendulum->GetActorLocation().X, Pendulum->GetActorLocation().Y, From.Z);
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BrakeMount), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q) && Hit.Distance < 400.f)
		{
			SetActorLocationAndRotation(Hit.ImpactPoint + Hit.ImpactNormal * 6.f, FRotator(0, Hit.ImpactNormal.Rotation().Yaw, 0));
		}
	}
}

AShelfLifePendulumBrake::AShelfLifePendulumBrake()
{
	bPipCanUse = false;
	bTockCanUse = false;
	bChainTarget = true;
	GazeShadow = CreateDefaultSubobject<UBoxComponent>(TEXT("GazeShadow"));
	GazeShadow->SetupAttachment(Root);
	GazeShadow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GazeShadow->SetBoxExtent(FVector(300, 300, 300));
	GazeShadow->ShapeColor = FColor(120, 90, 255);
	GazeShadow->SetUsingAbsoluteLocation(true);
	GazeShadow->SetUsingAbsoluteRotation(true);
}

FText AShelfLifePendulumBrake::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return IsHeldBy(User) ? LOCTEXT("ReleaseBrake2", "Safe to let go now") : LOCTEXT("HoldBrake", "Chain: hold the pendulum brake");
}

void AShelfLifePendulumBrake::Interact(ACharacter* User, bool bByChain)
{
	if (IsHeldBy(User))
	{
		ReleaseInteract(User);
		return;
	}
	if (Holder.IsValid()) return;
	Holder = User;
	HeldFor = 0;
	SqueakAt = 1.f;
	if (Pendulum) Pendulum->SetSwinging(false);
	USoundLibrary::PlayAt(this, TEXT("SFX_Pendulum_Brake"), GetFocusLocation(), .9f);
	if (UShelfLifeWatchwork* W = Watchwork())
	{
		W->SetGazeShadow(GazeShadow, true);
		W->AddMeter(.15f, TEXT("brake held"));
		W->Message(LOCTEXT("BrakeHeld", "Tock holds the brake - the stopped pendulum blocks the Lensling's view of the cabinet!"), ShelfLifeColors::Mint);
	}
	FShelfLifeFX::Click(this, GetFocusLocation(), GetActorRightVector(), ShelfLifeColors::Mint);
	if (Pendulum)
	{
		// (playtest: the ring at the pendulum read as a marker in the wrong place - the brake itself glows instead)
	}
}

void AShelfLifePendulumBrake::ReleaseInteract(ACharacter* User)
{
	if (!Holder.IsValid() || (User && Holder.Get() != User)) return;
	Holder.Reset();
	if (bJammed) return;   // the crank is wound: the pendulum stays stopped and keeps the Lensling dozing
	if (Pendulum) Pendulum->SetSwinging(true);
	if (UShelfLifeWatchwork* W = Watchwork())
	{
		W->SetGazeShadow(GazeShadow, false);
		W->Message(LOCTEXT("BrakeReleased", "The pendulum swings free again."), ShelfLifeColors::Cream, 2.5f);
	}
	if (Notch.IsValid()) Notch->Release(.3f);
}

void AShelfLifePendulumBrake::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Holder.IsValid())
	{
		return;
	}
	HeldFor += Dt;
	if (FVector::Dist(Holder->GetActorLocation(), GetFocusLocation()) > 1200.f)
	{
		ReleaseInteract(Holder.Get());
		return;
	}
	if (Pendulum && Pendulum->Mesh)
	{
		FRotator R = Pendulum->Mesh->GetRelativeRotation();
		FRotator::FReal& A = Pendulum->Axis == ESwingAxis::Pitch ? R.Pitch : (Pendulum->Axis == ESwingAxis::Yaw ? R.Yaw : R.Roll);
		A = FMath::FInterpTo(A, NotchAngle, Dt, 6.f);
		Pendulum->Mesh->SetRelativeRotation(R);
	}
	// Rising metallic squeak: little brass sparks at the hook, a faint sound clue.
	SqueakAt -= Dt;
	if (SqueakAt <= 0)
	{
		SqueakAt = FMath::Max(.35f, 1.3f - HeldFor * .08f);
		FShelfLifeFX::Sparkle(this, GetFocusLocation(), ShelfLifeColors::Brass, 8, 6);
		if (UShelfLifeWatchwork* W = Watchwork()) W->ReportStimulus(EShelfLifeStimulus::Sound, GetFocusLocation(), .12f + HeldFor * .01f, TEXT("brake squeak"));
	}
}

#undef LOCTEXT_NAMESPACE
