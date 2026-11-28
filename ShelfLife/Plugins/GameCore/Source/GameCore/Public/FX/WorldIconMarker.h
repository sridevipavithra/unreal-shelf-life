#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldIconMarker.generated.h"

class UMaterialBillboardComponent;
class UMaterialInstanceDynamic;

/** Floating icon over a point of interest. Fades in as a player's camera comes within range, out when right on it. */
UCLASS()
class GAMECORE_API AWorldIconMarker : public AActor
{
	GENERATED_BODY()

public:
	AWorldIconMarker();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Icon name (see UIconLibrary). */
	UPROPERTY(EditAnywhere, Category = "Marker")
	FString Icon;

	UPROPERTY(EditAnywhere, Category = "Marker", meta = (ClampMin = "1"))
	float Size = 90.f;

	/** Camera distance (cm) at which the icon starts to fade in. */
	UPROPERTY(EditAnywhere, Category = "Marker", meta = (ClampMin = "0"))
	float ShowWithin = 1500.f;

	/** Markers are opt-in per level: hidden (and not ticking) unless set. */
	UPROPERTY(EditAnywhere, Category = "Marker")
	bool bShowIcon = false;

	UPROPERTY(VisibleAnywhere, Category = "Marker")
	TObjectPtr<UMaterialBillboardComponent> Billboard;

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Clock = 0.f;
	float Opacity = 0.f;
};
