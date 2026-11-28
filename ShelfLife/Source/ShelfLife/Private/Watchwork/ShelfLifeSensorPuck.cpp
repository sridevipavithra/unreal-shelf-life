#include "Watchwork/ShelfLifeSensorPuck.h"
#include "FX/RingPulseActor.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"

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
#include "FX/AlertBubbleComponent.h"
#include "FX/ShelfLifeFX.h"
#include "FX/VisionConeComponent.h"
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

AShelfLifeSensorPuck::AShelfLifeSensorPuck()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetRelativeRotation(FRotator(0, -90, 0));   // assets face +Y; the puck rolls along actor +X
	Body->SetCanEverAffectNavigation(false);
	Eye = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Eye"));
	Eye->SetupAttachment(GetRootComponent());
	Eye->SetRelativeLocation(FVector(0, 0, 40));
	Eye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Eye);
	Lamp->SetRelativeLocation(FVector(25, 0, 22));
	Lamp->SetIntensity(800.f);
	Lamp->SetAttenuationRadius(300.f);
	Lamp->SetCastShadows(false);
	Cone = CreateDefaultSubobject<UVisionConeComponent>(TEXT("Cone"));
	Cone->SetupAttachment(Eye);
	Cone->SetRelativeLocation(FVector(0, 12, 22));
	Cone->SetRelativeRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-7.f)));
	Alert = CreateDefaultSubobject<UAlertBubbleComponent>(TEXT("Alert"));
	Alert->SetupAttachment(GetRootComponent());
	Alert->SetRelativeLocation(FVector(0, 0, 115));
	Alert->Size = 75.f;
}

void AShelfLifeSensorPuck::BeginPlay()
{
	Super::BeginPlay();
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->RegisterDevice(this);
	for (int32 I = 0; I < Eye->GetNumMaterials(); ++I)
	{
		const UMaterialInterface* M = Eye->GetMaterial(I);
		if (M && M->GetName().Contains(TEXT("Mint"))) LensGlow = Eye->CreateDynamicMaterialInstance(I);
	}
	if (Patrol.Num() == 0) Patrol.Add(GetActorLocation());
	Home = GetActorLocation();
	HomeYaw = GetActorRotation().Yaw;
	bAsleep = bStartAsleep || bSentry;   // the sentry naps until both toys are past the tremor mat (playtest)
	if (bSentry) GoTo(Home);
	else GoTo(Patrol[0]);
}

void AShelfLifeSensorPuck::ResetToPost()
{
	const bool bWasAsleep = bAsleep;
	SetActorLocationAndRotation(bSentry || bWakeOnMat || bWasAsleep ? Home : (Patrol.Num() ? Patrol[0] : Home), FRotator(0, HomeYaw, 0));
	SetState(EShelfLifeDeviceState::Scanning);
	StateAge = 0;
	if (bWakeOnMat) bAsleep = true;
	PatrolIndex = 0;
	GoTo(bSentry || bWakeOnMat ? Home : (Patrol.Num() ? Patrol[0] : Home));
}

void AShelfLifeSensorPuck::FaceToward(const FVector& At)
{
	SetActorRotation(FRotator(0, (At - GetActorLocation()).Rotation().Yaw, 0));
	EyeYaw = 0;
	Eye->SetRelativeRotation(FRotator(0, -90.f, 0));
}

void AShelfLifeSensorPuck::Wake()
{
	if (!bAsleep) return;
	bAsleep = false;
	Clock = 0;
	SetState(EShelfLifeDeviceState::Scanning);
	FShelfLifeFX::Click(this, Eye->GetComponentLocation() + FVector(0, 0, 25), FVector::UpVector, ShelfLifeColors::Mint);
	FShelfLifeFX::Sparkle(this, GetActorLocation() + FVector(0, 0, 30), ShelfLifeColors::Mint, 18, 40);
	USoundLibrary::PlayAt(this, TEXT("SFX_Puck_Wake"), GetActorLocation(), .8f);
	GoTo(bSentry ? Home : Patrol[PatrolIndex]);
}

FVector AShelfLifeSensorPuck::EyeDirection() const
{
	return FRotator(0, GetActorRotation().Yaw + EyeYaw, 0).Vector();
}

void AShelfLifeSensorPuck::SetState(EShelfLifeDeviceState NewState)
{
	if (State == NewState) return;
	State = NewState;
	StateAge = 0;
	if (NewState == EShelfLifeDeviceState::Notice)
	{
		USoundLibrary::PlayAt(this, TEXT("SFX_Lensling_Notice"), GetActorLocation(), .6f, 1.35f);
		FShelfLifeFX::Click(this, Eye->GetComponentLocation() + FVector(0, 0, 25), FVector::UpVector, ShelfLifeColors::Gold);
	}
}

void AShelfLifeSensorPuck::GoTo(FVector Where)
{
	Target = Where;
	Path.Reset();
	PathIndex = 0;
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		// Clues can be in the air (a squeaky brake, a shelf): investigate the floor below them.
		FNavLocation OnNav;
		if (Nav->ProjectPointToNavigation(Where, OnNav, FVector(300, 300, 1200))) Target = OnNav.Location;
		if (UNavigationPath* P = Nav->FindPathToLocationSynchronously(GetWorld(), GetActorLocation(), Target, this))
		{
			if (P->IsValid() && !P->IsPartial()) Path = P->PathPoints;
		}
	}
	bDirect = Path.Num() == 0;   // no navmesh: steer straight with obstacle feelers
	StuckClock = 0;
	StuckFrom = GetActorLocation();
}

bool AShelfLifeSensorPuck::Advance(float Dt, float MoveSpeed)
{
	if (bDirect)
	{
		const FVector L0 = GetActorLocation();
		if (FVector::Dist2D(L0, Target) < 45.f) return true;
		// Stuck for 2 s: give up on this target.
		StuckClock += Dt;
		if (StuckClock > 2.f)
		{
			if (FVector::Dist2D(L0, StuckFrom) < 30.f) return true;
			StuckClock = 0;
			StuckFrom = L0;
		}
		FVector Want = (Target - L0).GetSafeNormal2D();
		FCollisionQueryParams Feel(SCENE_QUERY_STAT(PuckFeel), false, this);
		if (const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) for (const AActor* T : W->GetToys()) Feel.AddIgnoredActor(T);
		const FVector From = L0 + FVector(0, 0, 42);   // feelers ride above rugs and floor seams
		FVector Chosen = Want;
		for (const float Turn : { 0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f, 160.f })
		{
			const FVector Dir = Want.RotateAngleAxis(Turn + SteerBias, FVector::UpVector);
			FHitResult Block;
			if (!GetWorld()->SweepSingleByChannel(Block, From, From + Dir * 70.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(30.f), Feel))
			{
				Chosen = Dir;
				SteerBias = FMath::FInterpTo(SteerBias, Turn != 0.f ? Turn * .3f : 0.f, Dt, 2.f);
				break;
			}
		}
		SetActorRotation(FRotator(0, FMath::FixedTurn(GetActorRotation().Yaw, Chosen.Rotation().Yaw, 260.f * Dt), 0));
		const float Facing = FMath::Clamp(FVector::DotProduct(GetActorForwardVector(), Chosen), .1f, 1.f);
		FHitResult Wall;
		const FVector Step = GetActorForwardVector() * MoveSpeed * Dt * Facing;
		if (!GetWorld()->SweepSingleByChannel(Wall, From, From + Step, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(28.f), Feel))
		{
			AddActorWorldOffset(Step);
		}
		const FVector L1 = GetActorLocation();
		FHitResult Ground;
		if (GetWorld()->LineTraceSingleByChannel(Ground, L1 + FVector(0, 0, 20), L1 - FVector(0, 0, 60), ECC_Visibility, Feel) && FMath::Abs(Ground.ImpactPoint.Z - L1.Z) < 20.f)
		{
			SetActorLocation(FVector(L1.X, L1.Y, Ground.ImpactPoint.Z + 1.f));
		}
		return false;
	}
	while (PathIndex < Path.Num() && FVector::Dist2D(GetActorLocation(), Path[PathIndex]) < 30.f) ++PathIndex;
	if (PathIndex >= Path.Num()) return true;
	FVector To = Path[PathIndex] - GetActorLocation();
	To.Z = 0;
	const FVector Dir = To.GetSafeNormal();
	SetActorRotation(FRotator(0, FMath::FixedTurn(GetActorRotation().Yaw, Dir.Rotation().Yaw, 240.f * Dt), 0));
	const float Facing = FVector::DotProduct(GetActorForwardVector(), Dir);
	FHitResult Hit;
	AddActorWorldOffset(Dir * MoveSpeed * Dt * FMath::Clamp(Facing, .15f, 1.f), true, &Hit);
	FHitResult Floor;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PuckFloor), false, this);
	const FVector L = GetActorLocation();
	// Height follows the navmesh path (the floor), with a trace for small bumps only.
	const float PathZ = Path[FMath::Min(PathIndex, Path.Num() - 1)].Z;
	float Z = PathZ;
	if (GetWorld()->LineTraceSingleByChannel(Floor, FVector(L.X, L.Y, PathZ + 25.f), FVector(L.X, L.Y, PathZ - 60.f), ECC_Visibility, Params)
		&& FMath::Abs(Floor.ImpactPoint.Z - PathZ) < 25.f)
	{
		Z = Floor.ImpactPoint.Z + 1.f;
	}
	SetActorLocation(FVector(L.X, L.Y, Z));
	return false;
}

bool AShelfLifeSensorPuck::CanSee(const ACharacter* Toy) const
{
	const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!Toy || !W || W->IsCarried(Toy) || bAsleep || CustomTimeDilation < .01f) return false;
	const FVector EyeAt = Eye->GetComponentLocation() + FVector(0, 0, 25);
	const FVector To = Toy->GetActorLocation() - EyeAt;
	if (To.Size() > ViewDistance) return false;
	if (FVector::DotProduct(To.GetSafeNormal2D(), EyeDirection()) < FMath::Cos(FMath::DegreesToRadians(ViewHalfAngle))) return false;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PuckSight), false, this);
	for (const AActor* T : W->GetToys()) Params.AddIgnoredActor(T);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, EyeAt, Toy->GetActorLocation(), ECC_Visibility, Params);
}

void AShelfLifeSensorPuck::Tick(float Dt)
{
	Super::Tick(Dt);
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W) return;
	Cone->SetVisibility(!bAsleep);
	if (bAsleep && bWakeOnMat)
	{
		FShelfLifeClue MatClue;
		if (W->GetBestClue(Home, 900.f, MatClue) && MatClue.Type == EShelfLifeStimulus::Vibration && W->Now() - MatClue.Time < 1.0)
		{
			Wake();
			LastClueTime = MatClue.Time;
			GoTo(MatClue.Location);
			SetState(EShelfLifeDeviceState::Notice);
			W->Message(LOCTEXT("MatWoke", "The rattle woke the puck!"), ShelfLifeColors::Berry, 2.5f);
		}
	}
	if (!bAsleep && bWakeOnMat && State == EShelfLifeDeviceState::Scanning && FVector::Dist2D(GetActorLocation(), Home) < 50.f && StateAge > 1.5f)
	{
		bAsleep = true;   // back on its dock: nods off again
		SetActorRotation(FRotator(0, HomeYaw, 0));
	}
	if (bAsleep)
	{
		// Docked: eye dark, a slow "charging" breath on the lamp.
		Lamp->SetLightColor(ShelfLifeColors::Mint);
		Lamp->SetIntensity(80.f + 60.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.5f));
		if (LensGlow) LensGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), .2f);
		Eye->SetRelativeRotation(FRotator(-25.f, -90.f, 0));
		Alert->SetIcon(FString());
		return;
	}
	Lamp->SetIntensity(800.f);
	if (!RollLoop) RollLoop = USoundLibrary::PlayLoop(GetRootComponent(), TEXT("SFX_Puck_Roll_Loop"), 0.f);
	if (RollLoop) RollLoop->SetVolumeMultiplier(FMath::Clamp(GetVelocity().Size2D() / 80.f, 0.f, 1.f) * .35f);
	Clock += Dt;
	StateAge += Dt;

	ACharacter* Spotted = nullptr;
	float Highest = 0;
	for (ACharacter* Toy : W->GetToys())
	{
		if (!CanSee(Toy)) continue;
		float Rate = (bWakeOnMat ? .9f : .08f) + .45f * FMath::Clamp(Toy->GetVelocity().Size() / 300.f, 0.f, 1.f);
		// Playtest: caught when it's close. Within 3 m full speed; at the edge of its sight it barely builds.
		const float D = FVector::Dist2D(Toy->GetActorLocation(), GetActorLocation());
		Rate *= FMath::GetMappedRangeValueClamped(FVector2D(300.f, ViewDistance), FVector2D(1.f, .12f), D);
		W->Notice(Toy, Dt * Rate, TEXT("The sensor puck"), this);
		if (W->GetSuspicion(Toy) >= Highest) { Highest = W->GetSuspicion(Toy); Spotted = Toy; }
	}

	// Hearing (playtest): a toy walking close by without sneaking is heard - the puck turns and comes to look.
	if (CustomTimeDilation > .01f && W->Now() - HeardAt > 1.5f)
	{
		for (ACharacter* Toy : W->GetToys())
		{
			if (!Toy || ShelfLife::IsSneaking(Toy) || Toy->GetVelocity().Size2D() < 15.f) continue;
			if (FVector::Dist2D(Toy->GetActorLocation(), GetActorLocation()) > FootstepHearing) continue;
			HeardAt = W->Now();
			W->ReportStimulus(EShelfLifeStimulus::Sound, Toy->GetActorLocation(), .4f, TEXT("footsteps"));
			EyeYaw = 0.f;
			FaceToward(Toy->GetActorLocation());   // it turns to the sound at once
			break;
		}
	}
	FShelfLifeClue Clue;
	bool bNewClue = W->GetBestClue(GetActorLocation(), HearingRange, Clue) && Clue.Time > LastClueTime + .5 && Clue.Type != EShelfLifeStimulus::Sight;
	if (bNewClue)
	{
		// Leashed to its own room: a sound only draws it if it's near its post and not behind a wall (it used to
		// wander through an open gate into the next hall after the brake's chain noise).
		FHitResult Wall;
		FCollisionQueryParams WQ(SCENE_QUERY_STAT(PuckLeash), false, this);
		for (const AActor* T : W->GetToys()) WQ.AddIgnoredActor(T);
		const FVector From = GetActorLocation() + FVector(0, 0, 40.f);
		const FVector To(Clue.Location.X, Clue.Location.Y, From.Z);
		const bool bWalled = GetWorld()->LineTraceSingleByChannel(Wall, From, To, ECC_Visibility, WQ) && Wall.GetComponent()
			&& Wall.GetComponent()->Mobility == EComponentMobility::Static && Wall.Distance < FVector::Dist(From, To) - 80.f;
		if (FVector::Dist2D(Clue.Location, Home) > LeashRadius || bWalled) bNewClue = false;
	}
	switch (State)
	{
	case EShelfLifeDeviceState::Scanning:
	case EShelfLifeDeviceState::Dormant:
		if (bSentry)
		{
			// Parked at its post, facing down the corridor; the eye sweeps a little.
			EyeYaw = 20.f * FMath::Sin(Clock * .9f);
			if (FVector::Dist2D(GetActorLocation(), Home) > 45.f) { if (Advance(Dt, Speed)) GoTo(Home); }
			else SetActorRotation(FRotator(0, FMath::FixedTurn(GetActorRotation().Yaw, HomeYaw, 120.f * Dt), 0));
		}
		else
		{
			EyeYaw = 55.f * FMath::Sin(Clock * 1.1f);
			if (Advance(Dt, Speed))
			{
				PatrolIndex = (PatrolIndex + 1) % Patrol.Num();
				GoTo(Patrol[PatrolIndex]);
			}
		}
		if (Spotted && Highest > .25f) { GoTo(Spotted->GetActorLocation()); SetState(EShelfLifeDeviceState::Notice); }
		else if (bNewClue) { LastClueTime = Clue.Time; GoTo(Clue.Location); SetState(EShelfLifeDeviceState::Notice); }
		break;
	case EShelfLifeDeviceState::Notice:   // stops, eye snaps forward, the lamp flashes
		EyeYaw = FMath::FInterpTo(EyeYaw, 0.f, Dt, 8.f);
		if (StateAge > .7f) SetState(EShelfLifeDeviceState::Investigate);
		break;
	case EShelfLifeDeviceState::Investigate:
		EyeYaw = FMath::FInterpTo(EyeYaw, 0.f, Dt, 6.f);
		if (Spotted && StateAge > .3f && FVector::Dist(Spotted->GetActorLocation(), Target) > 150.f) GoTo(Spotted->GetActorLocation());
		if (bNewClue && Clue.Type == EShelfLifeStimulus::Decoy) { LastClueTime = Clue.Time; GoTo(Clue.Location); }
		if (Advance(Dt, ChaseSpeed) || StateAge > 9.f) SetState(EShelfLifeDeviceState::Search);
		break;
	case EShelfLifeDeviceState::Search:   // pauses and sweeps its eye around the spot
		EyeYaw = 150.f * FMath::Sin(StateAge * 2.f);
		if (Spotted && Highest > .4f) { GoTo(Spotted->GetActorLocation()); SetState(EShelfLifeDeviceState::Investigate); }
		else if (StateAge > 3.f) { SetState(EShelfLifeDeviceState::Reset); GoTo(bSentry ? Home : Patrol[PatrolIndex]); }
		break;
	case EShelfLifeDeviceState::Reset:
		EyeYaw = FMath::FInterpTo(EyeYaw, 0.f, Dt, 3.f);
		if (Advance(Dt, Speed) || StateAge > 12.f) { SetState(EShelfLifeDeviceState::Scanning); GoTo(bSentry ? Home : Patrol[PatrolIndex]); }
		if (bNewClue) { LastClueTime = Clue.Time; GoTo(Clue.Location); SetState(EShelfLifeDeviceState::Notice); }
		break;
	}

	Bob += Dt * (State == EShelfLifeDeviceState::Investigate ? 18.f : 10.f);
	Body->SetRelativeLocation(FVector(0, 0, 1.5f * FMath::Abs(FMath::Sin(Bob))));
	Eye->SetRelativeRotation(FRotator(0, -90.f + EyeYaw, 0));
	FLinearColor Tell = ShelfLifeColors::Mint;
	if (State == EShelfLifeDeviceState::Notice || State == EShelfLifeDeviceState::Search) Tell = ShelfLifeColors::Gold;
	if (State == EShelfLifeDeviceState::Investigate || Highest > .5f) Tell = ShelfLifeColors::Berry;
	Lamp->SetLightColor(Tell);
	if (LensGlow)
	{
		LensGlow->SetVectorParameterValue(TEXT("BaseColor"), Tell);
		LensGlow->SetScalarParameterValue(TEXT("EmissiveStrength"), 8.f);
	}
	// Periscope ray: a soft cone from the lens, clipped by whatever it hits.
	FHitResult RayHit;
	FCollisionQueryParams RayParams(SCENE_QUERY_STAT(PuckRay), false, this);
	for (ACharacter* Toy : W->GetToys()) RayParams.AddIgnoredActor(Toy);
	const FVector RayFrom = Cone->GetComponentLocation();
	const float Reach = GetWorld()->LineTraceSingleByChannel(RayHit, RayFrom, RayFrom + Cone->GetRightVector() * ViewDistance, ECC_Visibility, RayParams)
		? RayHit.Distance + 30.f : ViewDistance;
	Cone->UpdateCone(Reach, ViewHalfAngle, Tell, 2.5f + 4.f * Highest);
	ShelfLife::ShowAlert(Alert, State, this);
	W->ReportState(State, TEXT("SENSOR PUCK"));
}

#undef LOCTEXT_NAMESPACE
