#include "Puzzle/ShelfLifeLaserTrap.h"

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
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Puzzle/ShelfLifeLaserLever.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"

AShelfLifeLaserTrap::AShelfLifeLaserTrap()
{
	PrimaryActorTick.bCanEverTick = true;
	// (playtest: no longer a time-lock target - two levers switch it off; the time lock is for the sentry)
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	auto MakePart = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(GetRootComponent());
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	};
	PostA = MakePart(TEXT("PostA"));
	PostB = MakePart(TEXT("PostB"));
	Beam = MakePart(TEXT("Beam"));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetRelativeLocation(FVector(0, 0, 30));
	Glow->SetLightColor(FLinearColor(1.f, .08f, .05f));
	Glow->SetIntensity(3000.f);
	Glow->SetAttenuationRadius(260.f);
	Glow->SetCastShadows(false);
}

void AShelfLifeLaserTrap::BeginPlay()
{
	Super::BeginPlay();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	const float Half = Width * .5f;
	for (UStaticMeshComponent* P : { PostA.Get(), PostB.Get() })
	{
		P->SetStaticMesh(Cube);
		P->SetRelativeScale3D(FVector(.12f, .12f, .6f));   // 12 x 12 x 60 cm brass posts
		if (Base) { UMaterialInstanceDynamic* M = P->CreateDynamicMaterialInstance(0, Base); M->SetVectorParameterValue(TEXT("Color"), ShelfLifeColors::Gold); }
	}
	PostA->SetRelativeLocation(FVector(0, -Half, 30));
	PostB->SetRelativeLocation(FVector(0, Half, 30));
	Beam->SetStaticMesh(Cyl);
	Beam->SetRelativeRotation(FRotator(0, 0, 90));                       // cylinder axis along local Y
	Beam->SetRelativeLocation(FVector(0, 0, 35));
	Beam->SetRelativeScale3D(FVector(.03f, .03f, Width / 100.f));
	if (Base) { UMaterialInstanceDynamic* M = Beam->CreateDynamicMaterialInstance(0, Base); M->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .05f, .03f)); }
}

void AShelfLifeLaserTrap::Tick(float Dt)
{
	Super::Tick(Dt);
	// Steady beam; off while anyone holds a lever (playtest: the blinking + time lock read badly).
	bool bLever = false;
	for (TActorIterator<AShelfLifeLaserLever> L(GetWorld()); L; ++L) if (L->IsHeld()) bLever = true;
	const bool bFrozen = bLever;
	const bool bNowOn = !bLever;
	if (bNowOn != bOn)
	{
		bOn = bNowOn;
		Beam->SetVisibility(bOn);
		Glow->SetIntensity(bOn ? 3000.f : (bFrozen ? 0.f : 400.f));
		if (bOn) USoundLibrary::PlayAt(this, TEXT("SFX_Chain_Throw"), GetActorLocation(), .15f, 2.2f);
	}
	if (!bOn) return;
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W || W->bCaught) return;
	const FVector A = GetActorTransform().TransformPosition(FVector(0, -Width * .5f, 35));
	const FVector B = GetActorTransform().TransformPosition(FVector(0, Width * .5f, 35));
	for (ACharacter* Toy : W->GetToys())
	{
		if (!Toy || W->IsCarried(Toy)) continue;
		const FVector C = Toy->GetActorLocation();
		const float R = Toy->GetSimpleCollisionRadius() + 6.f, H = Toy->GetSimpleCollisionHalfHeight();
		const FVector OnBeam = FMath::ClosestPointOnSegment(FVector(C.X, C.Y, A.Z), A, B);
		if (FVector::Dist2D(OnBeam, C) < R && FMath::Abs(A.Z - C.Z) < H + 4.f)
		{
			W->Catch(Toy, TEXT("The laser trap"));
			return;
		}
	}
}
