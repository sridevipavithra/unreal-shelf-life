#include "ShelfLifeDemoAutopilotComponent.h"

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

UShelfLifeDemoAutopilotComponent::UShelfLifeDemoAutopilotComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UShelfLifeDemoAutopilotComponent::BeginPlay()
{
	Super::BeginPlay();
	Director = CastChecked<AShelfLifeCoopDirector>(GetOwner());
	AddTickPrerequisiteActor(Director);   // run after the director's own tick, as the inline code used to
}

void UShelfLifeDemoAutopilotComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Director->bReady || Director->bMenu || !Director->bDemo)
	{
		return;
	}
	TickDemo(DeltaTime);
	// The game records itself: only its own rendered frames (with HUD), never the desktop.
	const FString Frame = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Demo/frames") / FString::Printf(TEXT("f_%05d.png"), Director->DemoFrame++));
	FScreenshotRequest::RequestScreenshot(Frame, true, false);
}

void UShelfLifeDemoAutopilotComponent::DemoNextStep()
{
	++DemoStep;
	DemoStepClock = 0;
	DemoActClock = 0;
	DemoPath.Reset();
	DemoRepath = 0;
	DemoBest = TNumericLimits<float>::Max();
	DemoStall = 0;
	UE_LOG(LogShelfLife, Display, TEXT("[Demo] step %d"), DemoStep);
}

bool UShelfLifeDemoAutopilotComponent::DemoWalk(const FVector& Goal, float Radius, float Dt)
{
	APlayerController* PC = Director->Slots.Num() ? Director->Slots[0].PC.Get() : nullptr;
	if (!PC || !Director->Pip.IsValid()) return false;
	const FVector Here = Director->Pip->GetActorLocation();
	// "There" only counts on the same side of the walls (a lane partition is thinner than the arrival radius).
	auto SameRoom = [&]()
	{
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(DemoSight), false, Director->Pip.Get());
		if (Director->Tock.IsValid()) Q.AddIgnoredActor(Director->Tock.Get());
		const bool bHit = GetWorld()->LineTraceSingleByChannel(H, Here + FVector(0, 0, 30), FVector(Goal.X, Goal.Y, Here.Z + 30), ECC_Visibility, Q);
		return !bHit || !H.GetComponent() || H.GetComponent()->Mobility != EComponentMobility::Static || H.Distance > FVector::Dist2D(Here, Goal) - 60.f;
	};
	const float D = FVector::Dist2D(Here, Goal);
	if (D < Radius && SameRoom()) return true;
	// Stalled (goal sits inside furniture, or blocked)? Accept the closest reachable spot in the same room.
	if (D < DemoBest - 15.f) { DemoBest = D; DemoStall = 0; }
	else if ((DemoStall += Dt) > 2.5f)
	{
		if (D < Radius + 260.f && SameRoom()) return true;
		DemoStall = 0;
		DemoRepath = 0;   // try a fresh path
	}
	DemoRepath -= Dt;
	if (DemoPath.Num() == 0 || DemoRepath <= 0)
	{
		DemoRepath = 1.f;
		DemoPath.Reset();
		FVector NavGoal = Goal;
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			FNavLocation Projected;
			if (Nav->ProjectPointToNavigation(Goal, Projected, FVector(250, 250, 400))) NavGoal = Projected.Location;
		}
		UNavigationPath* P = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Here, NavGoal);
		if (P && P->IsValid() && !P->IsPartial()) DemoPath = P->PathPoints;
		if (DemoPath.Num() < 2)
		{
			// No route from up here (the toys start on a display shelf the navmesh doesn't link down from):
			// hop off the nearest open edge like a player would, then path from the floor.
			const float Feet = Here.Z - Director->Pip->GetSimpleCollisionHalfHeight();
			FCollisionQueryParams LQ(SCENE_QUERY_STAT(DemoLedge), false, Director->Pip.Get());
			if (Director->Tock.IsValid()) LQ.AddIgnoredActor(Director->Tock.Get());
			FVector Drop = FVector::ZeroVector;
			for (const FVector& Dir : { FVector(0, 1, 0), FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, -1, 0) })
			{
				FHitResult H;
				const FVector Ahead = Here + Dir * 110.f;
				if (GetWorld()->LineTraceSingleByChannel(H, Here, Ahead, ECC_Visibility, LQ)) continue;   // wall / prop in the way
				if (!GetWorld()->LineTraceSingleByChannel(H, Ahead, Ahead - FVector(0, 0, 2000), ECC_Visibility, LQ) || H.ImpactPoint.Z < Feet - 60.f)
				{
					Drop = Ahead + Dir * 60.f;
					break;
				}
			}
			DemoPath = { Here, Drop.IsZero() ? Goal : Drop };
			DemoRepath = .6f;
		}
		DemoPath.RemoveAt(0);
	}
	while (DemoPath.Num() > 1 && FVector::Dist2D(Here, DemoPath[0]) < 45.f) DemoPath.RemoveAt(0);
	const FVector To = (DemoPath[0] - Here).GetSafeNormal2D();
	Director->Pip->AddMovementInput(To, 1.f);
	// The camera eases round behind the direction of travel, like a player steering with the mouse.
	const FRotator Want(-12.f, To.Rotation().Yaw, 0);
	PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), Want, Dt, 2.5f));
	return false;
}

void UShelfLifeDemoAutopilotComponent::TickDemo(float Dt)
{
	if (Director->bIntro || Director->bBeat || Director->bGameOver || !Director->Pip.IsValid() || !Director->Tock.IsValid()) return;   // beats are watched, not skipped
	DemoClock += Dt;
	DemoStepClock += Dt;
	APlayerController* PC = Director->Slots.Num() ? Director->Slots[0].PC.Get() : nullptr;
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	UShelfLifePipAbilityComponent* Ab = Director->Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();
	if (!PC || !W || !Ab) return;
	Director->FindPuzzle();
	AShelfLifePendulumBrake* Brake = Cast<AShelfLifePendulumBrake>(Director->BrakeRef.Get());
	AShelfLifeCrank* Crank = Cast<AShelfLifeCrank>(Director->CrankRef.Get());
	AShelfLifeKeyCabinet* Cabinet = Cast<AShelfLifeKeyCabinet>(Director->CabinetRef.Get());
	AShelfLifeShutter* Shutter = Cast<AShelfLifeShutter>(Director->ShutterRef.Get());
	if (!Brake || !Crank || !Cabinet || !Shutter) return;
	auto Ground = [this](FVector At)
	{
		FHitResult H;
		return GetWorld()->LineTraceSingleByChannel(H, At + FVector(0, 0, 200), At - FVector(0, 0, 2000), ECC_Visibility) ? H.ImpactPoint : At;
	};
	auto Skip = [&](const FVector& To)
	{
		UE_LOG(LogShelfLife, Warning, TEXT("[Demo] step %d stuck - skipping ahead"), DemoStep);
		Director->Pip->SetActorLocation(Ground(To) + FVector(0, 0, Director->Pip->GetSimpleCollisionHalfHeight() + 5), false, nullptr, ETeleportType::TeleportPhysics);
	};
	auto Aim = [&](const FVector& At)
	{
		const FRotator Want = (At - PC->PlayerCameraManager->GetCameraLocation()).Rotation();
		PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), Want, Dt, 4.f));
	};
	auto Use = [&](AShelfLifeInteractable* I) { if (I && I->CanInteract(Director->Pip.Get(), false)) I->Interact(Director->Pip.Get(), false); };
	// v1.0 linear layout: the clock-hall doorway (east end of lane 2, out of the Lensling's range).
	const FVector BrakeSpot = Ground(FVector(2150, 960, 100));
	switch (DemoStep)
	{
	case 0:   // a beat to look around
		if (DemoStepClock > 2.f) DemoNextStep();
		break;
	case 1:   // walk to Tock, pick him up (F)
		if (DemoWalk(Director->Tock->GetActorLocation(), 70.f, Dt) || DemoStepClock > 25.f)
		{
			if (DemoStepClock > 25.f) Skip(Director->Tock->GetActorLocation() + FVector(60, 0, 0));
			if (!Director->Tock->IsCarried()) Ab->TryCarryOrPlace();
			DemoNextStep();
		}
		break;
	case 2:   // carry him up and over the glowing crossing wall, then to the clock-hall doorway (view of the brake)
	{
		AShelfLifeGravityZone* Cross = nullptr;
		for (TActorIterator<AShelfLifeGravityZone> It(GetWorld()); It; ++It) if (It->bCrossing) Cross = *It;
		if (Cross && !bDemoClimbed)
		{
			if (Ab->IsGravityShifted())
			{
				Ab->ScriptedForward = 1.f;                     // W: walk up the wall
				if (FMath::Fmod(DemoStepClock, .5f) < Dt)
				{
					UE_LOG(LogShelfLife, Display, TEXT("[Wall] t=%.1f at %s facing %s up %s mode %d speed %.0f"), DemoStepClock, *Director->Pip->GetActorLocation().ToCompactString(),
						*Director->Pip->GetActorForwardVector().ToCompactString(), *Director->Pip->GetActorUpVector().ToCompactString(),
						static_cast<int32>(Director->Pip->GetCharacterMovement()->MovementMode), Director->Pip->GetVelocity().Size());
				}
			}
			else if (Director->Pip->GetActorLocation().Z > Cross->GetTopZ()) { bDemoClimbed = true; Ab->ScriptedForward = 0.f; }
			else if (Ab->CanCrossWall()) Ab->TryCrossWall();                            // E at the wall
			else DemoWalk(Ground(Cross->GetActorLocation()) + FVector(0, 0, 50.f), 30.f, Dt);
			if (DemoStepClock > 60.f) { Ab->ScriptedForward = 0.f; bDemoClimbed = true; Skip(BrakeSpot); }
			break;
		}
		if (DemoWalk(BrakeSpot, 50.f, Dt) || DemoStepClock > 90.f)
		{
			if (DemoStepClock > 90.f) Skip(BrakeSpot);
			DemoNextStep();
		}
		break;
	}
	case 3:   // aim at the brass brake and throw Tock's chain (right mouse)
		Aim(Brake->GetFocusLocation());
		if (DemoStepClock > 1.2f)
		{
			if (UShelfLifeInteractorComponent* R = Director->RiderChain(Director->Pip.Get())) R->Interact();
			if (!Brake->IsHeld()) Brake->Interact(Director->Tock.Get(), true);
			DemoNextStep();
		}
		break;
	case 4:   // Tock keeps the brake hooked from Pip's cap; the stopped pendulum shades the hall
		if (DemoStepClock > 1.5f)
		{
			if (!Brake->IsHeld()) Brake->Interact(Director->Tock.Get(), true);
			DemoNextStep();
		}
		break;
	case 5:   // to the crank
		if (DemoWalk(Crank->GetFocusLocation(), Crank->UseRange * .8f, Dt) || DemoStepClock > 30.f)
		{
			if (DemoStepClock > 30.f) Skip(Crank->GetFocusLocation());
			DemoNextStep();
		}
		break;
	case 6:   // turn the red hand to the triangle (E, a click at a time)
		Aim(Crank->GetFocusLocation());
		DemoActClock += Dt;
		if (DemoActClock > .45f && !Crank->IsAligned()) { DemoActClock = 0; Use(Crank); }
		if (Crank->IsAligned() || DemoStepClock > 12.f) DemoNextStep();
		break;
	case 7:   // to the cabinet
	{
		const FVector Front = Cabinet->GetFocusLocation() + Cabinet->GetActorRightVector() * 60.f;   // assets face +local Y
		if (DemoWalk(Front, 50.f, Dt) || DemoStepClock > 30.f)
		{
			if (DemoStepClock > 30.f) Skip(Front);
			DemoNextStep();
		}
		break;
	}
	case 8:   // open it, take the key (E)
		Aim(Cabinet->GetFocusLocation());
		DemoActClock += Dt;
		if (DemoActClock > .8f)
		{
			DemoActClock = 0;
			if (!Cabinet->IsOpen()) Use(Cabinet);
			else if (W->Key.IsValid() && !W->bKeyTaken) W->Key->Interact(Director->Pip.Get(), false);
		}
		if (W->bKeyTaken || DemoStepClock > 10.f) DemoNextStep();
		break;
	case 9:   // through gate 2, over the tremor mat (no sprinting), freeze the sentry puck (Q), past it to the shutter
	{
		AShelfLifeSensorPuck* Sentry = nullptr;
		for (TActorIterator<AShelfLifeSensorPuck> It(GetWorld()); It; ++It) if (It->bSentry) Sentry = *It;
		if (Sentry && !bDemoLockedSentry)
		{
			// Stop just outside its sight at the corridor mouth, look at it, time-lock it.
			const FVector Stand = Ground(Sentry->GetActorLocation() + FVector(-1150.f, 0, 100.f));
			if (DemoWalk(Stand, 60.f, Dt) || DemoStepClock > 45.f)
			{
				Aim(Sentry->GetActorLocation());
				DemoActClock += Dt;
				if (DemoActClock > .8f)
				{
					DemoActClock = 0;
					const FVector Eye = Director->Pip->GetActorLocation() + FVector(0, 0, 60.f);
					if (UShelfLifeTimePowers* T = UShelfLifeTimePowers::Get(this))
						bDemoLockedSentry = T->TryTimeLock(Eye, (Sentry->GetActorLocation() - Eye).GetSafeNormal(), Director->Tock.Get()) || DemoStepClock > 50.f;
				}
			}
			break;
		}
		const FVector SlotAt = Shutter->GetActorLocation() + Shutter->GetActorRightVector() * 200.f;
		if (DemoWalk(SlotAt, 70.f, Dt) || DemoStepClock > 75.f)
		{
			if (DemoStepClock > 75.f) Skip(SlotAt);
			DemoNextStep();
		}
		break;
	}
	case 10:  // key in, pull the handles (E)
		Aim(Shutter->GetActorLocation() + FVector(0, 0, 120));
		DemoActClock += Dt;
		if (DemoActClock > 1.f)
		{
			DemoActClock = 0;
			if (Shutter->CanInteract(Director->Pip.Get(), false)) Shutter->Interact(Director->Pip.Get(), false);
			for (AShelfLifeShutterHandle* H : Shutter->Handles) if (H) H->Interact(Director->Pip.Get(), false);
		}
		if (W->bEscaped || DemoStepClock > 12.f) DemoNextStep();
		break;
	case 11:  // enjoy the ending, then quit
		Aim(Shutter->GetActorLocation() + FVector(0, 0, 200));
		if (DemoStepClock > 9.f)
		{
			UE_LOG(LogShelfLife, Display, TEXT("[Demo] done in %.0f s, catches %d"), DemoClock, W->Catches);
			FPlatformMisc::RequestExit(false);
			Director->bDemo = false;
		}
		break;
	default: break;
	}
}

#undef LOCTEXT_NAMESPACE
