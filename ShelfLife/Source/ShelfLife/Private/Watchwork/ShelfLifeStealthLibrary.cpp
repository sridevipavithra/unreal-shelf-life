#include "Watchwork/ShelfLifeStealthLibrary.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "CableComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FX/AlertBubbleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

FString ShelfLife::GetAlertIcon(EShelfLifeDeviceState State, const AActor* Device)
{
	if (Device && Device->CustomTimeDilation < .01f) return TEXT("Al_Frozen");
	switch (State)
	{
	case EShelfLifeDeviceState::Notice: return TEXT("Al_Curious");
	case EShelfLifeDeviceState::Investigate: return TEXT("Al_Alarm");
	case EShelfLifeDeviceState::Search: return TEXT("Al_Search");
	default: return FString();
	}
}

void ShelfLife::ShowAlert(UAlertBubbleComponent* Bubble, EShelfLifeDeviceState State, const AActor* Device)
{
	if (!Bubble)
	{
		return;
	}
	const FString Icon = ShelfLife::GetAlertIcon(State, Device);
	// Icons are white line art; colour carries the meaning.
	const FLinearColor Tint = Icon.Contains(TEXT("Alarm")) ? ShelfLifeColors::Berry
		: (Icon.Contains(TEXT("Curious")) || Icon.Contains(TEXT("Search"))) ? ShelfLifeColors::Gold
		: Icon.Contains(TEXT("Frozen")) ? ShelfLifeColors::Mint : FLinearColor::White;
	Bubble->SetIcon(Icon, Tint);
}

bool ShelfLife::IsSneaking(const ACharacter* Toy)
{
	const UShelfLifeWatchwork* W = Toy ? UShelfLifeWatchwork::Get(Toy) : nullptr;
	if (W && W->IsCarried(Toy)) return true;
	const APlayerController* PC = Toy ? Cast<APlayerController>(Toy->GetController()) : nullptr;
	return PC && (PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right) || PC->IsInputKeyDown(EKeys::LeftShift));
}
