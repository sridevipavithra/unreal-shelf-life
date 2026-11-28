#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifePendulumBrake.generated.h"

class ACharacter;
class ARingPulseActor;
class ASwingingPropActor;
class UBoxComponent;

/** Pendulum brake (Docs/03 step 3): Tock hooks and holds it; the pendulum stops at a notch and casts a gaze shadow. */
UCLASS()
class SHELFLIFE_API AShelfLifePendulumBrake : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifePendulumBrake();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Brake") TObjectPtr<ASwingingPropActor> Pendulum;
	UPROPERTY(EditAnywhere, Category = "Brake") float NotchAngle = 6.f;
	/** The area the stopped pendulum hides from the Lensling (cabinet + crank). */
	UPROPERTY(VisibleAnywhere, Category = "Brake") TObjectPtr<UBoxComponent> GazeShadow;

	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	virtual void ReleaseInteract(ACharacter* User) override;
	virtual bool IsHeldBy(const ACharacter* User) const override { return Holder.Get() == User; }
	/** Held by a chain, or jammed: once the key is out, the stopped pendulum stays stopped (the way out stays safe). */
	bool IsHeld() const { return Holder.IsValid() || bJammed; }
	/** The crank is wound: the pendulum stays stopped on its own - safe to let go. */
	void Jam() { bJammed = true; }
	bool IsJammed() const { return bJammed; }

private:
	bool bJammed = false;
	TWeakObjectPtr<ACharacter> Holder;
	float HeldFor = 0, SqueakAt = 0;
	TWeakObjectPtr<ARingPulseActor> Notch;
};
