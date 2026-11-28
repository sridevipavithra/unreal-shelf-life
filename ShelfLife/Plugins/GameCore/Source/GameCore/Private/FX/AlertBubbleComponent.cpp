#include "FX/AlertBubbleComponent.h"

#include "Assets/IconLibrary.h"
#include "Engine/Texture2D.h"
#include "GameCoreSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

UAlertBubbleComponent::UAlertBubbleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
}

void UAlertBubbleComponent::BeginPlay()
{
	Super::BeginPlay();
	RestLocation = GetRelativeLocation();
	if (UMaterialInterface* Base = UGameCoreSettings::Load(UGameCoreSettings::Get().AlertIconMaterial))
	{
		Material = UMaterialInstanceDynamic::Create(Base, this);
		AddElement(Material, nullptr, false, Size, Size, nullptr);
	}
	SetVisibility(false);
}

void UAlertBubbleComponent::SetIcon(const FString& Name, const FLinearColor& Tint)
{
	if (Name == Current)
	{
		return;
	}
	Current = Name;
	if (Name.IsEmpty() || !Material || !bShowIcons)
	{
		SetVisibility(false);
		return;
	}
	if (UTexture2D* Icon = UIconLibrary::GetIcon(Name))
	{
		Material->SetTextureParameterValue(TEXT("Icon"), Icon);
	}
	Material->SetVectorParameterValue(TEXT("Tint"), Tint);
	SetVisibility(true);
	Pop = 0.f;
}

void UAlertBubbleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Clock += DeltaTime;
	Pop = FMath::Min(1.f, Pop + DeltaTime * 3.5f);
	// Ease-out-back pop with a little wobble, then a gentle bob.
	const float Scale = Pop < 1.f ? 1.f + 1.7f * FMath::Pow(Pop - 1.f, 3.f) + .7f * FMath::Pow(Pop - 1.f, 2.f) : 1.f;
	SetWorldScale3D(FVector(FMath::Max(.05f, Scale)));
	SetRelativeLocation(RestLocation + FVector(0.f, 0.f, 6.f * FMath::Sin(Clock * 3.f)));
}
