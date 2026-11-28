#pragma once

#include "CoreMinimal.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "ShelfLifeShutter.generated.h"

class ACharacter;
class AShelfLifeShutterHandle;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/** Loading shutter exit: insert the key, then both handles within a forgiving window. */
UCLASS()
class SHELFLIFE_API AShelfLifeShutter : public AShelfLifeInteractable
{
	GENERATED_BODY()
public:
	AShelfLifeShutter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, Category = "Shutter") TArray<TObjectPtr<AShelfLifeShutterHandle>> Handles;
	UPROPERTY(VisibleAnywhere, Category = "Shutter") TObjectPtr<USceneComponent> KeySlot;
	/** A brass keyhole post between the two handles, lit while it waits for the key (playtest: "where to put the key?"). */
	UPROPERTY(VisibleAnywhere, Category = "Shutter") TObjectPtr<UStaticMeshComponent> KeyPost;
	UPROPERTY(VisibleAnywhere, Category = "Shutter") TObjectPtr<UPointLightComponent> KeyGlow;
	/** Seconds both handles must overlap (Docs/03: forgiving 3 s; doubled automatically in solo swap mode). */
	UPROPERTY(EditAnywhere, Category = "Shutter") float Window = 5.f;
	virtual bool CanInteract(const ACharacter* User, bool bByChain) const override;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const override;
	virtual void Interact(ACharacter* User, bool bByChain) override;
	void HandlePulled();
	float GetWindow() const;
	bool bSoloAssist = false;
	bool IsOpen() const { return bOpen; }
	bool IsKeyIn() const { return bKeyIn; }
private:
	bool bKeyIn = false, bOpen = false;
	float Lift = 0, GlowClock = 0;
	FVector ClosedLocation;
};
