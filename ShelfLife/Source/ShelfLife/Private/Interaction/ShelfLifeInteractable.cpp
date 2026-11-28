#include "Interaction/ShelfLifeInteractable.h"
#include "FX/MeshOverlay.h"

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

AShelfLifeInteractable::AShelfLifeInteractable()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

bool AShelfLifeInteractable::CanInteract(const ACharacter* User, bool bByChain) const
{
	const UShelfLifeWatchwork* W = Watchwork();
	if (!W || !User) return false;
	if (W->IsPip(User)) return bPipCanUse && !bByChain;
	if (W->IsTock(User)) return bByChain ? bChainTarget : (bTockCanUse || bChainTarget);
	return false;
}

void AShelfLifeInteractable::SetFocused(bool bFocused, bool bByChain)
{
	bHighlighted = bFocused;
	bHighlightChain = bFocused && bByChain;
	RefreshGlow();
}

void AShelfLifeInteractable::SetChainHint(bool bOn)
{
	if (bOn == bChainHint) return;
	bChainHint = bOn;
	RefreshGlow();
}

void AShelfLifeInteractable::RefreshGlow()
{
	// 3 = aimed chain target (strong gold), 2 = focused for E (mint), 1 = chain target in range (faint gold).
	const int32 Level = bHighlightChain ? 3 : bHighlighted ? 2 : bChainHint ? 1 : 0;
	if (Level == GlowLevel) return;
	GlowLevel = Level;
	if (Level == 3) Highlight.Apply(this, ShelfLifeColors::Gold, 1.f, this);
	else if (Level == 2) Highlight.Apply(this, ShelfLifeColors::Mint, .35f, this);
	else if (Level == 1) Highlight.Apply(this, ShelfLifeColors::Gold, .3f, this);   // a clear "this one" glow on approach
	else Highlight.Remove();
}

UShelfLifeWatchwork* AShelfLifeInteractable::Watchwork() const
{
	return UShelfLifeWatchwork::Get(this);
}
