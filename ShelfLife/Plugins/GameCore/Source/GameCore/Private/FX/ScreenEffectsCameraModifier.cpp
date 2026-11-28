#include "FX/ScreenEffectsCameraModifier.h"

#include "Camera/PlayerCameraManager.h"
#include "FX/ScreenEffectsSubsystem.h"

bool UScreenEffectsCameraModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	Super::ModifyCamera(DeltaTime, InOutPOV);
	if (const UScreenEffectsSubsystem* Effects = UScreenEffectsSubsystem::Get(CameraOwner))
	{
		InOutPOV.Location += InOutPOV.Rotation.RotateVector(Effects->GetShakeOffset());
		InOutPOV.FOV = FMath::Clamp(InOutPOV.FOV + Effects->GetFOVOffset(), 30.f, 140.f);
	}
	return false;   // keep evaluating later modifiers
}
