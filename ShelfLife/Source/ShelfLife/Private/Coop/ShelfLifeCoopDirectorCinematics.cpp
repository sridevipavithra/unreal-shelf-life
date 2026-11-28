// AShelfLifeCoopDirector - Cinematics: the intro cutscene and Watchwork tour, encounter beats ("villain intros"), caught / game over / retry.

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
#include "ShelfLifeLog.h"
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

void AShelfLifeCoopDirector::UpdateCinematic(float Dt)
{
	if (!Pip.IsValid() || !Tock.IsValid()) return;
	APlayerController* PC = Slots.Num() ? Slots[0].PC.Get() : nullptr;
	if (!PC || (ScriptedCamera.IsValid() && PC->GetViewTarget() == ScriptedCamera.Get())) return;
	const FVector P = Pip->GetActorLocation(), T = Tock->GetActorLocation();
	FVector Dir = (T - P).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) Dir = Pip->GetActorForwardVector();
	const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
	if (!CineCam)
	{
		CineCam = GetWorld()->SpawnActor<ACameraActor>(P, FRotator::ZeroRotator);
		CineCam->GetCameraComponent()->SetFieldOfView(42.f);
		CineCam->GetCameraComponent()->bConstrainAspectRatio = false;
		PipFacing = Dir.Rotation();
		TockFacing = (-Dir).Rotation();
	}
	// Speaker framing: narrator = slow push-in establishing shot, otherwise over the listener's shoulder.
	if (IntroIndex == 0 && UpdateTour(PC, Dt)) return;
	const FString Who = CurrentIntroSpeaker();
	const int32 Shot = Who == TEXT("Pip") ? 1 : (Who == TEXT("Tock") ? 2 : 0);
	const float Age = IntroAge;
	// Aim at the faces themselves (from the visible meshes' bounds, so any toy proportions frame right).
	auto FaceAt = [](const USkeletalMeshComponent* M, const FVector& Fallback, float Frac)
	{
		if (!M) return Fallback;
		const FBox B = M->Bounds.GetBox();
		return FVector(Fallback.X, Fallback.Y, B.Min.Z + (B.Max.Z - B.Min.Z) * Frac);
	};
	const FVector PipHead = FaceAt(URetargetedVisualLibrary::GetVisual(Pip.Get()), P, .55f);
	const FVector TockHead = FaceAt(Tock->GetMesh(), T, .72f);
	// Keep every shot out of the furniture: sweep from what we look at toward the wanted spot and stop short.
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CineCam), false, Pip.Get());
	Q.AddIgnoredActor(Tock.Get());
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	auto Clear = [&](const FVector& From, const FVector& To, float& Free) -> FVector
	{
		FHitResult H;
		const bool bHit = GetWorld()->SweepSingleByObjectType(H, From, To, FQuat::Identity, Solid, FCollisionShape::MakeSphere(25.f), Q);
		Free = bHit ? H.Distance : FVector::Dist(From, To);
		return bHit ? From + (To - From).GetSafeNormal() * FMath::Max(H.Distance - 20.f, 40.f) : To;
	};
	FVector At, Look;
	if (Shot == 0)
	{
		const FVector Mid = (P + T) * .5f;
		Look = Mid + FVector(0, 0, 30.f);
		if (EstablishDir.IsNearlyZero())   // pick the side of the toys with the clearest view, once
		{
			float Best = -1.f;
			for (const FVector& D : { -Side, Side, -Dir, Dir, (-Side - Dir).GetSafeNormal(), (Side - Dir).GetSafeNormal() })
			{
				float Free = 0;
				Clear(Look, Look + D * 650.f + FVector(0, 0, 240.f), Free);
				if (Free > Best) { Best = Free; EstablishDir = D; }
			}
		}
		float Free;
		At = Clear(Look, Look + EstablishDir * (650.f - Age * 25.f) + FVector(0, 0, 240.f - Age * 8.f), Free);
	}
	else
	{
		// Over the listener's shoulder. Try both shoulders and a higher angle; take the clearest. If every option
		// is cramped by furniture, use the wide two-shot instead of pushing the lens into someone's ears.
		const bool bPip = Shot == 1;
		const FVector Listener = bPip ? T : P;
		const FVector Away = bPip ? Dir : -Dir;            // from the speaker through the listener
		Look = bPip ? PipHead : TockHead;
		const float Dist = 115.f - Age * 3.f;
		const FVector ListenerEye(Listener.X, Listener.Y, Look.Z);
		const FVector Offs[] = { Side * 55.f + FVector(0, 0, 6.f), -Side * 55.f + FVector(0, 0, 6.f),
			Side * 50.f + FVector(0, 0, 60.f), -Side * 50.f + FVector(0, 0, 60.f) };
		if (Shot != CineShot || CineAngle < 0)
		{
			// Choose the angle once when the shot starts, then hold it (re-choosing every frame made the camera jitter).
			float Best = -1.f;
			for (int32 I = 0; I < 4; ++I)
			{
				const FVector Want = ListenerEye + Away * Dist + Offs[I];
				float Free;
				Clear(Look, Want, Free);
				const float Ratio = Free / FMath::Max(1.f, FVector::Dist(Look, Want)) * (Offs[I].Z > 50.f ? .8f : 1.f);
				if (Ratio > Best) { Best = Ratio; CineAngle = I; CineFree = Ratio; }
			}
		}
		const float BestFree = CineFree;
		float Free;
		At = Clear(Look, ListenerEye + Away * Dist + Offs[CineAngle], Free);
		// Never a face-filling extreme close-up: if furniture (a shelf board) pushes the lens in, use the two-shot.
		if (BestFree < .75f || FVector::Dist(At, Look) < 95.f)
		{
			const FVector Mid = (P + T) * .5f;
			if (EstablishDir.IsNearlyZero()) EstablishDir = -Side;
			// Try a few heights (on a shelf the board above blocks a high angle) and keep the most open one.
			float BestTwo = -1.f;
			for (const float Up : { 70.f, 30.f, 120.f, 160.f })
			{
				float F2;
				const FVector Try = Clear(Mid + FVector(0, 0, 30.f), Mid + FVector(0, 0, 30.f) + EstablishDir * 420.f + FVector(0, 0, Up), F2);
				if (F2 > BestTwo + 30.f) { BestTwo = F2; At = Try; }
			}
			Look = Mid + FVector(0, 0, 30.f);
		}
	}
	const bool bCut = Shot != CineShot;
	CineShot = Shot;
	const FVector Pos = bCut ? At : FMath::VInterpTo(CineCam->GetActorLocation(), At, Dt, 4.f);
	CineLook = bCut ? Look : FMath::VInterpTo(CineLook, Look, Dt, 2.5f);   // steady aim (the bodies animate)
	Look = CineLook;
	CineCam->SetActorLocationAndRotation(Pos, (Look - Pos).Rotation());
	CineLens(FVector::Dist(Pos, Look), 42.f);
	if (PC->GetViewTarget() != CineCam) PC->SetViewTarget(CineCam);
	// The toys act: hesitant steps, glances and turns (StageIntro); the talk / react clips and painted faces do the rest.
	StageIntro(Dt);
}

bool AShelfLifeCoopDirector::UpdateTour(APlayerController* PC, float Dt)
{
	// Opening shot only (the guards are introduced when the players first meet them): a slow crane from high over
	// the shop down onto the two toys at their shelf, timed to the narrator's line.
	if (!Pip.IsValid() || !Tock.IsValid()) return false;
	const FVector Mid = (Pip->GetActorLocation() + Tock->GetActorLocation()) * .5f + FVector(0, 0, 30.f);
	// The crane must stay inside the room: every position is swept from the toys outward and stops short of
	// walls, ceiling and furniture (it used to start outside the building and fly through the wall).
	FCollisionQueryParams Q(SCENE_QUERY_STAT(Establish), false, Pip.Get());
	Q.AddIgnoredActor(Tock.Get());
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	auto Reach = [&](const FVector& To) -> FVector
	{
		FHitResult H;
		if (!GetWorld()->SweepSingleByObjectType(H, Mid, To, FQuat::Identity, Solid, FCollisionShape::MakeSphere(40.f), Q)) return To;
		return Mid + (To - Mid).GetSafeNormal() * FMath::Max(H.Distance - 30.f, 60.f);
	};
	if (EstablishDir.IsNearlyZero())
	{
		// Pick the direction with the most open room (usually straight down the aisle).
		float Best = -1.f;
		const FVector Dir = (Tock->GetActorLocation() - Pip->GetActorLocation()).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector);
		for (const FVector& D : { Dir, -Dir, -Side, Side, (-Side - Dir).GetSafeNormal(), (Side - Dir).GetSafeNormal(), (-Side + Dir).GetSafeNormal(), (Side + Dir).GetSafeNormal() })
		{
			const float Free = FVector::Dist(Mid, Reach(Mid + D * 1100.f + FVector(0, 0, 380.f)));
			if (Free > Best) { Best = Free; EstablishDir = D; }
		}
	}
	const float Length = FMath::Max(IntroVoiceLength + .7f, 6.f);
	const float T = FMath::Clamp(IntroAge / Length, 0.f, 1.f);
	const float E = T * T * (3 - 2 * T);
	const FVector High = Reach(Mid + EstablishDir * 1100.f + FVector(0, 0, 380.f));
	const FVector Low = Reach(Mid + EstablishDir * 420.f + FVector(0, 0, 110.f));
	const FVector At = FMath::Lerp(High, Low, E);
	const FVector Look = FMath::Lerp(Mid + FVector(0, 0, -60.f), Mid, E);
	const bool bCut = CineShot != 100;
	CineShot = 100;
	const FVector Pos = bCut ? At : FMath::VInterpTo(CineCam->GetActorLocation(), At, Dt, 6.f);
	CineLook = bCut ? Look : FMath::VInterpTo(CineLook, Look, Dt, 6.f);
	CineCam->SetActorLocationAndRotation(Pos, (CineLook - Pos).Rotation());
	CineLens(FVector::Dist(Pos, CineLook), FMath::Lerp(55.f, 42.f, E));
	if (PC->GetViewTarget() != CineCam) PC->SetViewTarget(CineCam);
	return true;
}

void AShelfLifeCoopDirector::CineLens(float FocusDistance, float FOV)
{
	if (!CineCam) return;
	UCameraComponent* Cam = CineCam->GetCameraComponent();
	Cam->SetFieldOfView(FOV);
	FPostProcessSettings& P = Cam->PostProcessSettings;
	Cam->PostProcessBlendWeight = 1.f;
	P.bOverride_DepthOfFieldFocalDistance = true;
	P.DepthOfFieldFocalDistance = FocusDistance;
	P.bOverride_DepthOfFieldFstop = true;
	P.DepthOfFieldFstop = 1.8f;
	P.bOverride_DepthOfFieldSensorWidth = true;
	P.DepthOfFieldSensorWidth = 36.f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = .55f;
	P.bOverride_FilmGrainIntensity = true;
	P.FilmGrainIntensity = .08f;
}

float AShelfLifeCoopDirector::GetTourCardAge() const
{
	if (!bBeat || Beat.Title.IsEmpty()) return -1.f;
	return BeatAge - (Beat.bGuard ? 1.f : .5f);   // guards: the card slams in as the punch-in lands
}

bool AShelfLifeCoopDirector::GetTourCaption(FText& Title, FText& Body) const
{
	if (GetTourCardAge() < 0) return false;
	Title = Beat.Title;
	Body = FText::GetEmpty();   // playtest: no sub-text on the cards - the voice-over covers it
	return true;
}

void AShelfLifeCoopDirector::TickBeats(float Dt)
{
	TickChainGlow();
	if (bIntro || bGameOver || !Pip.IsValid() || !Tock.IsValid()) return;
	if (bBeat) return;
	FindPuzzle();
	if (IsStoryBusy()) return;   // playtest: finish the line on screen (and any queued) before the next cutscene
	if (const UShelfLifePipAbilityComponent* BPA = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>(); BPA && (BPA->IsGravityShifted() || BPA->IsTraversing())) return;
	if ((Pip->GetCharacterMovement() && Pip->GetCharacterMovement()->IsFalling()) || (Tock->GetCharacterMovement() && Tock->GetCharacterMovement()->IsFalling())) return;
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	// Who is out in the level: Pip (with Tock riding), or Tock on his own if he's the one being played.
	TArray<ACharacter*> Eyes = { Pip.Get() };
	if (!Tock->IsCarried()) Eyes.Add(Tock.Get());
	auto Sees = [&](AActor* Target, const FVector& At, float Range)
	{
		for (ACharacter* E : Eyes)
		{
			const FVector From = E->GetActorLocation() + FVector(0, 0, 40.f);
			if (FVector::Dist(From, At) > Range) continue;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BeatSight), true, E);
			Q.AddIgnoredActor(Pip.Get());
			Q.AddIgnoredActor(Tock.Get());
			Q.AddIgnoredActor(Target);
			FHitResult H;
			if (!GetWorld()->LineTraceSingleByChannel(H, From, At, ECC_Visibility, Q) || FVector::Dist(H.ImpactPoint, At) < 80.f) return true;
		}
		return false;
	};
	auto Try = [&](FBeat&& B, const FVector& At, float Range)
	{
		if (SeenBeats.Contains(B.Id) || !B.Target.IsValid() || !Sees(B.Target.Get(), At, Range)) return false;
		StartBeat(B);
		return true;
	};
	for (TActorIterator<AShelfLifeLenslingCamera> It(GetWorld()); It; ++It)
	{
		FBeat B;
		B.Target = *It; B.Id = TEXT("Lensling"); B.Size = 75.f; B.Speaker = TEXT("Tock");
		B.Title = LOCTEXT("BeatLens", "THE LENSLING");
		B.Body = LOCTEXT("BeatLensB", "Sees everything in its light. Stay out of the cone.");
		B.Line = LOCTEXT("XL1", "The Lensling! Stay out of its light!");
		const bool bSpotted = It->CanSee(Pip.Get()) || It->CanSee(Tock.Get())
			|| (!SeenBeats.Contains(B.Id) && Sees(*It, It->GetFocusLocation() + It->GetLookDirection() * 160.f, 2300.f));   // the eye pokes out of the wall
		if (bSpotted && !SeenBeats.Contains(B.Id)) { StartBeat(B); return; }
		if (Try(MoveTemp(B), It->GetFocusLocation(), 2300.f)) return;
	}
	// FTUE order: the docked puck only wakes once Tock is picked up and Pip has hopped down to the floor - its
	// wake-up IS its introduction (nothing else plays first, nothing overlaps).
	const bool bOnFloor = Pip->GetCharacterMovement() && Pip->GetCharacterMovement()->IsMovingOnGround()
		&& Pip->GetActorLocation().Z - Pip->GetSimpleCollisionHalfHeight() < 40.f;
	for (TActorIterator<AShelfLifeSensorPuck> It(GetWorld()); It; ++It)
	{
		FBeat B;
		B.Target = *It; B.Size = 45.f;
		if (It->bSentry)
		{
			B.Id = TEXT("Sentry"); B.Speaker = TEXT("Tock");
			B.Title = LOCTEXT("BeatSentry", "SENTRY PUCK");
			B.Body = LOCTEXT("BeatSentryB", "Parks in the way and never blinks. Freeze it, then slip past.");
			B.Line = LOCTEXT("XT1", "That one won't budge. Freeze it - then tiptoe by!");
			// Wakes (and is introduced) only once BOTH toys are through the laser trap, in the loading run (playtest).
			bool bPastMat = true;
			for (TActorIterator<AShelfLifeLaserTrap> L(GetWorld()); L; ++L)
			{
				const FVector LA = L->GetActorLocation();
				auto Past = [LA](const AActor* A) { return A->GetActorLocation().X > LA.X + 40.f && FMath::Abs(A->GetActorLocation().Y - LA.Y) < 300.f && A->GetActorLocation().Y > 1640.f; };   // in the loading run only (the hall's north edge is within 5 m of it)
				bPastMat = Past(Pip.Get()) && Past(Tock.Get());
			}
			if (!bPastMat) continue;
			// Playtest: the sentry wakes with a voice line only (no cutscene).
			if (It->IsAsleep()) It->Wake();
			if (!SeenBeats.Contains(B.Id))
			{
				SeenBeats.Add(B.Id);
				Say(TEXT("Tock"), B.Line);
				return;
			}
			continue;
		}
		B.Id = TEXT("Puck"); B.Speaker = TEXT("Pip");
		B.Title = LOCTEXT("BeatPuck", "SENSOR PUCK");
		B.Body = LOCTEXT("BeatPuckB", "Rolls its rounds and peeks with a ray. Hide till it passes.");
		B.Line = LOCTEXT("XP1", "A sensor puck! Hide till it rolls past.");
		if (It->bWakeOnMat) continue;   // the mat's sleeper is part of the mat beat
		if (It->IsAsleep())
		{
			// Wake (and introduce) it only once Pip, with Tock aboard, is actually near it - not on pick-up.
			const float Near = FMath::Min(FVector::Dist2D(Pip->GetActorLocation(), It->GetActorLocation()), FVector::Dist2D(Tock->GetActorLocation(), It->GetActorLocation()));
			if (!bOnFloor || Near > 700.f) continue;
			It->Wake();
			if (!SeenBeats.Contains(B.Id)) { StartBeat(B); return; }
			continue;
		}
		if (Try(MoveTemp(B), It->GetActorLocation() + FVector(0, 0, 25.f), 1000.f)) return;
	}
	// The crossing wall: introduced once the puck lesson is done and Tock is aboard (strictly in order).
	float PuckX = 0.f;
	for (TActorIterator<AShelfLifeSensorPuck> P0(GetWorld()); P0; ++P0) if (!P0->bSentry && !P0->bWakeOnMat) PuckX = P0->GetActorLocation().X;
	const bool bBothPastPuck = Pip->GetActorLocation().X > PuckX + 150.f && Tock->GetActorLocation().X > PuckX + 150.f;
	if (SeenBeats.Contains(TEXT("Puck")) && bBothPastPuck)
	{
		for (TActorIterator<AShelfLifeGravityZone> It(GetWorld()); It; ++It)
		{
			if (!It->bCrossing) continue;
			FBeat B;
			B.Target = *It; B.Id = TEXT("Climb"); B.Size = 200.f; B.Speaker = TEXT("Tock"); B.bGuard = false; B.MinLength = 2.6f;
			B.Title = LOCTEXT("BeatGravity", "GRAVITY WALL");
			B.Body = LOCTEXT("BeatGravityB", "Walk into the purple glow and up - over the top into the next hall.");
			B.Line = LOCTEXT("XG1", "A purple wall? Wall-walking time!");
			const float Near = FMath::Min(FVector::Dist2D(Pip->GetActorLocation(), It->GetActorLocation()), FVector::Dist2D(Tock->GetActorLocation(), It->GetActorLocation()));
			// Playtest: no cutscene for the wall - Tock just says it when they're up close.
			if (Near < 450.f && !SeenBeats.Contains(B.Id))
			{
				SeenBeats.Add(B.Id);
				Say(TEXT("Tock"), B.Line);
				return;
			}
		}
	}
	// The laser trap: introduced once Tock has the spring and they're close (after the mat).
	for (TActorIterator<AShelfLifeLaserTrap> It(GetWorld()); It; ++It)
	{
		if (!SeenBeats.Contains(TEXT("Mat")) || !(W && W->bTimeLockUnlocked)) break;
		// Playtest: no cutscene - Tock just says it when they get close.
		// Only after Tock's hourglass line has been said (it's queued first; IsStoryBusy holds this until it's over).
		if (!SeenBeats.Contains(TEXT("Laser")) && Told.Contains(TEXT("Spring")) && FVector::Dist2D(Tock->GetActorLocation(), It->GetActorLocation()) < 600.f)
		{
			SeenBeats.Add(TEXT("Laser"));
			Say(TEXT("Tock"), LOCTEXT("XLV", "A laser! Pip, hold that lever - I'll grab the other one!"));
			return;
		}
	}
	for (TActorIterator<AShelfLifeTremorMat> It(GetWorld()); It; ++It)
	{
		FBeat B;
		B.Target = *It; B.Id = TEXT("Mat"); B.Size = 120.f; B.Speaker = TEXT("Tock");
		B.Title = LOCTEXT("BeatMat", "TREMOR MAT");
		B.Body = LOCTEXT("BeatMatB3", "A puck naps beside it. Walk on the mat and the rattle wakes it - sneak across!");
		B.Line = LOCTEXT("XM1", "Tremor mat! Tippy-toes... no stomping!");
		if (Try(MoveTemp(B), It->GetActorLocation() + FVector(0, 0, 10.f), 750.f)) return;
	}
	// The pendulum brake: a device beat (no villain card) once the Lensling has been met.
	if (AShelfLifePendulumBrake* Brake = Cast<AShelfLifePendulumBrake>(BrakeRef.Get()); Brake && SeenBeats.Contains(TEXT("Lensling")) && !Brake->IsHeld())
	{
		// Playtest: no cutscene for the pendulum - once both are down on the hall floor, Tock just says it.
		const bool bDown = bReachedHall && Pip->GetCharacterMovement() && Pip->GetCharacterMovement()->IsMovingOnGround();
		if (bDown && !SeenBeats.Contains(TEXT("Brake")))
		{
			SeenBeats.Add(TEXT("Brake"));
			Say(TEXT("Tock"), LOCTEXT("XB3", "The Lensling ticks with this clock! Stop the pendulum and it'll nod off."));
			return;
		}
	}
	// The pendulum just stopped: show the Lensling nodding off (cause -> effect, the first time).
	for (TActorIterator<AShelfLifeLenslingCamera> It(GetWorld()); It; ++It)
	{
		if (true || !It->IsDozing() || SeenBeats.Contains(TEXT("Doze"))) continue;   // (playtest: cutscene removed)
		FBeat B;
		B.Target = *It; B.Id = TEXT("Doze"); B.Size = 90.f; B.Speaker = TEXT("Pip"); B.bGuard = false; B.MinLength = 2.8f;
		B.Line = LOCTEXT("XD1", "Look - its eye's closing! Sneak past while it snoozes.");
		StartBeat(B);
		return;
	}
	// A gate that just opened: show where the way forward is.
	for (const TWeakObjectPtr<AActor>& G : GateRefs)
	{
		const AShelfLifeGate* Gate = Cast<AShelfLifeGate>(G.Get());
		if (!Gate || Gate->OpenAge() < 0 || Gate->OpenAge() > 8.f) continue;   // (waits for a jump to land)
		const FName Id(*FString::Printf(TEXT("Gate_%s"), *Gate->GetName()));
		if (SeenBeats.Contains(Id)) continue;
		FBeat B;
		B.Target = const_cast<AShelfLifeGate*>(Gate); B.Id = Id; B.Size = 260.f; B.bGuard = false; B.MinLength = 2.6f;
		if (Gate->OpensWhen == EShelfLifeGateOpens::KeyTaken)
		{
			B.Speaker = TEXT("Tock");
			B.Line = LOCTEXT("XGT", "The gate! To the shutter, quick-quick!");
		}
		else if (Gate->OpensWhen == EShelfLifeGateOpens::BrakeHeld)
		{
			B.Speaker = TEXT("Pip");
			B.Line = LOCTEXT("XB2", "It stopped! The crank's through here.");
		}
		else
		{
			B.Speaker = TEXT("Pip");
			B.Line = LOCTEXT("XG0", "Hold on tight - the gate's open!");
		}
		StartBeat(B);
		return;
	}
	(void)W;
}

void AShelfLifeCoopDirector::StartBeat(const FBeat& B)
{
	APlayerController* PC = Slots.Num() ? Slots[0].PC.Get() : nullptr;
	AActor* Target = B.Target.Get();
	if (!PC || !Target) return;
	SeenBeats.Add(B.Id);
	Beat = B;
	bBeat = true;
	BeatAge = 0;
	UE_LOG(LogShelfLife, Log, TEXT("Beat: %s"), *B.Id.ToString());
	BeatCenter = Target->GetActorLocation();
	if (const AShelfLifeInteractable* I = Cast<AShelfLifeInteractable>(Target)) BeatCenter = I->GetFocusLocation();
	if (const AShelfLifeGate* G = Cast<AShelfLifeGate>(Target)) BeatCenter = G->GetViewPoint();
	if (AShelfLifeSensorPuck* BeatPuck = Cast<AShelfLifeSensorPuck>(Target))
	{
		BeatCenter += FVector(0, 0, 25.f);
		BeatPuck->FaceToward(Pip->GetActorLocation());   // it looks at the toys for its introduction
	}
	// Shoot from where the player already looks (a little higher and further back): it's open space, and the cut
	// back to play is seamless. Fall back to a spot above Pip if that view is blocked.
	FVector CamAt;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamAt, CamRot);
	BeatStartRot = CamRot;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BeatVantage), true, Target);
	Q.AddIgnoredActor(Pip.Get());
	Q.AddIgnoredActor(Tock.Get());
	FHitResult H;
	const FVector Head = Pip->GetActorLocation() + FVector(0, 0, 60.f);
	const FVector ToSub = (BeatCenter - Head).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(ToSub, FVector::UpVector);
	const FVector Options[] = { Head - ToSub * 120.f + FVector(0, 0, 110.f), Head + Side * 90.f + FVector(0, 0, 120.f), Head - Side * 90.f + FVector(0, 0, 120.f),
		Head + FVector(0, 0, 170.f), CamAt + FVector(0, 0, 40.f), CamAt };
	auto SeesSubject = [&](const FVector& O)
	{
		return !GetWorld()->SweepSingleByChannel(H, O, BeatCenter, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.f), Q) || FVector::Dist(H.ImpactPoint, BeatCenter) < 70.f;
	};
	bool bFound = false;
	for (const FVector& O : Options)
	{
		FHitResult Blocked;
		const bool bInside = GetWorld()->SweepSingleByChannel(Blocked, Head, O, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(25.f), Q);
		if (bInside) continue;
		if (SeesSubject(O)) { BeatVantage = O; bFound = true; break; }
	}
	if (!bFound)
	{
		// Nothing near Pip sees it (a block or shelf in the way): shoot from the subject's side of the room instead,
		// on the side facing Pip, from a spot that is open and has a clear line to it.
		BeatVantage = Options[3];
		const FVector Back = (Head - BeatCenter).GetSafeNormal2D();
		for (const float Yaw : { 0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f, 180.f })
		{
			for (const float Dist : { 380.f, 260.f, 520.f })
			{
				const FVector O = BeatCenter + Back.RotateAngleAxis(Yaw, FVector::UpVector) * Dist + FVector(0, 0, 160.f);
				FHitResult Blocked;
				if (GetWorld()->SweepSingleByChannel(Blocked, BeatCenter + FVector(0, 0, 60.f), O, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(30.f), Q)) continue;
				if (SeesSubject(O)) { BeatVantage = O; bFound = true; break; }
			}
			if (bFound) break;
		}
		if (bFound) { CamAt = BeatVantage; CamRot = (BeatCenter - BeatVantage).Rotation(); }   // cut straight there
	}
	if (!CineCam)
	{
		CineCam = GetWorld()->SpawnActor<ACameraActor>(CamAt, CamRot);
		CineCam->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	CineCam->SetActorLocationAndRotation(CamAt, CamRot);
	CineLook = BeatStartLook = CamAt + CamRot.Vector() * 500.f;
	CineLens(500.f, 75.f);
	for (FSlot& S : Slots) if (S.PC.IsValid()) { S.PC->SetViewTarget(CineCam); S.PC->SetIgnoreMoveInput(true); S.PC->SetIgnoreLookInput(true); }
	Freeze(true);
	if (UCharacterMovementComponent* M = Pip->GetCharacterMovement()) M->StopMovementImmediately();
	// The beat's line plays now (anything queued is stale once the camera cuts away).
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this); W && !B.Line.IsEmpty())
	{
		// The beat's line jumps the queue; what was waiting (an interrupted line too) plays after it, not lost.
		Say(B.Speaker, B.Line);
		FShelfLifeLine Mine = W->Lines.Pop();
		const double Now = W->Now();
		W->Lines.RemoveAll([](const FShelfLifeLine& L) { return L.bStarted; });   // a line cut off by the beat is dropped
		for (FShelfLifeLine& L : W->Lines) L.QueuedAt = Now + 4.0;                    // the rest wait their turn
		W->Lines.Insert(Mine, 0);
		W->LineAge = 0;
	}
	if (B.bGuard)
	{
		if (UShelfLifePipAbilityComponent* A = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>()) A->React(false);
		Tock->React(false);
		FaceAnimator->Express(true, true, 4, 1.4f);
	}
}

void AShelfLifeCoopDirector::UpdateBeat(APlayerController* PC, float Dt)
{
	if (!bBeat || !CineCam) return;
	BeatAge += Dt;
	// Length: the voiced line plus a beat, never shorter than MinLength.
	float Length = Beat.MinLength;
	if (const FShelfLifeLine* L = CurrentLine(); L && L->bStarted && L->Text.EqualTo(Beat.Line)) Length = FMath::Max(Length, L->Duration + .2f);
	if (BeatAge > Length) { EndBeat(); return; }
	const bool bGuard = Beat.bGuard;
	// 0 - .6 s: the camera turns from the player's view to the subject. Guards: a telephoto punch-in at .7 s with
	// a dutch tilt and a flash; devices / gates: a slow push.
	const float Turn = FMath::Clamp(BeatAge / .6f, 0.f, 1.f);
	const float TurnE = Turn * Turn * (3 - 2 * Turn);
	const FVector Look = FMath::Lerp(BeatStartLook, BeatCenter, TurnE);
	const FVector Pos = FMath::Lerp(CineCam->GetActorLocation(), BeatVantage + (BeatCenter - BeatVantage).GetSafeNormal() * (BeatAge * 18.f), FMath::Min(1.f, Dt * 6.f));
	const float D = FMath::Max(100.f, FVector::Dist(Pos, BeatCenter));
	const float Punch = bGuard ? FMath::Clamp((BeatAge - .7f) / .3f, 0.f, 1.f) : FMath::Clamp((BeatAge - .3f) / (Length - .3f), 0.f, 1.f);
	const float E = bGuard ? 1.f - FMath::Pow(1.f - Punch, 3.f) : Punch * Punch * (3 - 2 * Punch);
	const float WideW = FMath::Max(D * 1.4f, 600.f);
	const float CloseW = Beat.Size * (bGuard ? 3.4f : 4.5f);
	const float FOV = FMath::Clamp(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Lerp(WideW, CloseW, E) * .5f / D)), 8.f, 80.f);
	if (bGuard && Punch >= 1.f && LastFlashShot != 1000)
	{
		LastFlashShot = 1000;
		if (UScreenEffectsSubsystem* FX = UScreenEffectsSubsystem::Get(this)) FX->Flash(ShelfLifeColors::Berry, .12f);
	}
	FRotator R = (Look - Pos).Rotation();
	R.Roll = bGuard ? 6.f * E : 0.f;
	CineCam->SetActorLocationAndRotation(Pos, R);
	CineLens(D, FOV);
	CineLook = Look;
}

void AShelfLifeCoopDirector::EndBeat()
{
	if (!bBeat) return;
	bBeat = false;
	LastFlashShot = -99;
	Freeze(false);
	// Fair restart: whatever was building up while the camera was away is forgiven.
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this))
	{
		for (ACharacter* Toy : W->GetToys()) W->SetSuspicion(Toy, FMath::Min(W->GetSuspicion(Toy), .15f));
	}
	for (FSlot& S : Slots)
	{
		if (!S.PC.IsValid()) continue;
		S.PC->SetIgnoreMoveInput(false);
		S.PC->SetIgnoreLookInput(false);
		APawn* Pawn = S.PC->GetPawn();
		if (Pawn == Pip.Get() && CameraRig->GetPipCamera()) S.PC->SetViewTarget(CameraRig->GetPipCamera());
		else if (Pawn) S.PC->SetViewTarget(Pawn);
	}
	if (CineCam)
	{
		CineCam->Destroy();
		CineCam = nullptr;
	}
	if (Beat.Id == TEXT("Puck")) Hint(LOCTEXT("HintHide", "Hide"), LOCTEXT("HintHideB", "Duck behind the blocks - move while it looks away"));
	if (Beat.Id == TEXT("Sentry")) Hint(TockKey(TEXT("Q"), TEXT("Y")), LOCTEXT("HintTimeLock", "Time lock: look at it and freeze it, then walk past"), 2);
	if (Beat.Id == TEXT("Climb")) Hint(LOCTEXT("HintE", "E"), LOCTEXT("HintWallWalk", "At the purple wall: step on, walk up and over (E lets go)"), 1);
	if (Beat.Id == TEXT("Mat")) Hint(LOCTEXT("HintSneak", "Sneak"), LOCTEXT("HintSneakB", "Sneak across - Pip: hold Shift, Tock: hold B"));
}

void AShelfLifeCoopDirector::Freeze(bool bOn)
{
	// Guards hold still while the camera is away (and during the caught screen).
	if (bOn)
	{
		Frozen.Reset();
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if ((It->IsA<AShelfLifeLenslingCamera>() || It->IsA<AShelfLifeSensorPuck>() || It->IsA<AShelfLifeTremorMat>()) && It->CustomTimeDilation > .01f)
			{
				It->CustomTimeDilation = 0.f;
				Frozen.Add(*It);
			}
		}
	}
	else
	{
		for (const TWeakObjectPtr<AActor>& A : Frozen) if (A.IsValid()) A->CustomTimeDilation = 1.f;
		Frozen.Reset();
	}
}

void AShelfLifeCoopDirector::TickGameOver(float Dt)
{
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W) return;
	if (!bGameOver)
	{
		if (!W->bCaught) return;
		bGameOver = true;
		GameOverAge = 0;
		if (bBeat) EndBeat();
		Freeze(true);
		W->Lines.Reset();
		W->LineAge = 0;
		Say(TEXT("Pip"), LOCTEXT("XCA", "Eep! Caught!"));
		CameraRig->Jolt();
		if (UScreenEffectsSubsystem* FX = UScreenEffectsSubsystem::Get(this)) FX->Flash(ShelfLifeColors::Berry, .25f);
		for (FSlot& S : Slots) if (S.PC.IsValid()) { S.PC->SetIgnoreMoveInput(true); S.PC->SetIgnoreLookInput(true); }
		if (UCharacterMovementComponent* M = Pip.IsValid() ? Pip->GetCharacterMovement() : nullptr) M->StopMovementImmediately();
	}
	GameOverAge += Dt;
	// The camera drifts in on the caught toy while the screen dims.
	if (CameraRig->GetPipCamera() && Pip.IsValid() && Slots.Num() && Slots[0].PC.IsValid() && Slots[0].PC->GetViewTarget() == CameraRig->GetPipCamera())
	{
		const FVector Focus = Pip->GetActorLocation() + FVector(0, 0, 30.f);
		const FVector At = FMath::VInterpTo(CameraRig->GetPipCamera()->GetActorLocation(), Focus + (CameraRig->GetPipCamera()->GetActorLocation() - Focus).GetSafeNormal() * 140.f, Dt, .8f);
		FRotator R = FMath::RInterpTo(CameraRig->GetPipCamera()->GetActorRotation(), (Focus - At).Rotation(), Dt, 3.f);
		R.Roll = FMath::Min(GameOverAge * 4.f, 5.f);
		CameraRig->GetPipCamera()->SetActorLocationAndRotation(At, R);
	}
	if (GameOverAge - Dt <= 0.f && GameOverAge > 0.f) USoundLibrary::Play2D(this, TEXT("SFX_Caught_Reset"), .8f, .9f);
	// Retry: any player's E / Enter / Space / A / X / left click (polled - Slate focus didn't deliver it in split
	// screen), or by itself after a few seconds.
	if (GameOverAge > .6f)
	{
		bool bPressed = GameOverAge > 4.f;
		for (const FSlot& S : Slots)
		{
			const APlayerController* RPC = S.PC.Get();
			if (!RPC) continue;
			for (const FKey& K : { EKeys::E, EKeys::Enter, EKeys::SpaceBar, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Left })
				bPressed |= RPC->WasInputKeyJustPressed(K) || RPC->IsInputKeyDown(K);
		}
		if (bPressed) { Retry(); return; }
	}
	// After a beat, hand the mouse to the retry button (keyboard / gamepad work too).
	if (GameOverAge > .9f && GameOverAge - Dt <= .9f)
	{
		for (FSlot& S : Slots)
		{
			if (!S.PC.IsValid()) continue;
			S.PC->SetShowMouseCursor(true);
			FInputModeGameAndUI Mode;
			Mode.SetHideCursorDuringCapture(false);
			if (S.HUD.IsValid()) Mode.SetWidgetToFocus(S.HUD);
			S.PC->SetInputMode(Mode);
		}
	}
}

FText AShelfLifeCoopDirector::GetCaughtText() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	FString By = W ? W->CaughtBy : FString();
	if (By.IsEmpty()) By = TEXT("the Watchwork");
	return FText::Format(LOCTEXT("CaughtBy", "Spotted by {0}."), FText::FromString(By));
}

void AShelfLifeCoopDirector::Retry()
{
	// Instant, in place (playtest: reloading the level froze the window ~8 s and looked broken). Back to the start of
	// the room you were caught in; progress made so far (key, stopped pendulum, time spring) is kept.
	if (!bGameOver || GameOverAge < .4f) return;
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	bGameOver = false;
	Freeze(false);
	if (W)
	{
		W->bCaught = false;
		W->CaughtBy.Reset();
		for (ACharacter* Toy : W->GetToys()) W->SetSuspicion(Toy, 0.f);
		W->Lines.Reset();
		W->LineAge = 0;
	}
	if (UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this)) if (T->GetLocked()) T->ReleaseLock();
	for (TActorIterator<AShelfLifeSensorPuck> It(GetWorld()); It; ++It) It->ResetToPost();
	for (TActorIterator<AShelfLifeLenslingCamera> It(GetWorld()); It; ++It) It->ResetAlert();
	// Checkpoint: start of the current room.
	FVector CP = Pip.IsValid() ? Pip->GetActorLocation() : FVector::ZeroVector;
	float Yaw = 0.f;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It) if (!It->PlayerStartTag.IsEqual(TEXT("Tock"))) { CP = It->GetActorLocation(); Yaw = It->GetActorRotation().Yaw; break; }
	if (bReachedRun) { CP = FVector(320.f, 1760.f, 100.f); Yaw = 0.f; }   // just inside the loading run (gate 2 is gone)
	else if (bReachedHall) { CP = FVector(2150.f, 960.f, 100.f); Yaw = 180.f; }
	auto Place = [this](ACharacter* C, const FVector& At, float FaceYaw)
	{
		if (!C) return;
		FHitResult Floor;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(RetryFloor), false, C);
		if (Pip.IsValid()) Q.AddIgnoredActor(Pip.Get());
		if (Tock.IsValid()) Q.AddIgnoredActor(Tock.Get());
		FVector To = At;
		if (GetWorld()->LineTraceSingleByChannel(Floor, At + FVector(0, 0, 300.f), At - FVector(0, 0, 1500.f), ECC_Visibility, Q)) To.Z = Floor.ImpactPoint.Z + C->GetSimpleCollisionHalfHeight() + 2.f;
		C->SetActorLocationAndRotation(To, FRotator(0, FaceYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
		if (UCharacterMovementComponent* M = C->GetCharacterMovement()) { M->StopMovementImmediately(); M->SetMovementMode(MOVE_Walking); }
	};
	if (Pip.IsValid())
	{
		if (UShelfLifePipAbilityComponent* Ab = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>()) Ab->TryLetGoWall();
		Place(Pip.Get(), CP, Yaw);
	}
	if (Tock.IsValid() && !Tock->IsCarried()) Place(Tock.Get(), CP + FRotator(0, Yaw, 0).RotateVector(FVector(-30.f, 90.f, 0.f)), Yaw);
	for (FSlot& S : Slots)
	{
		if (!S.PC.IsValid()) continue;
		S.PC->SetShowMouseCursor(false);
		S.PC->SetInputMode(FInputModeGameOnly());
		S.PC->SetIgnoreMoveInput(false);
		S.PC->SetIgnoreLookInput(false);
		S.PC->SetControlRotation(FRotator(-12.f, Yaw, 0));
	}
	CameraRig->SnapNextUpdate();
	GraceLeft = 3.f;   // guards blind for a moment while you get your bearings
	if (W) W->Message(LOCTEXT("RetryHere", "Back at the start of this room - try again!"), ShelfLifeColors::Mint, 2.5f);
}

#undef LOCTEXT_NAMESPACE
