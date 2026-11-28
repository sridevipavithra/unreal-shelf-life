#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeInteractorComponent.generated.h"

class AShelfLifeInteractable;

UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifeInteractorComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UShelfLifeInteractorComponent();
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Tock's chain reaches marked anchors this far away (in view, line of sight). */
	UPROPERTY(EditAnywhere, Category = "Interact") bool bUsesChain = false;
	UPROPERTY(EditAnywhere, Category = "Interact") float ChainRange = 200.f;   // playtest: 2 m - Tock has to get close (challenge)

	FText GetPrompt() const;
	void Interact();
	AShelfLifeInteractable* GetFocus() const { return Focus.Get(); }
	/** The current focus is reached with the chain (or is being held by it). */
	bool IsFocusByChain() const { return bFocusByChain && Focus.IsValid(); }
	AShelfLifeInteractable* GetHeld() const { return Held.Get(); }
	void ReleaseHeld();

private:
	TWeakObjectPtr<AShelfLifeInteractable> Focus;
	TWeakObjectPtr<AShelfLifeInteractable> Held;
	bool bFocusByChain = false;
	void GetAim(FVector& From, FVector& Dir) const;
};
