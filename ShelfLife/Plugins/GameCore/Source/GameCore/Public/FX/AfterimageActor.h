#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AfterimageActor.generated.h"

class UMaterialInstanceDynamic;
class UPoseableMeshComponent;
class USkeletalMeshComponent;

/** A fading, tinted copy of a skeletal mesh's current pose (dash trails, rewind echoes, decoys). */
UCLASS(NotBlueprintable)
class GAMECORE_API AAfterimageActor : public AActor
{
	GENERATED_BODY()

public:
	AAfterimageActor();

	virtual void Tick(float DeltaSeconds) override;

	/** Copies Source's pose at its current transform. Null when there is no world, mesh or game world. */
	static AAfterimageActor* Spawn(const UObject* WorldContext, USkeletalMeshComponent* Source, const FLinearColor& Color, float Life = .45f, float Intensity = 4.f);

private:
	UPROPERTY()
	TObjectPtr<UPoseableMeshComponent> Pose;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float Age = 0.f;
	float Life = .45f;
	float Intensity = 4.f;
};
