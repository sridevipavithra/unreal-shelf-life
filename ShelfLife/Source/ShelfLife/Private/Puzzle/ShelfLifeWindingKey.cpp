#include "Puzzle/ShelfLifeWindingKey.h"
#include "Interaction/ShelfLifeInteractable.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "AnimationRuntime.h"
#include "Assets/SoundLibrary.h"
#include "CableComponent.h"
#include "Camera/CameraComponent.h"
#include "Characters/ShelfLifePipAbilityComponent.h"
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
#include "FX/ScreenEffectsSubsystem.h"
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

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeWindingKey::AShelfLifeWindingKey()
{
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FocusOffset = FVector(0, 0, 10);
	UseRange = 200.f;
}

bool AShelfLifeWindingKey::CanInteract(const ACharacter* User, bool bByChain) const
{
	// Once taken it's carried and inserted as before; in the cabinet it's out of reach - Tock jumps for it.
	return false;
}

FText AShelfLifeWindingKey::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return LOCTEXT("TakeKey", "Take the winding key");
}

void AShelfLifeWindingKey::Interact(ACharacter* User, bool bByChain)
{
	FlyFrom = Mesh->GetComponentLocation();   // it flies from here to Pip's back (Tick)
	USoundLibrary::PlayAt(this, TEXT("SFX_Key_Pickup"), FlyFrom, .8f);
	FlyAge = 0.f;
	if (UShelfLifePipAbilityComponent* A = User ? User->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr) A->React(true);
	Carrier = User;
	USkeletalMeshComponent* Visual = URetargetedVisualLibrary::GetVisual(User);
	if (Visual && Visual->DoesSocketExist(TEXT("Key")))
	{
		AttachToComponent(Visual, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("Key"));
	}
	else
	{
		AttachToActor(User, FAttachmentTransformRules::KeepWorldTransform);
		SetActorRelativeLocation(FVector(-28, 0, 15));
		SetActorRelativeRotation(FRotator(0, 90, 0));
	}
	SetActorScale3D(FVector(.32f));   // was .6 - far too big on Pip's back
	FShelfLifeFX::Sparkle(this, FlyFrom, ShelfLifeColors::Gold, 30, 20);
	if (UShelfLifeWatchwork* W = Watchwork())
	{
		W->Key = this;
		if (!W->bKeyTaken)
		{
			W->bKeyTaken = true;
			W->ReportStimulus(EShelfLifeStimulus::Alarm, GetActorLocation(), .8f, TEXT("glass chime"));
			W->Message(LOCTEXT("GotKey", "Pip has the winding key! The glass chimes - the Watchwork starts searching."), ShelfLifeColors::Gold, 5.f);
			if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->Flash(ShelfLifeColors::Gold, .2f);
		}
		else
		{
			W->Message(LOCTEXT("GotKeyAgain", "Got the key back."), ShelfLifeColors::Gold, 2.5f);
		}
	}
}

void AShelfLifeWindingKey::Drop(FVector Location)
{
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Carrier.Reset();
	SetActorScale3D(FVector(1.f));
	SetActorLocation(Location);
	SetActorRotation(FRotator::ZeroRotator);
}

void AShelfLifeWindingKey::Insert(USceneComponent* Slot)
{
	Carrier.Reset();
	bInserted = true;
	AttachToComponent(Slot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	SetActorScale3D(FVector(1.f));
	FShelfLifeFX::Click(this, GetActorLocation(), Slot->GetRightVector(), ShelfLifeColors::Gold);
}

void AShelfLifeWindingKey::Tick(float Dt)
{	Super::Tick(Dt);
	if (!bLocked && !Carrier.IsValid() && !bInserted)
	{
		Bob += Dt;
		Mesh->SetRelativeLocation(FVector(0, 0, 8 + 6 * FMath::Sin(Bob * 2.5f)));
		Mesh->SetRelativeRotation(FRotator(0, Bob * 60.f, 0));
		if (FMath::Fmod(Bob, .5f) < Dt) FShelfLifeFX::Sparkle(this, GetActorLocation() + FVector(0, 0, 15), ShelfLifeColors::Gold, 3, 12);
	}
	else if (FlyAge < .5f && Carrier.IsValid())
	{
		// Pickup: an arc from the cabinet to Pip's back with a spin, sparkling, then it settles.
		FlyAge += Dt;
		const float T = FMath::Clamp(FlyAge / .5f, 0.f, 1.f);
		const float E = 1.f - (1.f - T) * (1.f - T);
		Mesh->SetWorldLocation(FMath::Lerp(FlyFrom, GetActorLocation(), E) + FVector(0, 0, 60.f * FMath::Sin(PI * T)));
		Mesh->SetRelativeRotation(FRotator(0, 720.f * E, 0));
		if (FMath::Fmod(FlyAge, .08f) < Dt) FShelfLifeFX::Sparkle(this, Mesh->GetComponentLocation(), ShelfLifeColors::Gold, 4, 8);
		if (T >= 1.f) FShelfLifeFX::Sparkle(this, GetActorLocation(), ShelfLifeColors::Gold, 18, 16);
	}
	else
	{
		Mesh->SetRelativeLocation(FVector::ZeroVector);
		Mesh->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

#undef LOCTEXT_NAMESPACE
