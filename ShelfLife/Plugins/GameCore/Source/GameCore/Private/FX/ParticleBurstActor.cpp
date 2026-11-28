#include "FX/ParticleBurstActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameCoreLog.h"
#include "GameCoreSettings.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace UE::GameCore::Private
{
	FVector RandomInCone(const FVector& Axis, float HalfAngleDeg)
	{
		return HalfAngleDeg >= 179.f ? FMath::VRand() : FMath::VRandCone(Axis.GetSafeNormal(), FMath::DegreesToRadians(HalfAngleDeg));
	}

	/** Particles shrink away over the last 15% of their life (solid shapes have no alpha fade). */
	float EndShrink(float LifeFraction)
	{
		return LifeFraction > .85f ? (1.f - LifeFraction) / .15f : 1.f;
	}
}

AParticleBurstActor::AParticleBurstActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	SetActorEnableCollision(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto MakeLayer = [this](const TCHAR* Name, UStaticMesh* Mesh, bool bCastShadow)
	{
		UInstancedStaticMeshComponent* Layer = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Layer->SetupAttachment(GetRootComponent());
		Layer->SetStaticMesh(Mesh);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCastShadow(bCastShadow);
		Layer->SetCanEverAffectNavigation(false);
		Layer->NumCustomDataFloats = 4;   // RGB tint + intensity
		Layer->SetAbsolute(true, true, true);
		return Layer;
	};
	Orbs = MakeLayer(TEXT("Orbs"), Sphere.Object, false);
	Streaks = MakeLayer(TEXT("Streaks"), Cube.Object, false);
	Solids = MakeLayer(TEXT("Solids"), Cube.Object, true);
	Confetti = MakeLayer(TEXT("Confetti"), Cube.Object, true);
}

AParticleBurstActor* AParticleBurstActor::Burst(const UObject* WorldContext, const FVector& Location, const FParticleBurstParams& Params)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer || !World->IsGameWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AParticleBurstActor* FX = World->SpawnActor<AParticleBurstActor>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (FX)
	{
		FX->Emit(Location, Params);
	}
	return FX;
}

void AParticleBurstActor::BindAssets()
{
	bAssetsBound = true;
	const UGameCoreSettings& Settings = UGameCoreSettings::Get();
	if (UMaterialInterface* Glow = UGameCoreSettings::Load(Settings.ParticleMaterial))
	{
		Orbs->SetMaterial(0, Glow);
		Streaks->SetMaterial(0, Glow);
	}
	else
	{
		static bool bWarned = false;
		UE_CLOG(!bWarned, LogGameCore, Warning, TEXT("GameCore: ParticleMaterial is not set or missing (Project Settings > Game Core)."));
		bWarned = true;
	}
	if (UMaterialInterface* Chip = UGameCoreSettings::Load(Settings.ConfettiMaterial))
	{
		Confetti->SetMaterial(0, Chip);
	}
	if (UStaticMesh* SolidMesh = UGameCoreSettings::Load(Settings.SolidParticleMesh))
	{
		Solids->SetStaticMesh(SolidMesh);
		SolidMeshScale = 1.f / FMath::Max(Settings.SolidParticleMeshDiameter, 1.f);
		if (UMaterialInterface* SolidMaterial = UGameCoreSettings::Load(Settings.SolidParticleMaterial))
		{
			for (int32 Slot = 0; Slot < SolidMesh->GetStaticMaterials().Num(); ++Slot)
			{
				Solids->SetMaterial(Slot, SolidMaterial);
			}
		}
	}
}

void AParticleBurstActor::Emit(const FVector& Location, const FParticleBurstParams& Params)
{
	using namespace UE::GameCore::Private;
	if (!bAssetsBound)
	{
		BindAssets();
	}
	const FVector Axis = Params.Direction.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	Particles.Reserve(Particles.Num() + Params.Count);
	for (int32 Index = 0; Index < Params.Count; ++Index)
	{
		FParticle P;
		FVector Dir;
		if (Params.bPlanar)
		{
			const FVector Tangent = FVector::VectorPlaneProject(FMath::VRand(), Axis).GetSafeNormal(UE_SMALL_NUMBER, Axis.ToOrientationQuat().GetRightVector());
			const float Lift = FMath::Sin(FMath::DegreesToRadians(FMath::Min(Params.Spread, 89.f)));
			Dir = (Tangent + Axis * FMath::FRandRange(0.f, Lift)).GetSafeNormal();
			P.Position = Location + Tangent * Params.SpawnRadius;
		}
		else
		{
			Dir = RandomInCone(Axis, Params.Spread);
			P.Position = Location + FMath::VRand() * FMath::FRand() * Params.SpawnRadius;
		}
		P.Velocity = Dir * FMath::FRandRange(Params.Speed.X, Params.Speed.Y) + Params.InheritVelocity;
		P.Life = FMath::Max(.02f, FMath::FRandRange(Params.Life.X, Params.Life.Y));
		P.Size = FMath::FRandRange(Params.Size.X, Params.Size.Y);
		P.EndSize = Params.EndSize;
		P.Gravity = Params.Gravity;
		P.Drag = Params.Drag;
		P.Stretch = Params.Shape == EParticleShape::Streak ? FMath::Max(Params.Stretch, .01f) : 0.f;
		P.Intensity = Params.Intensity;
		P.Flutter = Params.Flutter;
		P.Seed = FMath::FRand() * 100.f;
		P.StartColor = Params.Color;
		P.EndColor = Params.EndColor;
		P.Shape = Params.Shape;
		P.Spin = FQuat(FMath::VRand(), FMath::FRandRange(0.f, PI));
		P.SpinAxis = FMath::VRand();
		P.SpinRate = FMath::FRandRange(3.f, 12.f);
		Particles.Add(P);
	}
	SetActorTickEnabled(true);
}

void AParticleBurstActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (int32 Index = Particles.Num() - 1; Index >= 0; --Index)
	{
		FParticle& P = Particles[Index];
		P.Age += DeltaSeconds;
		if (P.Age >= P.Life)
		{
			Particles.RemoveAtSwap(Index);
			continue;
		}
		if (AttractStrength > 0.f)
		{
			P.Velocity += (Attractor - P.Position).GetSafeNormal() * AttractStrength * DeltaSeconds;
		}
		if (P.Flutter > 0.f)
		{
			P.Velocity += FVector(FMath::Sin(P.Age * 6.f + P.Seed), FMath::Cos(P.Age * 5.f + P.Seed * 1.7f), 0.f) * P.Flutter * DeltaSeconds;
		}
		P.Velocity += FVector(0.f, 0.f, P.Gravity) * DeltaSeconds;
		P.Velocity *= FMath::Max(0.f, 1.f - P.Drag * DeltaSeconds);
		P.Position += P.Velocity * DeltaSeconds;
		if (P.Shape == EParticleShape::Solid || P.Shape == EParticleShape::Confetti)
		{
			P.Spin = FQuat(P.SpinAxis, P.SpinRate * DeltaSeconds) * P.Spin;
		}
	}
	SyncInstances(Orbs, EParticleShape::Orb);
	SyncInstances(Streaks, EParticleShape::Streak);
	SyncInstances(Solids, EParticleShape::Solid);
	SyncInstances(Confetti, EParticleShape::Confetti);
	if (!bPersistent && Particles.IsEmpty())
	{
		Destroy();
	}
}

void AParticleBurstActor::SyncInstances(UInstancedStaticMeshComponent* Target, EParticleShape Shape) const
{
	using namespace UE::GameCore::Private;
	TArray<FTransform> Transforms;
	TArray<float> CustomData;
	for (const FParticle& P : Particles)
	{
		if (P.Shape != Shape)
		{
			continue;
		}
		const float T = FMath::Clamp(P.Age / P.Life, 0.f, 1.f);
		const float Size = P.Size * FMath::Lerp(1.f, P.EndSize, T) / 100.f;   // basic shapes are 100 cm
		const float Fade = FMath::Clamp((1.f - T) * 3.f, 0.f, 1.f) * FMath::Clamp(P.Age * 30.f, 0.f, 1.f);
		switch (Shape)
		{
		case EParticleShape::Streak:
		{
			const float Length = Size * (1.f + P.Stretch * P.Velocity.Size());
			const FQuat Facing = FRotationMatrix::MakeFromX(P.Velocity.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)).ToQuat();
			Transforms.Add(FTransform(Facing, P.Position, FVector(Length, Size * .35f, Size * .35f)));
			break;
		}
		case EParticleShape::Solid:
		{
			const float Scale = SolidMeshScale > 0.f ? P.Size * SolidMeshScale : Size;
			Transforms.Add(FTransform(P.Spin, P.Position, FVector(Scale * EndShrink(T))));
			break;
		}
		case EParticleShape::Confetti:
			Transforms.Add(FTransform(P.Spin, P.Position, FVector(Size, Size * .7f, Size * .12f) * EndShrink(T)));
			break;
		default:
			Transforms.Add(FTransform(FQuat::Identity, P.Position, FVector(Size)));
		}
		const FLinearColor Color = FMath::Lerp(P.StartColor, P.EndColor, T);
		CustomData.Append({ Color.R, Color.G, Color.B, P.Intensity * Fade });
	}

	if (Transforms.IsEmpty())
	{
		if (Target->GetInstanceCount() > 0)
		{
			Target->ClearInstances();
		}
		return;
	}
	if (Target->GetInstanceCount() != Transforms.Num())
	{
		Target->ClearInstances();
		Target->AddInstances(Transforms, false, true);
	}
	else
	{
		Target->BatchUpdateInstancesTransforms(0, Transforms, true, false, true);
	}
	for (int32 Index = 0; Index < Transforms.Num(); ++Index)
	{
		Target->SetCustomData(Index, TArrayView<const float>(CustomData.GetData() + Index * 4, 4), false);
	}
	Target->MarkRenderStateDirty();
}
