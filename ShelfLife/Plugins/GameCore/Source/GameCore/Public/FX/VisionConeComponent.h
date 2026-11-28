#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "VisionConeComponent.generated.h"

class UMaterialInstanceDynamic;

/** Soft translucent cone that shows what a sensor can see. Apex at the component, opening along local +Y. */
UCLASS(ClassGroup = (GameCore), meta = (BlueprintSpawnableComponent))
class GAMECORE_API UVisionConeComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UVisionConeComponent();

	virtual void BeginPlay() override;

	/** Resizes the cone to a view distance (cm) and half-angle (degrees) and tints it. Call whenever they change. */
	void UpdateCone(float Length, float HalfAngleDegrees, const FLinearColor& Color, float Intensity = 4.f);

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;
};
