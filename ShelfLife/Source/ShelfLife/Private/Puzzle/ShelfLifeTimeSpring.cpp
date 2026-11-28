#include "Puzzle/ShelfLifeTimeSpring.h"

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
#include "FX/RingPulseActor.h"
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
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeTimeSpring::AShelfLifeTimeSpring()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetRelativeLocation(FVector(0, 0, 40));
	Glow->SetIntensity(4000.f);
	Glow->SetAttenuationRadius(420.f);
	Glow->SetLightColor(ShelfLifeColors::Gold);
	Glow->SetCastShadows(false);
}

void AShelfLifeTimeSpring::BeginPlay()
{
	Super::BeginPlay();
	// Playtest: an hourglass reads as "time" - the shop's hourglass, sized to ~45 cm tall whatever its authored size.
	if (UStaticMesh* Glass = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Environment/Dressing/SM_Env_Hourglass_A.SM_Env_Hourglass_A")))
	{
		Mesh->SetStaticMesh(Glass);
		const float H = FMath::Max(1.f, Glass->GetBoundingBox().GetSize().Z);
		Mesh->SetWorldScale3D(FVector(45.f / H));
	}
}

void AShelfLifeTimeSpring::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bTaken) return;
	Clock += Dt;
	Mesh->SetRelativeLocation(FVector(0, 0, 30.f + 8.f * FMath::Sin(Clock * 2.4f)));
	Mesh->SetRelativeRotation(FRotator(0, Clock * 90.f, 0));
	Glow->SetIntensity(2000.f + 900.f * FMath::Sin(Clock * 3.f));
	if (FMath::Fmod(Clock, .35f) < Dt) FShelfLifeFX::Sparkle(this, GetActorLocation() + FVector(0, 0, 40), ShelfLifeColors::Gold, 3, 18);
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W || !W->Tock.IsValid()) return;
	// Tock walks into it - or Pip with Tock riding on his cap.
	const ACharacter* T = W->Tock.Get();
	// (Playtest: no magnet - Tock walks right up to it. It sits on the path in the corridor mouth.)
	const FVector At = GetActorLocation();
	const bool bTock = FVector::Dist2D(T->GetActorLocation(), At) < 70.f;   // walk into it
	const bool bRide = W->IsCarried(T) && W->Pip.IsValid() && FVector::Dist2D(W->Pip->GetActorLocation(), At) < 70.f;
	if (!bTock && !bRide) return;
	bTaken = true;
	W->bTimeLockUnlocked = true;
	Mesh->SetVisibility(false);
	Glow->SetVisibility(false);
	FShelfLifeFX::Sparkle(this, At + FVector(0, 0, 40), ShelfLifeColors::Gold, 40, 60);
	ARingPulseActor::Spawn(this, At + FVector(0, 0, 5), FVector::UpVector, 10, 180, .5f, ShelfLifeColors::Gold, 8, .05f, .08f);
	USoundLibrary::PlayAt(this, TEXT("SFX_Key_Pickup"), At, .9f, 1.3f);
	USoundLibrary::PlayAt(this, TEXT("SFX_TimeLock"), At, .5f, 1.4f);
	W->Message(LOCTEXT("SpringTaken", "Tock found a time spring - he can freeze gadgets now!"), ShelfLifeColors::Gold, 3.f);
}

#undef LOCTEXT_NAMESPACE
