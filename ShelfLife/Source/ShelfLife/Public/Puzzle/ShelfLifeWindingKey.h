#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeWindingKey.generated.h"

class ACharacter;
class USceneComponent;

/** The key that winds the shop's shutter. Starts locked inside the cabinet; dropped at a safe display if its carrier is caught. */
UCLASS()
class SHELFLIFE_API AShelfLifeWindingKey : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeWindingKey();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Key") bool bLocked = true;
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	void Drop(FVector Location);
	void Insert(USceneComponent* Slot);
	ACharacter* GetCarrier() const { return Carrier.Get(); }
	bool IsInserted() const { return bInserted; }
private:
	TWeakObjectPtr<ACharacter> Carrier;
	bool bInserted = false;
	float Bob = 0, FlyAge = 99.f;
	FVector FlyFrom = FVector::ZeroVector;
};
