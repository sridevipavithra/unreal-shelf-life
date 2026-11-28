#include "Interaction/ShelfLifeInteractorComponent.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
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
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Retargeter/IKRetargeter.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

UShelfLifeInteractorComponent::UShelfLifeInteractorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UShelfLifeInteractorComponent::GetAim(FVector& From, FVector& Dir) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	// Riding on Pip, Tock aims with the carrier's camera ("aim at anything brass").
	if (!PC && Pawn)
	{
		if (const APawn* Carrier = Cast<APawn>(Pawn->GetAttachParentActor())) PC = Cast<APlayerController>(Carrier->GetController());
	}
	if (PC)
	{
		FRotator Rot;
		PC->GetPlayerViewPoint(From, Rot);
		Dir = Rot.Vector();
		return;
	}
	From = GetOwner()->GetActorLocation();
	Dir = GetOwner()->GetActorForwardVector();
}

void UShelfLifeInteractorComponent::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	ACharacter* Me = Cast<ACharacter>(GetOwner());
	if (!Me) return;
	if (Held.IsValid() && !Held->IsHeldBy(Me)) Held.Reset();

	AShelfLifeInteractable* Best = Held.Get();
	bool bBestChain = Held.IsValid();
	if (!Best)
	{
		float BestNear = TNumericLimits<float>::Max();
		float BestAngle = TNumericLimits<float>::Max();
		AShelfLifeInteractable* Chain = nullptr;
		FVector AimFrom, AimDir;
		GetAim(AimFrom, AimDir);
		const FVector Here = Me->GetActorLocation();
		for (TActorIterator<AShelfLifeInteractable> It(GetWorld()); It; ++It)
		{
			AShelfLifeInteractable* I = *It;
			const FVector FocusAt = I->GetFocusLocation();
			const float Dist = FVector::Dist(Here, FocusAt);
			// A rider (Tock on Pip's cap) can't reach out and touch things - he only chains. (Near-reach used to win
			// over the chain, so at the shutter RMB grabbed the handle Pip had just pulled, not the far one.)
			const bool bRider = Me->GetAttachParentActor() != nullptr;
			if (!bRider && Dist <= I->UseRange + Me->GetSimpleCollisionRadius() && I->CanInteract(Me, false) && Dist < BestNear)
			{
				// Not through walls: the lane partitions are thin, a device on the other side is not "right here".
				FHitResult Wall;
				FCollisionQueryParams WQ(SCENE_QUERY_STAT(UseSight), false, Me);
				WQ.AddIgnoredActor(I);
				if (AActor* Parent = Me->GetAttachParentActor()) WQ.AddIgnoredActor(Parent);
				if (GetWorld()->LineTraceSingleByChannel(Wall, Here + FVector(0, 0, 30), FocusAt, ECC_Visibility, WQ)
					&& Wall.GetComponent() && Wall.GetComponent()->Mobility == EComponentMobility::Static && FVector::Dist(Wall.ImpactPoint, FocusAt) > 90.f) continue;
				BestNear = Dist;
				Best = I;
			}
			if (bUsesChain && Dist <= ChainRange && I->CanInteract(Me, true))
			{
				const FVector To = (FocusAt - AimFrom).GetSafeNormal();
				const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(To, AimDir), -1.f, 1.f)));
				if (Angle < 16.f && Angle < BestAngle)   // tight: the crosshair shows exactly what gets hooked
				{
					FHitResult Hit;
					FCollisionQueryParams Params(SCENE_QUERY_STAT(ChainSight), false, Me);
					Params.AddIgnoredActor(I);
					if (AActor* Parent = Me->GetAttachParentActor()) Params.AddIgnoredActor(Parent);
					// Clear line, or the line stops on the target's own parts / right at it (beams, housings).
					const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Here + FVector(0, 0, 30), FocusAt, ECC_Visibility, Params);
					const AActor* HitActor = Hit.GetActor();
					const bool bOnTarget = HitActor && (HitActor == I || HitActor->GetAttachParentActor() == I || HitActor->GetOwner() == I || I->GetAttachParentActor() == HitActor);
					if (!bBlocked || bOnTarget || FVector::Dist(Hit.ImpactPoint, FocusAt) < 90.f)
					{
						BestAngle = Angle;
						Chain = I;
					}
				}
			}
		}
		if (!Best && Chain)
		{
			Best = Chain;
			bBestChain = true;
		}
		else
		{
			bBestChain = false;
		}
	}
	if (Focus.Get() != Best)
	{
		if (Focus.IsValid()) Focus->SetFocused(false);
		// Highlight for whoever is driving: Tock himself, or Pip's player while Tock rides along.
		const APawn* Carrier = Cast<APawn>(Me->GetAttachParentActor());
		if (Best && (Me->IsLocallyControlled() || (Carrier && Carrier->IsLocallyControlled()))) Best->SetFocused(true, bBestChain);
	}
	else if (Best && Best->IsValidLowLevelFast() && bBestChain != bFocusByChain)
	{
		Best->SetFocused(true, bBestChain);
	}
	Focus = Best;
	bFocusByChain = bBestChain;
}

FText UShelfLifeInteractorComponent::GetPrompt() const
{
	const ACharacter* Me = Cast<ACharacter>(GetOwner());
	const UShelfLifePipAbilityComponent* Pip = Me ? Me->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr;
	if (Pip && !Focus.IsValid())
	{
		if (Pip->IsGravityShifted()) return LOCTEXT("LetGoWall", "Let go of the wall");
		if (Pip->CanCrossWall()) return LOCTEXT("WalkWall", "Walk on the purple wall");
		// Two players: Tock hops on / off himself (his X) - Pip has no carry button. Solo: Pip's E.
		const UShelfLifeWatchwork* PW = UShelfLifeWatchwork::Get(this);
		if (PW && PW->bSolo)
		{
			if (Pip->IsCarrying()) return LOCTEXT("PlaceTock", "Put Tock down");
			if (Pip->IsNearTock() && Pip->CanPickUpHere()) return LOCTEXT("PickTock", "Pick up Tock");
		}
	}
	return Focus.IsValid() ? Focus->GetPrompt(Me, bFocusByChain) : FText::GetEmpty();
}

void UShelfLifeInteractorComponent::Interact()
{
	ACharacter* Me = Cast<ACharacter>(GetOwner());
	if (!Me) return;
	if (AShelfLifeInteractable* Target = Focus.Get())
	{
		Target->Interact(Me, bFocusByChain);
		if (Target->IsHeldBy(Me)) Held = Target;
		else if (Held.Get() == Target) Held.Reset();
	}
}

void UShelfLifeInteractorComponent::ReleaseHeld()
{
	if (Held.IsValid()) Held->ReleaseInteract(Cast<ACharacter>(GetOwner()));
	Held.Reset();
}

void UShelfLifeInteractorComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	ReleaseHeld();
	if (Focus.IsValid()) Focus->SetFocused(false);
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
