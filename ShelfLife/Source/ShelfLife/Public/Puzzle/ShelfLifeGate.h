#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeGate.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EShelfLifeGateOpens : uint8 { Never, TockCarried, BrakeHeld, KeyTaken };

/**
 * A toy-block gate between two lanes of the level (one way forward). It sinks into the floor once its condition
 * is met and stays open; the director frames it with a short camera beat so players see where to go next.
 */
UCLASS()
class SHELFLIFE_API AShelfLifeGate : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeGate();
	virtual void Tick(float Dt) override;
	UPROPERTY(VisibleAnywhere, Category = "Gate") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, Category = "Gate") TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(EditAnywhere, Category = "Gate") EShelfLifeGateOpens OpensWhen = EShelfLifeGateOpens::Never;
	/** How far it sinks (cm) and how long it takes. */
	UPROPERTY(EditAnywhere, Category = "Gate") float SinkDepth = 420.f;
	UPROPERTY(EditAnywhere, Category = "Gate") float OpenSeconds = 1.6f;
	bool IsOpen() const { return bOpen; }
	/** Seconds since it started opening (<0 while closed). */
	float OpenAge() const { return bOpen ? Age : -1.f; }
	FVector GetViewPoint() const;
	void Open();
private:
	bool bOpen = false;
	float Age = 0;
	FVector Rest = FVector::ZeroVector;
	bool ConditionMet() const;
};
