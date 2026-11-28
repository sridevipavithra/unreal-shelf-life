#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeCrank.generated.h"

class ACharacter;
class UStaticMeshComponent;

/** Clock-face crank (Docs/03 step 4): Pip turns it until the red hand points at the triangle. */
UCLASS()
class SHELFLIFE_API AShelfLifeCrank : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeCrank();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, Category = "Crank") TObjectPtr<UStaticMeshComponent> Dial;
	UPROPERTY(EditAnywhere, Category = "Crank") int32 Steps = 8;
	UPROPERTY(EditAnywhere, Category = "Crank") int32 TargetStep = 3;
	UPROPERTY(VisibleAnywhere, Category = "Crank") int32 Step = 0;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	bool IsAligned() const { return Step == TargetStep; }
	bool IsWinding() const { return WindLeft > 0.f; }
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override { return !IsAligned() && !IsWinding() && Super::CanInteract(User, bByChain); }
private:
	float DialAngle = 0, WindLeft = 0;
};
