#include "FX/VisionConeComponent.h"

#include "Engine/StaticMesh.h"
#include "GameCoreSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

UVisionConeComponent::UVisionConeComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetUsingAbsoluteScale(true);
	SetCanEverAffectNavigation(false);
	bReceivesDecals = false;
}

void UVisionConeComponent::BeginPlay()
{
	Super::BeginPlay();
	const UGameCoreSettings& Settings = UGameCoreSettings::Get();
	if (!GetStaticMesh())
	{
		SetStaticMesh(UGameCoreSettings::Load(Settings.VisionConeMesh));
	}
	if (UMaterialInterface* Base = UGameCoreSettings::Load(Settings.VisionConeMaterial))
	{
		Material = UMaterialInstanceDynamic::Create(Base, this);
		for (int32 Slot = 0; Slot < FMath::Max(1, GetNumMaterials()); ++Slot)
		{
			SetMaterial(Slot, Material);
		}
	}
}

void UVisionConeComponent::UpdateCone(float Length, float HalfAngleDegrees, const FLinearColor& Color, float Intensity)
{
	// The cone mesh is 100 cm long (Y) and 100 cm in radius (X/Z) at its open end.
	const float Radius = Length * FMath::Tan(FMath::DegreesToRadians(HalfAngleDegrees));
	SetWorldScale3D(FVector(Radius / 100.f, Length / 100.f, Radius / 100.f));
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Tint"), Color);
		Material->SetScalarParameterValue(TEXT("Intensity"), Intensity);
	}
}
