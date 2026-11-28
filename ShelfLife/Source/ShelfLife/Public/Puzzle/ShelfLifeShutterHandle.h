#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeShutterHandle.generated.h"

class ACharacter;
class AShelfLifeShutter;

/** One of the two separated exit handles (Docs/03 step 6). Pip or Tock can pull it. */
UCLASS()
class SHELFLIFE_API AShelfLifeShutterHandle : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeShutterHandle();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Shutter") TObjectPtr<AShelfLifeShutter> Shutter;
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	bool IsPulled() const { return PulledFor >= 0; }
	void ResetHandle() { PulledFor = -1; }
	float PulledFor = -1;
private:
	float Angle = 0;
};
