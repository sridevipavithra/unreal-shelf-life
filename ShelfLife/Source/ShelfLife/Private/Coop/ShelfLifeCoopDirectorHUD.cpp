// AShelfLifeCoopDirector - HUD queries: everything SShelfLifeHUD reads, per local player.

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

FText AShelfLifeCoopDirector::GetToyName(const APlayerController* PC) const
{
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	if (P && P == Tock.Get()) return LOCTEXT("Tock", "TOCK");
	return LOCTEXT("Pip", "PIP");
}

FText AShelfLifeCoopDirector::GetPrompt(const APlayerController* PC) const
{
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	const UShelfLifeInteractorComponent* I = P ? P->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr;
	if (Cast<AShelfLifeTockCharacter>(P) && I)
	{
		// RT / LT are taught once: after the first grapple / let-go, those prompts stay hidden.
		if (I->GetHeld() && bReleaseTaught) return FText::GetEmpty();
		if (!I->GetHeld() && bGrappleTaught && I->GetFocus() && (I->IsFocusByChain() || IsGrappleOnly(I->GetFocus()))) return FText::GetEmpty();
	}
	if (const AShelfLifePendulumBrake* HB = I ? Cast<AShelfLifePendulumBrake>(I->GetHeld()) : nullptr; HB && (!HB->IsJammed() || IsCinematic()))
	{
		return FText::GetEmpty();   // holding the brake: no release prompt until it's safe (crank wound)
	}
	if (I && I->GetFocus() && !I->IsFocusByChain()) return I->GetPrompt();          // E: a device right here
	if (const UShelfLifeInteractorComponent* R = RiderChain(P)) return R->GetPrompt();       // RMB: chain from Pip's back
	if (Cast<AShelfLifeTockCharacter>(P) && GrabbableKey()) return LOCTEXT("PromptGrabKey", "Grab the key");
	if (Cast<AShelfLifeTockCharacter>(P) && LockTarget.IsValid() && !(I && I->GetFocus() && !I->IsFocusByChain()))
		return FText::Format(LOCTEXT("PromptFreeze", "Freeze: {0}"), LockName(LockTarget.Get()));
	if (Cast<AShelfLifeTockCharacter>(P) && (!I || !I->GetHeld()))
	{
		const int32 Hop = TockHopState();
		const int32 KP = KeyPhase();
		if (Hop == 2 && KP == 3 && !Tock->IsCapJumping()) return LOCTEXT("PromptCapJump", "Jump off Pip's cap");
		if (Hop == 1 && (AtCrossingWall() || KP == 1)) return LOCTEXT("PromptHopOn", "Hop onto Pip");
		if (Hop == 2 && NeedHopOff()) return LOCTEXT("PromptHopOff", "Hop off");
	}
	return I ? I->GetPrompt() : FText::GetEmpty();                                   // F: carry / chain (Tock)
}

FText AShelfLifeCoopDirector::GetPromptKey(const APlayerController* PC) const
{
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	const bool bPad = PC && PC->GetLocalPlayer() && PC->GetLocalPlayer()->GetControllerId() > 0;
	const UShelfLifeInteractorComponent* I = P ? P->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr;
	auto K = [bPad](const TCHAR* Key, const TCHAR* Pad) { return FText::FromString(bPad ? Pad : Key); };
	if (const UShelfLifePipAbilityComponent* PA = P ? P->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr; PA && (PA->CanCrossWall() || PA->IsGravityShifted())) return K(TEXT("E"), TEXT("X"));
	if (I && I->GetFocus() && !I->IsFocusByChain() && !(Cast<AShelfLifeTockCharacter>(P) && IsGrappleOnly(I->GetFocus())))
		return IsSharedKeyboardP2(PC) ? K(TEXT("U"), TEXT("X")) : K(TEXT("E"), TEXT("X"));
	if (I && I->GetHeld()) return K(TEXT("RMB"), TEXT("LT"));
	if (RiderChain(P) || (I && I->GetFocus() && (I->IsFocusByChain() || IsGrappleOnly(I->GetFocus())))) return K(TEXT("RMB"), TEXT("RT"));
	if (Cast<AShelfLifeTockCharacter>(P) && GrabbableKey()) return K(TEXT("E"), TEXT("X"));
	if (Cast<AShelfLifeTockCharacter>(P) && LockTarget.IsValid() && !(I && I->GetFocus() && !I->IsFocusByChain())) return K(TEXT("Q"), TEXT("Y"));
	if (Cast<AShelfLifeTockCharacter>(P) && TockHopState() == 2 && KeyPhase() == 3) return K(TEXT("Space"), TEXT("A"));
	if (Cast<AShelfLifeTockCharacter>(P) && TockHopState() != 0) return K(TEXT("E"), TEXT("X"));
	return K(TEXT("E"), TEXT("X"));
}

float AShelfLifeCoopDirector::GetSuspicion(const APlayerController* PC) const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const ACharacter* C = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	return W && C ? W->GetSuspicion(W->IsCarried(C) ? W->Pip.Get() : C) : 0.f;
}

FText AShelfLifeCoopDirector::GetWatchworkText() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W) return FText::GetEmpty();
	if (W->bEscaped) return LOCTEXT("WWEscaped", "The shutter is open - freedom smells like rain!");
	const bool bPuck = W->WorstDevice.Contains(TEXT("PUCK"));
	switch (W->WorstState)
	{
	case EShelfLifeDeviceState::Notice:
		return bPuck ? LOCTEXT("PuckNotice", "Bloop? A sensor puck heard something...") : LOCTEXT("LensNotice", "Click! The Lensling's iris twitches...");
	case EShelfLifeDeviceState::Investigate:
		return bPuck ? LOCTEXT("PuckInvestigate", "A sensor puck is rolling over to look!") : LOCTEXT("LensInvestigate", "The Lensling is staring right at it!");
	case EShelfLifeDeviceState::Search:
		return bPuck ? LOCTEXT("PuckSearch", "A puck sniffs around, periscope spinning...") : LOCTEXT("LensSearch", "The Lensling squints this way and that...");
	default:
		return W->bKeyTaken ? LOCTEXT("WWAlert", "The Watchwork is all a-flutter - hurry to the shutter!")
			: LOCTEXT("WWScan", "The Watchwork hums along. Mind the glowing rays.");
	}
}

FLinearColor AShelfLifeCoopDirector::GetWatchworkColor() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W) return FLinearColor::White;
	switch (W->WorstState)
	{
	case EShelfLifeDeviceState::Notice:
	case EShelfLifeDeviceState::Search: return ShelfLifeColors::Gold;
	case EShelfLifeDeviceState::Investigate: return ShelfLifeColors::Berry;
	default: return ShelfLifeColors::Mint;
	}
}

float AShelfLifeCoopDirector::GetMeter() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return W ? W->TimeMeter : 0.f;
}

FText AShelfLifeCoopDirector::GetMeterText() const
{
	const UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this);
	if (T && T->GetLocked()) return FText::Format(LOCTEXT("MeterLock", "TIME LOCK  {0}s"), FText::AsNumber(FMath::CeilToInt(T->GetLockRemaining())));
	if (T && T->IsRewinding()) return LOCTEXT("MeterRewind", "REWINDING...");
	return LOCTEXT("Meter2", "TIME METER   Q lock");
}

FText AShelfLifeCoopDirector::GetHelp(const APlayerController* PC) const
{
	const bool bTock = PC && PC->GetPawn() && PC->GetPawn() == Tock.Get();
	const FText Solo = Slots.Num() > 1 ? FText::GetEmpty() : LOCTEXT("SoloHelp", "\nTab / Back   swap Pip <-> Tock      P / Start   split screen: player 2 plays Tock (gamepad or IJKL keys)");
	if (bTock)
	{
		if (Slots.Num() > 1)
		{
			return LOCTEXT("TockHelpP2b", "TOCK (player 2)   gamepad: left stick move, right stick look, A use, X chain (again: release), Y time lock, hold B sneak\nshared keyboard: IJKL move   arrows look   U chain / use   Y time lock");
		}
		return FText::Format(LOCTEXT("TockHelp", "TOCK   WASD move (slow wobble)   Right mouse / RT  chain: hook, hold, release   E  use   X / Y  brace\nQ / LB  time lock    R / RB  rewind    H  hide help{0}"), Solo);
	}
	return FText::Format(LOCTEXT("PipHelp2", "PIP   WASD move   Space jump   hold Shift  sneak   E  use / walk the purple wall\nSolo: E pick up / put down Tock   Right mouse  Tock's chain   Q  time lock{0}"), Solo);
}

FText AShelfLifeCoopDirector::GetToySubtitle(const APlayerController* PC) const
{
	return IsTockView(PC) ? LOCTEXT("TockSub", "the clockwork robot") : LOCTEXT("PipSub", "the wind-up mushroom");
}

FString AShelfLifeCoopDirector::PortraitIcon(const APlayerController* PC) const
{
	return IsTockView(PC) ? TEXT("Hud_Tock") : TEXT("Hud_Pip");
}

bool AShelfLifeCoopDirector::IsTockView(const APlayerController* PC) const
{
	return PC && Tock.IsValid() && PC->GetPawn() == Tock.Get();
}

bool AShelfLifeCoopDirector::IsSharedKeyboardP2(const APlayerController* PC) const
{
	return Slots.Num() > 1 && PC && Slots[1].PC.Get() == PC;
}

bool AShelfLifeCoopDirector::HasKey(const APlayerController* PC) const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return W && PC && W->Key.IsValid() && W->Key->GetCarrier() && W->Key->GetCarrier() == PC->GetPawn();
}

bool AShelfLifeCoopDirector::IsActionReady(const APlayerController* PC, EShelfLifeAction Action) const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this);
	if (!W) return true;
	switch (Action)
	{
	case EShelfLifeAction::TimeLock: return W->bTimeLockUnlocked || W->bFreeCarry;   // free once Tock has the hourglass
	case EShelfLifeAction::Rewind: return W->TimeMeter >= (T ? T->GetRewindCost() : .45f) && !(T && T->IsRewinding());
	case EShelfLifeAction::Decoy:
	{
		const UShelfLifePipAbilityComponent* A = Pip.IsValid() ? Pip->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr;
		return !A || A->GetDecoyCooldown() <= 0.f;
	}
	default: return true;
	}
}

FText AShelfLifeCoopDirector::ActionCooldownText(const APlayerController* PC, EShelfLifeAction Action) const
{
	if (Action == EShelfLifeAction::Decoy)
	{
		const UShelfLifePipAbilityComponent* A = Pip.IsValid() ? Pip->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr;
		if (A && A->GetDecoyCooldown() > 0) return FText::AsNumber(FMath::CeilToInt(A->GetDecoyCooldown()));
	}
	return FText::GetEmpty();
}

FString AShelfLifeCoopDirector::WatchworkDeviceIcon() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return W && W->WorstDevice.Contains(TEXT("PUCK")) ? TEXT("Mk_Puck") : TEXT("Mk_Lensling");
}

FString AShelfLifeCoopDirector::WatchworkAlertIcon() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const FString Icon = W ? ShelfLife::GetAlertIcon(W->WorstState, nullptr) : FString();
	return Icon.IsEmpty() ? FString(TEXT("Al_Calm")) : Icon;
}

FText AShelfLifeCoopDirector::GetHint(const APlayerController* PC) const
{
	// Playtest: the always-on "H show controls" footer was annoying. H still toggles the controls panel.
	return FText::GetEmpty();
}

bool AShelfLifeCoopDirector::GetThreat(const APlayerController* PC, FText& Label, float& Bearing, float& Level, FString& Icon) const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const ACharacter* Toy = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!W || !Toy || IsCinematic()) return false;
	const AActor* Watcher = W->GetWatcher(Toy);
	// A carried Tock is seen as part of Pip.
	if (!Watcher && Tock.IsValid() && Toy == Tock.Get() && W->IsCarried(Tock.Get()) && Pip.IsValid())
	{
		Toy = Pip.Get();
		Watcher = W->GetWatcher(Toy);
	}
	if (!Watcher) return false;
	Level = W->GetSuspicion(Toy);
	const FString Name = W->GetWatcherName(Toy);
	Label = FText::Format(LOCTEXT("ThreatLabel", "{0} can see you - get out of its light!"), FText::FromString(Name));
	FVector CamAt;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamAt, CamRot);
	Bearing = FMath::FindDeltaAngleDegrees(CamRot.Yaw, (Watcher->GetActorLocation() - CamAt).Rotation().Yaw);
	Icon = Name.Contains(TEXT("puck")) ? TEXT("Mk_Puck") : TEXT("Mk_Lensling");
	return true;
}

FString AShelfLifeCoopDirector::MessageIcon(const FLinearColor& C)
{
	if (C.Equals(ShelfLifeColors::Berry, .05f)) return TEXT("Al_Alarm");
	if (C.Equals(ShelfLifeColors::Gold, .05f)) return TEXT("Hud_Key");
	if (C.Equals(ShelfLifeColors::Mint, .05f)) return TEXT("Ab_Chain");
	if (C.Equals(ShelfLifeColors::Plum, .05f)) return TEXT("Ab_Rewind");
	if (C.Equals(ShelfLifeColors::Sky, .05f)) return TEXT("Ab_Brace");
	return TEXT("Ab_Interact");
}

const FSlateBrush* AShelfLifeCoopDirector::IconBrush(const FString& Name, float Size)
{
	if (Name.IsEmpty()) return nullptr;
	if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(Name)) return Found->Get();
	UTexture2D* Tex = UIconLibrary::GetIcon(Name);
	if (!Tex) return nullptr;
	IconRefs.Add(Tex);
	TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
	B->SetResourceObject(Tex);
	B->ImageSize = FVector2D(Size);
	B->DrawAs = ESlateBrushDrawType::Image;
	Brushes.Add(Name, B);
	return B.Get();
}

bool AShelfLifeCoopDirector::WantsCrosshair(const APlayerController* PC) const
{
	// Tock's aim only (never Pip's own crosshair), and only while there's something in reach to chain or time-lock.
	const UShelfLifeInteractorComponent* TI = Tock.IsValid() ? Tock->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr;
	return PC && PC == TockAimPC() && !(TI && TI->GetHeld()) && (bChainTargetInView || bLockTargetInView);
}

AActor* AShelfLifeCoopDirector::GetChainLock(const APlayerController* PC) const
{
	if (!WantsCrosshair(PC)) return nullptr;
	const UShelfLifeInteractorComponent* I = Tock->FindComponentByClass<UShelfLifeInteractorComponent>();
	if (!I || !I->IsFocusByChain()) return nullptr;
	return I->GetFocus();
}

bool AShelfLifeCoopDirector::GetTimedHold(FVector& At, float& Fraction) const
{
	if (IsCinematic()) return false;
	if (const UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this); T && T->GetLocked())
	{
		FVector Origin, Extent;
		T->GetLocked()->GetActorBounds(true, Origin, Extent);
		if (Extent.IsNearlyZero()) T->GetLocked()->GetActorBounds(false, Origin, Extent);   // (the laser has no collision)
		At = Origin + FVector(0, 0, FMath::Min(Extent.Z, 80.f) + 30.f);
		Fraction = FMath::Clamp(T->GetLockRemaining() / FMath::Max(T->GetLockDuration(), .01f), 0.f, 1.f);
		return true;
	}
	for (TActorIterator<AShelfLifeLenslingCamera> It(GetWorld()); It; ++It)
	{
		const float F = It->GetHoldFraction();
		if (F < 0) continue;
		At = It->GetFocusLocation() + FVector(0, 0, 70.f);
		Fraction = F;
		return true;
	}
	return false;
}

bool AShelfLifeCoopDirector::GetMechanicHint(const APlayerController* PC, FText& Key, FText& Text, float& Age) const
{
	if (IsCinematic() || HintAge > 6.f || HintText.IsEmpty()) return false;
	if (!GetPrompt(PC).IsEmpty()) return false;   // one prompt at a time: the interaction prompt already shows the key
	if (IsSubtitleUp()) return false;             // never over a subtitle: it waits until the line has finished
	if (Slots.Num() > 1 && HintFor != 0)
	{
		const APawn* P = PC ? PC->GetPawn() : nullptr;
		if ((HintFor == 1 && P != Pip.Get()) || (HintFor == 2 && P != Tock.Get())) return false;   // the other player's job
	}
	Key = HintKey;
	Text = HintText;
	Age = HintAge;
	return true;
}

#undef LOCTEXT_NAMESPACE
