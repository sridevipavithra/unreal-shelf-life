#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeWindUpDecoy.generated.h"

class UStaticMeshComponent;

/** Pip's wind-up mouse: rolls away ticking; sound-sensitive devices turn to investigate it (Docs/05). */
UCLASS()
class SHELFLIFE_API AShelfLifeWindUpDecoy : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeWindUpDecoy();
	virtual void Tick(float DeltaSeconds) override;
	void Launch(FVector Direction, float Speed);
	UPROPERTY(VisibleAnywhere, Category = "Decoy") TObjectPtr<UStaticMeshComponent> Mesh;
	/** Seconds it rolls and ticks before winding down. */
	UPROPERTY(EditAnywhere, Category = "Decoy", meta = (ClampMin = "0")) float Duration = 6.f;
private:
	FVector Velocity = FVector::ZeroVector;
	float Age = 0, TickAt = 0;
};
