// AShelfLifeCoopDirector - Objectives and guidance: each toy's checklist, route progress, guide wisps, ambient sparkle.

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

void AShelfLifeCoopDirector::FindPuzzle()
{
	auto Find = [this](TWeakObjectPtr<AActor>& Ref, UClass* Class)
	{
		if (Ref.IsValid()) return;
		for (TActorIterator<AActor> It(GetWorld(), Class); It; ++It) { Ref = *It; break; }
	};
	Find(BrakeRef, AShelfLifePendulumBrake::StaticClass());
	Find(CrankRef, AShelfLifeCrank::StaticClass());
	Find(CabinetRef, AShelfLifeKeyCabinet::StaticClass());
	Find(ShutterRef, AShelfLifeShutter::StaticClass());
	Find(LensRef, AShelfLifeLenslingCamera::StaticClass());
	Find(ZoneRef, AShelfLifeGravityZone::StaticClass());
	if (GateRefs.Num() == 0) for (TActorIterator<AShelfLifeGate> It(GetWorld()); It; ++It) GateRefs.Add(*It);
}

void AShelfLifeCoopDirector::TickRoute()
{
	// Where Pip has got to along the route (for the checklist).
	if (!Pip.IsValid()) return;
	const FVector P = Pip->GetActorLocation();
	const bool bFloor = P.Z < 200.f;
	// (Gate 2 is gone - playtest: grab the key and go. Lanes: hall from y 8 m, loading run from y 16 m.)
	if (bFloor && P.Y > 1660.f) bReachedRun = true;
	if (bFloor && P.Y > 830.f) bReachedHall = true;
	for (TActorIterator<AShelfLifeSensorPuck> It(GetWorld()); It; ++It)
	{
		if (It->bSentry && bReachedRun && P.X > It->GetActorLocation().X + 60.f) bPastSentry = true;
	}
}

void AShelfLifeCoopDirector::GetObjectives(bool bTock, TArray<FShelfLifeObjective>& Out) const
{
	Out.Reset();
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	const AShelfLifePendulumBrake* Brake = Cast<AShelfLifePendulumBrake>(BrakeRef.Get());
	const AShelfLifeCrank* Crank = Cast<AShelfLifeCrank>(CrankRef.Get());
	const AShelfLifeKeyCabinet* Cabinet = Cast<AShelfLifeKeyCabinet>(CabinetRef.Get());
	const AShelfLifeShutter* Shutter = Cast<AShelfLifeShutter>(ShutterRef.Get());
	const bool bOut = W && W->bEscaped;
	const bool bKey = (W && W->bKeyTaken) || bOut;
	const bool bKeyIn = (Shutter && Shutter->IsKeyIn()) || bOut;
	const bool bBrake = (Brake && Brake->IsHeld()) || (Cabinet && Cabinet->IsOpen()) || bKey;
	const bool bCrank = (Crank && Crank->IsAligned()) || bKey;
	// Each step waits for its trigger (playtest): the finished one clears, nothing shows until the next one's cutscene.
	bool bReadyNext = true;
	auto Add = [&Out, &bReadyNext](const FText& Text, bool bDone, const FText& Tip) { Out.Add({ Text, bDone, Tip, bReadyNext }); bReadyNext = true; };
	auto After = [this, &bReadyNext](const TCHAR* Beat) { bReadyNext = SeenBeats.Contains(FName(Beat)); };
	// Loading run, in order (playtest): through the gate together -> (mat cutscene) sneak across -> sentry.
	bool bBothPastMat = bPastSentry;
	if (Pip.IsValid() && Tock.IsValid())
		for (TActorIterator<AShelfLifeTremorMat> M(GetWorld()); M; ++M)
		{
			const float MatX = M->GetActorLocation().X + 130.f;
			const float MatY = M->GetActorLocation().Y;
			auto Past = [MatX, MatY](const AActor* A) { return A->GetActorLocation().X > MatX && FMath::Abs(A->GetActorLocation().Y - MatY) < 450.f && A->GetActorLocation().Y > 1640.f; };   // loading run only
			bBothPastMat |= Past(Pip.Get()) && Past(Tock.Get());   // in the loading run, not the aisle at the same X
		}
	const bool bThroughGate = SeenBeats.Contains(TEXT("Mat")) || bBothPastMat;
	// First lesson: slip past the aisle puck unseen (both toys past it).
	bool bPastPuck = bReachedHall;
	if (Pip.IsValid() && Tock.IsValid())
		for (TActorIterator<AShelfLifeSensorPuck> P0(GetWorld()); P0; ++P0)
			if (!P0->bSentry && !P0->bWakeOnMat)
			{
				const float PuckX = P0->GetActorLocation().X + 150.f;
				bPastPuck |= Pip->GetActorLocation().X > PuckX && Tock->GetActorLocation().X > PuckX;
			}
	const FText PuckObj = LOCTEXT("ObjPuck", "Get past the sensor puck without being seen");
	const FText PuckTip = LOCTEXT("TipPuck", "Hide behind the blocks - go while it looks away");
	const bool bSpring = (W && W->bTimeLockUnlocked) || bPastSentry;
	bool bPastLaser = bPastSentry, bTockPastLaser = bPastSentry;
	if (Pip.IsValid() && Tock.IsValid())
		for (TActorIterator<AShelfLifeLaserTrap> L(GetWorld()); L; ++L)
		{
			const FVector LA = L->GetActorLocation();
			auto Past = [LA](const AActor* A) { return A->GetActorLocation().X > LA.X + 40.f && FMath::Abs(A->GetActorLocation().Y - LA.Y) < 300.f && A->GetActorLocation().Y > 1640.f; };   // in the loading run only (the hall's north edge is within 5 m of it)
			bPastLaser |= Past(Pip.Get()) && Past(Tock.Get());
			bTockPastLaser |= Past(Tock.Get());
		}
	const bool bTwo = true;   // one route for 1 and 2 players (1 player switches toys)
	if (!bTock)
	{
		if (bTwo) { After(TEXT("Puck")); Add(PuckObj, bPastPuck, PuckTip); }
		if (bTwo) After(TEXT("Climb")); bReadyNext |= bReachedHall;
		if (bTwo) Add(LOCTEXT("ObjPipWall4", "Walk up the purple wall with Tock"), bReachedHall, LOCTEXT("TipPipWall2", "Tock hops on (his X) - then E at the purple wall"));
		else
		{
			Add(LOCTEXT("ObjPip1", "Pick up Tock"), bEverCarried, LOCTEXT("TipPip1b", "E next to Tock"));
			After(TEXT("Puck")); Add(PuckObj, bPastPuck, PuckTip);
			After(TEXT("Climb")); bReadyNext |= bReachedHall;
			Add(LOCTEXT("ObjPipWall", "Climb the purple wall into the clock hall"), bReachedHall, LOCTEXT("TipPipWallSolo", "E at the purple wall"));
		}
		After(TEXT("Brake")); bReadyNext |= bBrake;
		if (!bTwo) Add(LOCTEXT("ObjPipBrake", "Chain the glowing brake - stop the pendulum"), bBrake, LOCTEXT("TipPipBrake", "Right mouse when it glows gold"));
		Add(LOCTEXT("ObjPipCrank2", "Wind the crank"), bCrank, bTwo ? LOCTEXT("TipPipCrank", "E at the crank - Tock keeps the Lensling asleep") : LOCTEXT("TipPipCrankSolo", "E at the crank"));
		{
			const int32 KP = KeyPhase();
			bool bUnder = false;   // (playtest: no "let Tock hop on" step - just get under the key)
			for (TActorIterator<AShelfLifeWindingKey> K(GetWorld()); K; ++K)
				if (Pip.IsValid() && !K->bLocked && !K->GetCarrier() && FVector::Dist2D(Pip->GetActorLocation(), K->GetFocusLocation()) < 120.f) bUnder = true;
			if (KP == 0 || !bUnder) Add(LOCTEXT("ObjPipK2", "Walk under the cabinet"), bKey, LOCTEXT("TipPipK2", "Stand right below the key"));
			else Add(LOCTEXT("ObjPipK3", "Hold still under the key"), bKey, LOCTEXT("TipPipK3", "Tock jumps off your cap for it"));
		}
		Add(LOCTEXT("ObjRun", "Head to the loading run together"), bThroughGate, LOCTEXT("TipRun", "Through the doorway by the Lensling"));
		After(TEXT("Mat"));
		Add(LOCTEXT("ObjMat", "Sneak across the tremor mat"), bBothPastMat, LOCTEXT("TipMatPip2", "Hold Space - walking rattles the sleeping puck awake"));
		bReadyNext = bSpring;
		Add(LOCTEXT("ObjPipLever1", "Hold the lever so Tock can cross"), bTockPastLaser, FText::GetEmpty());
		Add(LOCTEXT("ObjPipLever2", "Cross while Tock holds the far lever"), bPastLaser, FText::GetEmpty());
		After(TEXT("Sentry"));
		Add(bTwo ? LOCTEXT("ObjPipSentry4", "Sneak past the sentry once Tock freezes it") : LOCTEXT("ObjPipSentry", "Freeze the sentry puck (Q), walk past"), bPastSentry,
			bTwo ? LOCTEXT("TipPipSentry", "Its eye goes grey while frozen - go!") : LOCTEXT("TipPipSentrySolo", "Q while looking at it"));
		bReadyNext = bKeyIn;   // shows once Tock has put the key in
		Add(LOCTEXT("ObjPip6", "Pull a handle together"), bOut, bTwo ? LOCTEXT("TipPip6b", "The glowing handles beside the shutter - take one (E), Tock takes the other") : LOCTEXT("TipPip6Solo", "E on one handle - Tock chains the other (RMB)"));
	}
	else
	{
		After(TEXT("Puck")); Add(PuckObj, bPastPuck, PuckTip);
		After(TEXT("Climb")); bReadyNext |= bReachedHall;
		Add(LOCTEXT("ObjTockWall3", "Ride Pip over the purple wall"), bReachedHall, LOCTEXT("TipTockWall2", "Meet Pip at the purple wall - X to hop on"));
		After(TEXT("Brake")); bReadyNext |= bBrake;
		Add(LOCTEXT("ObjTock1f", "Chain the glowing brake"), bBrake, Tock.IsValid() && Tock->IsCarried()
			? LOCTEXT("TipTockBrake3", "Hop off Pip (X), get close - RT when it glows gold") : LOCTEXT("TipTockBrake2", "Get close - RT when it glows gold"));
		Add(LOCTEXT("ObjTock2e", "Hold the brake until Pip winds the crank"), bCrank, LOCTEXT("TipTockHold3", "Letting go wakes the Lensling"));
		{
			const int32 KP = KeyPhase();
			if (KP == 1) Add(LOCTEXT("ObjTockK1", "Hop onto Pip"), bKey, LOCTEXT("TipTockK1", "Walk up to Pip - X"));
			else Add(LOCTEXT("ObjTockK3", "Jump and grab the key"), bKey, LOCTEXT("TipTockK3", "A to jump - X when you're level with the key"));   // (no "ride" step)
		}
		Add(LOCTEXT("ObjRun", "Head to the loading run together"), bThroughGate, LOCTEXT("TipRun", "Through the doorway by the Lensling"));
		After(TEXT("Mat"));
		Add(LOCTEXT("ObjMat", "Sneak across the tremor mat"), bBothPastMat, LOCTEXT("TipMatTock", "Hold B - walking rattles the sleeping puck awake"));
		Add(LOCTEXT("ObjTockGlass", "Grab the hourglass"), bSpring, LOCTEXT("TipGlass", "The glowing hourglass past the mat - walk into it"));
		bReadyNext = bSpring;
		Add(LOCTEXT("ObjTockLever1", "Cross while Pip holds the lever"), bTockPastLaser, FText::GetEmpty());
		Add(LOCTEXT("ObjTockLever2", "Hold the far lever for Pip"), bPastLaser, FText::GetEmpty());
		After(TEXT("Sentry"));
		Add(LOCTEXT("ObjTockSentry3", "Freeze the sentry puck"), bPastSentry, LOCTEXT("TipTockSentry2", "Aim at it until it glows blue - then Y, and sneak past"));
		Add(LOCTEXT("ObjTockKeyIn", "Put the key in the shutter"), bKeyIn, LOCTEXT("TipTockKeyIn2", "The glowing brass post in front of the shutter - X"));
		Add(LOCTEXT("ObjTock6", "Pull the other shutter handle with Pip"), bOut, LOCTEXT("TipTock6c", "The glowing handles beside the shutter - take the other one (X) with Pip"));
	}
}

AActor* AShelfLifeCoopDirector::ObjectiveTarget(bool bTock) const
{
	TArray<FShelfLifeObjective> List;
	GetObjectives(bTock, List);
	int32 Next = 0;
	while (List.IsValidIndex(Next) && List[Next].bDone) ++Next;
	const AShelfLifeShutter* Shutter = Cast<AShelfLifeShutter>(ShutterRef.Get());
	auto Handle = [this, Shutter](int32 I) -> AActor*
	{
		if (Shutter && Shutter->Handles.IsValidIndex(I) && Shutter->Handles[I]) return Shutter->Handles[I].Get();
		return ShutterRef.Get();
	};
	if (bTock)
	{
		if (Next <= 1) return BrakeRef.Get();
		return Next == 2 ? Handle(1) : nullptr;
	}
	switch (Next)
	{
	case 0: return Tock.IsValid() && !Tock->IsCarried() ? Tock.Get() : nullptr;
	case 1: return CrankRef.Get();
	case 2: return CabinetRef.Get();
	case 3: return ShutterRef.Get();
	case 4: return Handle(0);
	default: return nullptr;
	}
}

AActor* AShelfLifeCoopDirector::LineTarget() const
{
	// The device a voice line is about, so the wisps point at what's being explained.
	const FShelfLifeLine* L = CurrentLine();
	if (!L) return nullptr;
	const FString& K = L->Key;
	auto Nearest = [this](UClass* Class) -> AActor*
	{
		AActor* Best = nullptr;
		float BestD = TNumericLimits<float>::Max();
		const FVector From = Pip.IsValid() ? Pip->GetActorLocation() : FVector::ZeroVector;
		for (TActorIterator<AActor> It(GetWorld(), Class); It; ++It)
		{
			const float D = FVector::DistSquared(It->GetActorLocation(), From);
			if (D < BestD) { BestD = D; Best = *It; }
		}
		return Best;
	};
	if (K == TEXT("L1") || K == TEXT("L2")) return LensRef.Get();
	if (K.StartsWith(TEXT("P")) && K.Len() == 2) return Nearest(AShelfLifeSensorPuck::StaticClass());
	if (K.StartsWith(TEXT("M")) && K.Len() == 2) return Nearest(AShelfLifeTremorMat::StaticClass());
	if (K == TEXT("B1") || K == TEXT("B2") || K == TEXT("C1")) return BrakeRef.Get();
	if (K == TEXT("K1")) return CrankRef.Get();
	if (K == TEXT("CB1")) return CabinetRef.Get();
	if (K == TEXT("G1")) return ZoneRef.Get();
	if (K == TEXT("SH1") || K == TEXT("KY2")) return ShutterRef.Get();
	return nullptr;
}

void AShelfLifeCoopDirector::TickGuide(float Dt)
{
	if (!Pip.IsValid() || bIntro) return;
	FindPuzzle();
	if (Tock.IsValid() && Tock->IsCarried()) bEverCarried = true;
	// (Guide wisp streams were removed: players read them as misleading pointers. The Watchwork tour and the
	// objective checklist do the guiding now.)
}

void AShelfLifeCoopDirector::TickWhimsy(float Dt)
{
	if (!Pip.IsValid() || bIntro) return;
	// Fairy motes drifting around the toys - the night shop should feel enchanted (It Takes Two, Child of Light).
	WhimsyClock += Dt;
	if (WhimsyClock > .16f)
	{
		WhimsyClock = 0;
		const ACharacter* Around = (FMath::RandBool() || !Tock.IsValid()) ? static_cast<ACharacter*>(Pip.Get()) : static_cast<ACharacter*>(Tock.Get());
		static const FLinearColor Glows[] = { ShelfLifeColors::Gold, ShelfLifeColors::Mint, FLinearColor(1.f, .7f, .9f), ShelfLifeColors::Sky };
		FParticleBurstParams M;
		M.Count = 1;
		M.Spread = 70.f;
		M.Speed = FVector2D(8, 22);
		M.Life = FVector2D(3.f, 5.5f);
		M.Size = FVector2D(3.f, 6.f);
		M.Color = Glows[FMath::RandRange(0, 3)];
		M.EndColor = M.Color;
		M.Intensity = 6.f;
		M.Drag = .2f;
		M.Flutter = 30.f;
		M.EndSize = .1f;
		const FVector2D Ring = FVector2D(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)).GetSafeNormal() * FMath::FRandRange(120.f, 520.f);
		AParticleBurstActor::Burst(this, Around->GetActorLocation() + FVector(Ring, FMath::FRandRange(-20.f, 240.f)), M);
	}
	// Pip's paws leave little sparkle puffs while running.
	StepClock += Dt;
	const float Speed = Pip->GetVelocity().Size2D();
	if (Speed > 40.f && Pip->GetCharacterMovement()->IsMovingOnGround() && StepClock > FMath::Clamp(30.f / Speed, .12f, .35f))
	{
		StepClock = 0;
		FParticleBurstParams S;
		S.Count = 5;
		S.Spread = 75.f;
		S.Speed = FVector2D(25, 70);
		S.Life = FVector2D(.4f, .9f);
		S.Size = FVector2D(2.f, 4.f);
		S.Color = ShelfLifeColors::Gold;
		S.EndColor = FLinearColor(1.f, .6f, .9f);
		S.Intensity = 5.f;
		S.Drag = 3.f;
		AParticleBurstActor::Burst(this, Pip->GetActorLocation() - FVector(0, 0, Pip->GetSimpleCollisionHalfHeight() - 3.f), S);
	}
}

#undef LOCTEXT_NAMESPACE
