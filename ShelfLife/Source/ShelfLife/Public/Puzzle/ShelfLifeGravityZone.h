#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeGravityZone.generated.h"

class ARingPulseActor;
class UBoxComponent;
class UStaticMeshComponent;

/** Gravity zone (ported): inside it, Pip's gravity points along GravityDirection so he can walk up a wall. */
UCLASS()
class SHELFLIFE_API AShelfLifeGravityZone : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeGravityZone();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, Category = "Gravity") TObjectPtr<UBoxComponent> Bounds;
	UPROPERTY(EditAnywhere, Category = "Gravity") FVector GravityDirection = FVector(1, 0, 0);
	UPROPERTY(EditAnywhere, Category = "Gravity") int32 Priority = 10;
	/** A wall you walk up and OVER (the way into the next hall): at the top Pip steps onto the cap; needs Tock aboard. */
	UPROPERTY(EditAnywhere, Category = "Gravity") bool bCrossing = false;
	bool Contains(FVector Point, float Margin = 0.f) const;
	float GetTopZ() const;
	virtual void BeginPlay() override;
private:
	float MoteAt = 0, Clock = 0;
	TArray<TWeakObjectPtr<ARingPulseActor>> Markers;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Panels;
};
