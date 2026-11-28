#include "Time/RewindComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

URewindComponent::URewindComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

bool URewindComponent::BeginRewind(float Seconds, float Speed)
{
	AActor* Owner = GetOwner();
	if (bRewinding || Frames.Num() < 2 || Owner->GetAttachParentActor())
	{
		return false;
	}
	bRewinding = true;
	Cursor = Frames.Last().Time;
	EndTime = FMath::Max(Frames[0].Time, Cursor - Seconds);
	PlaySpeed = Speed;
	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->DisableMovement();
	}
	else if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
	{
		bWasSimulating = Body->IsSimulatingPhysics();
		if (bWasSimulating)
		{
			Body->SetSimulatePhysics(false);
		}
	}
	OnRewindStarted();
	return true;
}

void URewindComponent::Finish()
{
	bRewinding = false;
	AActor* Owner = GetOwner();
	Frames.RemoveAll([this](const FFrame& Frame) { return Frame.Time > Cursor; });   // the rewound future is gone
	Clock = Cursor;
	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (!Owner->GetAttachParentActor())
		{
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		}
	}
	else if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
	{
		if (bWasSimulating)
		{
			Body->SetSimulatePhysics(true);
			Body->SetPhysicsLinearVelocity(Frames.Num() ? Frames.Last().Velocity : FVector::ZeroVector);
		}
	}
	OnRewindFinished();
}

void URewindComponent::Record(float DeltaTime)
{
	const AActor* Owner = GetOwner();
	if (Owner->GetAttachParentActor())
	{
		return;   // carried: it just rides along
	}
	Clock += DeltaTime;
	SampleAge += DeltaTime;
	if (SampleAge < SampleInterval)
	{
		return;
	}
	SampleAge = 0.f;
	FFrame Frame;
	Frame.Time = Clock;
	Frame.Transform = Owner->GetActorTransform();
	Frame.Velocity = Owner->GetVelocity();
	Frames.Add(Frame);
	while (Frames.Num() > 2 && Frames[0].Time < Clock - HistorySeconds)
	{
		Frames.RemoveAt(0);
	}
}

void URewindComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bRewinding)
	{
		Record(DeltaTime);
		return;
	}
	AActor* Owner = GetOwner();
	Cursor = FMath::Max(EndTime, Cursor - DeltaTime * PlaySpeed);
	int32 Index = 0;
	while (Index + 1 < Frames.Num() && Frames[Index + 1].Time < Cursor)
	{
		++Index;
	}
	const FFrame& From = Frames[Index];
	const FFrame& To = Frames[FMath::Min(Index + 1, Frames.Num() - 1)];
	const float Alpha = FMath::Clamp((Cursor - From.Time) / FMath::Max(.0001f, To.Time - From.Time), 0.f, 1.f);
	FTransform Transform;
	Transform.Blend(From.Transform, To.Transform, Alpha);
	Transform.SetScale3D(Owner->GetActorScale3D());   // scale is not part of the history
	Owner->SetActorTransform(Transform, false, nullptr, ETeleportType::TeleportPhysics);
	OnRewindStep(Transform, DeltaTime);
	if (Cursor <= EndTime + .001f)
	{
		Finish();
	}
}
