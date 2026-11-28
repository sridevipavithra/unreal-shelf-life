#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RewindComponent.generated.h"

/**
 * Records its owner's transform and velocity for the last HistorySeconds and can play it back in reverse. Characters
 * have movement suspended while rewinding; simulated bodies pause physics and get their recorded velocity back.
 * Attached owners (being carried) neither record nor rewind. Override the On* hooks for feedback.
 */
UCLASS(ClassGroup = (GameCore), meta = (BlueprintSpawnableComponent))
class GAMECORE_API URewindComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URewindComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Seconds of history kept. */
	UPROPERTY(EditAnywhere, Category = "Rewind", meta = (ClampMin = "0.1"))
	float HistorySeconds = 6.f;

	/** Seconds between recorded samples. */
	UPROPERTY(EditAnywhere, Category = "Rewind", meta = (ClampMin = "0.01"))
	float SampleInterval = .04f;

	/** Plays back up to Seconds of history at Speed x real time. False if already rewinding or nothing is recorded. */
	bool BeginRewind(float Seconds, float Speed);

	bool IsRewinding() const { return bRewinding; }

	float GetRecordedSeconds() const { return Frames.Num() > 1 ? Frames.Last().Time - Frames[0].Time : 0.f; }

protected:
	virtual void OnRewindStarted() {}
	virtual void OnRewindFinished() {}
	/** Each playback frame, after the owner moved to Transform. */
	virtual void OnRewindStep(const FTransform& Transform, float DeltaTime) {}

private:
	struct FFrame
	{
		float Time = 0.f;
		FTransform Transform;
		FVector Velocity = FVector::ZeroVector;
	};

	void Record(float DeltaTime);
	void Finish();

	TArray<FFrame> Frames;
	float Clock = 0.f;
	float SampleAge = 0.f;
	/** Playback position on the history timeline, moving back toward EndTime. */
	float Cursor = 0.f;
	float EndTime = 0.f;
	float PlaySpeed = 2.f;
	bool bRewinding = false;
	bool bWasSimulating = false;
};
