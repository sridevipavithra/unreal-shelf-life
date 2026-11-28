#include "Puzzle/ShelfLifeLaserLever.h"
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
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeLaserLever::AShelfLifeLaserLever()
{
	PrimaryActorTick.bCanEverTick = true;
	bPipCanUse = true;
	bTockCanUse = true;
	bChainTarget = false;
	UseRange = 170.f;
	SwitchBox = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwitchBox"));
	SwitchBox->SetupAttachment(GetRootComponent());
	SwitchBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AShelfLifeLaserLever::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// A toy-sized switch: a brass box (24 x 14 x 30 cm) with a red toggle that flips up while held.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Paint = [Base](UStaticMeshComponent* C, const FLinearColor& Col)
	{
		if (!Base) return;
		UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Base);
		M->SetVectorParameterValue(TEXT("Color"), Col);
	};
	SwitchBox->SetStaticMesh(Cube);
	SwitchBox->SetRelativeLocation(FVector(0, 0, 15.f));
	SwitchBox->SetRelativeScale3D(FVector(.14f, .24f, .30f) / GetActorScale3D());
	Paint(SwitchBox, ShelfLifeColors::Gold);
	if (Mesh)
	{
		Mesh->SetStaticMesh(Cyl);
		Mesh->SetRelativeLocation(FVector(9.f, 0, 20.f));
		Mesh->SetRelativeScale3D(FVector(.05f, .05f, .16f) / GetActorScale3D());
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Paint(Mesh, ShelfLifeColors::Berry);
	}
	FocusOffset = FVector(0, 0, 20.f);
}

bool AShelfLifeLaserLever::CanInteract(const ACharacter* User, bool bByChain) const
{
	return !bByChain && (!Holder.IsValid() || Holder.Get() == User) && Super::CanInteract(User, bByChain);
}

FText AShelfLifeLaserLever::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return Holder.Get() == User ? LOCTEXT("LeverLetGo", "Let go of the lever") : LOCTEXT("LeverHold", "Hold the lever - laser off");
}

void AShelfLifeLaserLever::Interact(ACharacter* User, bool bByChain)
{
	if (Holder.Get() == User) { Holder.Reset(); return; }
	if (Holder.IsValid()) return;
	Holder = User;
	USoundLibrary::PlayAt(this, TEXT("SFX_Chain_Pull"), GetFocusLocation(), .5f, 1.1f);
	FShelfLifeFX::Click(this, GetFocusLocation(), GetActorRightVector(), ShelfLifeColors::Mint);
}

void AShelfLifeLaserLever::Tick(float Dt)
{
	Super::Tick(Dt);
	// Held only while the holder stays right by it (walk away = let go).
	if (Holder.IsValid() && FVector::Dist2D(Holder->GetActorLocation(), GetActorLocation()) > 160.f) Holder.Reset();
	Tilt = FMath::FInterpTo(Tilt, Holder.IsValid() ? 70.f : 20.f, Dt, 12.f);   // toggle: down = laser on, up = held (off)
	if (Mesh) Mesh->SetRelativeRotation(FRotator(-Tilt, 0, 0));
}

#undef LOCTEXT_NAMESPACE
