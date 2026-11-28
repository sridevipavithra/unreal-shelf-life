#include "Animation/RetargetedVisualLibrary.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/RetargetPoseAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameCoreSettings.h"
#include "GameFramework/Character.h"
#include "Misc/PackageName.h"

// Kept as the original string so characters saved before GameCore existed are still recognised.
const FName URetargetedVisualLibrary::VisualTag(TEXT("ShelfLifeVisual"));

USkeletalMeshComponent* URetargetedVisualLibrary::GetVisual(const ACharacter* Character)
{
	if (!Character)
	{
		return nullptr;
	}
	TArray<USkeletalMeshComponent*> Meshes;
	Character->GetComponents(Meshes);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		if (Mesh->ComponentHasTag(VisualTag))
		{
			return Mesh;
		}
	}
	return Character->GetMesh();
}

USkeletalMeshComponent* URetargetedVisualLibrary::SetupRetargetedVisual(ACharacter* Character, USkeletalMesh* Mesh, float ActorScale, float VisualScale)
{
	if (!Character || !Mesh || !Character->GetMesh())
	{
		return nullptr;
	}
	USkeletalMeshComponent* Driver = Character->GetMesh();
	if (USkeletalMeshComponent* Existing = GetVisual(Character); Existing && Existing != Driver)
	{
		return Existing;
	}
	ActorScale = FMath::Clamp(ActorScale, .1f, 2.f);
	Character->SetActorScale3D(FVector(ActorScale));

	USkeletalMeshComponent* Visual = NewObject<USkeletalMeshComponent>(Character, TEXT("RetargetedVisual"));
	Visual->ComponentTags.Add(VisualTag);
	Visual->SetupAttachment(Driver);
	Visual->SetSkeletalMeshAsset(Mesh);
	Visual->SetRelativeScale3D(FVector(VisualScale / ActorScale));   // world size = authored size x VisualScale
	Visual->SetAnimInstanceClass(URetargetPoseAnimInstance::StaticClass());
	Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCanEverAffectNavigation(false);
	Visual->AddTickPrerequisiteComponent(Driver);   // retarget from this frame's driver pose
	Character->AddInstanceComponent(Visual);
	Visual->RegisterComponent();

	// The driver keeps evaluating while invisible; only the retargeted mesh renders.
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->SetVisibility(false, false);
	Driver->SetCastShadow(false);
	TArray<USkeletalMeshComponent*> Others;
	Character->GetComponents(Others);
	for (USkeletalMeshComponent* Other : Others)
	{
		if (Other != Visual && Other != Driver)
		{
			Other->SetVisibility(false, true);   // any other skinned parts of the driver character
		}
	}
	return Visual;
}

UAnimSequence* URetargetedVisualLibrary::LoadDriverClip(FName Name)
{
	const FString Asset = Name.ToString();
	for (const FString& Folder : UGameCoreSettings::Get().DriverClipFolders)
	{
		const FString Package = FString::Printf(TEXT("%s/%s"), *Folder, *Asset);
		if (!FPackageName::DoesPackageExist(Package))
		{
			continue;
		}
		if (UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, *Asset), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return Clip;
		}
	}
	return nullptr;
}

UAnimMontage* URetargetedVisualLibrary::PlayDriverClip(ACharacter* Character, FName Name, float Rate)
{
	UAnimInstance* Anim = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	UAnimSequence* Clip = Anim ? LoadDriverClip(Name) : nullptr;
	return Clip ? Anim->PlaySlotAnimationAsDynamicMontage(Clip, UGameCoreSettings::Get().DriverClipSlot, .08f, .2f, Rate) : nullptr;
}
