#include "Puzzle/ShelfLifeShutter.h"
#include "Puzzle/ShelfLifeWindingKey.h"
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
#include "Puzzle/ShelfLifeShutterHandle.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "ShelfLifeLog.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeShutter::AShelfLifeShutter()
{
	KeySlot = CreateDefaultSubobject<USceneComponent>(TEXT("KeySlot"));
	KeySlot->SetupAttachment(Root);
	KeyPost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyPost"));
	KeyPost->SetupAttachment(Root);
	KeyPost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	KeyGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyGlow"));
	KeyGlow->SetupAttachment(Root);
	KeyGlow->SetLightColor(ShelfLifeColors::Gold);
	KeyGlow->SetAttenuationRadius(300.f);
	KeyGlow->SetCastShadows(false);
	KeyGlow->SetIntensity(0.f);
	UseRange = 320.f;
	bTockCanUse = true;   // Tock carries the key now (he grabbed it) - he puts it in
}

bool AShelfLifeShutter::CanInteract(const ACharacter* User, bool bByChain) const
{
	const UShelfLifeWatchwork* W = Watchwork();
	return !bKeyIn && W && W->Key.IsValid() && W->Key->GetCarrier() == User && Super::CanInteract(User, bByChain);
}

FText AShelfLifeShutter::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return LOCTEXT("InsertKey", "Insert the winding key");
}

void AShelfLifeShutter::Interact(ACharacter* User, bool bByChain)
{
	UShelfLifeWatchwork* W = Watchwork();
	if (!W || !W->Key.IsValid()) return;
	W->Key->Insert(KeySlot);
	USoundLibrary::PlayAt(this, TEXT("SFX_Key_Pickup"), KeySlot->GetComponentLocation(), .7f, .8f);
	bKeyIn = true;
	W->AddMeter(.15f, TEXT("key inserted"));
	W->Message(LOCTEXT("KeyIn", "Key in! Now pull BOTH handles within a few seconds of each other."), ShelfLifeColors::Gold, 5.f);
}

float AShelfLifeShutter::GetWindow() const
{
	return bSoloAssist ? Window * 2.f : Window;
}

void AShelfLifeShutter::HandlePulled()
{
	UShelfLifeWatchwork* W = Watchwork();
	if (!bKeyIn)
	{
		for (AShelfLifeShutterHandle* H : Handles) if (H) H->ResetHandle();
		if (W) W->Message(LOCTEXT("Locked", "The shutter is locked - insert the winding key first."), ShelfLifeColors::Cream, 3.f);
		return;
	}
	for (AShelfLifeShutterHandle* H : Handles)
	{
		if (H && !H->IsPulled())
		{
			if (W) W->Message(FText::Format(LOCTEXT("OneMore", "One handle down - pull the other within {0} seconds!"), FText::AsNumber(FMath::RoundToInt(GetWindow()))), ShelfLifeColors::Gold, 2.5f);
			return;
		}
	}
	bOpen = true;
	ClosedLocation = Mesh->GetRelativeLocation();
	USoundLibrary::PlayAt(this, TEXT("SFX_Shutter_Open"), GetActorLocation() + FVector(0, 0, 200.f), 1.f, .85f);
	if (W)
	{
		W->bEscaped = true;
		W->Message(LOCTEXT("Escaped", "The shutter rolls up - Pip and Tock escape the Clock Gallery!"), ShelfLifeColors::Gold, 8.f);
	}
	FShelfLifeFX::Celebrate(this, GetActorLocation() + FVector(0, 0, 100));
	UE_LOG(LogShelfLife, Log, TEXT("Clock Gallery complete"));
}

void AShelfLifeShutter::BeginPlay()
{
	Super::BeginPlay();
	// The key slot sits on a little brass post in the doorway, midway between the two handles - you can't miss it.
	if (Handles.Num() >= 2 && Handles[0] && Handles[1])
	{
		FVector Mid = (Handles[0]->GetActorLocation() + Handles[1]->GetActorLocation()) * .5f;
		FHitResult Floor;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(KeyPostFloor), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Floor, Mid + FVector(0, 0, 200), Mid - FVector(0, 0, 400), ECC_Visibility, Q)) Mid.Z = Floor.ImpactPoint.Z;
		if (UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
		{
			KeyPost->SetStaticMesh(Cyl);
			KeyPost->SetWorldLocation(Mid + FVector(0, 0, 30.f));
			KeyPost->SetWorldScale3D(FVector(.22f, .22f, .6f));   // 22 cm wide, 60 cm tall
			if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
			{
				UMaterialInstanceDynamic* M = KeyPost->CreateDynamicMaterialInstance(0, Base);
				M->SetVectorParameterValue(TEXT("Color"), ShelfLifeColors::Gold);
			}
		}
		KeySlot->SetWorldLocation(Mid + FVector(0, 0, 64.f));
		KeyGlow->SetWorldLocation(Mid + FVector(0, 0, 90.f));
		FocusOffset = GetActorTransform().InverseTransformPosition(KeySlot->GetComponentLocation());
	}
}

void AShelfLifeShutter::Tick(float Dt)
{
	Super::Tick(Dt);
	// Waiting for the key (someone carries it): the post pulses gold and sparkles.
	const UShelfLifeWatchwork* W = Watchwork();
	const bool bWaiting = !bKeyIn && W && W->Key.IsValid() && W->Key->GetCarrier();
	GlowClock += Dt;
	KeyGlow->SetIntensity(bWaiting ? 3000.f + 2000.f * FMath::Sin(GlowClock * 5.f) : 0.f);
	if (bWaiting && FMath::Fmod(GlowClock, .3f) < Dt) FShelfLifeFX::Sparkle(this, KeySlot->GetComponentLocation(), ShelfLifeColors::Gold, 3, 20);
	if (bOpen && Lift < 650.f)
	{
		Lift = FMath::Min(650.f, Lift + Dt * 260.f);
		Mesh->SetRelativeLocation(ClosedLocation + FVector(0, 0, Lift));
	}
}

#undef LOCTEXT_NAMESPACE
