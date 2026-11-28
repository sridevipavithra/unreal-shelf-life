#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "ScreenEffectsCameraModifier.generated.h"

/** Applies UScreenEffectsSubsystem's shake and FOV kicks to a player's camera. Add one per local player. */
UCLASS()
class GAMECORE_API UScreenEffectsCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
};
