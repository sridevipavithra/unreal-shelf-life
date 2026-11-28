#include "Puzzle/ShelfLifeCrank.h"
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
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeCrank::AShelfLifeCrank()
{
	Dial = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dial"));
	Dial->SetupAttachment(Mesh);
	Dial->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FocusOffset = FVector(0, 0, 60);
}

FText AShelfLifeCrank::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return IsAligned() ? LOCTEXT("CrankWound", "The crank is wound") : LOCTEXT("CrankWind", "Wind the crank");
}

void AShelfLifeCrank::Interact(ACharacter* User, bool bByChain)
{
	// Playtest: the 8-step dial puzzle was unreadable. One press: Pip winds it - the face spins round (about its
	// own axis) and clicks into place - that's the cabinet's first lock.
	if (IsAligned() || IsWinding()) return;
	WindLeft = 1.3f;
	USoundLibrary::PlayAt(this, TEXT("SFX_Crank_Wind"), Dial->GetComponentLocation(), .8f);
	FShelfLifeFX::Sparkle(this, Dial->GetComponentLocation(), ShelfLifeColors::Brass, 10, 14);
}

void AShelfLifeCrank::Tick(float Dt)
{
	Super::Tick(Dt);
	if (WindLeft > 0.f)
	{
		WindLeft -= Dt;
		DialAngle -= 520.f * Dt;   // ratcheting round its own (Z) axis - it used to spin on the wrong one
		if (FMath::Fmod(WindLeft, .18f) < Dt) FShelfLifeFX::Sparkle(this, Dial->GetComponentLocation(), ShelfLifeColors::Brass, 3, 8);
		if (WindLeft <= 0.f)
		{
			Step = TargetStep;
			FShelfLifeFX::Click(this, Dial->GetComponentLocation(), Dial->GetRightVector(), ShelfLifeColors::Gold);
			if (UShelfLifeWatchwork* W = Watchwork())
			{
				W->AddMeter(.25f, TEXT("crank wound"));
				W->Message(LOCTEXT("Wound", "Click! The crank is wound - one lock on the cabinet is open."), ShelfLifeColors::Gold);
			}
		}
	}
	Dial->SetRelativeRotation(FRotator(0, DialAngle, 0));
}

#undef LOCTEXT_NAMESPACE
