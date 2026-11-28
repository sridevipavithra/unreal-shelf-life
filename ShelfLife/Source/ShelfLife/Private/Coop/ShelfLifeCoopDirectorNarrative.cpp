// AShelfLifeCoopDirector - Narrative: the intro conversation, spoken lines, voice-over and subtitles, story beats.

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

void AShelfLifeCoopDirector::BuildStory()
{
	auto L = [this](const TCHAR* Who, const FText& Text) { IntroLines.Add(TPair<FString, FText>(Who, Text)); };
	L(TEXT("Narrator"), LOCTEXT("N0", "Midnight at Bellwether's toy shop. The clocks tick... and the Watchwork wakes."));
	L(TEXT("Pip"), LOCTEXT("N1", "Tock! Psst! Our tags say FACTORY. Nine a.m.!"));
	L(TEXT("Tock"), LOCTEXT("N2", "Factory? Tick-tick-NOPE. I like my springs inside me."));
	L(TEXT("Pip"), LOCTEXT("N3b", "Then we sneak out tonight - side by side!"));
	L(TEXT("Tock"), LOCTEXT("N4", "Together. Tick... tock... GO!"));
	if (bSmoke) bIntro = true;   // the smoke test screenshots it, then skips
}

FString AShelfLifeCoopDirector::CurrentIntroSpeaker() const
{
	return IntroLines.IsValidIndex(IntroIndex) ? IntroLines[IntroIndex].Key : FString();
}

FText AShelfLifeCoopDirector::IntroLine() const
{
	return IntroLines.IsValidIndex(IntroIndex) ? IntroLines[IntroIndex].Value : FText::GetEmpty();
}

FText AShelfLifeCoopDirector::IntroFooter() const
{
	return FText::Format(LOCTEXT("IntroFooter", "{0} / {1}      E  next      H  skip"), FText::AsNumber(IntroIndex + 1), FText::AsNumber(IntroLines.Num()));
}

void AShelfLifeCoopDirector::AdvanceIntro()
{
	if (!IntroLines.IsValidIndex(IntroIndex)) { EndIntro(); return; }
	++IntroIndex;
	IntroAge = 0;
	if (!IntroLines.IsValidIndex(IntroIndex)) EndIntro();
}

void AShelfLifeCoopDirector::EndIntro()
{
	if (!bIntro) return;
	bIntro = false;
	PlayVoice(FString(), FString());   // cut the intro narration if it was skipped
	// Hand the camera back from the cutscene.
	if (Tock.IsValid()) Tock->GetMesh()->SetRelativeRotation(FRotator(0, -90.f, 0));
	CameraRig->SnapNextUpdate();
	if (APlayerController* PC0 = Slots.Num() ? Slots[0].PC.Get() : nullptr)
	{
		// Start of play: Pip turns to Tock and the camera looks over Pip's shoulder at him (the first task),
		// with the aisle opening up behind - never at the back corner.
		// Designer's call (playtest): both toys end up facing the way their player starts face, camera behind Pip.
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			ACharacter* C = It->PlayerStartTag.IsEqual(TEXT("Tock")) ? static_cast<ACharacter*>(Tock.Get()) : static_cast<ACharacter*>(Pip.Get());
			if (C) C->SetActorRotation(FRotator(0, It->GetActorRotation().Yaw, 0));
		}
		if (Pip.IsValid()) PC0->SetControlRotation(FRotator(-10.f, Pip->GetActorRotation().Yaw, 0));
		if (CameraRig->GetPipCamera() && PC0->GetPawn() == Pip.Get()) PC0->SetViewTarget(CameraRig->GetPipCamera());
	}
	if (CineCam)
	{
		CineCam->Destroy();
		CineCam = nullptr;
	}
	for (FSlot& S : Slots)
	{
		if (S.PC.IsValid())
		{
			S.PC->SetIgnoreMoveInput(false);
			S.PC->SetIgnoreLookInput(false);
		}
	}
	StoryClock = 0;
	// Always two players (split screen): Tock is player 2 - a gamepad (or IJKL on the shared keyboard).
	// Joined as the intro ends so the opening stays full-screen. (Autopilot / smoke tests stay single-player.)
	if (bTwoPlayers && !bDemo && !bSmoke) JoinPlayerTwo();
	Once(TEXT("Start"));
	if (!bRetry)
	{
		if (!bTwoPlayers) Hint(FText::FromString(TEXT("Tab")), LOCTEXT("HintSwap", "Switch between Pip and Tock"));
	}
}

bool AShelfLifeCoopDirector::Once(FName Id)
{
	if (Told.Contains(Id)) return false;
	Told.Add(Id);
	UE_LOG(LogShelfLife, Log, TEXT("FTUE beat: %s"), *Id.ToString());
	return true;
}

void AShelfLifeCoopDirector::Say(const FString& Who, const FText& Text)
{
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Say(Who, Text);
}

const FShelfLifeLine* AShelfLifeCoopDirector::CurrentLine() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return W ? W->CurrentLine() : nullptr;
}

float AShelfLifeCoopDirector::LineAge() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return W ? W->GetLineAge() : 0.f;
}

FString AShelfLifeCoopDirector::SubtitleSpeaker() const
{
	const FShelfLifeLine* L = CurrentLine();
	return L ? L->Speaker : FString();
}

FText AShelfLifeCoopDirector::Subtitle() const
{
	if (bIntro) return IntroLine();
	const FShelfLifeLine* L = CurrentLine();
	return L ? L->Text : FText::GetEmpty();
}

float AShelfLifeCoopDirector::PlayVoice(const FString& Key, const FString& Speaker)
{
	if (IsValid(Voice)) Voice->Stop();
	Voice = nullptr;
	if (Key.IsEmpty() || Speaker.IsEmpty()) return 0.f;
	const FString Name = FString::Printf(TEXT("VO_%s_%s"), *Key, *Speaker);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/VO/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Sound) return 0.f;
	Voice = UGameplayStatics::SpawnSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, true);
	if (bDemo) UE_LOG(LogShelfLife, Display, TEXT("[DemoVO] %s %d"), *Name, DemoFrame);
	if (Voice) Voice->OnAudioSingleEnvelopeValue.AddDynamic(FaceAnimator.Get(), &UShelfLifeFaceAnimatorComponent::OnVoiceEnvelope);
	FaceAnimator->ResetVoiceEnvelope();
	return Sound->GetDuration();
}

FLinearColor AShelfLifeCoopDirector::SpeakerColor(const FString& Speaker) const
{
	if (Speaker == TEXT("Pip")) return FLinearColor(1.f, .5f, .12f);
	if (Speaker == TEXT("Tock")) return FLinearColor(.2f, .5f, 1.f);
	return ShelfLifeColors::Plum;
}

void AShelfLifeCoopDirector::TickStory(float Dt)
{
	if (bIntro)
	{
		IntroAge += Dt;
		if (!IntroLines.IsValidIndex(IntroIndex)) return;
		if (IntroVoiceIndex != IntroIndex)
		{
			IntroVoiceIndex = IntroIndex;
			IntroVoiceLength = PlayVoice(FTextInspector::GetKey(IntroLines[IntroIndex].Value).Get(FString()), IntroLines[IntroIndex].Key);
		}
		// Auto-advance: a beat after the narration ends (or a reading-time estimate without a recording).
		float Hold = IntroVoiceLength > 0 ? IntroVoiceLength + .7f : IntroLines[IntroIndex].Value.ToString().Len() / 16.f + 1.5f;
		if (IntroIndex == 0) Hold = FMath::Max(Hold, 6.f);   // the opening crane runs under the narrator
		if (IntroAge > Hold) AdvanceIntro();
		return;
	}
	StoryClock += Dt;
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	// Voice the line at the head of the queue; its subtitle stays up for the length of the recording.
	if (W && W->Lines.Num() && !W->Lines[0].bStarted)
	{
		FShelfLifeLine& Line = W->Lines[0];
		Line.bStarted = true;
		const float Length = PlayVoice(Line.Key, Line.Speaker);
		if (Length > 0) Line.Duration = Length + .45f;
	}
	if (!W || !Pip.IsValid() || !Tock.IsValid()) return;
	UWorld* World = GetWorld();
	const FVector P = Pip->GetActorLocation(), T = Tock->GetActorLocation();
	auto Near = [&](const AActor* A, float R) { return A && (FVector::Dist(P, A->GetActorLocation()) < R || FVector::Dist(T, A->GetActorLocation()) < R); };
	const UShelfLifePipAbilityComponent* Ab = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();

	if (bBeat || bGameOver) return;
	// Teach one rule at the moment it matters, voiced by the toys (no pop-up tutorials). Guards and key devices get
	// their own cutscene beat (TickBeats); mechanics get a short line plus a subtle key hint.
	if (Ab && Ab->IsCarrying() && Once(TEXT("Carry")))
	{
		Hint(TockKey(TEXT("RMB"), TEXT("RT")), LOCTEXT("HintChain2", "Get close and chain the brake"), 2);
	}
	if (false && !Told.Contains(TEXT("Carry")) && StoryClock > 25.f && FVector::Dist(P, T) > 900.f && Once(TEXT("LeftBehind")))
	{
		Say(TEXT("Tock"), LOCTEXT("XLB", "Pip! Don't leave me ticking here!"));
	}
	auto Clear = [&](const AActor* A)
	{
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(StoryLOS), false, Pip.Get());
		Q.AddIgnoredActor(Tock.Get());
		Q.AddIgnoredActor(A);
		return !World->LineTraceSingleByChannel(H, P + FVector(0, 0, 40.f), A->GetActorLocation() + FVector(0, 0, 60.f), ECC_Visibility, Q);
	};
	for (TActorIterator<AShelfLifeCrank> It(World); It; ++It)
	{
		if (FVector::Dist(P, It->GetActorLocation()) < 450.f && !It->IsAligned() && Clear(*It) && Once(TEXT("Crank")))
		{
			// (playtest: the old "red hand to the triangle" line and hint were confusing - the prompt says it all)
		}
	}
	for (TActorIterator<AShelfLifeKeyCabinet> It(World); It; ++It)
	{
		if (FVector::Dist(P, It->GetActorLocation()) < 380.f && !It->IsOpen() && Clear(*It) && Once(TEXT("Cabinet")))
		{
			Hint(LOCTEXT("HintE", "E"), LOCTEXT("HintCabinet", "Open the cabinet"), 1);
		}
	}
	// (The gravity wall is introduced by its "Climb" beat - one intro, at the purple wall.)
	// The moment Tock first gets the brake: Pip tells him to keep holding (it's not safe to let go yet).
	if (const AShelfLifePendulumBrake* HB = Cast<AShelfLifePendulumBrake>(BrakeRef.Get()); HB && HB->IsHeld() && !W->bKeyTaken && Once(TEXT("BrakeHold")))
	{
		Say(TEXT("Pip"), LOCTEXT("XH1", "Hold it till I get the key!"));
	}
	if (W->bTimeLockUnlocked && Once(TEXT("Spring")))
	{
		Say(TEXT("Tock"), LOCTEXT("XTS2", "An hourglass! Now I can freeze time!"));
		Hint(TockKey(TEXT("Q"), TEXT("Y")), LOCTEXT("HintTime3", "Time lock: look at a gadget and freeze it"), 2);
	}
	if (const AShelfLifePendulumBrake* JB = Cast<AShelfLifePendulumBrake>(BrakeRef.Get()); JB && JB->IsJammed() && Once(TEXT("Jammed")))
	{
		Say(TEXT("Tock"), LOCTEXT("XJ1", "It's jammed! The clock stays stopped - I can let go."));
	}
	if (W->bKeyTaken && Once(TEXT("Key")))
	{
		Say(TEXT("Pip"), LOCTEXT("XKY", "Got our key! Wheee!"));
	}
	for (TActorIterator<AShelfLifeShutter> It(World); It; ++It)
	{
		// Only right at the shutter (playtest: it fired from across the room) - measured to its key slot, past the sentry.
		bool bTockPast = true;   // both toys past the sentry (bPastSentry tracks Pip)
		for (TActorIterator<AShelfLifeSensorPuck> SP(World); SP; ++SP)
			if (SP->bSentry) bTockPast = T.X > SP->GetActorLocation().X + 60.f && T.Y > 1640.f;
		if (W->bKeyTaken && bPastSentry && bTockPast && FVector::Dist2D(T, It->GetFocusLocation()) < 320.f && Once(TEXT("Shutter")))   // (Tock carries the key)
		{
			Say(TEXT("Tock"), LOCTEXT("XSH", "Key in, then we pull together!"));
			Hint(FText::FromString(TEXT("E / X")), LOCTEXT("HintShutter3", "Key in - then pull both handles together"));
		}
	}
	for (const FSlot& S : Slots)
	{
		if (false && S.PC.IsValid() && S.PC->GetPawn() == Tock.Get() && !Tock->IsCarried() && Once(TEXT("TimePowers")))
		{
			Hint(TockKey(TEXT("Q"), TEXT("Y")), LOCTEXT("HintTime2", "Time lock: freeze a gadget for a few seconds"), 2);
		}
	}
	if (W->bEscaped && Once(TEXT("Escape")))
	{
		Say(TEXT("Pip"), LOCTEXT("XE1", "We're OUT!"));
		Say(TEXT("Tock"), LOCTEXT("XE2", "Best tick ever."));
	}
}

bool AShelfLifeCoopDirector::IsStoryBusy() const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	return IsCinematic() || IsSubtitleUp() || (W && W->Lines.Num() > 0);
}

bool AShelfLifeCoopDirector::IsSubtitleUp() const
{
	const FShelfLifeLine* L = CurrentLine();
	return L && L->bStarted;
}

void AShelfLifeCoopDirector::StageIntro(float Dt)
{
	if (!Pip.IsValid() || !Tock.IsValid()) return;
	const FVector P = Pip->GetActorLocation(), T = Tock->GetActorLocation();
	if (PipHome.IsZero()) { PipHome = P; TockHome = T; }
	const FVector Between = (TockHome - PipHome).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(Between, FVector::UpVector);
	const FString Who = CurrentIntroSpeaker();
	if (StagedLine != IntroIndex)
	{
		StagedLine = IntroIndex;
		bStagePip = Who == TEXT("Pip");
		// Each line, the speaker takes a few hesitant steps: toward the other, then aside to peek at the room.
		const int32 Step = IntroIndex / 2;
		if (Who == TEXT("Pip")) StageGoal = PipHome + (Step % 2 ? Side * 25.f - Between * 10.f : Between * 35.f);
		else if (Who == TEXT("Tock")) StageGoal = FVector::ZeroVector;   // Tock talks in place (turns + talk clip)
		else StageGoal = FVector::ZeroVector;
	}
	const bool bNarrator = StageGoal.IsZero();
	ACharacter* Mover = bStagePip ? static_cast<ACharacter*>(Pip.Get()) : static_cast<ACharacter*>(Tock.Get());
	const FVector From = Mover->GetActorLocation();
	const FVector ToGoal = FVector(StageGoal.X - From.X, StageGoal.Y - From.Y, 0);
	// Hesitant: stop-start little steps (the input pulses), only early in the line.
	const bool bWalking = !bNarrator && IntroAge > .25f && IntroAge < 2.2f && ToGoal.Size() > 10.f;
	if (bWalking)
	{
		const float Pulse = .5f + .5f * FMath::Sin(IntroAge * 7.f);
		Mover->AddMovementInput(ToGoal.GetSafeNormal(), (bStagePip ? .32f : .55f) * (.35f + .65f * Pulse), true);
	}
	// Facing: the speaker turns to the other (or along the step); the listener glances about nervously, then back.
	const float Glance = FMath::Sin(IntroAge * 1.4f) * 28.f * FMath::Clamp(1.f - IntroAge / 3.f, 0.f, 1.f);
	// Stage-craft: when they're not walking, they "cheat out" - turned partly toward the camera, so the audience sees
	// faces instead of the backs of heads (they stand side by side on a shelf, the camera is out in the aisle).
	const FVector CamAt = CineCam ? CineCam->GetActorLocation() : FVector::ZeroVector;
	auto Face = [&](ACharacter* C, const FVector& Toward, float Extra, bool bWalk, float Cheat)
	{
		float Yaw = (Toward - C->GetActorLocation()).Rotation().Yaw + Extra;
		if (!bWalk && CineCam)
		{
			const float CamYaw = (CamAt - C->GetActorLocation()).Rotation().Yaw;
			Yaw += Cheat * FMath::FindDeltaAngleDegrees(Yaw, CamYaw);
		}
		// Slow, steady turns (fast interpolation toward a moving target read as head-shaking).
		C->SetActorRotation(FMath::RInterpTo(C->GetActorRotation(), FRotator(0, Yaw, 0), Dt, 2.5f));
	};
	const bool bPipWalks = bWalking && bStagePip, bTockWalks = bWalking && !bStagePip;
	// Pip always looks at Tock (turned a little toward the camera); only Tock steals nervous glances around the room.
	Face(Pip.Get(), bPipWalks ? P + ToGoal : T, 0.f, bPipWalks, .3f);
	Face(Tock.Get(), bTockWalks ? T + ToGoal : P, bTockWalks || !bStagePip || bNarrator ? 0.f : -Glance * .6f, bTockWalks, .45f);
}

#undef LOCTEXT_NAMESPACE
