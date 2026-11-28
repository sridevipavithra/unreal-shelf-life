#pragma once

#include "CoreMinimal.h"
#include "Time/RewindComponent.h"
#include "ShelfLifeRewindComponent.generated.h"

/** GameCore rewind with Shelf Life feedback: a plum ring on start, pose echoes and tape motes while it plays back. */
UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifeRewindComponent : public URewindComponent
{
	GENERATED_BODY()

protected:
	virtual void OnRewindStarted() override;
	virtual void OnRewindFinished() override;
	virtual void OnRewindStep(const FTransform& Transform, float DeltaTime) override;

private:
	float EchoAge = 0.f;
};
