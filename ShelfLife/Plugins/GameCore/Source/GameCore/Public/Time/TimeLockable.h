#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TimeLockable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTimeLockable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Marks an actor as a valid UTimeLockSubsystem target. (Actors tagged "TimeLockable" also qualify, for placed
 * props that have no code of their own.)
 */
class GAMECORE_API ITimeLockable
{
	GENERATED_BODY()

public:
	/** Lets a target refuse a lock in its current state. */
	virtual bool CanBeTimeLocked() const { return true; }
};
