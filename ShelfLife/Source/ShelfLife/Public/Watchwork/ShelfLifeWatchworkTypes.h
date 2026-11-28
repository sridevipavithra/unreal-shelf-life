#pragma once

#include "CoreMinimal.h"
#include "ShelfLifeWatchworkTypes.generated.h"

UENUM(BlueprintType)
enum class EShelfLifeStimulus : uint8 { Sight, Sound, Vibration, Decoy, Alarm };

UENUM(BlueprintType)
enum class EShelfLifeDeviceState : uint8 { Dormant, Scanning, Notice, Investigate, Search, Reset };

USTRUCT(BlueprintType)
struct FShelfLifeClue
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category = "Watchwork") EShelfLifeStimulus Type = EShelfLifeStimulus::Sound;
	UPROPERTY(BlueprintReadOnly, Category = "Watchwork") FVector Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Watchwork") float Time = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Watchwork") float Confidence = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Watchwork") FString Source;
};

struct FShelfLifeMessage
{
	FText Text;
	FLinearColor Color;
	float Expires = 0;
	float Start = 0;
};

/** One line of Pip / Tock banter (the narrative FTUE). */
struct FShelfLifeLine
{
	FString Speaker;
	FText Text;
	float Duration = 4.f;
	/** LOCTEXT key of the line; the voice-over asset is /Game/Audio/VO/VO_<Key>_<Speaker>. */
	FString Key;
	/** Set once the director has started this line's voice-over (and synced Duration to it). */
	bool bStarted = false;
	/** When it was queued: a line that waited too long is dropped (it would describe something already past). */
	double QueuedAt = 0;
};
