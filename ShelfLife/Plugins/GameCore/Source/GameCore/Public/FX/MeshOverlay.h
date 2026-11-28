#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class UObject;

/**
 * A glowing overlay material applied to every visible mesh of an actor (focus highlights, frozen glows), which
 * remembers each mesh's previous overlay so Remove() restores it exactly. Value type: embed one per effect.
 */
struct GAMECORE_API FMeshOverlay
{
	/** Replaces any overlay this instance applied before. Outer owns the dynamic material (defaults to Target). */
	void Apply(AActor* Target, const FLinearColor& Color, float Charge, UObject* Outer = nullptr);

	/** Material "Charge" parameter (glow strength / pulse). */
	void SetCharge(float Charge);

	void Remove();

	bool IsActive() const { return !Meshes.IsEmpty(); }

private:
	TArray<TWeakObjectPtr<UMeshComponent>> Meshes;
	TArray<TWeakObjectPtr<UMaterialInterface>> Previous;
	TWeakObjectPtr<UMaterialInstanceDynamic> Material;
};
