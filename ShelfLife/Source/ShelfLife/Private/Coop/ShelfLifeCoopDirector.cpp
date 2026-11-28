// AShelfLifeCoopDirector - Session: setup, players, input, per-frame update.

#include "Coop/ShelfLifeCoopDirector.h"
#include "Engine/Engine.h"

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

AShelfLifeCoopDirector::FOnDirectorBeginPlay AShelfLifeCoopDirector::OnDirectorBeginPlay;

AShelfLifeCoopDirector::AShelfLifeCoopDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	CameraRig = CreateDefaultSubobject<UShelfLifeCameraRigComponent>(TEXT("CameraRig"));
	FaceAnimator = CreateDefaultSubobject<UShelfLifeFaceAnimatorComponent>(TEXT("FaceAnimator"));
	Music = CreateDefaultSubobject<UShelfLifeMusicComponent>(TEXT("Music"));
	PipMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Art/Characters/Pip/SK_Pip.SK_Pip")));
}

void AShelfLifeCoopDirector::BeginPlay()
{
	Super::BeginPlay();
	bSmoke = FParse::Param(FCommandLine::Get(), TEXT("ShelfLifeSmoke"));
	bDemo = FParse::Param(FCommandLine::Get(), TEXT("ShelfLifeDemo"));
	bSplitTest = FParse::Param(FCommandLine::Get(), TEXT("ShelfLifeSplitTest"));
	BuildInput();
	BuildStory();
	OnDirectorBeginPlay.Broadcast(this);   // development modules attach their automation here
}

void AShelfLifeCoopDirector::EndPlay(const EEndPlayReason::Type Reason)
{
	for (FSlot& S : Slots)
	{
		if (S.HUD.IsValid() && GEngine && GEngine->GameViewport && S.PC.IsValid() && S.PC->GetLocalPlayer())
		{
			GEngine->GameViewport->RemoveViewportWidgetForPlayer(S.PC->GetLocalPlayer(), S.HUD.ToSharedRef());
		}
		if (S.PC.IsValid() && S.Input.IsValid()) S.PC->PopInputComponent(S.Input.Get());
	}
	Slots.Reset();
	Super::EndPlay(Reason);
}

void AShelfLifeCoopDirector::BuildInput()
{
	InputConfig = NewObject<UShelfLifeInputConfig>(this, TEXT("InputConfig"));
	InputConfig->Build();
}

void AShelfLifeCoopDirector::Setup()
{
	UWorld* World = GetWorld();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Spawned = PC ? PC->GetPawn() : nullptr;
	if (!Spawned) return;   // try again next tick
	ACharacter* Driver = Cast<ACharacter>(Spawned);
	if (!Driver)
	{
		// The sample can spawn its Mover-based pawn; Pip needs the CharacterMovement version.
		UClass* CMC = LoadClass<ACharacter>(nullptr, TEXT("/Game/Blueprints/SandboxCharacter_CMC.SandboxCharacter_CMC_C"));
		UE_LOG(LogShelfLife, Log, TEXT("Player pawn is %s; swapping to SandboxCharacter_CMC (%s)"), *Spawned->GetClass()->GetName(), CMC ? TEXT("found") : TEXT("MISSING"));
		if (!CMC) { bReady = true; return; }
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		Driver = World->SpawnActor<ACharacter>(CMC, Spawned->GetActorLocation(), FRotator(0, Spawned->GetActorRotation().Yaw, 0), Params);
		if (!Driver) { bReady = true; return; }
		PC->UnPossess();
		Spawned->Destroy();
		PC->Possess(Driver);
	}
	bReady = true;
	Pip = Driver;
	if (USkeletalMesh* Mesh = PipMesh.LoadSynchronous())
	{
		URetargetedVisualLibrary::SetupRetargetedVisual(Driver, Mesh, PipActorScale * ToyScale, ToyScale);
	}
	else
	{
		UE_LOG(LogShelfLife, Warning, TEXT("SK_Pip not found - Pip keeps the mannequin look"));
	}
	// Toy-scale follow camera (the sample's own camera rig is tuned for a full-size mannequin).
	CameraRig->SetupPipCamera(Driver, PC);
	AddTickPrerequisiteActor(Driver);   // the director places cameras last...
	SetTickGroup(TG_PostUpdateWork);     // ...after both camera arms (PostPhysics)
	auto* Abilities = NewObject<UShelfLifePipAbilityComponent>(Driver, TEXT("PipAbilities"));
	Abilities->SpeedScale = PipSpeedScale;
	Abilities->JumpScale = .72f;
	Driver->AddInstanceComponent(Abilities);
	Abilities->RegisterComponent();
	auto* Interactor = NewObject<UShelfLifeInteractorComponent>(Driver, TEXT("Interactor"));
	Driver->AddInstanceComponent(Interactor);
	Interactor->RegisterComponent();
	auto* Rewind = NewObject<UShelfLifeRewindComponent>(Driver, TEXT("Rewind"));
	Driver->AddInstanceComponent(Rewind);
	Rewind->RegisterComponent();

	// The game mode may drop Pip on any PlayerStart; Pip belongs on the non-Tock start next to Tock's.
	{
		auto IsTockStart = [](APlayerStart* S)
		{
			bool bTock = S->PlayerStartTag == TEXT("Tock") || S->ActorHasTag(TEXT("Tock"));
#if WITH_EDITOR
			bTock |= S->GetActorLabel().Contains(TEXT("Tock"));
#endif
			return bTock;
		};
		FVector TockStart = Driver->GetActorLocation();
		for (TActorIterator<APlayerStart> It(World); It; ++It) { if (IsTockStart(*It)) { TockStart = It->GetActorLocation(); break; } }
		APlayerStart* Best = nullptr;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			if (!IsTockStart(*It) && (!Best || FVector::DistSquared(It->GetActorLocation(), TockStart) < FVector::DistSquared(Best->GetActorLocation(), TockStart))) Best = *It;
		}
		if (Best)
		{
			Driver->SetActorLocationAndRotation(Best->GetActorLocation(), FRotator(0, Best->GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation(FRotator(-8.f, Best->GetActorRotation().Yaw, 0));
		}
	}
	SpawnTock();
	// Stand both toys exactly on the floor under their starts (a low start sank them, then the capsule popped back up).
	for (ACharacter* C : { static_cast<ACharacter*>(Driver), static_cast<ACharacter*>(Tock.Get()) })
	{
		if (!C) continue;
		FHitResult Floor;
		FCollisionQueryParams FQ(SCENE_QUERY_STAT(SpawnFloor), false, C);
		FQ.AddIgnoredActor(Driver);
		if (Tock.IsValid()) FQ.AddIgnoredActor(Tock.Get());
		const FVector L = C->GetActorLocation();
		if (World->LineTraceSingleByChannel(Floor, L + FVector(0, 0, 150.f), L - FVector(0, 0, 1500.f), ECC_Visibility, FQ))
		{
			C->SetActorLocation(FVector(L.X, L.Y, Floor.ImpactPoint.Z + C->GetSimpleCollisionHalfHeight() + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
			if (UCharacterMovementComponent* M = C->GetCharacterMovement()) { M->StopMovementImmediately(); M->SetMovementMode(MOVE_Walking); }
		}
	}
	// A retry (after being caught) reloads the level with ?ShelfLifeRetry: skip the intro and the beats already seen.
	if (AGameModeBase* GM = World->GetAuthGameMode(); GM && UGameplayStatics::HasOption(GM->OptionsString, TEXT("ShelfLifeRetry")))
	{
		bRetry = true;
		TArray<FString> Parts;
		UGameplayStatics::ParseOption(GM->OptionsString, TEXT("Seen")).ParseIntoArray(Parts, TEXT("."));
		for (const FString& Part : Parts) SeenBeats.Add(FName(*Part));
		bTwoPlayers = UGameplayStatics::ParseOption(GM->OptionsString, TEXT("Players")) == TEXT("2");
	}
	// Local players survive a level reload: a 1-player retry after a 2-player run must drop the old player 2.
	if (!bTwoPlayers)
	{
		if (APlayerController* Stale = UGameplayStatics::GetPlayerController(this, 1)) UGameplayStatics::RemovePlayer(Stale, true);
	}
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this))
	{
		W->bCatchEndsRun = !bSmoke && !bDemo;   // caught = game over + retry (scripted runs keep the soft reset)
		W->Pip = Driver;
		W->Tock = Tock.Get();
		for (TActorIterator<AShelfLifeWindingKey> It(World); It; ++It) { W->Key = *It; break; }
	}
	// Loose physics props can be rewound too.
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Rewindable")) && !It->FindComponentByClass<UShelfLifeRewindComponent>())
		{
			auto* R = NewObject<UShelfLifeRewindComponent>(*It);
			It->AddInstanceComponent(R);
			R->RegisterComponent();
		}
	}
	AddSlot(PC);
	if (bRetry) EndIntro();
	else if (!bDemo && !bSmoke)
	{
		// Start menu first: the intro waits behind it.
		bMenu = true;
		PC->SetShowMouseCursor(true);
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		if (Slots.Num() && Slots[0].HUD.IsValid()) Mode.SetWidgetToFocus(Slots[0].HUD);
		PC->SetInputMode(Mode);
	}
	if (bIntro)
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
	}
	UE_LOG(LogShelfLife, Log, TEXT("Co-op ready: Pip=%s (visual %s), Tock=%s"), *Driver->GetName(),
		URetargetedVisualLibrary::GetVisual(Driver) != Driver->GetMesh() ? TEXT("SK_Pip") : TEXT("mannequin"), Tock.IsValid() ? *Tock->GetName() : TEXT("none"));
}

void AShelfLifeCoopDirector::SpawnTock()
{
	UWorld* World = GetWorld();
	FTransform Spawn = Pip.IsValid() ? FTransform(Pip->GetActorRotation(), Pip->GetActorLocation() + Pip->GetActorRightVector() * 120.f) : GetActorTransform();
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (It->PlayerStartTag == TEXT("Tock") || It->ActorHasTag(TEXT("Tock")))
		{
			Spawn = FTransform(FRotator(0, It->GetActorRotation().Yaw, 0), It->GetActorLocation());
			break;
		}
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Tock = World->SpawnActor<AShelfLifeTockCharacter>(AShelfLifeTockCharacter::StaticClass(), Spawn, Params);
	if (Tock.IsValid())
	{
		Tock->SetActorScale3D(FVector(TockScale));
		Tock->SpawnDefaultController();
		AddTickPrerequisiteActor(Tock.Get());   // place the cameras after the toys have moved this frame (no stutter)
	}
}

void AShelfLifeCoopDirector::AddSlot(APlayerController* PC)
{
	if (!PC) return;
	FSlot Slot;
	Slot.PC = PC;
	auto* Input = NewObject<UEnhancedInputComponent>(PC, NAME_None);
	Input->Priority = 50;
	Input->RegisterComponent();
	TWeakObjectPtr<APlayerController> Weak = PC;
	for (const auto& Pair : InputConfig->Actions)
	{
		const EShelfLifeAction Action = Pair.Key;
		Input->BindActionValueLambda(Pair.Value, ETriggerEvent::Started, [this, Weak, Action](const FInputActionValue&) { OnAction(Weak, Action); });
	}
	Input->BindActionValueLambda(InputConfig->TockMove, ETriggerEvent::Triggered, [Weak](const FInputActionValue& V)
	{
		if (AShelfLifeTockCharacter* T = Weak.IsValid() ? Cast<AShelfLifeTockCharacter>(Weak->GetPawn()) : nullptr) T->Move(V.Get<FVector2D>());
	});
	Input->BindActionValueLambda(InputConfig->TockLookMouse, ETriggerEvent::Triggered, [Weak](const FInputActionValue& V)
	{
		if (AShelfLifeTockCharacter* T = Weak.IsValid() ? Cast<AShelfLifeTockCharacter>(Weak->GetPawn()) : nullptr) T->Look(V.Get<FVector2D>() * .5f);
	});
	Input->BindActionValueLambda(InputConfig->TockLookStick, ETriggerEvent::Triggered, [Weak](const FInputActionValue& V)
	{
		AShelfLifeTockCharacter* T = Weak.IsValid() ? Cast<AShelfLifeTockCharacter>(Weak->GetPawn()) : nullptr;
		// Curved stick response (fine aim near centre, full speed at the edge) and gentler top speeds - it was
		// linear 140 deg/s and very hard to control.
		FVector2D S = V.Get<FVector2D>();
		S = FVector2D(FMath::Sign(S.X) * S.X * S.X, FMath::Sign(S.Y) * S.Y * S.Y);
		if (T) T->Look(S * FVector2D(110.f, 75.f) * T->GetWorld()->GetDeltaSeconds());
	});
	Input->BindActionValueLambda(InputConfig->P2Move, ETriggerEvent::Triggered, [this](const FInputActionValue& V)
	{
		if (AShelfLifeTockCharacter* T = P2Tock()) T->Move(V.Get<FVector2D>());
	});
	Input->BindActionValueLambda(InputConfig->P2Look, ETriggerEvent::Triggered, [this](const FInputActionValue& V)
	{
		if (AShelfLifeTockCharacter* T = P2Tock()) T->Look(V.Get<FVector2D>() * 110.f * T->GetWorld()->GetDeltaSeconds());
	});
	PC->PushInputComponent(Input);
	Slot.Input = Input;
	if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Sub->AddMappingContext(InputConfig->SharedContext, 20);
	}
	if (PC->PlayerCameraManager) PC->PlayerCameraManager->AddNewCameraModifier(UScreenEffectsCameraModifier::StaticClass());
	if (GEngine && GEngine->GameViewport && PC->GetLocalPlayer())
	{
		Slot.HUD = SNew(SShelfLifeHUD).Director(this).PC(PC);
		GEngine->GameViewport->AddViewportWidgetForPlayer(PC->GetLocalPlayer(), Slot.HUD.ToSharedRef(), 10);
	}
	Slots.Add(Slot);
}

void AShelfLifeCoopDirector::UpdateSlot(FSlot& Slot)
{
	APlayerController* PC = Slot.PC.Get();
	if (!PC) return;
	APawn* Pawn = PC->GetPawn();
	if (Pawn == Slot.Pawn.Get()) return;
	Slot.Pawn = Pawn;
	UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	const bool bWantTock = Cast<AShelfLifeTockCharacter>(Pawn) != nullptr;
	if (Sub && bWantTock != Slot.bTockContext)
	{
		if (bWantTock) Sub->AddMappingContext(InputConfig->TockContext, 30);
		else Sub->RemoveMappingContext(InputConfig->TockContext);
		Slot.bTockContext = bWantTock;
	}
}

void AShelfLifeCoopDirector::OnAction(TWeakObjectPtr<APlayerController> WeakPC, EShelfLifeAction Action)
{
	APlayerController* PC = WeakPC.Get();
	if (!PC || !bReady) return;
	if (bGameOver)
	{
		if (Action == EShelfLifeAction::Interact || Action == EShelfLifeAction::P2Interact || Action == EShelfLifeAction::Carry || Action == EShelfLifeAction::Jump) Retry();
		return;
	}
	if (bIntro)
	{
		if (Action == EShelfLifeAction::Interact || Action == EShelfLifeAction::P2Interact || Action == EShelfLifeAction::Jump) AdvanceIntro();
		if (Action == EShelfLifeAction::Help) EndIntro();
		return;
	}
	if (bBeat)
	{
		if ((Action == EShelfLifeAction::Interact || Action == EShelfLifeAction::P2Interact || Action == EShelfLifeAction::Jump) && BeatAge > .8f) EndBeat();
		return;
	}
	ACharacter* Me = Cast<ACharacter>(PC->GetPawn());
	AShelfLifeTockCharacter* AsTock = Cast<AShelfLifeTockCharacter>(Me);
	UShelfLifePipAbilityComponent* AsPip = Me ? Me->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr;
	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	switch (Action)
	{
	case EShelfLifeAction::Interact:   // use devices only
		if (AsPip && (AsPip->TryLetGoWall() || AsPip->TryCrossWall())) break;   // E: onto the purple wall / let go
		if (UShelfLifeInteractorComponent* I = Me ? Me->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr)
		{
			if (AsTock)
			{
				// The brake (and the Lensling) are grapple targets: RT only, even up close (playtest: X grabbed it).
				if (AShelfLifeWindingKey* GK = GrabbableKey()) { GK->Interact(AsTock, false); break; }   // timed grab mid-jump: Tock keeps it
				if (I->GetFocus() && !I->IsFocusByChain() && !IsGrappleOnly(I->GetFocus())) { I->Interact(); break; }
				if (TockHop()) break;
				break;
			}
			if (!I->IsFocusByChain()) I->Interact();
		}
		break;
	case EShelfLifeAction::Jump:       // A: Tock hops (Pip jumps with the sample's Space)
		if (AsTock && AsTock->IsCarried() && Pip.IsValid())
		{
			// Pip's mushroom cap bounces him straight up and back onto it - he never leaves the cap (playtest: no
			// double hop, no drifting, lands back). Under the key, the bounce peaks just above it: time X to grab.
			UShelfLifePipAbilityComponent* PA = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();
			if (PA && !PA->IsGravityShifted() && !PA->IsTraversing())
			{
				float Apex = 70.f;
				for (TActorIterator<AShelfLifeWindingKey> K(GetWorld()); K; ++K)
				{
					if (K->bLocked || K->GetCarrier() || K->IsInserted()) continue;
					const FVector KA = K->GetFocusLocation();
					if (FVector::Dist2D(KA, AsTock->GetActorLocation()) < 260.f) Apex = FMath::Clamp(KA.Z - (AsTock->GetActorLocation().Z + 25.f) + 20.f, 60.f, 260.f);
				}
				AsTock->StartCapJump(Apex);
				if (UShelfLifeWatchwork* JW = UShelfLifeWatchwork::Get(this)) JW->MushroomJumpAt = GetWorld()->GetTimeSeconds();
				FShelfLifeFX::Sparkle(this, Pip->GetActorLocation() + FVector(0, 0, 60.f), ShelfLifeColors::Mint, 10, 20);
			}
		}
		else if (AsTock) AsTock->Jump();
		break;
	case EShelfLifeAction::Release:    // LT: Tock lets go of whatever his chain holds
		if (UShelfLifeInteractorComponent* I = AsTock ? AsTock->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr)
		{
			if (I->GetHeld()) { I->Interact(); if (!I->GetHeld()) bReleaseTaught = true; }
		}
		break;
	case EShelfLifeAction::Carry:
		if (AsPip) AsPip->TryCarryOrPlace();
		break;
	case EShelfLifeAction::Chain:      // Tock's chain: from Pip's back, or when playing Tock
		if (UShelfLifeInteractorComponent* R = RiderChain(Me)) R->Interact();
		else if (UShelfLifeInteractorComponent* I = AsTock ? AsTock->FindComponentByClass<UShelfLifeInteractorComponent>() : nullptr)
		{
			if (!I->GetHeld() && I->GetFocus() && (I->IsFocusByChain() || IsGrappleOnly(I->GetFocus())))
			{
				I->Interact();
				if (I->GetHeld()) bGrappleTaught = true;
			}
		}
		break;
	case EShelfLifeAction::TimeLock:   // Tock's clockwork powers - Pip can't use them
		// Tock's clockwork power - also from Pip's cap while he rides (solo play needs it for the sentry puck).
		if (UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this))
		{
			if (AsTock && (LockTarget.IsValid() || T->GetLocked())) T->TryTimeLock(ViewLoc, ViewRot.Vector(), Me);
		}
		break;
	case EShelfLifeAction::Rewind:
		if (UShelfLifeTimePowers* T = AsTock ? UShelfLifeTimePowers::Get(this) : nullptr) T->TryRewind(Me);
		break;
	case EShelfLifeAction::Decoy:
		if (AsPip) AsPip->TryDecoy();
		break;
	case EShelfLifeAction::Ability:
		if (AsPip) AsPip->TryStomp();
		if (AsTock) AsTock->ToggleBrace();
		break;
	case EShelfLifeAction::Dodge:
		if (AsPip) AsPip->TryDodge();
		break;
	case EShelfLifeAction::Swap:
		if (Slots.Num() < 2) SwapToy(PC);   // 1 player: Tab switches between Pip and Tock
		break;
	case EShelfLifeAction::Join:
		JoinPlayerTwo();
		break;
	case EShelfLifeAction::Help:
		bHelp = !bHelp;
		break;
	default:   // player 2 on the shared keyboard (only mapped once split screen is on)
		if (AShelfLifeTockCharacter* T = P2Tock())
		{
			APlayerController* P2 = Cast<APlayerController>(T->GetController());
			FVector L2 = T->GetActorLocation();
			FRotator R2 = T->GetActorRotation();
			if (P2) P2->GetPlayerViewPoint(L2, R2);
			if (Action == EShelfLifeAction::P2Interact) { if (UShelfLifeInteractorComponent* I = T->FindComponentByClass<UShelfLifeInteractorComponent>()) I->Interact(); }
			if (Action == EShelfLifeAction::P2Brace) T->ToggleBrace();
			if (Action == EShelfLifeAction::P2Lock) { if (UShelfLifeTimePowers* TP = UShelfLifeTimePowers::Get(this)) TP->TryTimeLock(L2, R2.Vector(), T); }
			if (Action == EShelfLifeAction::P2Rewind) { if (UShelfLifeTimePowers* TP = UShelfLifeTimePowers::Get(this)) TP->TryRewind(T); }
		}
		break;
	}
}

void AShelfLifeCoopDirector::SwapToy(APlayerController* PC)
{
	if (Slots.Num() > 1 || !Pip.IsValid() || !Tock.IsValid()) return;
	APawn* Target = PC->GetPawn() == Pip.Get() ? static_cast<APawn*>(Tock.Get()) : static_cast<APawn*>(Pip.Get());
	if (AController* Old = Target->GetController(); Old && Old != PC) Old->UnPossess();
	const FRotator Keep = Target->GetActorRotation();
	PC->Possess(Target);
	PC->SetControlRotation(FRotator(-12.f, Keep.Yaw, 0));
	if (APawn* Other = Target == Pip.Get() ? static_cast<APawn*>(Tock.Get()) : nullptr) { if (!Other->GetController()) Other->SpawnDefaultController(); }
	FShelfLifeFX::Sparkle(this, Target->GetActorLocation(), ShelfLifeColors::Mint, 14, 30);
}

void AShelfLifeCoopDirector::TickMusic()
{
	if (IsScriptedRun())
	{
		return;   // scripted runs stay quiet
	}
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	FShelfLifeMusicState State;
	State.bTitle = bMenu || bIntro;
	State.bDucked = bBeat || bGameOver;
	State.bGameOver = bGameOver;
	State.bEscaped = W && W->bEscaped;
	if (W)
	{
		for (ACharacter* Toy : W->GetToys())
		{
			State.WorstSuspicion = FMath::Max(State.WorstSuspicion, W->GetSuspicion(Toy));
		}
	}
	Music->UpdateMusic(State);
}

void AShelfLifeCoopDirector::ChooseMode(bool bTwo)
{
	if (!bMenu) return;
	bMenu = false;
	bTwoPlayers = bTwo;
	for (FSlot& S : Slots)
	{
		if (!S.PC.IsValid()) continue;
		S.PC->SetShowMouseCursor(false);
		S.PC->SetInputMode(FInputModeGameOnly());
	}
}

void AShelfLifeCoopDirector::JoinPlayerTwo()
{
	if (Slots.Num() > 1 || !Tock.IsValid()) return;
	// Temporal anti-aliasing (TSR / TAA) leaves the second split-screen view frozen or full of garbage in this
	// project (verified: player 2's camera moved, its picture didn't). FXAA renders both views correctly.
	if (IConsoleVariable* AA = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))) AA->Set(1, ECVF_SetByConsole);   // console priority: the project setting outranks a game setting
	APlayerController* P1 = Slots.Num() ? Slots[0].PC.Get() : nullptr;
	if (P1 && P1->GetPawn() == Tock.Get() && Pip.IsValid()) P1->Possess(Pip.Get());
	// On a retry the local player 2 still exists (CreatePlayer would fail): reuse its controller.
	APlayerController* P2 = UGameplayStatics::GetPlayerController(this, 1);
	if (!P2) P2 = UGameplayStatics::CreatePlayer(this, 1, true);
	if (!P2) { UE_LOG(LogShelfLife, Warning, TEXT("Player 2 could not join")); return; }
	if (APawn* Spawned = P2->GetPawn(); Spawned && Spawned != Tock.Get()) Spawned->Destroy();
	if (AController* Old = Tock->GetController(); Old && Old != P2) Old->UnPossess();
	P2->Possess(Tock.Get());
	AddSlot(P2);
	// Player 2 can use a gamepad, or share the keyboard with player 1 (IJKL + arrows).
	if (P1)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(P1->GetLocalPlayer()))
		{
			Sub->AddMappingContext(InputConfig->SharedKeyboardP2, 25);
		}
	}
	for (TActorIterator<AShelfLifeShutter> It(GetWorld()); It; ++It) It->bSoloAssist = false;
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->Message(LOCTEXT("Joined", "Player 2 joined as Tock!"), ShelfLifeColors::Sky);
}

void AShelfLifeCoopDirector::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bReady)
	{
		SetupDelay -= Dt;
		// Hold the screen black until the sample mannequin has become Pip, then fade in (no mannequin flash).
		APlayerController* First = UGameplayStatics::GetPlayerController(this, 0);
		APlayerCameraManager* CM = First ? First->PlayerCameraManager.Get() : nullptr;
		if (CM && !bSmoke) CM->SetManualCameraFade(1.f, FLinearColor::Black, false);
		if (SetupDelay <= 0) Setup();
		if (bReady && CM && !bSmoke) CM->StartCameraFade(1.f, 0.f, .9f, FLinearColor::Black, false, false);
		if (SetupDelay < -5.f && FMath::Fmod(-SetupDelay, 5.f) < Dt)
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			UE_LOG(LogShelfLife, Warning, TEXT("Co-op director waiting: PC=%s pawn=%s"), PC ? *PC->GetName() : TEXT("none"),
				PC && PC->GetPawn() ? *PC->GetPawn()->GetClass()->GetName() : TEXT("none"));
		}
		return;
	}
	if (UShelfLifeWatchwork* HoldW = UShelfLifeWatchwork::Get(this))
	{
		// Guards are blind during cinematics and for a short grace after control is handed to the players.
		GraceLeft = IsCinematic() ? 3.f : FMath::Max(0.f, GraceLeft - Dt);
		HoldW->bHold = GraceLeft > 0.f;
		HoldW->bSolo = false;   // 1 player plays both toys by the same rules as 2 players
		HoldW->bFreeCarry = bDemo || bSmoke;
	}
	if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
	{
		const bool bOneScreen = IsCinematic() && Slots.Num() > 1 && !FParse::Param(FCommandLine::Get(), TEXT("ShelfLifeNoOneScreen"));
		if (VC->IsSplitscreenForceDisabled() != bOneScreen) VC->SetForceDisableSplitscreen(bOneScreen);
	}
	for (FSlot& S : Slots)
	{
		// A view with a broken camera renders garbage: log it and put the player back on their own toy.
		APlayerController* SPC = S.PC.Get();
		if (!SPC || !SPC->PlayerCameraManager) continue;
		const FVector CamAt = SPC->PlayerCameraManager->GetCameraLocation();
		const FRotator CamRot = SPC->PlayerCameraManager->GetCameraRotation();
		if (CamAt.ContainsNaN() || CamRot.ContainsNaN() || CamAt.Size() > 1e6)
		{
			UE_LOG(LogShelfLife, Warning, TEXT("[Camera] %s has a broken view (%s %s) - resetting"), *SPC->GetName(), *CamAt.ToString(), *CamRot.ToString());
			SPC->SetControlRotation(FRotator(-10.f, 0, 0));
			if (APawn* P = SPC->GetPawn()) SPC->SetViewTarget(P == Pip.Get() && CameraRig->GetPipCamera() ? static_cast<AActor*>(CameraRig->GetPipCamera()) : static_cast<AActor*>(P));
		}
	}
	TickMusic();
	if (bMenu)
	{
		if (bIntro) UpdateCinematic(0.f);
		return;
	}
	TickGameOver(Dt);
	TickStory(Dt);
	TickWhimsy(Dt);
	TickShake(Dt);
	TickGuide(Dt);
	TickFaces(Dt);
	TickBeats(Dt);
	TickMushroom();
	TickRoute();
	if (!IsSubtitleUp()) HintAge += Dt;
	if (bIntro) UpdateCinematic(Dt);
	if (bBeat) UpdateBeat(Slots.Num() ? Slots[0].PC.Get() : nullptr, Dt);
	for (FSlot& Slot : Slots)
	{
		UpdateSlot(Slot);
		if (!bIntro && !bBeat && !bGameOver && Slot.PC.IsValid() && Pip.IsValid() && Slot.PC->GetPawn() == Pip.Get()) UpdatePipCamera(Slot.PC.Get(), Dt);
		if (!IsCinematic() && !bHoldTockCamera && Slot.PC.IsValid() && Tock.IsValid() && Slot.PC->GetPawn() == Tock.Get() && Tock->CameraArm)
		{
			CameraRig->UpdateTockCamera(Slot.PC.Get(), Tock.Get());
		}
	}
	if (Slots.Num() == 1)
	{
		for (TActorIterator<AShelfLifeShutter> It(GetWorld()); It; ++It) It->bSoloAssist = true;
	}
}

void AShelfLifeCoopDirector::UpdatePipCamera(APlayerController* PC, float Dt)
{
	if (ScriptedCamera.IsValid() && PC->GetViewTarget() == ScriptedCamera.Get())
	{
		return;   // the smoke test is framing a shot
	}
	CameraRig->UpdatePipCamera(PC, Pip.Get(), Tock.Get(), Dt);
}

AShelfLifeTockCharacter* AShelfLifeCoopDirector::P2Tock() const
{
	if (Slots.Num() < 2 || !Slots[1].PC.IsValid()) return nullptr;
	return Cast<AShelfLifeTockCharacter>(Slots[1].PC->GetPawn());
}

void AShelfLifeCoopDirector::GetSpokenLine(FString& OutSpeaker, FString& OutKey) const
{
	OutSpeaker.Reset();
	OutKey.Reset();
	const bool bVoicePlaying = Voice && Voice->IsPlaying();
	if (bIntro)
	{
		if (IntroLines.IsValidIndex(IntroIndex) && (bVoicePlaying || IntroVoiceLength <= 0 || IntroAge < IntroVoiceLength))
		{
			OutSpeaker = IntroLines[IntroIndex].Key;
			OutKey = FTextInspector::GetKey(IntroLines[IntroIndex].Value).Get(FString());
		}
	}
	else if (const FShelfLifeLine* Line = CurrentLine())
	{
		if (bVoicePlaying || LineAge() < Line->Duration - .4f)
		{
			OutSpeaker = Line->Speaker;
			OutKey = Line->Key;
		}
	}
}

void AShelfLifeCoopDirector::TickFaces(float Dt)
{
	FString Speaker, Key;
	GetSpokenLine(Speaker, Key);
	FaceAnimator->UpdateFaces(Dt, Pip.Get(), Tock.Get(), Speaker, Key, UShelfLifeWatchwork::Get(this));
}

void AShelfLifeCoopDirector::TickShake(float Dt)
{
	if (CameraRig->UpdateShake(UShelfLifeWatchwork::Get(this), Pip.Get(), Tock.Get(), Dt))
	{
		// Caught: both toys flinch.
		if (UShelfLifePipAbilityComponent* Abilities = Pip.IsValid() ? Pip->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr)
		{
			Abilities->React(false);
		}
		if (Tock.IsValid())
		{
			Tock->React(false);
		}
		FaceAnimator->Express(true, true, ShelfLife::FaceCell::EyeSurprised, 1.5f);
	}
}

#undef LOCTEXT_NAMESPACE
