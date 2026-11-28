#include "FX/MeshOverlay.h"

#include "Components/MeshComponent.h"
#include "GameCoreSettings.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

void FMeshOverlay::Apply(AActor* Target, const FLinearColor& Color, float Charge, UObject* Outer)
{
	Remove();
	UMaterialInterface* Base = Target ? UGameCoreSettings::Load(UGameCoreSettings::Get().OverlayMaterial) : nullptr;
	if (!Base)
	{
		return;
	}
	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Outer ? Outer : Target);
	Instance->SetVectorParameterValue(TEXT("Tint"), Color);
	Instance->SetScalarParameterValue(TEXT("Charge"), Charge);
	Material = Instance;

	TArray<UMeshComponent*> Found;
	Target->GetComponents(Found);
	for (UMeshComponent* Mesh : Found)
	{
		if (!Mesh->IsVisible())
		{
			continue;
		}
		Meshes.Add(Mesh);
		Previous.Add(Mesh->GetOverlayMaterial());
		Mesh->SetOverlayMaterial(Instance);
	}
}

void FMeshOverlay::SetCharge(float Charge)
{
	if (Material.IsValid())
	{
		Material->SetScalarParameterValue(TEXT("Charge"), Charge);
	}
}

void FMeshOverlay::Remove()
{
	for (int32 Index = 0; Index < Meshes.Num(); ++Index)
	{
		if (Meshes[Index].IsValid())
		{
			Meshes[Index]->SetOverlayMaterial(Previous[Index].Get());
		}
	}
	Meshes.Reset();
	Previous.Reset();
	Material.Reset();
}
