#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeLaserLever.generated.h"

class ACharacter;
class UStaticMeshComponent;

/** A lever by the laser: while someone holds it (E / X, stay next to it), the beam is off. Two of them - one each side -
 *  make the crossing a co-op beat: Pip holds the near one for Tock, Tock holds the far one for Pip. */
UCLASS()
class SHELFLIFE_API AShelfLifeLaserLever : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeLaserLever();
	virtual void OnConstruction(const FTransform& Transform) override;   // builds the switch look (in the editor too)
	virtual void Tick(float DeltaSeconds) override;
	/** A small switch box (playtest: the handle lever was too big); Mesh is the red toggle on its front. */
	UPROPERTY(VisibleAnywhere, Category = "Lever") TObjectPtr<UStaticMeshComponent> SwitchBox;
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	bool IsHeld() const { return Holder.IsValid(); }
	const ACharacter* GetHolder() const { return Holder.Get(); }
private:
	TWeakObjectPtr<ACharacter> Holder;
	float Tilt = 0.f;
};
