#include "Time/ShelfLifeTimePowers.h"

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
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsSubsystem.h"
#include "FX/ShelfLifeFX.h"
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
#include "Time/ShelfLifeRewindComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

UShelfLifeTimePowers::UShelfLifeTimePowers()
{
	LockDuration = 12.f;
}

UShelfLifeTimePowers* UShelfLifeTimePowers::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UShelfLifeTimePowers>() : nullptr;
}

void UShelfLifeTimePowers::GatherLockCandidates(TArray<AActor*>& OutCandidates) const
{
	// Watchwork devices first (they register themselves), then GameCore's lockables (pendulum, tagged props).
	if (const UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this))
	{
		for (const TWeakObjectPtr<AActor>& Device : W->Devices)
		{
			if (Device.IsValid())
			{
				OutCandidates.AddUnique(Device.Get());
			}
		}
	}
	Super::GatherLockCandidates(OutCandidates);
}

bool UShelfLifeTimePowers::TryTimeLock(const FVector& ViewLocation, const FVector& ViewDirection, AActor* Instigator)
{
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (W && !W->bTimeLockUnlocked && !W->bFreeCarry)
	{
		W->Message(LOCTEXT("NoGlass", "Tock needs the hourglass for that - it's past the tremor mat."), ShelfLifeColors::Cream, 2.5f);
		return false;
	}
	if (GetLocked())
	{
		ReleaseLock();
		return true;
	}
	AActor* Target = FindLockTarget(ViewLocation, ViewDirection, Instigator);
	if (!Target)
	{
		if (W)
		{
			W->Message(LOCTEXT("NoLock", "Time Lock: look at a Watchwork device or the pendulum."), ShelfLifeColors::Cream, 2.f);
		}
		return false;
	}
	if (!W)
	{
		return false;   // (playtest: no meter cost - with messages off, an empty meter failed silently)
	}
	return LockActor(Target);
}

void UShelfLifeTimePowers::OnLockStarted(AActor* Target)
{
	LockGlow.Apply(Target, ShelfLifeColors::Gold, .5f, this);
	USoundLibrary::PlayAt(this, TEXT("SFX_TimeLock"), Target->GetActorLocation(), .8f);
	FVector Origin, Extent;
	GetVisualBounds(Target, Origin, Extent);
	const float Radius = FMath::Clamp(Extent.Size() * 1.2f, 110.f, 400.f);
	// (playtest: the big held ring was too much - the small timer over the target shows the freeze)
	FShelfLifeFX::Sparkle(this, Origin, ShelfLifeColors::Gold, 30, Radius * .5f);
	if (UScreenEffectsSubsystem* Effects = UScreenEffectsSubsystem::Get(this))
	{
		Effects->Flash(ShelfLifeColors::Gold, .12f);
	}
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this))
	{
		W->Message(FText::Format(LOCTEXT("Locked", "Time Lock! {0} is frozen for {1}s - it still remembers what it saw."),
			FText::FromString(Target->GetActorNameOrLabel()), FText::AsNumber(FMath::RoundToInt(LockDuration))), ShelfLifeColors::Gold);
	}
	SparkleIn = 0.f;
}

void UShelfLifeTimePowers::OnLockReleased(AActor* Target)
{
	FVector Origin, Extent;
	Target->GetActorBounds(true, Origin, Extent);
	ARingPulseActor::Spawn(this, Origin, FVector::UpVector, 20, FMath::Clamp(Extent.Size() * 1.5f, 80.f, 500.f), .45f, ShelfLifeColors::Brass, 8, .05f, .05f);
	FShelfLifeFX::Sparkle(this, Origin, ShelfLifeColors::Brass, 16, 40);
}

void UShelfLifeTimePowers::OnLockTick(AActor* Target, float Progress, float DeltaTime)
{
	if (UScreenEffectsSubsystem* Effects = UScreenEffectsSubsystem::Get(this))
	{
		Effects->RequestTimeLock(.6f);
	}
	SparkleIn -= DeltaTime;
	if (SparkleIn <= 0.f)
	{
		SparkleIn = LockDuration / 12.f;
		FVector Origin, Extent;
		Target->GetActorBounds(true, Origin, Extent);
		FShelfLifeFX::Sparkle(this, Origin + FMath::VRand() * Extent.Size() * .5f, ShelfLifeColors::Gold, 4, 5);
	}
}

bool UShelfLifeTimePowers::TryRewind(AActor* Instigator)
{
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W || IsRewinding())
	{
		return false;
	}
	if (!W->SpendMeter(RewindCost))
	{
		W->Message(LOCTEXT("NoMeterRewind", "Not enough time left in the meter to rewind."), ShelfLifeColors::Cream, 2.5f);
		return false;
	}
	int32 Started = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (UShelfLifeRewindComponent* Rewind = It->FindComponentByClass<UShelfLifeRewindComponent>())
		{
			const FVector Origin = It->GetActorLocation();
			if (Rewind->BeginRewind(RewindSeconds, 2.f))
			{
				++Started;
				// Time echo (Docs/04): the Watchwork keeps its memory and logs a faint echo at the origin.
				W->ReportStimulus(EShelfLifeStimulus::Sound, Origin, .2f, TEXT("time echo"));
			}
		}
	}
	if (Started == 0)
	{
		W->TimeMeter += RewindCost;   // refund: nothing had history to rewind
		return false;
	}
	RewindLeft = RewindSeconds / 2.f + .1f;
	if (UScreenEffectsSubsystem* Effects = UScreenEffectsSubsystem::Get(this))
	{
		Effects->Flash(ShelfLifeColors::Plum, .15f);
	}
	W->Message(LOCTEXT("Rewind", "Rewind! Toys and props roll back - the Watchwork still remembers."), ShelfLifeColors::Plum, 3.f);
	return true;
}

void UShelfLifeTimePowers::Tick(float DeltaTime)
{
	if (RewindLeft > 0.f)
	{
		RewindLeft -= DeltaTime;
		if (UScreenEffectsSubsystem* Effects = UScreenEffectsSubsystem::Get(this))
		{
			Effects->RequestRewind(1.f);
		}
	}
	Super::Tick(DeltaTime);
}

#undef LOCTEXT_NAMESPACE
