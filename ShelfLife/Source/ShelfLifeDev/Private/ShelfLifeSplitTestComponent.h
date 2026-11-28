#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeSplitTestComponent.generated.h"

class ACameraActor;
class AShelfLifeCoopDirector;

/**
 * Split-screen test (-ShelfLifeSplitTest): joins player 2, turns player 1's view and captures both views to
 * Saved/Demo/split_*.png with camera diagnostics (this is how the temporal-AA split-screen bug was found).
 * Lives in the ShelfLifeDev module (never in Shipping); attached to the co-op director when its switch is on the
 * command line. Ticks after the director, through the director's private state (friend).
 */
UCLASS(ClassGroup = (ShelfLifeDev))
class UShelfLifeSplitTestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeSplitTestComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void TickSplitTest(float Dt);

	UPROPERTY(Transient)
	TObjectPtr<AShelfLifeCoopDirector> Director;

	float SplitTestClock = 0.f;
	int32 SplitTestShot = 0;
};
