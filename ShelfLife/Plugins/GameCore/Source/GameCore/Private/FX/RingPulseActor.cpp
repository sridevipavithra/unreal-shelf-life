#include "FX/RingPulseActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameCoreLog.h"
#include "GameCoreSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace UE::GameCore::Private
{
	/** The engine plane is 100 cm across; rings sit 3 cm off their surface to avoid z-fighting. */
	constexpr float RingPlaneSize = 100.f;
	constexpr float RingSurfaceOffset = 3.f;
}

ARingPulseActor::ARingPulseActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Plane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	SetRootComponent(Plane);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Plane->SetStaticMesh(PlaneMesh.Object);
	Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plane->SetCastShadow(false);
	Plane->SetCanEverAffectNavigation(false);
	SetActorEnableCollision(false);
}

ARingPulseActor* ARingPulseActor::Spawn(const UObject* WorldContext, const FVector& Location, const FVector& Normal, float StartRadius, float EndRadius,
	float Life, const FLinearColor& Color, float Intensity, float Thickness, float Fill, ERingStyle Style)
{
	using namespace UE::GameCore::Private;
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Up = Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	ARingPulseActor* Ring = World->SpawnActor<ARingPulseActor>(Location + Up * RingSurfaceOffset, FRotationMatrix::MakeFromZ(Up).Rotator(), Spawn);
	if (!Ring)
	{
		return nullptr;
	}
	if (UMaterialInterface* Base = UGameCoreSettings::Load(UGameCoreSettings::Get().RingMaterial))
	{
		Ring->Material = UMaterialInstanceDynamic::Create(Base, Ring);
		Ring->Plane->SetMaterial(0, Ring->Material);
		Ring->Material->SetVectorParameterValue(TEXT("Tint"), Color);
		Ring->Material->SetScalarParameterValue(TEXT("Thickness"), Thickness);
		Ring->Material->SetScalarParameterValue(TEXT("Fill"), Fill);
		Ring->Material->SetScalarParameterValue(TEXT("Style"), static_cast<float>(Style));
	}
	else
	{
		static bool bWarned = false;
		UE_CLOG(!bWarned, LogGameCore, Warning, TEXT("GameCore: RingMaterial is not set or missing (Project Settings > Game Core)."));
		bWarned = true;
	}
	Ring->StartRadius = StartRadius;
	Ring->EndRadius = FMath::Max(EndRadius, StartRadius + 1.f);
	Ring->Life = FMath::Max(.05f, Life);
	Ring->BaseIntensity = Intensity;
	Ring->SetActorScale3D(FVector(Ring->EndRadius * 2.f / RingPlaneSize, Ring->EndRadius * 2.f / RingPlaneSize, 1.f));
	Ring->Tick(0.f);
	return Ring;
}

void ARingPulseActor::Release(float FadeTime)
{
	bHeld = false;
	FadeOut = FMath::Max(.01f, FadeTime);
	FadeAge = 0.f;
}

void ARingPulseActor::SetColor(const FLinearColor& Color)
{
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Tint"), Color);
	}
}

void ARingPulseActor::SetHand(float Turns)
{
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Hand"), Turns);
	}
}

void ARingPulseActor::Follow(const FVector& Location, const FVector& Normal, float Radius)
{
	using namespace UE::GameCore::Private;
	const FVector Up = Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	StartRadius = EndRadius = FMath::Max(Radius, 1.f);
	SetActorLocationAndRotation(Location + Up * RingSurfaceOffset, FRotationMatrix::MakeFromZ(Up).Rotator());
	SetActorScale3D(FVector(EndRadius * 2.f / RingPlaneSize, EndRadius * 2.f / RingPlaneSize, 1.f));
}

void ARingPulseActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / Life, 0.f, 1.f);
	const float EaseOut = 1.f - FMath::Pow(1.f - T, 3.f);
	float Fade = bHeld ? 1.f : FMath::Clamp((1.f - T) * 2.5f, 0.f, 1.f);
	if (FadeOut > 0.f)
	{
		FadeAge += DeltaSeconds;
		Fade *= FMath::Clamp(1.f - FadeAge / FadeOut, 0.f, 1.f);
		if (FadeAge >= FadeOut)
		{
			Destroy();
			return;
		}
	}
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Radius"), FMath::Lerp(StartRadius, EndRadius, EaseOut) / EndRadius * .97f);
		Material->SetScalarParameterValue(TEXT("Intensity"), BaseIntensity);
		Material->SetScalarParameterValue(TEXT("Fade"), Fade);
	}
	if (!bHeld && FadeOut < 0.f && T >= 1.f)
	{
		Destroy();
	}
}
