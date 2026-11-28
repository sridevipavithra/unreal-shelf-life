#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeTimeSpring.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** The time spring: Tock (or Pip carrying him) walks into it and Tock's time lock comes online. */
UCLASS()
class SHELFLIFE_API AShelfLifeTimeSpring : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeTimeSpring();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	UPROPERTY(VisibleAnywhere, Category = "Spring") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, Category = "Spring") TObjectPtr<UPointLightComponent> Glow;
	bool IsTaken() const { return bTaken; }
private:
	bool bTaken = false;
	float Clock = 0.f;
};
