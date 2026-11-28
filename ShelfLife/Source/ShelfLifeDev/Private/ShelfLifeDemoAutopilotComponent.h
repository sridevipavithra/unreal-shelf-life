#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeDemoAutopilotComponent.generated.h"

class ACameraActor;
class AShelfLifeCoopDirector;

/**
 * Demo autopilot (-ShelfLifeDemo): after the intro, drives Pip through the whole level the way a player would
 * (nav-mesh walking, a following camera, real button actions) and captures every rendered frame at a fixed
 * 30 fps to Saved/Demo/frames. ShelfLifeArt/Unreal/record_demo.ps1 turns them into the demo video.
 * Lives in the ShelfLifeDev module (never in Shipping); attached to the co-op director when its switch is on the
 * command line. Ticks after the director, through the director's private state (friend).
 */
UCLASS(ClassGroup = (ShelfLifeDev))
class UShelfLifeDemoAutopilotComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeDemoAutopilotComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void DemoNextStep();
	/** Walks Pip toward Goal along the nav mesh (camera follows like a player). True on arrival. */
	bool DemoWalk(const FVector& Goal, float Radius, float Dt);
	void TickDemo(float Dt);

	UPROPERTY(Transient)
	TObjectPtr<AShelfLifeCoopDirector> Director;

	int32 DemoStep = 0;
	float DemoClock = 0;
	float DemoStepClock = 0;
	float DemoRepath = 0;
	float DemoActClock = 0;
	float DemoBest = 1e9f;
	float DemoStall = 0;
	bool bDemoLockedSentry = false;
	bool bDemoClimbed = false;
	bool bDemoWasTraversing = false;
	TArray<FVector> DemoPath;
};
