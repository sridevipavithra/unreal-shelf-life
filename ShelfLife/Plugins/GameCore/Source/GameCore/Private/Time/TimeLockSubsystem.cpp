#include "Time/TimeLockSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Time/TimeLockable.h"

namespace UE::GameCore::Private
{
	/** Not exactly zero: a zero dilation can divide by zero in movement code. */
	constexpr float FrozenTimeDilation = .0001f;
	const FName TimeLockableTag(TEXT("TimeLockable"));
}

bool UTimeLockSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void UTimeLockSubsystem::GetVisualBounds(const AActor* Actor, FVector& OutOrigin, FVector& OutExtent)
{
	Actor->GetActorBounds(true, OutOrigin, OutExtent);
	if (OutExtent.IsNearlyZero())
	{
		Actor->GetActorBounds(false, OutOrigin, OutExtent);
	}
}

void UTimeLockSubsystem::GatherLockCandidates(TArray<AActor*>& OutCandidates) const
{
	using namespace UE::GameCore::Private;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const ITimeLockable* Lockable = Cast<ITimeLockable>(*It);
		if ((Lockable && Lockable->CanBeTimeLocked()) || It->ActorHasTag(TimeLockableTag))
		{
			OutCandidates.AddUnique(*It);
		}
	}
}

AActor* UTimeLockSubsystem::FindLockTarget(const FVector& ViewLocation, const FVector& ViewDirection, const AActor* Instigator) const
{
	TArray<AActor*> Candidates;
	GatherLockCandidates(Candidates);

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AActor* Candidate : Candidates)
	{
		if (!Candidate || Candidate == Instigator)
		{
			continue;
		}
		FVector Origin, Extent;
		GetVisualBounds(Candidate, Origin, Extent);
		const FVector ToTarget = Origin - ViewLocation;
		const float Distance = ToTarget.Size();
		if (Distance > MaxLockDistance)
		{
			continue;
		}
		const float Cosine = FVector::DotProduct(ToTarget / FMath::Max(Distance, 1.f), ViewDirection);
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cosine, -1.f, 1.f)));
		// Big or close targets are easier to hit: widen the cone by their angular radius.
		const float Allowed = LockConeDegrees + FMath::RadiansToDegrees(FMath::Atan2(Extent.Size(), Distance));
		if (Angle > Allowed)
		{
			continue;
		}
		const float Score = Angle + Distance * .002f;   // 1 degree off-centre ~ 5 m further away
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

bool UTimeLockSubsystem::LockActor(AActor* Target)
{
	using namespace UE::GameCore::Private;
	if (!Target)
	{
		return false;
	}
	if (Locked.IsValid())
	{
		ReleaseLock();
	}
	Locked = Target;
	LockLeft = LockDuration;
	OriginalDilation = Target->CustomTimeDilation;
	Target->CustomTimeDilation = FrozenTimeDilation;
	bLockedPhysics = false;
	if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Target->GetRootComponent()); Body && Body->IsSimulatingPhysics())
	{
		bLockedPhysics = true;
		SavedLinearVelocity = Body->GetPhysicsLinearVelocity();
		SavedAngularVelocity = Body->GetPhysicsAngularVelocityInDegrees();
		Body->SetSimulatePhysics(false);
	}
	OnLockStarted(Target);
	return true;
}

void UTimeLockSubsystem::ReleaseLock()
{
	AActor* Target = Locked.Get();
	if (Target)
	{
		Target->CustomTimeDilation = OriginalDilation;
		if (bLockedPhysics)
		{
			if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Target->GetRootComponent()))
			{
				Body->SetSimulatePhysics(true);
				Body->SetPhysicsLinearVelocity(SavedLinearVelocity);
				Body->SetPhysicsAngularVelocityInDegrees(SavedAngularVelocity);
			}
		}
	}
	LockGlow.Remove();
	Locked.Reset();
	LockLeft = 0.f;
	bLockedPhysics = false;
	if (Target)
	{
		OnLockReleased(Target);
	}
}

void UTimeLockSubsystem::Tick(float DeltaTime)
{
	if (!Locked.IsValid())
	{
		if (LockLeft > 0.f)
		{
			ReleaseLock();   // the target was destroyed while frozen
		}
		return;
	}
	LockLeft -= DeltaTime;
	OnLockTick(Locked.Get(), 1.f - LockLeft / FMath::Max(LockDuration, UE_SMALL_NUMBER), DeltaTime);
	if (LockLeft <= 0.f)
	{
		ReleaseLock();
	}
}
