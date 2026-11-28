#include "Puzzle/ShelfLifeKeyCabinet.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Puzzle/ShelfLifeCrank.h"
#include "Puzzle/ShelfLifePendulumBrake.h"
#include "Puzzle/ShelfLifeWindingKey.h"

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
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeKeyCabinet::AShelfLifeKeyCabinet()
{
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("AlarmGlow"));
	Glow->SetupAttachment(Root);
	Glow->SetLightColor(ShelfLifeColors::Berry);
	Glow->SetIntensity(0);
	Glow->SetAttenuationRadius(600);
	Glow->SetCastShadows(false);
	UseRange = 260.f;
	FocusOffset = FVector(0, 0, 80);
}

bool AShelfLifeKeyCabinet::CanInteract(const ACharacter* User, bool bByChain) const
{
	return false;   // it opens by itself when the crank is wound (playtest: no extra E)
}

FText AShelfLifeKeyCabinet::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return LOCTEXT("Latch", "Try the cabinet latch");
}

void AShelfLifeKeyCabinet::Interact(ACharacter* User, bool bByChain)
{
	UShelfLifeWatchwork* W = Watchwork();
	const bool bCrank = Crank && Crank->IsAligned();
	const bool bBrake = Brake && Brake->IsHeld();
	if (bCrank && bBrake)
	{
		bOpen = true;
		if (Key) Key->bLocked = false;
		USoundLibrary::PlayAt(this, TEXT("SFX_Latch_Open"), GetFocusLocation(), .8f);
		FShelfLifeFX::Click(this, GetFocusLocation(), GetActorRightVector(), ShelfLifeColors::Mint);
		FShelfLifeFX::Sparkle(this, Key ? Key->GetActorLocation() : GetFocusLocation(), ShelfLifeColors::Gold, 40, 40);
		if (W)
		{
			W->AddMeter(.2f, TEXT("cabinet opened"));
			W->Message(LOCTEXT("Opened", "The latch clicks open - take the winding key!"), ShelfLifeColors::Mint);
		}
		return;
	}
	// Wrong attempt: warning glow + glass ring and the Lensling rechecks (never an instant catch).
	AlarmAge = 0;
	ARingPulseActor::Spawn(this, GetFocusLocation(), GetActorRightVector(), 20, 220, .6f, ShelfLifeColors::Berry, 8, .06f, .05f);
	if (W)
	{
		W->ReportStimulus(EShelfLifeStimulus::Alarm, GetActorLocation(), .55f, TEXT("cabinet alarm"));
		USoundLibrary::PlayAt(this, TEXT("SFX_Alarm"), GetFocusLocation(), .7f);
		W->Message(!bBrake ? LOCTEXT("NeedBrake", "The latch rings! The Lensling can still see the cabinet - Tock should hold the pendulum brake.")
			: LOCTEXT("NeedCrank2", "The latch rings! Wind the crank first."), ShelfLifeColors::Berry, 4.5f);
	}
}

void AShelfLifeKeyCabinet::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bOpen && Crank && Crank->IsAligned())
	{
		bOpen = true;
		if (Key) Key->bLocked = false;
		if (Brake) Brake->Jam();   // the wound crank locks the pendulum: Tock can let go now
		USoundLibrary::PlayAt(this, TEXT("SFX_Latch_Open"), GetFocusLocation(), .8f);
		FShelfLifeFX::Click(this, GetFocusLocation(), GetActorRightVector(), ShelfLifeColors::Mint);
		FShelfLifeFX::Sparkle(this, Key ? Key->GetActorLocation() : GetFocusLocation(), ShelfLifeColors::Gold, 40, 40);
		if (UShelfLifeWatchwork* W = Watchwork()) W->AddMeter(.2f, TEXT("cabinet opened"));
	}
	AlarmAge += Dt;
	Glow->SetIntensity(AlarmAge < 1.5f ? 9000.f * (.5f + .5f * FMath::Sin(AlarmAge * 25.f)) * (1 - AlarmAge / 1.5f) : 0.f);
}

#undef LOCTEXT_NAMESPACE
