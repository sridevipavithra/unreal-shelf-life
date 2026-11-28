#include "Props/SwingingPropActor.h"

#include "Components/StaticMeshComponent.h"

ASwingingPropActor::ASwingingPropActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetMobility(EComponentMobility::Movable);
	RootComponent = Pivot;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Pivot);
	Mesh->SetMobility(EComponentMobility::Movable);
}

void ASwingingPropActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bSwinging || !Mesh)
	{
		return;
	}

	Elapsed += DeltaSeconds;
	const float Cycle = FMath::Fmod(Elapsed + PhaseSeconds, PeriodSeconds) / PeriodSeconds;
	float Swing = FMath::Sin(Cycle * 2.f * PI);
	if (EndHoldFraction > 0.f)
	{
		// Stretch the sine and clamp it: the swing reaches the end sooner and holds there.
		Swing = FMath::Clamp(Swing / (1.f - EndHoldFraction), -1.f, 1.f);
	}
	CurrentAngle = AmplitudeDegrees * Swing;

	FRotator Rotation = FRotator::ZeroRotator;
	switch (Axis)
	{
	case ESwingAxis::Roll:  Rotation.Roll = CurrentAngle; break;
	case ESwingAxis::Pitch: Rotation.Pitch = CurrentAngle; break;
	case ESwingAxis::Yaw:   Rotation.Yaw = CurrentAngle; break;
	}
	Mesh->SetRelativeRotation(Rotation);
}
