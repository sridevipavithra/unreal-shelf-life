#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeCameraRigComponent.generated.h"

class ACameraActor;
class ACharacter;
class AShelfLifeTockCharacter;
class APlayerController;
class USpringArmComponent;
class UShelfLifeWatchwork;

/**
 * Third-person cameras for both toys, plus the detection shake that replaces alert text.
 *  - Pip: a camera actor on the end of a spring arm attached to Pip (the Game Animation Sample's own camera rig is
 *    tuned for a full-size mannequin and keeps re-enabling itself, so we view through our own actor). The arm turns
 *    with gravity on the purple wall, lengthens and lifts while Tock rides, and pulls in when Pip is close to a wall.
 *  - Tock: a camera actor that follows the end of Tock's own spring arm (player 2's view).
 *  - Shake: grows while a guard watches a toy, jolts on a catch.
 */
UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifeCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeCameraRigComponent();

	/** Builds Pip's spring arm and camera actor and points the player's view down the aisle. */
	void SetupPipCamera(ACharacter* Pip, APlayerController* PC);

	/** Per frame while a player controls Pip. */
	void UpdatePipCamera(APlayerController* PC, ACharacter* Pip, const AShelfLifeTockCharacter* Tock, float DeltaTime);

	/** Per frame while a player controls Tock (outside cinematics). */
	void UpdateTockCamera(APlayerController* PC, AShelfLifeTockCharacter* Tock);

	/** Eases the detection shake toward what the guards see. True on the frame a new catch happened. */
	bool UpdateShake(const UShelfLifeWatchwork* Watchwork, const ACharacter* Pip, AShelfLifeTockCharacter* Tock, float DeltaTime);

	/** A sharp shake on both views (caught). */
	void Jolt() { ShakePip = ShakeTock = 1.4f; }

	/** Jump to the wanted framing next update instead of easing (after a cutscene or a teleport). */
	void SnapNextUpdate() { bSnap = true; }

	ACameraActor* GetPipCamera() const { return PipCamera; }
	ACameraActor* GetTockCamera() const { return TockCamera; }

	/** Arm length behind Pip (cm). */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "50"))
	float PipCameraDistance = 210.f;

	/** Over-the-shoulder offset (cm, to the right) so Pip sits slightly left of centre. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float PipShoulderOffset = 24.f;

	/** Pitch limits for both toys' views: no looking straight up or down (the arm would fold into the floor). */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinPitch = -40.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxPitch = 10.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> PipCamera;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> TockCamera;

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> PipBoom;

	bool bSnap = false;
	/** 0 -> 1 while Tock rides on Pip (longer, higher arm). */
	float CarryBlend = 0.f;
	/** Camera frame turned so the wall Pip walks on reads as the floor. */
	FQuat GravityFrame = FQuat::Identity;
	float ShakePip = 0.f;
	float ShakeTock = 0.f;
	float ShakeClock = 0.f;
	int32 LastCatches = 0;
};
