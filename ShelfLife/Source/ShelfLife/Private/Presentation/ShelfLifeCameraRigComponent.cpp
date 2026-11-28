#include "Presentation/ShelfLifeCameraRigComponent.h"

#include "Animation/RetargetedVisualLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Watchwork/ShelfLifeWatchwork.h"

namespace ShelfLife::CameraRig::Private
{
	constexpr float FieldOfView = 75.f;

	ACameraActor* SpawnViewCamera(UWorld* World, const FVector& Location)
	{
		ACameraActor* Camera = World->SpawnActor<ACameraActor>(Location, FRotator::ZeroRotator);
		Camera->GetCameraComponent()->SetFieldOfView(FieldOfView);
		Camera->GetCameraComponent()->bConstrainAspectRatio = false;
		return Camera;
	}

	/** Smooth positional jitter for the detection shake (Perlin noise, not random pops). */
	FVector ShakeJitter(float Clock, float Amount)
	{
		return FVector(FMath::PerlinNoise1D(Clock * 9.f), FMath::PerlinNoise1D(Clock * 9.f + 31.f), FMath::PerlinNoise1D(Clock * 9.f + 67.f)) * 7.f * Amount;
	}
}

UShelfLifeCameraRigComponent::UShelfLifeCameraRigComponent()
{
	PrimaryComponentTick.bCanEverTick = false;   // driven by the director, after both toys moved this frame
}

void UShelfLifeCameraRigComponent::SetupPipCamera(ACharacter* Pip, APlayerController* PC)
{
	using namespace ShelfLife::CameraRig::Private;
	// The sample character's own cameras would fight ours: switch them off.
	TArray<UActorComponent*> Components;
	Pip->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (Component->IsA<UCameraComponent>() || Component->GetClass()->GetName().Contains(TEXT("GameplayCamera")))
		{
			Component->Deactivate();
		}
	}
	PipCamera = SpawnViewCamera(GetWorld(), Pip->GetActorLocation());

	// A regular spring arm does the follow (collision probe, lag); the camera actor sits on its end.
	PipBoom = NewObject<USpringArmComponent>(Pip, TEXT("ShelfLifeBoom"));
	PipBoom->RegisterComponent();
	PipBoom->AttachToComponent(Pip->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	PipBoom->SetRelativeLocation(FVector::ZeroVector);
	PipBoom->bUsePawnControlRotation = false;   // rotated in gravity space by UpdatePipCamera
	PipBoom->bDoCollisionTest = true;
	PipBoom->ProbeSize = 12.f;
	PipBoom->ProbeChannel = ECC_Camera;
	PipBoom->bEnableCameraLag = true;
	PipBoom->CameraLagSpeed = 12.f;
	PipBoom->bEnableCameraRotationLag = false;
	PipBoom->TargetArmLength = PipCameraDistance;
	PipBoom->PrimaryComponentTick.TickGroup = TG_PostPhysics;   // after Pip's movement this frame
	PipBoom->AddTickPrerequisiteComponent(Pip->GetCharacterMovement());
	bSnap = true;
	PC->SetControlRotation(FRotator(-8.f, Pip->GetActorRotation().Yaw, 0.f));
}

void UShelfLifeCameraRigComponent::UpdatePipCamera(APlayerController* PC, ACharacter* Pip, const AShelfLifeTockCharacter* Tock, float DeltaTime)
{
	using namespace ShelfLife::CameraRig::Private;
	if (!PipCamera || !PipBoom || !Pip)
	{
		return;
	}
	if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
	{
		CameraManager->ViewPitchMin = MinPitch;
		CameraManager->ViewPitchMax = MaxPitch;
	}
	// Carrying Tock: the arm is longer and the pivot sits above his head.
	const bool bRiding = Tock && Tock->IsCarried();
	CarryBlend = FMath::FInterpTo(CarryBlend, bRiding ? 1.f : 0.f, DeltaTime, 3.f);
	const float HalfHeight = Pip->GetSimpleCollisionHalfHeight();

	// Gravity space: on the purple wall the whole view turns so the wall is the floor - Pip stays upright on screen
	// and W walks away from the camera, up the wall. On the floor the frame is identity (a plain spring arm).
	const FVector Up = -Pip->GetCharacterMovement()->GetGravityDirection();
	const FQuat Frame = FQuat::FindBetweenNormals(FVector::UpVector, Up);
	GravityFrame = bSnap ? Frame : FQuat::Slerp(GravityFrame, Frame, FMath::Min(1.f, DeltaTime * 5.f));
	const FRotator Control = PC->GetControlRotation();
	PipBoom->SetWorldRotation(GravityFrame * FRotator(FMath::ClampAngle(Control.Pitch, MinPitch, MaxPitch), Control.Yaw, 0.f).Quaternion());
	PipBoom->TargetArmLength = PipCameraDistance + 60.f * CarryBlend;
	PipBoom->TargetOffset = Up * (HalfHeight * .9f + 35.f * CarryBlend);
	PipBoom->SocketOffset = FVector(0.f, PipShoulderOffset * (1.f - .5f * CarryBlend), 0.f);
	if (bSnap)
	{
		PipBoom->bEnableCameraLag = false;
	}
	PipBoom->UpdateComponentToWorld();
	const FVector BoomEnd = PipBoom->GetSocketLocation(USpringArmComponent::SocketName);
	const FRotator BoomRotation = PipBoom->GetSocketRotation(USpringArmComponent::SocketName);
	PipCamera->SetActorLocationAndRotation(BoomEnd + ShakeJitter(ShakeClock, ShakePip),
		BoomRotation + FRotator(0.f, 0.f, FMath::PerlinNoise1D(ShakeClock * 7.f + 13.f) * 3.f * ShakePip));
	if (bSnap)
	{
		PipBoom->bEnableCameraLag = true;
		bSnap = false;
	}

	// Never hide Tock: mesh visibility is shared by both split-screen views, so hiding him for Pip's lens made him
	// vanish from player 2's own screen too.
	if (Tock && !Tock->GetMesh()->IsVisible())
	{
		Tock->GetMesh()->SetVisibility(true, false);
	}
	// Pip is only ever hidden when the lens is literally inside him.
	if (USkeletalMeshComponent* Visual = URetargetedVisualLibrary::GetVisual(Pip))
	{
		const FVector Pivot = Pip->GetActorLocation() + FVector(0.f, 0.f, HalfHeight);
		const bool bHide = FVector::Dist(BoomEnd, Pivot) < 30.f;
		if (Visual->IsVisible() == bHide)
		{
			Visual->SetVisibility(!bHide, false);
		}
	}
	if (PC->GetViewTarget() != PipCamera)
	{
		PC->SetViewTarget(PipCamera);
	}
}

void UShelfLifeCameraRigComponent::UpdateTockCamera(APlayerController* PC, AShelfLifeTockCharacter* Tock)
{
	using namespace ShelfLife::CameraRig::Private;
	if (!Tock || !Tock->CameraArm)
	{
		return;
	}
	if (APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
	{
		CameraManager->ViewPitchMin = MinPitch;
		CameraManager->ViewPitchMax = Tock->IsCarried() ? MaxPitch + 2.f : MaxPitch;
	}
	if (!TockCamera)
	{
		TockCamera = SpawnViewCamera(GetWorld(), Tock->GetActorLocation());
	}
	Tock->CameraArm->UpdateComponentToWorld();   // this frame's arm (else the camera trails a frame and stutters)
	// The camera holds still during a cap jump.
	TockCamera->SetActorLocationAndRotation(Tock->CameraArm->GetSocketLocation(USpringArmComponent::SocketName) - FVector(0.f, 0.f, Tock->GetCapJumpOffset()),
		Tock->CameraArm->GetSocketRotation(USpringArmComponent::SocketName));
	if (PC->GetViewTarget() != TockCamera)
	{
		PC->SetViewTarget(TockCamera);
	}
}

bool UShelfLifeCameraRigComponent::UpdateShake(const UShelfLifeWatchwork* Watchwork, const ACharacter* Pip, AShelfLifeTockCharacter* Tock, float DeltaTime)
{
	if (!Watchwork)
	{
		return false;
	}
	ShakeClock += DeltaTime;
	auto Wanted = [Watchwork](const ACharacter* Toy) { return Toy && Watchwork->GetWatcher(Toy) ? .15f + .55f * Watchwork->GetSuspicion(Toy) : 0.f; };
	const bool bTockCarried = Tock && Watchwork->IsCarried(Tock);
	const float PipWant = Wanted(Pip);
	const float TockWant = bTockCarried ? PipWant : Wanted(Tock);
	ShakePip = FMath::FInterpTo(ShakePip, PipWant, DeltaTime, PipWant > ShakePip ? 6.f : 3.f);
	ShakeTock = FMath::FInterpTo(ShakeTock, TockWant, DeltaTime, TockWant > ShakeTock ? 6.f : 3.f);
	bool bCaught = false;
	if (Watchwork->Catches != LastCatches)
	{
		LastCatches = Watchwork->Catches;
		Jolt();
		bCaught = true;
	}
	if (Tock && Tock->Camera)
	{
		Tock->Camera->SetRelativeRotation(FRotator(FMath::PerlinNoise1D(ShakeClock * 9.f) * 2.f, FMath::PerlinNoise1D(ShakeClock * 9.f + 40.f) * 2.f,
			FMath::PerlinNoise1D(ShakeClock * 7.f + 13.f) * 3.f) * ShakeTock);
	}
	return bCaught;
}
