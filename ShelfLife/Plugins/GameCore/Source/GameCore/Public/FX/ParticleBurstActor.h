#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ParticleBurstActor.generated.h"

class UInstancedStaticMeshComponent;

/** How a particle is drawn. */
UENUM(BlueprintType)
enum class EParticleShape : uint8
{
	/** Soft glowing mote (additive). */
	Orb,
	/** Spark stretched along its velocity (additive). */
	Streak,
	/** Small lit mesh that spins (UGameCoreSettings::SolidParticleMesh, e.g. a cog). */
	Solid,
	/** Flat lit chip that spins and flutters (paper, wood splinters). */
	Confetti
};

/** One burst of CPU particles. Distances in cm, times in seconds, speeds in cm/s. */
USTRUCT(BlueprintType)
struct GAMECORE_API FParticleBurstParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	EParticleShape Shape = EParticleShape::Orb;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	int32 Count = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FVector Direction = FVector::UpVector;

	/** Half-angle of the emission cone in degrees (180 = sphere). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0", ClampMax = "180"))
	float Spread = 180.f;

	/** Emit in the plane perpendicular to Direction (ground rings). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	bool bPlanar = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	float SpawnRadius = 0.f;

	/** Random range (min, max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FVector2D Speed = FVector2D(100, 300);

	/** Random range (min, max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FVector2D Life = FVector2D(.3f, .7f);

	/** Diameter, random range (min, max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FVector2D Size = FVector2D(2, 4);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FLinearColor Color = FLinearColor(1.f, .8f, .35f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FLinearColor EndColor = FLinearColor(1.f, .62f, .22f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	float Intensity = 1.f;

	/** Vertical acceleration (negative = falls). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	float Gravity = 0.f;

	/** Fraction of velocity lost per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	float Drag = 2.f;

	/** Streak length per unit of speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	float Stretch = 0.f;

	/** Size multiplier reached at the end of life. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	float EndSize = 0.f;

	/** Gentle sideways flutter (paper confetti, dust). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles", meta = (ClampMin = "0"))
	float Flutter = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Particles")
	FVector InheritVelocity = FVector::ZeroVector;
};

/**
 * Lightweight CPU particle system drawn with instanced static meshes (one draw call per shape). Meant for short,
 * stylised bursts where a Niagara asset per effect would be overkill. Materials come from UGameCoreSettings and are
 * bound lazily, so the class works before any asset exists (bursts are simply invisible).
 */
UCLASS(NotBlueprintable)
class GAMECORE_API AParticleBurstActor : public AActor
{
	GENERATED_BODY()

public:
	AParticleBurstActor();

	virtual void Tick(float DeltaSeconds) override;

	/** Fire-and-forget burst: spawns an actor that destroys itself when its last particle dies. Null on servers. */
	static AParticleBurstActor* Burst(const UObject* WorldContext, const FVector& Location, const FParticleBurstParams& Params);

	/** Adds particles to this actor. */
	void Emit(const FVector& Location, const FParticleBurstParams& Params);

	/** Pulls every particle toward Point (cm/s² of Strength); 0 turns it off. */
	void SetAttractor(const FVector& Point, float Strength) { Attractor = Point; AttractStrength = Strength; }

	/** Keep the actor alive when it runs out of particles (emitters fed every frame). */
	void SetPersistent(bool bInPersistent) { bPersistent = bInPersistent; }

private:
	struct FParticle
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		float Age = 0.f;
		float Life = 1.f;
		float Size = 5.f;
		float EndSize = 0.f;
		float Gravity = 0.f;
		float Drag = 2.f;
		float Stretch = 0.f;
		float Intensity = 1.f;
		float Flutter = 0.f;
		float Seed = 0.f;
		FLinearColor StartColor = FLinearColor::White;
		FLinearColor EndColor = FLinearColor::White;
		EParticleShape Shape = EParticleShape::Orb;
		FQuat Spin = FQuat::Identity;
		FVector SpinAxis = FVector::UpVector;
		float SpinRate = 0.f;
	};

	void BindAssets();
	void SyncInstances(UInstancedStaticMeshComponent* Target, EParticleShape Shape) const;

	TArray<FParticle> Particles;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Orbs;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Streaks;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Solids;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Confetti;

	FVector Attractor = FVector::ZeroVector;
	float AttractStrength = 0.f;
	/** Scale that maps a requested diameter onto SolidParticleMesh (0 = the fallback cube is used). */
	float SolidMeshScale = 0.f;
	bool bAssetsBound = false;
	bool bPersistent = false;
};
