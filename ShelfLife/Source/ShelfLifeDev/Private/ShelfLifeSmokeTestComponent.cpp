#include "ShelfLifeSmokeTestComponent.h"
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

UShelfLifeSmokeTestComponent::UShelfLifeSmokeTestComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UShelfLifeSmokeTestComponent::BeginPlay()
{
	Super::BeginPlay();
	Director = CastChecked<AShelfLifeCoopDirector>(GetOwner());
	AddTickPrerequisiteActor(Director);   // run after the director's own tick, as the inline code used to
}

void UShelfLifeSmokeTestComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Watchdog: a stuck run must never hang the machine it runs on.
	if (Director->bSmoke && GetWorld()->GetRealTimeSeconds() > 120.0)
	{
		SmokeLog(TEXT("TIMEOUT - giving up"));
		FPlatformMisc::RequestExit(false);
		Director->bSmoke = false;
	}
	if (!Director->bReady || Director->bMenu || !Director->bSmoke)
	{
		return;
	}
	TickSmoke(DeltaTime);
}

void UShelfLifeSmokeTestComponent::SmokeLog(const FString& Line) const
{
	UE_LOG(LogShelfLife, Display, TEXT("[Smoke] %s"), *Line);
}

void UShelfLifeSmokeTestComponent::Shot(const FString& Name, FVector CameraAt, FVector LookAt)
{
	APlayerController* PC = Director->Slots.Num() ? Director->Slots[0].PC.Get() : nullptr;
	if (!PC) return;
	if (!SmokeCamera)
	{
		SmokeCamera = GetWorld()->SpawnActor<ACameraActor>(CameraAt, FRotator::ZeroRotator);
		SmokeCamera->GetCameraComponent()->SetFieldOfView(70.f);
		SmokeCamera->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	SmokeCamera->SetActorLocationAndRotation(CameraAt, (LookAt - CameraAt).Rotation());
	PC->SetViewTarget(SmokeCamera);
	Director->ScriptedCamera = SmokeCamera;
	ShotFromPlayer(Name);
}

void UShelfLifeSmokeTestComponent::ShotFromPlayer(const FString& Name)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Smoke") / (Name + TEXT(".png")));
	FScreenshotRequest::RequestScreenshot(Path, bShotUI, false);
	bShotUI = false;
	SmokeLog(FString::Printf(TEXT("screenshot %s"), *Path));
}

void UShelfLifeSmokeTestComponent::TickSmoke(float Dt)
{
	SmokeClock += Dt;
	UWorld* World = GetWorld();
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	UShelfLifePipAbilityComponent* Abilities = Director->Pip.IsValid() ? Director->Pip->FindComponentByClass<UShelfLifePipAbilityComponent>() : nullptr;
	APlayerController* PC = Director->Slots.Num() ? Director->Slots[0].PC.Get() : nullptr;
	if (!W || !Abilities || !PC || !Director->Tock.IsValid()) return;
	auto Find = [World](UClass* Class) -> AActor*
	{
		for (TActorIterator<AActor> It(World, Class); It; ++It) return *It;
		return nullptr;
	};
	auto Ground = [World](FVector At)
	{
		FHitResult Hit;
		return World->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 300), At - FVector(0, 0, 2000), ECC_Visibility) ? Hit.ImpactPoint : At;
	};
	auto Place = [&](ACharacter* C, FVector At, float Yaw)
	{
		// Nearest spot around At whose floor is at At's height and where the capsule fits (not on top of a box).
		FVector G = Ground(At);
		const FCollisionShape Capsule = FCollisionShape::MakeCapsule(C->GetSimpleCollisionRadius(), C->GetSimpleCollisionHalfHeight());
		FCollisionQueryParams Ignore(SCENE_QUERY_STAT(SmokePlace), false, C);
		bool bFound = false;
		for (float R : { 0.f, 70.f, 140.f, 220.f })
		{
			for (int32 I = 0; I < (R > 0 ? 12 : 1) && !bFound; ++I)
			{
				const FVector Try = At + FVector(FMath::Cos(I * PI / 6), FMath::Sin(I * PI / 6), 0) * R;
				FHitResult Hit;
				if (!World->LineTraceSingleByChannel(Hit, Try + FVector(0, 0, 60), Try - FVector(0, 0, 400), ECC_Visibility, Ignore)) continue;
				if (Hit.ImpactPoint.Z > At.Z + 10.f) continue;   // that's a box top / shelf, not the floor we're on
				const FVector Center = Hit.ImpactPoint + FVector(0, 0, C->GetSimpleCollisionHalfHeight() + 3);
				if (World->OverlapAnyTestByChannel(Center, FQuat::Identity, ECC_Pawn, Capsule, Ignore)) continue;
				G = Hit.ImpactPoint;
				bFound = true;
			}
			if (bFound) break;
		}
		C->SetActorLocationAndRotation(G + FVector(0, 0, C->GetSimpleCollisionHalfHeight() + 3), FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
		C->GetCharacterMovement()->StopMovementImmediately();
	};
	AShelfLifeLenslingCamera* Lens = Cast<AShelfLifeLenslingCamera>(Find(AShelfLifeLenslingCamera::StaticClass()));
	AShelfLifePendulumBrake* Brake = Cast<AShelfLifePendulumBrake>(Find(AShelfLifePendulumBrake::StaticClass()));
	AShelfLifeCrank* Crank = Cast<AShelfLifeCrank>(Find(AShelfLifeCrank::StaticClass()));
	AShelfLifeKeyCabinet* Cabinet = Cast<AShelfLifeKeyCabinet>(Find(AShelfLifeKeyCabinet::StaticClass()));
	AShelfLifeShutter* Shutter = Cast<AShelfLifeShutter>(Find(AShelfLifeShutter::StaticClass()));
	AShelfLifeGravityZone* Zone = Cast<AShelfLifeGravityZone>(Find(AShelfLifeGravityZone::StaticClass()));
	const FVector PipAt = Director->Pip->GetActorLocation();
	// Cameras always sit on the room-interior side of their subject (room centre ~ (1200, 900)).
	auto Near = [](FVector Target, float Dist, float Height)
	{
		return Target + (FVector(1200, 1200, Target.Z) - Target).GetSafeNormal2D() * Dist + FVector(0, 0, Height);
	};

	auto At = [&](float T) { return SmokeClock >= T && SmokeStep < 100 && SmokeClock - Dt < T; };
	// Tour shots: jump to a time, let the camera settle (startup frames are slow), then screenshot.
	if (At(.05f)) Director->IntroAge = 5.4f;                         // the Lensling, zoom landed
	if (At(.45f)) { bShotUI = true; ShotFromPlayer(TEXT("00_intro")); }
	if (At(.5f)) Director->IntroAge = 9.4f;                          // the sensor puck
	if (At(.9f)) { bShotUI = true; ShotFromPlayer(TEXT("00a_puck")); }
	if (At(1.0f)) Director->EndIntro();
	if (At(1.6f))
	{
		if (Director->CameraRig->GetPipCamera()) PC->SetViewTarget(Director->CameraRig->GetPipCamera());   // the overview shot left its own camera active
		Director->CameraRig->SnapNextUpdate();
		Director->UpdatePipCamera(PC, Dt);
		bShotUI = true;
		ShotFromPlayer(TEXT("01b_dialogue_hud"));
		{
			TArray<FHitResult> Hits;
			FCollisionObjectQueryParams All(FCollisionObjectQueryParams::AllObjects);
			World->LineTraceMultiByObjectType(Hits, Director->CameraRig->GetPipCamera() ? Director->CameraRig->GetPipCamera()->GetActorLocation() : FVector::ZeroVector, Director->Pip->GetActorLocation() + FVector(0, 0, 30), All, FCollisionQueryParams(SCENE_QUERY_STAT(SmokeCam), true, Director->Pip.Get()));
			FString Names;
			for (const FHitResult& H : Hits) Names += FString::Printf(TEXT("%s/%s(r%.0f) "), H.GetActor() ? *H.GetActor()->GetName() : TEXT("?"), H.GetComponent() ? *H.GetComponent()->GetName() : TEXT("?"), H.GetComponent() ? H.GetComponent()->Bounds.SphereRadius : 0.f);
			SmokeLog(FString::Printf(TEXT("camera->pip blockers: %s"), Names.IsEmpty() ? TEXT("none") : *Names));
		}
		SmokeLog(FString::Printf(TEXT("camera: cam %s pip %s rot %s viewtarget %s"), Director->CameraRig->GetPipCamera() ? *Director->CameraRig->GetPipCamera()->GetActorLocation().ToCompactString() : TEXT("none"),
			*Director->Pip->GetActorLocation().ToCompactString(), *PC->GetControlRotation().ToCompactString(), PC->GetViewTarget() ? *PC->GetViewTarget()->GetName() : TEXT("none")));
	}
	if (At(3.0f))
	{
		const UShelfLifePipAbilityComponent* A = Director->Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();
		FHitResult F;
		const float FloorT = World->LineTraceSingleByChannel(F, Director->Tock->GetActorLocation(), Director->Tock->GetActorLocation() - FVector(0, 0, 300), ECC_Visibility) ? F.ImpactPoint.Z : 0.f;
		SmokeLog(FString::Printf(TEXT("ground: Tock base-floor %.1f cm, Pip paw-floor %.1f cm"), Director->Tock->GetMesh()->GetComponentLocation().Z - FloorT, A ? A->GetFootGap() : -1.f));
	}
	if (At(1.2f))
	{
		SmokeLog(FString::Printf(TEXT("setup Pip visual=%s scale=%.2f Tock=%s lens=%d brake=%d crank=%d cabinet=%d shutter=%d zone=%d"),
			URetargetedVisualLibrary::GetVisual(Director->Pip.Get()) != Director->Pip->GetMesh() ? TEXT("SK_Pip") : TEXT("MISSING"), Director->Pip->GetActorScale3D().X,
			*Director->Tock->GetName(), Lens != nullptr, Brake != nullptr, Crank != nullptr, Cabinet != nullptr, Shutter != nullptr, Zone != nullptr));
		bShotUI = true;
		ShotFromPlayer(TEXT("01_player_view"));
	}
	if (At(1.5f)) Shot(TEXT("02_overview"), FVector(150, 150, 900), FVector(1200, 1200, 150));
	if (At(2.0f))
	{
		Place(Director->Tock.Get(), PipAt + Director->Pip->GetActorRightVector() * 110.f, Director->Pip->GetActorRotation().Yaw);
		// FX check: a held clock face + sparkles + a click ring between the toys.
		const FVector Mid = (PipAt + Director->Tock->GetActorLocation()) * .5f + FVector(0, 0, 40);
		if (ARingPulseActor* Face = ARingPulseActor::Spawn(this, Mid, Director->Pip->GetActorForwardVector(), 60, 90, 2.5f, ShelfLifeColors::Gold, 6, .03f, .04f, ERingStyle::ClockFace))
		{
			Face->SetHand(.25f);
		}
		FShelfLifeFX::Sparkle(this, Mid, ShelfLifeColors::Mint, 40, 40);
	}
	if (At(2.5f))
	{
		const FVector Mid = (PipAt + Director->Tock->GetActorLocation()) * .5f;
		FShelfLifeFX::Sparkle(this, Mid + FVector(0, 0, 50), ShelfLifeColors::Gold, 30, 30);
		Shot(TEXT("03_toys"), Mid + Director->Pip->GetActorForwardVector() * 260.f + FVector(0, 0, 30), Mid);
	}
	if (At(3.2f))
	{
		Place(Director->Tock.Get(), PipAt + Director->Pip->GetActorRightVector() * 100.f, Director->Pip->GetActorRotation().Yaw);
		const bool bOk = Abilities->TryCarryOrPlace();
		SmokeLog(FString::Printf(TEXT("carry: %s (attached=%d)"), bOk ? TEXT("ok") : TEXT("FAILED"), Director->Tock->IsCarried()));
		{
			// Repeated pick-ups must not compound Tock's scale: riding, he is always his rest size x RideScale.
			// (Compare with that, not with the scale right after the first pick-up: he is still mid-hop then.)
			const float Before = Director->Tock->GetActorScale3D().X;
			for (int32 I = 0; I < 3; ++I) { Abilities->TryCarryOrPlace(); Abilities->TryCarryOrPlace(); }
			const float Expected = Director->TockScale * Director->Tock->RideScale;
			SmokeLog(FString::Printf(TEXT("tock scale after 3 extra carries: %.3f -> %.3f, riding size %.3f (%s)"), Before, Director->Tock->GetActorScale3D().X, Expected,
				FMath::IsNearlyEqual(Expected, Director->Tock->GetActorScale3D().X, .001f) ? TEXT("ok") : TEXT("WRONG SCALE")));
		}
	}
	if (At(3.8f)) Shot(TEXT("04_carry"), Near(PipAt, 240.f, 40.f), Director->Pip->GetActorLocation() + FVector(0, 0, 20));
	if (At(4.3f))
	{
		Abilities->TryCarryOrPlace();
		SmokeLog(FString::Printf(TEXT("place: carried=%d"), Director->Tock->IsCarried()));
	}
	if (At(4.6f) && Lens)
	{
		UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this);
		const FVector From = Lens->GetActorLocation() + Lens->GetActorRightVector() * 900.f + FVector(0, 0, -200);
		const bool bOk = T && T->TryTimeLock(From, (Lens->GetActorLocation() - From).GetSafeNormal(), Director->Pip.Get());
		SmokeLog(FString::Printf(TEXT("time lock: %s target=%s"), bOk ? TEXT("ok") : TEXT("FAILED"), T && T->GetLocked() ? *T->GetLocked()->GetName() : TEXT("none")));
	}
	if (At(5.2f) && Lens) Shot(TEXT("05_timelock"), Lens->GetActorLocation() + FVector(0, -600, -180), Lens->GetActorLocation());
	if (At(5.6f))
	{
		if (UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this)) T->ReleaseLock();
		Place(Director->Pip.Get(), PipAt + Director->Pip->GetActorForwardVector() * 300.f, Director->Pip->GetActorRotation().Yaw);
		PC->SetViewTarget(Director->Pip.Get());
	}
	if (At(6.6f))
	{
		W->TimeMeter = 1.f;
		UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this);
		SmokeLog(FString::Printf(TEXT("rewind: %s"), T && T->TryRewind(Director->Pip.Get()) ? TEXT("ok") : TEXT("FAILED")));
	}
	if (At(7.1f)) Shot(TEXT("06_rewind"), Near(PipAt, 420.f, 120.f), PipAt);
	if (At(8.2f))
	{
		PC->SetViewTarget(Director->Pip.Get());
		Director->Pip->LaunchCharacter(FVector(0, 0, 900), false, true);
	}
	if (At(8.55f)) SmokeLog(FString::Printf(TEXT("stomp: %s"), Abilities->TryStomp() ? TEXT("ok") : TEXT("FAILED")));
	if (At(8.75f)) Shot(TEXT("07_stomp"), Near(Ground(Director->Pip->GetActorLocation()), 420.f, 200.f), Ground(Director->Pip->GetActorLocation()));
	if (At(9.6f)) SmokeLog(FString::Printf(TEXT("decoy: %s"), Abilities->TryDecoy() ? TEXT("ok") : TEXT("FAILED")));
	if (At(10.4f))
	{
		AShelfLifeWindUpDecoy* Mouse = Cast<AShelfLifeWindUpDecoy>(Find(AShelfLifeWindUpDecoy::StaticClass()));
		const FVector Target = Mouse ? Mouse->GetActorLocation() : Director->Pip->GetActorLocation();
		Shot(TEXT("08_decoy"), Near(Target, 260.f, 110.f), Target);
	}
	if (At(10.8f))
	{
		PC->SetViewTarget(Director->Pip.Get());
		SmokeLog(FString::Printf(TEXT("dodge: %s"), Abilities->TryDodge() ? TEXT("ok") : TEXT("FAILED")));
	}
	if (At(10.95f)) Shot(TEXT("09_dodge"), Near(Director->Pip->GetActorLocation(), 340.f, 80.f), Director->Pip->GetActorLocation());
	// ---- chain while riding: Pip carries Tock, the player aims at the brake, E must go to Tock's chain
	if (At(11.3f) && Brake)
	{
		const FVector From = Brake->GetFocusLocation() + FVector(-300, -300, 0);
		Place(Director->Pip.Get(), From, 45.f);
		Place(Director->Tock.Get(), Director->Pip->GetActorLocation() + Director->Pip->GetActorRightVector() * 90.f, 45.f);
		Abilities->TryCarryOrPlace();
		PC->SetControlRotation((Brake->GetFocusLocation() - Director->Pip->GetActorLocation()).Rotation());
		if (Director->CameraRig->GetPipCamera()) PC->SetViewTarget(Director->CameraRig->GetPipCamera());
		Director->CameraRig->SnapNextUpdate();
	}
	if (At(11.45f) && Brake)
	{
		const UShelfLifeInteractorComponent* R = Director->RiderChain(Director->Pip.Get());
		{
			FVector VA; FRotator VR;
			PC->GetPlayerViewPoint(VA, VR);
			const FVector To = (Brake->GetFocusLocation() - VA).GetSafeNormal();
			const float Angle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(To, VR.Vector())));
			FHitResult H;
			FCollisionQueryParams QP(SCENE_QUERY_STAT(SmokeChain), false, Director->Tock.Get());
			QP.AddIgnoredActor(Brake);
			QP.AddIgnoredActor(Director->Pip.Get());
			const bool bBlocked = World->LineTraceSingleByChannel(H, Director->Tock->GetActorLocation() + FVector(0, 0, 30), Brake->GetFocusLocation(), ECC_Visibility, QP);
			const UShelfLifeInteractorComponent* TI = Director->Tock->FindComponentByClass<UShelfLifeInteractorComponent>();
			SmokeLog(FString::Printf(TEXT("carried aim: angle %.1f dist %.0f blocked=%d by %s (%.0f from focus) tockFocus=%s chain=%d canChain=%d"), Angle,
				FVector::Dist(Director->Tock->GetActorLocation(), Brake->GetFocusLocation()), bBlocked, H.GetActor() ? *H.GetActor()->GetName() : TEXT("-"),
				bBlocked ? FVector::Dist(H.ImpactPoint, Brake->GetFocusLocation()) : 0.f, TI && TI->GetFocus() ? *TI->GetFocus()->GetName() : TEXT("none"),
				TI ? TI->IsFocusByChain() : 0, Brake->CanInteract(Director->Tock.Get(), true)));
		}
		SmokeLog(FString::Printf(TEXT("chain while carried: %s (carried=%d)"), R && R->GetFocus() ? *R->GetFocus()->GetName() : TEXT("NONE"), Director->Tock->IsCarried()));
		if (Director->Tock->IsCarried()) Abilities->TryCarryOrPlace();
	}
	// ---- Borrowed Gaze puzzle, scripted
	if (At(11.5f) && Brake && Crank && Cabinet)
	{
		PC->SetViewTarget(Director->Pip.Get());
		Brake->Interact(Director->Tock.Get(), true);
		if (UShelfLifeInteractorComponent* I = Director->Tock->FindComponentByClass<UShelfLifeInteractorComponent>()) { (void)I; }
		for (int32 I = 0; I < 12 && !Crank->IsAligned(); ++I) Crank->Interact(Director->Pip.Get(), false);
		Place(Director->Pip.Get(), Cabinet->GetActorLocation() - Cabinet->GetActorRightVector() * 150.f, Cabinet->GetActorRotation().Yaw + 90.f);
		Cabinet->Interact(Director->Pip.Get(), false);
		SmokeLog(FString::Printf(TEXT("puzzle: brake held=%d crank aligned=%d cabinet open=%d"), Brake->IsHeld(), Crank->IsAligned(), Cabinet->IsOpen()));
	}
	if (At(12.0f) && Cabinet && Lens)
	{
		Shot(TEXT("10_puzzle"), Cabinet->GetActorLocation() - Cabinet->GetActorRightVector() * 700.f + FVector(0, 0, 350), Cabinet->GetActorLocation());
		SmokeLog(FString::Printf(TEXT("lensling sees pip in shadow: %d"), Lens->CanSee(Director->Pip.Get())));
	}
	if (At(12.6f) && W->Key.IsValid() && Shutter)
	{
		W->Key->Interact(Director->Pip.Get(), false);
		Brake->ReleaseInteract(Director->Tock.Get());
		SmokeLog(FString::Printf(TEXT("key: carrier=%s taken=%d"), W->Key->GetCarrier() ? *W->Key->GetCarrier()->GetName() : TEXT("none"), W->bKeyTaken));
		Place(Director->Pip.Get(), Shutter->GetActorLocation() + Shutter->GetActorRightVector() * 200.f, Shutter->GetActorRotation().Yaw - 90.f);
		if (Shutter->CanInteract(Director->Pip.Get(), false)) Shutter->Interact(Director->Pip.Get(), false);
		for (AShelfLifeShutterHandle* H : Shutter->Handles) if (H) H->Interact(Director->Pip.Get(), false);
		SmokeLog(FString::Printf(TEXT("shutter open=%d escaped=%d"), Shutter->IsOpen(), W->bEscaped));
	}
	if (At(13.4f) && Shutter) Shot(TEXT("11_escape"), Shutter->GetActorLocation() + FVector(0, 650, 260), Shutter->GetActorLocation() + FVector(0, 0, 150));
	if (At(14.0f) && Zone)
	{
		PC->SetViewTarget(Director->Pip.Get());
		Place(Director->Pip.Get(), Zone->GetActorLocation() - Zone->GetActorForwardVector() * 50.f, Zone->GetActorRotation().Yaw);
	}
	if (At(15.2f) && Zone) Shot(TEXT("12_gravity"), Near(Zone->GetActorLocation() - FVector(0, 0, 400), 650.f, 250.f), Director->Pip->GetActorLocation());
	if (At(15.6f))
	{
		if (AActor* Puck = Find(AShelfLifeSensorPuck::StaticClass()))
		{
			Shot(TEXT("12b_puck"), Near(Puck->GetActorLocation(), 330.f, 170.f), Puck->GetActorLocation() + FVector(0, 0, 20));
		}
	}
	if (At(6.0f))
	{
		if (AActor* Puck = Find(AShelfLifeSensorPuck::StaticClass())) SmokeLog(FString::Printf(TEXT("puck early at %s"), *Puck->GetActorLocation().ToCompactString()));
	}
	if (At(16.0f)) Shot(TEXT("13_lane1"), FVector(80, 400, 950), FVector(1800, 400, 0));
	if (At(16.4f)) Shot(TEXT("13_lane2"), FVector(2330, 1200, 950), FVector(600, 1200, 0));
	if (At(16.8f)) Shot(TEXT("13_lane3"), FVector(80, 2000, 950), FVector(1800, 2000, 0));
	// ---- split-screen look check
	if (At(17.8f)) Director->JoinPlayerTwo();
	if (At(19.5f)) { PC->SetViewTarget(Director->Pip.Get()); bShotUI = true; ShotFromPlayer(TEXT("15_split")); }
	if (At(20.0f)) { if (auto* FX = UScreenEffectsSubsystem::Get(this)) FX->SetEnabled(false); }
	if (At(21.0f)) ShotFromPlayer(TEXT("16_split_nofx"));
	if (At(21.5f)) { for (TActorIterator<APostProcessVolume> It(World); It; ++It) It->bEnabled = false; }
	if (At(22.5f)) ShotFromPlayer(TEXT("17_split_nopp"));
	if (At(23.2f))
	{
		if (AActor* Puck = Find(AShelfLifeSensorPuck::StaticClass()))
		{
			SmokeLog(FString::Printf(TEXT("puck at %s state %d"), *Puck->GetActorLocation().ToCompactString(), static_cast<int32>(Cast<AShelfLifeSensorPuck>(Puck)->GetState())));
		}
		SmokeLog(FString::Printf(TEXT("done: catches=%d meter=%.2f messages=%d"), W->Catches, W->TimeMeter, W->GetMessages().Num()));
		SmokeStep = 100;
		FPlatformMisc::RequestExit(false);
	}
}

#undef LOCTEXT_NAMESPACE
