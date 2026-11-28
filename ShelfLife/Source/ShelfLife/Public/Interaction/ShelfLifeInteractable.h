#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FX/MeshOverlay.h"
#include "ShelfLifeInteractable.generated.h"

class ACharacter;
class USceneComponent;
class UShelfLifeWatchwork;
class UStaticMeshComponent;

UCLASS(Abstract)
class SHELFLIFE_API AShelfLifeInteractable : public AActor
{
	GENERATED_BODY()
public:
	AShelfLifeInteractable();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interact") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interact") TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Interact") bool bPipCanUse = true;
	UPROPERTY(EditAnywhere, Category = "Interact") bool bTockCanUse = false;
	/** Tock can reach it with the clockwork chain from ChainRange away. */
	UPROPERTY(EditAnywhere, Category = "Interact") bool bChainTarget = false;
	UPROPERTY(EditAnywhere, Category = "Interact") float UseRange = 170.f;
	/** Where prompts, chain hooks and highlights aim (relative). */
	UPROPERTY(EditAnywhere, Category = "Interact") FVector FocusOffset = FVector(0, 0, 30);

	virtual bool CanInteract(const ACharacter* User, bool bByChain) const;
	virtual FText GetPrompt(const ACharacter* User, bool bByChain) const { return FText::FromString(TEXT("Use")); }
	virtual void Interact(ACharacter* User, bool bByChain) {}
	/** Held interactions (Tock holding the brake): released when the user lets go or moves away. */
	virtual void ReleaseInteract(ACharacter* User) {}
	virtual bool IsHeldBy(const ACharacter* User) const { return false; }
	FVector GetFocusLocation() const { return GetActorTransform().TransformPosition(FocusOffset); }
	/** Focus highlight; bByChain = it's what Tock's chain would hook (strong gold, so "what can I grapple" is obvious). */
	void SetFocused(bool bFocused, bool bByChain = false);
	/** Faint gold shimmer: a chain target in range and in view (set each frame by the director). */
	void SetChainHint(bool bOn);

protected:
	FMeshOverlay Highlight;
	bool bHighlighted = false, bHighlightChain = false, bChainHint = false;
	int32 GlowLevel = 0;
	void RefreshGlow();
	UShelfLifeWatchwork* Watchwork() const;
};
