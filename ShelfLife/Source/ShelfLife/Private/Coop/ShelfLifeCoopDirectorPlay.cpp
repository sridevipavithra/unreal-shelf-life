// AShelfLifeCoopDirector - Co-op play rules: Tock riding on Pip, the mushroom-cap jump, the chain and time-lock targets.

#include "Coop/ShelfLifeCoopDirector.h"

#include "Animation/RetargetPoseAnimInstance.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "Assets/IconLibrary.h"
#include "Assets/SoundLibrary.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/ShelfLifePipAbilityComponent.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Characters/ShelfLifeWindUpDecoy.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Coop/ShelfLifeInputConfig.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "FX/AfterimageActor.h"
#include "FX/AlertBubbleComponent.h"
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsCameraModifier.h"
#include "FX/ScreenEffectsSubsystem.h"
#include "FX/ShelfLifeFX.h"
#include "FX/VisionConeComponent.h"
#include "FX/WorldIconMarker.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Interaction/ShelfLifeInteractorComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Presentation/ShelfLifeCameraRigComponent.h"
#include "Presentation/ShelfLifeFaceAnimatorComponent.h"
#include "Presentation/ShelfLifeMusicComponent.h"
#include "Props/SwingingPropActor.h"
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
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Time/ShelfLifeRewindComponent.h"
#include "Time/ShelfLifeTimePowers.h"
#include "UI/SShelfLifeHUD.h"
#include "UnrealClient.h"
#include "Watchwork/ShelfLifeLenslingCamera.h"
#include "Watchwork/ShelfLifeSensorPuck.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"
#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeWindingKey* AShelfLifeCoopDirector::GrabbableKey() const
{
	// The key in the open cabinet, with Tock level with it (he has to time X at the top of the cap jump).
	if (!Tock.IsValid()) return nullptr;
	for (TActorIterator<AShelfLifeWindingKey> It(GetWorld()); It; ++It)
	{
		if (It->bLocked || It->GetCarrier() || It->IsInserted()) continue;
		const FVector K = It->GetFocusLocation(), T = Tock->GetActorLocation() + FVector(0, 0, 25.f);
		if (FVector::Dist2D(K, T) < 120.f && FMath::Abs(K.Z - T.Z) < 55.f) return *It;
	}
	return nullptr;
}

bool AShelfLifeCoopDirector::IsGrappleOnly(const AActor* Device)
{
	return Cast<AShelfLifePendulumBrake>(Device) || Cast<AShelfLifeLenslingCamera>(Device);
}

int32 AShelfLifeCoopDirector::TockHopState() const
{
	// 1: Tock can hop onto Pip here, 2: he's riding and can hop off, 0: neither.
	if (!Tock.IsValid() || !Pip.IsValid()) return 0;
	const UShelfLifePipAbilityComponent* PA = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();
	if (!PA || PA->IsGravityShifted() || PA->IsTraversing()) return 0;
	if (Tock->IsCarried()) return 2;
	return PA->IsNearTock() && PA->CanPickUpHere() ? 1 : 0;
}

int32 AShelfLifeCoopDirector::KeyPhase() const
{
	if (!Pip.IsValid() || !Tock.IsValid()) return 0;
	for (TActorIterator<AShelfLifeKeyCabinet> It(GetWorld()); It; ++It)
	{
		if (!It->IsOpen() || !It->Key || It->Key->GetCarrier() || It->Key->IsInserted()) continue;
		if (!Tock->IsCarried()) return 1;
		return FVector::Dist2D(Pip->GetActorLocation(), It->Key->GetFocusLocation()) < 120.f ? 3 : 2;
	}
	return 0;
}

bool AShelfLifeCoopDirector::IsKeyPhaseLive() const
{
	return KeyPhase() != 0;
}

bool AShelfLifeCoopDirector::NeedHopOff() const
{
	const AShelfLifePendulumBrake* B = Cast<AShelfLifePendulumBrake>(BrakeRef.Get());
	return bReachedHall && Tock.IsValid() && Tock->IsCarried() && B && !B->IsHeld() && KeyPhase() == 0;
}

bool AShelfLifeCoopDirector::AtCrossingWall() const
{
	if (!Pip.IsValid() || bReachedHall) return false;
	for (TActorIterator<AShelfLifeGravityZone> It(GetWorld()); It; ++It)
	{
		if (It->bCrossing && It->Contains(Pip->GetActorLocation(), 450.f)) return true;
	}
	return false;
}

bool AShelfLifeCoopDirector::KeyJumpTime() const
{
	for (TActorIterator<AShelfLifeKeyCabinet> It(GetWorld()); It; ++It)
	{
		if (It->IsOpen() && It->Key && !It->Key->GetCarrier() && !It->Key->IsInserted()) return true;
	}
	return false;
}

void AShelfLifeCoopDirector::TickMushroom()
{
	// Straight up and back down onto the cap (playtest: he drifted forward and fell off): Tock's XY is held over
	// Pip's head for the whole flight, and he's caught again when he comes back down to cap height.
	if (!bMushroom) return;
	if (!Tock.IsValid() || !Pip.IsValid() || Tock->IsCarried() || GetWorld()->GetTimeSeconds() - MushroomStart > 4.0) { bMushroom = false; return; }
	UCharacterMovementComponent* M = Tock->GetCharacterMovement();
	const FVector P = Pip->GetActorLocation();
	FVector T = Tock->GetActorLocation();
	T.X = P.X; T.Y = P.Y;
	Tock->SetActorLocation(T, false, nullptr, ETeleportType::TeleportPhysics);
	if (M) { M->Velocity.X = 0.f; M->Velocity.Y = 0.f; }
	if (M && M->Velocity.Z < 0.f && T.Z <= MushroomFromZ + 5.f)
	{
		bMushroom = false;
		if (UShelfLifePipAbilityComponent* PA = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>()) PA->TryCarryOrPlace();
		USoundLibrary::PlayAt(this, TEXT("SFX_Tock_Hop"), T, .5f, 1.1f);
	}
}

bool AShelfLifeCoopDirector::TockHop()
{
	const int32 State = TockHopState();
	if (State == 0 || !Pip.IsValid() || Tock->IsCapJumping()) return false;
	UShelfLifePipAbilityComponent* PA = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();
	const bool bDone = PA && PA->TryCarryOrPlace();
	if (bDone && State == 1) bHopOnTaught = true;
	if (bDone && State == 2) bHopOffTaught = true;
	return bDone;
}

UShelfLifeInteractorComponent* AShelfLifeCoopDirector::RiderChain(const APawn* Pawn) const
{
	// Pip borrowing Tock's chain from his cap is a SOLO thing: with two players, Tock's prompts and actions are his own.
	if (true || !Pawn || !Tock.IsValid() || Pawn != Pip.Get() || Tock->GetAttachParentActor() != Pawn) return nullptr;   // (no cap-chain: Tock is always played)
	UShelfLifeInteractorComponent* I = Tock->FindComponentByClass<UShelfLifeInteractorComponent>();
	return I && I->IsFocusByChain() ? I : nullptr;
}

void AShelfLifeCoopDirector::TickChainGlow()
{
	// Everything Tock's chain could hook shimmers faintly while it's in range and in view, so players can scan the
	// room for grapple points ("anything brass" meant nothing); the aimed one glows strong gold (SetFocused).
	APlayerController* PC = TockAimPC();
	const bool bShow = PC != nullptr;
	bChainTargetInView = false;
	const UShelfLifeInteractorComponent* I = Tock.IsValid() ? Tock->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr;
	FVector ViewLoc = FVector::ZeroVector;
	FRotator ViewRot = FRotator::ZeroRotator;
	if (PC) PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	for (TActorIterator<AShelfLifeInteractable> It(GetWorld()); It; ++It)
	{
		bool bOn = false;
		if (bShow && I && It->CanInteract(Tock.Get(), true))
		{
			const FVector At = It->GetFocusLocation();
			const FVector To = At - ViewLoc;
			if (FVector::Dist(At, Tock->GetActorLocation()) <= I->ChainRange && FVector::DotProduct(To.GetSafeNormal(), ViewRot.Vector()) > .55f)
			{
				FHitResult H;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(ChainGlow), false, *It);
				Q.AddIgnoredActor(Pip.Get());
				Q.AddIgnoredActor(Tock.Get());
				bOn = !GetWorld()->LineTraceSingleByChannel(H, ViewLoc, At, ECC_Visibility, Q) || FVector::Dist(H.ImpactPoint, At) < 90.f;
			}
		}
		bChainTargetInView |= bOn;   // (crosshair: only within real reach)
		// Approach glow (playtest): devices glow as you get near, not only inside the 2 m chain reach - Tock's chain
		// targets within 6 m, Pip's devices (crank, cabinet, handles) within 4.5 m.
		bool bNear = bOn;
		// The brake Tock is holding stays lit, so it's clear what the chain is on (playtest).
		if (const AShelfLifePendulumBrake* HB = Cast<AShelfLifePendulumBrake>(*It); HB && HB->IsHeld() && !HB->IsJammed()) bNear = true;
		if (!bNear && Tock.IsValid() && (It->CanInteract(Tock.Get(), true) || It->CanInteract(Tock.Get(), false)) && FVector::Dist(It->GetFocusLocation(), Tock->GetActorLocation()) < 600.f) bNear = true;
		if (!bNear && Pip.IsValid() && It->CanInteract(Pip.Get(), false) && FVector::Dist(It->GetFocusLocation(), Pip->GetActorLocation()) < 450.f) bNear = true;
		It->SetChainHint(bNear);
	}
	// Something Tock could time-lock, within the same reach, in front of his view.
	bLockTargetInView = false;
	if (PC)
	{
		if (const UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this))
		{
			const AActor* Lock = T->FindLockTarget(ViewLoc, ViewRot.Vector(), Tock.Get());
			const UShelfLifeWatchwork* LW = UShelfLifeWatchwork::Get(this);
			bLockTargetInView = LW && (LW->bTimeLockUnlocked || LW->bFreeCarry) && Lock && FVector::Dist(Lock->GetActorLocation(), Tock->GetActorLocation()) <= 1200.f;
			LockTarget = bLockTargetInView ? const_cast<AActor*>(Lock) : nullptr;
		}
	}
	if (!bLockTargetInView) LockTarget = nullptr;
	// Mark the time-lock target in the world (playtest: "I don't know what I'm targeting"): a pulsing cyan light
	// on it and cyan sparkles; Tock's prompt names it ("Y  Freeze: Laser trap").
	if (!LockMarker)
	{
		LockMarker = NewObject<UPointLightComponent>(this, TEXT("LockMarker"));
		LockMarker->SetupAttachment(GetRootComponent());
		LockMarker->RegisterComponent();
		LockMarker->SetLightColor(FLinearColor(.2f, .85f, 1.f));
		LockMarker->SetAttenuationRadius(220.f);
		LockMarker->SetCastShadows(false);
	}
	if (AActor* LT = LockTarget.Get())
	{
		FVector O, E;
		LT->GetActorBounds(false, O, E);
		LockMarkerClock += GetWorld()->GetDeltaSeconds();
		LockMarker->SetWorldLocation(O + FVector(0, 0, FMath::Min(E.Z, 60.f) + 20.f));
		LockMarker->SetIntensity(5000.f + 3000.f * FMath::Sin(LockMarkerClock * 8.f));
		LockMarker->SetVisibility(true);
		if (FMath::Fmod(LockMarkerClock, .2f) < GetWorld()->GetDeltaSeconds())
			FShelfLifeFX::Sparkle(this, O + FVector(0, 0, FMath::Min(E.Z, 60.f) + 10.f), FLinearColor(.2f, .85f, 1.f), 4, FMath::Clamp(E.Size2D() * .6f, 25.f, 120.f));
	}
	else LockMarker->SetVisibility(false);
}

APlayerController* AShelfLifeCoopDirector::TockAimPC() const
{
	// Whoever aims Tock's chain / time lock: Tock's own player, or (solo) Pip's player while Tock rides.
	if (IsCinematic() || !Tock.IsValid()) return nullptr;
	for (const FSlot& S : Slots) if (S.PC.IsValid() && S.PC->GetPawn() == Tock.Get()) return S.PC.Get();
	return nullptr;
}

FText AShelfLifeCoopDirector::LockName(const AActor* A)
{
	if (const AShelfLifeSensorPuck* P = Cast<AShelfLifeSensorPuck>(A)) return P->bSentry ? LOCTEXT("LkSentry", "Sentry puck") : LOCTEXT("LkPuck", "Sensor puck");
	if (Cast<AShelfLifeLaserTrap>(A)) return LOCTEXT("LkLaser", "Laser trap");
	if (Cast<AShelfLifeLenslingCamera>(A)) return LOCTEXT("LkLens", "Lensling");
	if (Cast<AShelfLifeTremorMat>(A)) return LOCTEXT("LkMat", "Tremor mat");
	return LOCTEXT("LkGadget", "Gadget");
}

#undef LOCTEXT_NAMESPACE
