#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ShelfLifeInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/** Every discrete input the co-op session reacts to. P2* are player 2's keys on a shared keyboard. */
UENUM()
enum class EShelfLifeAction : uint8
{
	Interact, TimeLock, Rewind, Decoy, Ability, Dodge, Swap, Join, Help,
	P2Interact, P2Brace, P2Lock, P2Rewind, Carry, Chain, Release, Jump
};

/**
 * Shelf Life's Enhanced Input setup, built in code so there are no input assets to keep in sync with gameplay.
 *  - SharedContext: buttons both toys use (keyboard + gamepad).
 *  - TockContext: Tock's own movement and look, added while a player controls Tock.
 *  - SharedKeyboardP2: player 2 on player 1's keyboard (IJKL move, arrows look, U / O / Y / N actions).
 * Pip's movement comes from the Game Animation Sample's own mapping context.
 */
UCLASS()
class SHELFLIFE_API UShelfLifeInputConfig : public UObject
{
	GENERATED_BODY()

public:
	/** Creates every action and mapping context (call once). */
	void Build();

	UPROPERTY()
	TObjectPtr<UInputMappingContext> SharedContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> TockContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> SharedKeyboardP2;

	/** One boolean action per EShelfLifeAction. */
	UPROPERTY()
	TMap<EShelfLifeAction, TObjectPtr<UInputAction>> Actions;

	UPROPERTY()
	TObjectPtr<UInputAction> TockMove;

	UPROPERTY()
	TObjectPtr<UInputAction> TockLookMouse;

	UPROPERTY()
	TObjectPtr<UInputAction> TockLookStick;

	UPROPERTY()
	TObjectPtr<UInputAction> P2Move;

	UPROPERTY()
	TObjectPtr<UInputAction> P2Look;
};
