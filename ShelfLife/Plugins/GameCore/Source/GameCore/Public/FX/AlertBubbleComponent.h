#pragma once

#include "CoreMinimal.h"
#include "Components/MaterialBillboardComponent.h"
#include "AlertBubbleComponent.generated.h"

class UMaterialInstanceDynamic;

/** Icon bubble over an NPC or device (?, !, a magnifier...). Pops in with a little overshoot, bobs, drawn on top. */
UCLASS(ClassGroup = (GameCore), meta = (BlueprintSpawnableComponent))
class GAMECORE_API UAlertBubbleComponent : public UMaterialBillboardComponent
{
	GENERATED_BODY()

public:
	UAlertBubbleComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Shows the named icon (see UIconLibrary) in Tint, or hides the bubble for an empty name. */
	void SetIcon(const FString& Name, const FLinearColor& Tint = FLinearColor::White);

	/** Billboard size in world units (set before BeginPlay). */
	UPROPERTY(EditAnywhere, Category = "Alert")
	float Size = 30.f;

	/** When false the bubble never shows (another channel, e.g. the HUD, carries the alert). */
	UPROPERTY(EditAnywhere, Category = "Alert")
	bool bShowIcons = false;

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	FString Current;
	float Pop = 1.f;
	float Clock = 0.f;
	FVector RestLocation = FVector::ZeroVector;
};
