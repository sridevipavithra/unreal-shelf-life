#include "Time/ShelfLifeRewindComponent.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "AnimationRuntime.h"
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
#include "FX/AfterimageActor.h"
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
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
#include "UObject/ConstructorHelpers.h"

void UShelfLifeRewindComponent::OnRewindStarted()
{
	const AActor* Owner = GetOwner();
	ARingPulseActor::Spawn(this, Owner->GetActorLocation() - FVector(0, 0, Owner->GetSimpleCollisionHalfHeight()), FVector::UpVector, 10, 110, .8f,
		ShelfLifeColors::Plum, 7, .06f, .15f);
	EchoAge = 0.f;
}

void UShelfLifeRewindComponent::OnRewindFinished()
{
	FShelfLifeFX::Sparkle(this, GetOwner()->GetActorLocation(), ShelfLifeColors::Gold, 20, 25);
}

void UShelfLifeRewindComponent::OnRewindStep(const FTransform& Transform, float DeltaTime)
{
	// Every 80 ms: a plum pose echo of the toy and a few gold "tape" motes.
	EchoAge += DeltaTime;
	if (EchoAge <= .08f)
	{
		return;
	}
	EchoAge = 0.f;
	if (ACharacter* Toy = Cast<ACharacter>(GetOwner()))
	{
		AAfterimageActor::Spawn(this, URetargetedVisualLibrary::GetVisual(Toy), ShelfLifeColors::Plum, .5f, 3.f);
	}
	FParticleBurstParams Tape;
	Tape.Count = 3;
	Tape.Speed = FVector2D(20, 80);
	Tape.Life = FVector2D(.3f, .5f);
	Tape.Size = FVector2D(3.f, 5.f);
	Tape.SpawnRadius = 25;
	Tape.Color = ShelfLifeColors::Gold;
	Tape.EndColor = ShelfLifeColors::Plum;
	AParticleBurstActor::Burst(this, Transform.GetLocation(), Tape);
}
