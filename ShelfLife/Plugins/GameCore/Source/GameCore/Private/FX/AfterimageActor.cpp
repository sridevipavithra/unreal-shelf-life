#include "FX/AfterimageActor.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameCoreSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

AAfterimageActor::AAfterimageActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Pose = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Pose"));
	SetRootComponent(Pose);
	Pose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pose->SetCastShadow(false);
	SetActorEnableCollision(false);
}

AAfterimageActor* AAfterimageActor::Spawn(const UObject* WorldContext, USkeletalMeshComponent* Source, const FLinearColor& Color, float Life, float Intensity)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !Source || !Source->GetSkeletalMeshAsset() || !World->IsGameWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAfterimageActor* Ghost = World->SpawnActor<AAfterimageActor>(Source->GetComponentLocation(), Source->GetComponentRotation(), Spawn);
	if (!Ghost)
	{
		return nullptr;
	}
	Ghost->SetActorScale3D(Source->GetComponentScale());
	Ghost->Pose->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
	Ghost->Pose->CopyPoseFromSkeletalComponent(Source);
	Ghost->Life = FMath::Max(Life, .01f);
	Ghost->Intensity = Intensity;
	if (UMaterialInterface* Base = UGameCoreSettings::Load(UGameCoreSettings::Get().AfterimageMaterial))
	{
		Ghost->Material = UMaterialInstanceDynamic::Create(Base, Ghost);
		Ghost->Material->SetVectorParameterValue(TEXT("Tint"), Color);
		for (int32 Slot = 0; Slot < Ghost->Pose->GetNumMaterials(); ++Slot)
		{
			Ghost->Pose->SetMaterial(Slot, Ghost->Material);
		}
	}
	return Ghost;
}

void AAfterimageActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Fade"), FMath::Square(FMath::Clamp(1.f - Age / Life, 0.f, 1.f)));
		Material->SetScalarParameterValue(TEXT("Intensity"), Intensity);
	}
	if (Age >= Life)
	{
		Destroy();
	}
}
