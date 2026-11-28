#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeLaserTrap.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** Laser trap across a corridor: on 1 s / off 0.5 s - too quick to walk through, so Tock time-locks it (frozen = off). */
UCLASS()
class SHELFLIFE_API AShelfLifeLaserTrap : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeLaserTrap();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Laser") float Width = 250.f;     // beam length across the corridor (local Y)
	UPROPERTY(EditAnywhere, Category = "Laser") float OnSeconds = 1.f;
	UPROPERTY(EditAnywhere, Category = "Laser") float OffSeconds = .5f;
	UPROPERTY(VisibleAnywhere, Category = "Laser") TObjectPtr<UStaticMeshComponent> PostA;
	UPROPERTY(VisibleAnywhere, Category = "Laser") TObjectPtr<UStaticMeshComponent> PostB;
	UPROPERTY(VisibleAnywhere, Category = "Laser") TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY(VisibleAnywhere, Category = "Laser") TObjectPtr<UPointLightComponent> Glow;
	bool IsOn() const { return bOn; }
private:
	float Cycle = 0.f;
	bool bOn = true;
};
