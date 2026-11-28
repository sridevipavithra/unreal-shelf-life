#include "Puzzle/ShelfLifeGravityZone.h"
#include "FX/RingPulseActor.h"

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
#include "FX/ParticleBurstActor.h"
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

AShelfLifeGravityZone::AShelfLifeGravityZone()
{
	PrimaryActorTick.bCanEverTick = true;
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("GravityBounds"));
	SetRootComponent(Bounds);
	Bounds->SetBoxExtent(FVector(300));
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->ShapeColor = FColor(160, 110, 255);
}

float AShelfLifeGravityZone::GetTopZ() const
{
	return Bounds->GetComponentLocation().Z + Bounds->GetScaledBoxExtent().Z;
}

bool AShelfLifeGravityZone::Contains(FVector Point, float Margin) const
{
	const FVector Local = Bounds->GetComponentTransform().InverseTransformPosition(Point);
	const FVector E = Bounds->GetUnscaledBoxExtent() + FVector(Margin) / Bounds->GetComponentScale().GetAbs().ComponentMax(FVector(.01f));
	return FMath::Abs(Local.X) <= E.X && FMath::Abs(Local.Y) <= E.Y && FMath::Abs(Local.Z) <= E.Z;
}

void AShelfLifeGravityZone::BeginPlay()
{
	Super::BeginPlay();
	// Make the zone readable: a plum "pad" where you step in and glowing rings climbing the wall.
	const FVector Down = GravityDirection.GetSafeNormal();
	const FVector E = Bounds->GetScaledBoxExtent();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GravityMarkers), false, this);
	const FVector Base = GetActorLocation() - FVector(0, 0, E.Z - 20.f);
	FVector Wall = Base + Down * 300.f;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Base, Base + Down * 2000.f, ECC_Visibility, Params)) Wall = Hit.ImpactPoint;
	FHitResult Floor;
	FVector Pad = Base;
	if (GetWorld()->LineTraceSingleByChannel(Floor, Base + FVector(0, 0, 50), Base - FVector(0, 0, 500), ECC_Visibility, Params)) Pad = Floor.ImpactPoint;
	// Mild pulsing honeycomb: a panel up the wall it lets you walk on, and a small pad where you step in.
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Hex = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/FX/M_FX_Honeycomb.M_FX_Honeycomb"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	auto Panel = [&](FVector Center, FVector Normal, FVector UpAxis, float SizeU, float SizeV)
	{
		if (!Plane || !Hex) return;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Plane);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
		C->RegisterComponent();
		C->SetWorldLocationAndRotation(Center + Normal * 3.f, FRotationMatrix::MakeFromZX(Normal, UpAxis).Rotator());
		C->SetWorldScale3D(FVector(SizeU / 100.f, SizeV / 100.f, 1.f));
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Hex, this);
		M->SetScalarParameterValue(TEXT("CellsU"), SizeV / 45.f);   // ~45 cm cells (shop is 4x scale); plane UVs run V along X
		M->SetScalarParameterValue(TEXT("CellsV"), SizeU / 45.f);
		C->SetMaterial(0, M);
		Panels.Add(C);
	};
	const FVector Across = FVector::CrossProduct(Down, FVector::UpVector).GetSafeNormal();
	const float Width = 2.f * FMath::Abs(FVector::DotProduct(GetActorTransform().TransformVectorNoScale(FVector(E.X, 0, 0)), Across))
		+ 2.f * FMath::Abs(FVector::DotProduct(GetActorTransform().TransformVectorNoScale(FVector(0, E.Y, 0)), Across));
	const float Height = bCrossing ? 2.f * E.Z : 900.f;
	Panel(FVector(Wall.X, Wall.Y, Pad.Z + Height * .5f), -Down, FVector::UpVector, Height, FMath::Clamp(Width, 200.f, 900.f));
	Panel(Pad + FVector(0, 0, 1.f), FVector::UpVector, Down, 260.f, 260.f);
}

void AShelfLifeGravityZone::Tick(float Dt)
{
	Super::Tick(Dt);
	Clock += Dt;
	// Gentle plum/fairy motes drifting "down" the zone's gravity so players can read it.
	MoteAt -= Dt;
	if (MoteAt > 0) return;
	MoteAt = .1f;
	const FVector E = Bounds->GetScaledBoxExtent();
	const FVector P = GetActorTransform().TransformPosition(FVector(FMath::FRandRange(-E.X, E.X), FMath::FRandRange(-E.Y, E.Y), FMath::FRandRange(-E.Z, E.Z)) / GetActorScale3D());
	FParticleBurstParams Mote;
	Mote.Count = 2;
	Mote.Direction = GravityDirection;
	Mote.Spread = 10;
	Mote.Speed = FVector2D(30, 70);
	Mote.Life = FVector2D(1.2f, 2.f);
	Mote.Size = FVector2D(3.f, 6.f);
	Mote.Color = ShelfLifeColors::Plum;
	Mote.EndColor = ShelfLifeColors::Fairy;
	Mote.Drag = .2f;
	Mote.Intensity = 1.f;
	AParticleBurstActor::Burst(this, P, Mote);
}
