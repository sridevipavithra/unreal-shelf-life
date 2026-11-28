#pragma once

#include "CoreMinimal.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

class AActor;
class ACharacter;
class UAlertBubbleComponent;

/** Stealth helpers shared by the toys and the Watchwork devices. */
namespace ShelfLife
{
	/** Is this toy's player holding sneak (keyboard Space or Shift, gamepad B)? Carried toys count as quiet. */
	SHELFLIFE_API bool IsSneaking(const ACharacter* Toy);

	/** Alert bubble icon for a device state ("" = no bubble). */
	SHELFLIFE_API FString GetAlertIcon(EShelfLifeDeviceState State, const AActor* Device);

	/** Shows a device's state in its alert bubble: icon by state, tinted by meaning (alarm berry, curious gold, frozen mint). */
	SHELFLIFE_API void ShowAlert(UAlertBubbleComponent* Bubble, EShelfLifeDeviceState State, const AActor* Device);
}
