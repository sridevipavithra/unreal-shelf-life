#include "Puzzle/ShelfLifeShutterHandle.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Puzzle/ShelfLifeShutter.h"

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
#include "Watchwork/ShelfLifeWatchwork.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeShutterHandle::AShelfLifeShutterHandle()
{
	bTockCanUse = true;
	bChainTarget = false;  // Tock pulls it by hand (X) - as a chain target his X was ignored unless he stood right on it
	UseRange = 200.f;
}

bool AShelfLifeShutterHandle::CanInteract(const ACharacter* User, bool bByChain) const
{
	// Only once the key is in (playtest: pulls before that sprang back silently - no prompt is clearer).
	return !IsPulled() && Shutter && Shutter->IsKeyIn() && !Shutter->IsOpen() && Super::CanInteract(User, bByChain);
}

FText AShelfLifeShutterHandle::GetPrompt(const ACharacter* User, bool bByChain) const
{
	return bByChain ? LOCTEXT("ChainHandle", "Chain: yank this handle") : LOCTEXT("PullHandle", "Pull the shutter handle");
}

void AShelfLifeShutterHandle::Interact(ACharacter* User, bool bByChain)
{
	if (IsPulled() || (Shutter && Shutter->IsOpen())) return;
	PulledFor = 0;
	FShelfLifeFX::Click(this, GetFocusLocation(), GetActorRightVector(), ShelfLifeColors::Brass);
	USoundLibrary::PlayAt(this, TEXT("SFX_Chain_Pull"), GetFocusLocation(), .5f, 1.25f);
	if (Shutter) Shutter->HandlePulled();
}

void AShelfLifeShutterHandle::Tick(float Dt)
{
	Super::Tick(Dt);
	if (PulledFor >= 0 && !(Shutter && Shutter->IsOpen()))
	{
		PulledFor += Dt;
		if (Shutter && PulledFor > Shutter->GetWindow())
		{
			PulledFor = -1;
			if (UShelfLifeWatchwork* W = Watchwork()) W->Message(LOCTEXT("SpringBack", "The handle springs back - pull both handles together!"), ShelfLifeColors::Cream, 3.f);
		}
	}
	Angle = FMath::FInterpTo(Angle, IsPulled() || (Shutter && Shutter->IsOpen()) ? -55.f : 0.f, Dt, 8.f);
	Mesh->SetRelativeRotation(FRotator(0, 0, Angle));
}

#undef LOCTEXT_NAMESPACE
