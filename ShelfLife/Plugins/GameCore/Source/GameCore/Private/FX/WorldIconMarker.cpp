#include "FX/WorldIconMarker.h"

#include "Assets/IconLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/MaterialBillboardComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameCoreSettings.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

AWorldIconMarker::AWorldIconMarker()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Billboard = CreateDefaultSubobject<UMaterialBillboardComponent>(TEXT("Billboard"));
	Billboard->SetupAttachment(GetRootComponent());
	Billboard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Billboard->SetCastShadow(false);
}

void AWorldIconMarker::BeginPlay()
{
	Super::BeginPlay();
	if (!bShowIcon)
	{
		Billboard->SetVisibility(false);
		SetActorTickEnabled(false);
		return;
	}
	if (UMaterialInterface* Base = UGameCoreSettings::Load(UGameCoreSettings::Get().WorldIconMaterial))
	{
		Material = UMaterialInstanceDynamic::Create(Base, this);
		if (UTexture2D* Texture = UIconLibrary::GetIcon(Icon))
		{
			Material->SetTextureParameterValue(TEXT("Icon"), Texture);
		}
		Material->SetScalarParameterValue(TEXT("Opacity"), 0.f);
		Billboard->AddElement(Material, nullptr, false, Size, Size, nullptr);
	}
	Clock = FMath::FRand() * 5.f;   // de-sync the bob of neighbouring markers
}

void AWorldIconMarker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	Billboard->SetRelativeLocation(FVector(0.f, 0.f, 8.f * FMath::Sin(Clock * 2.f)));

	float Nearest = TNumericLimits<float>::Max();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->PlayerCameraManager)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), GetActorLocation()));
		}
	}
	const float FadeIn = FMath::Clamp((ShowWithin - Nearest) / 400.f, 0.f, 1.f);
	const float FadeOutUpClose = FMath::Clamp((Nearest - 350.f) / 250.f, 0.f, 1.f);
	Opacity = FMath::FInterpTo(Opacity, FadeIn * FadeOutUpClose, DeltaSeconds, 4.f);
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Opacity"), Opacity * .92f);
	}
	Billboard->SetVisibility(Opacity > .02f);
}
