#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeKeyCabinet.generated.h"

class ACharacter;
class AShelfLifeCrank;
class AShelfLifePendulumBrake;
class AShelfLifeWindingKey;
class UPointLightComponent;

/** Alarmed key cabinet (Docs/03 step 5 + secondary device). Opens only while the brake is held and the crank is aligned. */
UCLASS()
class SHELFLIFE_API AShelfLifeKeyCabinet : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeKeyCabinet();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Cabinet") TObjectPtr<AShelfLifeCrank> Crank;
	UPROPERTY(EditAnywhere, Category = "Cabinet") TObjectPtr<AShelfLifePendulumBrake> Brake;
	UPROPERTY(EditAnywhere, Category = "Cabinet") TObjectPtr<AShelfLifeWindingKey> Key;
	/** Alarm bell mesh (glows berry when rung). */
	UPROPERTY(VisibleAnywhere, Category = "Cabinet") TObjectPtr<UPointLightComponent> Glow;
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	bool IsOpen() const { return bOpen; }
private:
	bool bOpen = false;
	float AlarmAge = 99;
};
