#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShelfLifeTremorMat.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Tremor mat (Docs/04): reads footsteps, landings and stomps; ticks faster with vibration, then reports to the Watchwork. */
UCLASS()
class SHELFLIFE_API AShelfLifeTremorMat : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeTremorMat();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, Category = "Mat") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, Category = "Mat") TObjectPtr<UBoxComponent> Zone;
	UPROPERTY(VisibleAnywhere, Category = "Mat") TObjectPtr<UPointLightComponent> Indicator;
	/** Speed (cm/s) above which steps register. Tiptoeing (walk) stays under it. */
	UPROPERTY(EditAnywhere, Category = "Mat") float StepSpeed = 230.f;
	UPROPERTY(EditAnywhere, Category = "Mat") float ReportThreshold = 1.f;
	/** External impulses (stomps, landings). */
	void AddVibration(float Amount);
	/** Is this toy standing inside a mat's zone? (Toys move at a quarter speed on the mat.) */
	bool Covers(const AActor* Toy) const;
	static bool IsOnAnyMat(const AActor* Toy);
private:
	float Vibration = 0, TickAge = 0, Cooldown = 0;
};
