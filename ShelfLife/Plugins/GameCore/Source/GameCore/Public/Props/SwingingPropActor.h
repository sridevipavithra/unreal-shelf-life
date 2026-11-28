#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Time/TimeLockable.h"
#include "SwingingPropActor.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESwingAxis : uint8
{
	Roll,
	Pitch,
	Yaw
};

/**
 * A mesh that swings back and forth around the actor's origin: a clock pendulum, a sign in the wind, a scanning
 * camera that pauses at each end. The mesh's own origin must be its pivot. Previews live in the editor viewport.
 * Time-lockable: a frozen pendulum stops mid-swing.
 */
UCLASS(Blueprintable, ClassGroup = (GameCore))
class GAMECORE_API ASwingingPropActor : public AActor, public ITimeLockable
{
	GENERATED_BODY()

public:
	ASwingingPropActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return bPreviewInEditor; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Swing")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Swing")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing")
	ESwingAxis Axis = ESwingAxis::Roll;

	/** Half the total swing, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing", meta = (ClampMin = "0"))
	float AmplitudeDegrees = 12.f;

	/** Time for one full back-and-forth cycle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing", meta = (ClampMin = "0.05"))
	float PeriodSeconds = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing")
	float PhaseSeconds = 0.f;

	/** 0 = smooth pendulum. Higher values hold at each end (a camera pausing at the end of its scan). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing", meta = (ClampMin = "0", ClampMax = "0.9"))
	float EndHoldFraction = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swing")
	bool bSwinging = true;

	UPROPERTY(EditAnywhere, Category = "Swing")
	bool bPreviewInEditor = true;

	/** Stop or resume the swing (e.g. a brake holds the pendulum). */
	UFUNCTION(BlueprintCallable, Category = "Swing")
	void SetSwinging(bool bEnable) { bSwinging = bEnable; }

	/** Current angle in degrees (gameplay checks such as "the pendulum blocks the lens"). */
	UFUNCTION(BlueprintPure, Category = "Swing")
	float GetCurrentAngle() const { return CurrentAngle; }

private:
	float Elapsed = 0.f;
	float CurrentAngle = 0.f;
};
