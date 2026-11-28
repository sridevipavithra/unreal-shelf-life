#include "Characters/ShelfLifeWindUpDecoy.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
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
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

AShelfLifeWindUpDecoy::AShelfLifeWindUpDecoy()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeRotation(FRotator(0, -90, 0));   // assets face +Y; the mouse runs along actor +X
}

void AShelfLifeWindUpDecoy::Launch(FVector Direction, float Speed)
{
	if (!Mesh->GetStaticMesh())
	{
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Props/Watchwork/SM_Item_WindUpMouse.SM_Item_WindUpMouse"), nullptr, LOAD_NoWarn));
	}
	Velocity = Direction.GetSafeNormal2D() * Speed;
}

void AShelfLifeWindUpDecoy::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	FVector Loc = GetActorLocation();
	FHitResult Hit;
	SetActorLocation(Loc + Velocity * Dt, true, &Hit);
	if (Hit.bBlockingHit)
	{
		Velocity = Velocity.MirrorByVector(Hit.ImpactNormal.GetSafeNormal2D()) * .7f;
	}
	Velocity *= FMath::Max(0.f, 1.f - Dt * .35f);
	if (!Velocity.IsNearlyZero(5.f)) SetActorRotation(FRotator(0, Velocity.Rotation().Yaw, 0));
	FHitResult Floor;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyFloor), false, this);
	Loc = GetActorLocation();
	if (GetWorld()->LineTraceSingleByChannel(Floor, Loc + FVector(0, 0, 40), Loc - FVector(0, 0, 300), ECC_Visibility, Params))
	{
		SetActorLocation(FVector(Loc.X, Loc.Y, Floor.ImpactPoint.Z + 1));
	}
	else
	{
		SetActorLocation(Loc - FVector(0, 0, 400 * Dt));
	}
	Mesh->SetRelativeRotation(FRotator(0, -90, 4.f * FMath::Sin(Age * 30.f)));
	TickAt -= Dt;
	if (TickAt <= 0 && Age < Duration)
	{
		TickAt = .5f;
		const bool bTick = FMath::Fmod(Age, 1.f) < .5f;
		FShelfLifeFX::TickPulse(this, GetActorLocation(), bTick ? ShelfLifeColors::Mint : ShelfLifeColors::Gold, 160);
		if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->ReportStimulus(EShelfLifeStimulus::Decoy, GetActorLocation(), .75f, TEXT("wind-up mouse"));
	}
	if (Age > Duration)
	{
		const float K = FMath::Clamp(1.f - (Age - Duration) / .4f, 0.f, 1.f);
		SetActorScale3D(FVector(FMath::Max(K, .01f)));
		if (K <= 0)
		{
			FShelfLifeFX::Sparkle(this, GetActorLocation(), ShelfLifeColors::Gold, 14, 10);
			Destroy();
		}
	}
}
