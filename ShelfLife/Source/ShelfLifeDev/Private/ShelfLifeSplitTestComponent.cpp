#include "ShelfLifeSplitTestComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameViewportClient.h"
#include "Components/SkeletalMeshComponent.h"

#include "Coop/ShelfLifeCoopDirector.h"
#include "Presentation/ShelfLifeCameraRigComponent.h"
#include "Characters/ShelfLifePipAbilityComponent.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Characters/ShelfLifeWindUpDecoy.h"
#include "FX/ShelfLifeFX.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Interaction/ShelfLifeInteractorComponent.h"
#include "Puzzle/ShelfLifeCrank.h"
#include "Puzzle/ShelfLifeGate.h"
#include "Puzzle/ShelfLifeGravityZone.h"
#include "Puzzle/ShelfLifeKeyCabinet.h"
#include "Puzzle/ShelfLifeLaserLever.h"
#include "Puzzle/ShelfLifeLaserTrap.h"
#include "Puzzle/ShelfLifePendulumBrake.h"
#include "Puzzle/ShelfLifeSafeDisplay.h"
#include "Puzzle/ShelfLifeShutter.h"
#include "Puzzle/ShelfLifeShutterHandle.h"
#include "Puzzle/ShelfLifeTimeSpring.h"
#include "Puzzle/ShelfLifeWindingKey.h"
#include "ShelfLifeColors.h"
#include "ShelfLifeLog.h"
#include "Time/ShelfLifeRewindComponent.h"
#include "Time/ShelfLifeTimePowers.h"
#include "Watchwork/ShelfLifeLenslingCamera.h"
#include "Watchwork/ShelfLifeSensorPuck.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"
#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "GameFramework/Character.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "Assets/IconLibrary.h"
#include "Assets/SoundLibrary.h"
#include "FX/AfterimageActor.h"
#include "FX/AlertBubbleComponent.h"
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsCameraModifier.h"
#include "FX/ScreenEffectsSubsystem.h"
#include "FX/VisionConeComponent.h"
#include "FX/WorldIconMarker.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

UShelfLifeSplitTestComponent::UShelfLifeSplitTestComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UShelfLifeSplitTestComponent::BeginPlay()
{
	Super::BeginPlay();
	Director = CastChecked<AShelfLifeCoopDirector>(GetOwner());
	AddTickPrerequisiteActor(Director);   // run after the director's own tick, as the inline code used to
}

void UShelfLifeSplitTestComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Director->bReady || !Director->bSplitTest)
	{
		return;
	}
	TickSplitTest(DeltaTime);
	Director->bHoldTockCamera = SplitTestShot == 2;   // the last capture aims player 2's camera itself
}

void UShelfLifeSplitTestComponent::TickSplitTest(float Dt)
{
	SplitTestClock += Dt;
	if (Director->bMenu && SplitTestClock > 1.f) Director->ChooseMode(true);
	if (Director->bIntro && SplitTestClock > 2.f) Director->EndIntro();
	if (Director->bBeat && Director->BeatAge > .5f) Director->EndBeat();
	// Last shot: aim player 2's camera straight at Tock from 1.5 m (is he drawn in that view at all?).
	if (SplitTestShot == 2 && Director->CameraRig->GetTockCamera() && Director->Tock.IsValid())
	{
		const FVector T = Director->Tock->GetActorLocation();
		const FVector From = T + FVector(-150.f, 0, 40.f);
		Director->CameraRig->GetTockCamera()->SetActorLocationAndRotation(From, (T - From).Rotation());
	}
	// Turn Pip's view (as the mouse would) and watch whether Tock's view follows (it must not).
	if (Director->Slots.Num() > 1 && SplitTestClock > 3.f && SplitTestClock < 8.f)
	{
		if (APlayerController* P1 = Director->Slots[0].PC.Get()) P1->AddYawInput(60.f * Dt);
		if (FMath::Fmod(SplitTestClock, 1.f) < Dt)
		{
			for (const AShelfLifeCoopDirector::FSlot& S : Director->Slots)
			{
				if (S.PC.IsValid()) UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] t=%.1f %s control %s"), SplitTestClock, *S.PC->GetName(), *S.PC->GetControlRotation().ToCompactString());
			}
		}
	}
	// The game's own rendered frames only (never the desktop).
	const float Shots[] = { 4.f, 6.f, 9.f };
	if (SplitTestShot < 3 && SplitTestClock > Shots[SplitTestShot])
	{
		const FString Frame = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Demo") / FString::Printf(TEXT("split_%d.png"), SplitTestShot));
		FScreenshotRequest::RequestScreenshot(Frame, true, false);
		for (const AShelfLifeCoopDirector::FSlot& S : Director->Slots)
		{
			if (!S.PC.IsValid() || !S.PC->PlayerCameraManager) continue;
			UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] %s view %s %s target %s"), *S.PC->GetName(), *S.PC->PlayerCameraManager->GetCameraLocation().ToCompactString(),
				*S.PC->PlayerCameraManager->GetCameraRotation().ToCompactString(), S.PC->GetViewTarget() ? *S.PC->GetViewTarget()->GetName() : TEXT("none"));
		}
		if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
		{
			UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] forceDisabled %d cinematic %d intro %d beat %d menu %d"), VC->IsSplitscreenForceDisabled() ? 1 : 0, Director->IsCinematic() ? 1 : 0, Director->bIntro ? 1 : 0, Director->bBeat ? 1 : 0, Director->bMenu ? 1 : 0);
			for (const AShelfLifeCoopDirector::FSlot& S : Director->Slots)
			{
				if (ULocalPlayer* LP = S.PC.IsValid() ? S.PC->GetLocalPlayer() : nullptr)
					UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] %s origin %s size %s lastDrawnFrom %s pcm %s"), *S.PC->GetName(), *LP->Origin.ToString(), *LP->Size.ToString(),
						*LP->LastViewLocation.ToCompactString(), S.PC->PlayerCameraManager ? *S.PC->PlayerCameraManager->GetClass()->GetName() : TEXT("none"));
			}
		}
		if (Director->Pip.IsValid() && Director->Tock.IsValid())
		{
			UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] pip %s  tock %s half %.1f scale %.2f mesh %s visible %d mode %d"), *Director->Pip->GetActorLocation().ToCompactString(),
				*Director->Tock->GetActorLocation().ToCompactString(), Director->Tock->GetSimpleCollisionHalfHeight(), Director->Tock->GetActorScale3D().Z,
				*Director->Tock->GetMesh()->GetComponentLocation().ToCompactString(), Director->Tock->GetMesh()->IsVisible() ? 1 : 0, static_cast<int32>(Director->Tock->GetCharacterMovement()->MovementMode));
			USkeletalMeshComponent* TM = Director->Tock->GetMesh();
			UE_LOG(LogShelfLife, Display, TEXT("[SplitTest] tock mesh asset %s ownerNoSee %d onlyOwner %d hiddenGame %d actorHidden %d rendered %d bounds %s scale %s"),
				TM->GetSkeletalMeshAsset() ? *TM->GetSkeletalMeshAsset()->GetName() : TEXT("NONE"), TM->bOwnerNoSee ? 1 : 0, TM->bOnlyOwnerSee ? 1 : 0, TM->bHiddenInGame ? 1 : 0,
				Director->Tock->IsHidden() ? 1 : 0, TM->WasRecentlyRendered(.5f) ? 1 : 0, *TM->Bounds.BoxExtent.ToCompactString(), *TM->GetComponentScale().ToCompactString());
		}
		++SplitTestShot;
	}
	if (SplitTestClock > 11.f) FPlatformMisc::RequestExit(false);
}

#undef LOCTEXT_NAMESPACE
