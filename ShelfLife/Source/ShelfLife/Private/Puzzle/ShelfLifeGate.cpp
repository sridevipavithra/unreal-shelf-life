#include "Puzzle/ShelfLifeGate.h"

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
#include "Puzzle/ShelfLifePendulumBrake.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"

AShelfLifeGate::AShelfLifeGate()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCanEverAffectNavigation(false);   // the nav mesh runs through: paths exist once it opens
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Mesh);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(0.f);
	Glow->SetAttenuationRadius(500.f);
	Glow->SetCastShadows(false);
	Glow->SetLightColor(ShelfLifeColors::Mint);
}

bool AShelfLifeGate::ConditionMet() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	switch (OpensWhen)
	{
	case EShelfLifeGateOpens::TockCarried: return W && W->Tock.IsValid() && W->IsCarried(W->Tock.Get());
	case EShelfLifeGateOpens::BrakeHeld:
		for (TActorIterator<AShelfLifePendulumBrake> It(GetWorld()); It; ++It) { if (It->IsHeld()) return true; }
		return false;
	case EShelfLifeGateOpens::KeyTaken: return W && W->bKeyTaken;
	default: return false;
	}
}

FVector AShelfLifeGate::GetViewPoint() const
{
	return (Rest.IsZero() ? GetActorLocation() : Rest) + FVector(0, 0, 120.f);
}

void AShelfLifeGate::Open()
{
	if (bOpen) return;
	bOpen = true;
	Age = 0;
	if (Rest.IsZero()) Rest = GetActorLocation();
	FShelfLifeFX::Sparkle(this, Rest + FVector(0, 0, 150.f), ShelfLifeColors::Mint, 40, 160);
	USoundLibrary::PlayAt(this, TEXT("SFX_Gate_Open"), Rest + FVector(0, 0, 150.f), 1.f);
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->AddMeter(.15f, TEXT("gate"));
}

void AShelfLifeGate::Tick(float Dt)
{
	Super::Tick(Dt);
	if (Rest.IsZero()) Rest = GetActorLocation();
	if (!bOpen && ConditionMet()) Open();
	if (!bOpen) return;
	Age += Dt;
	const float T = FMath::Clamp(Age / FMath::Max(.1f, OpenSeconds), 0.f, 1.f);
	const float E = T * T * (3 - 2 * T);
	// A little shudder before it drops, then it sinks away; the mint glow marks the way through.
	const float Shudder = Age < .35f ? FMath::Sin(Age * 90.f) * 3.f : 0.f;
	SetActorLocation(Rest + FVector(Shudder, 0, -SinkDepth * E));
	Glow->SetWorldLocation(Rest + FVector(0, 0, 160.f));
	Glow->SetIntensity(FMath::Lerp(0.f, 18.f, FMath::Clamp(Age * 2.f, 0.f, 1.f)));
	if (T >= 1.f) Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
