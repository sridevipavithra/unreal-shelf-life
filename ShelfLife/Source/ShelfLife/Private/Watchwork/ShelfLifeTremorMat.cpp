#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Assets/SoundLibrary.h"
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
#include "FX/ShelfLifeFX.h"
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

#define LOCTEXT_NAMESPACE "ShelfLife"

AShelfLifeTremorMat::AShelfLifeTremorMat()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);      // walk ON it (its mesh uses its real surface as collision)
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);    // feet plant ON the mat (real-surface collision now - the old box lifted them)
	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetupAttachment(GetRootComponent());
	Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Zone->SetBoxExtent(FVector(200, 200, 120));
	Zone->SetRelativeLocation(FVector(0, 0, 100));
	Indicator = CreateDefaultSubobject<UPointLightComponent>(TEXT("Indicator"));
	Indicator->SetupAttachment(GetRootComponent());
	Indicator->SetRelativeLocation(FVector(0, 0, 40));
	Indicator->SetLightColor(ShelfLifeColors::Berry);
	Indicator->SetIntensity(0);
	Indicator->SetAttenuationRadius(350);
	Indicator->SetCastShadows(false);
}

void AShelfLifeTremorMat::BeginPlay()
{
	Super::BeginPlay();
	if (UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this)) W->RegisterDevice(this);
	if (Mesh->GetStaticMesh())
	{
		const FBox B = Mesh->GetStaticMesh()->GetBoundingBox();
		const float ZS = FMath::Max(.1f, GetActorScale3D().Z);   // the mat is flattened in the level: keep the zone 2.4 m tall
		Zone->SetBoxExtent(FVector(B.GetExtent().X, B.GetExtent().Y, 120.f / ZS));
		Zone->SetRelativeLocation(FVector(B.GetCenter().X, B.GetCenter().Y, 100.f / ZS));
	}
}

bool AShelfLifeTremorMat::Covers(const AActor* Toy) const
{
	if (!Toy || !Zone) return false;
	const FVector Local = Zone->GetComponentTransform().InverseTransformPosition(Toy->GetActorLocation());
	const FVector E = Zone->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= E.X && FMath::Abs(Local.Y) <= E.Y && FMath::Abs(Local.Z) <= E.Z;
}

bool AShelfLifeTremorMat::IsOnAnyMat(const AActor* Toy)
{
	if (!Toy || !Toy->GetWorld()) return false;
	for (TActorIterator<AShelfLifeTremorMat> It(Toy->GetWorld()); It; ++It) if (It->Covers(Toy)) return true;
	return false;
}

void AShelfLifeTremorMat::AddVibration(float Amount)
{
	Vibration += Amount;
}

void AShelfLifeTremorMat::Tick(float Dt)
{
	Super::Tick(Dt);
	UShelfLifeWatchwork* W = UShelfLifeWatchwork::Get(this);
	if (!W) return;
	for (ACharacter* Toy : W->GetToys())
	{
		if (W->IsCarried(Toy)) continue;
		const FVector Local = Zone->GetComponentTransform().InverseTransformPosition(Toy->GetActorLocation());
		const FVector E = Zone->GetUnscaledBoxExtent();
		if (FMath::Abs(Local.X) > E.X || FMath::Abs(Local.Y) > E.Y || FMath::Abs(Local.Z) > E.Z) continue;
		// Playtest: walking set it off (carried + key-taken thresholds dropped it below Pip's walk). Now the rule is
		// exactly what the hint says: sprinting (Shift / stick click) or very fast movement shakes it; walking never does.
		const float Speed = Toy->GetVelocity().Size2D();
		// Playtest rule: on the mat both toys move at a quarter speed; holding sneak (Pip: Space, Tock: B) keeps it
		// quiet, plain walking still rattles it.
		const bool bSneakHeld = ShelfLife::IsSneaking(Toy);
		// Playtest: ANY noise wakes the puck at once - a step without sneaking, or a jump / landing on the mat.
		const UCharacterMovementComponent* TM = Toy->GetCharacterMovement();
		if ((Speed > 8.f && !bSneakHeld) || (TM && TM->IsFalling() && FMath::Abs(TM->Velocity.Z) > 180.f))
		{
			Vibration = FMath::Max(Vibration, ReportThreshold + .05f);
		}
	}
	Vibration = FMath::Max(0.f, Vibration - Dt * .5f);
	Cooldown -= Dt;
	TickAge += Dt * (1.f + Vibration * 10.f);
	const float Blink = FMath::Frac(TickAge) < .15f ? 1.f : 0.f;
	Indicator->SetIntensity(Vibration > .05f ? Blink * (600.f + 2400.f * FMath::Min(Vibration, 1.f)) : 0.f);
	if (Vibration >= ReportThreshold && Cooldown <= 0)
	{
		Cooldown = 3.f;
		Vibration = .3f;
		W->ReportStimulus(EShelfLifeStimulus::Vibration, GetActorLocation(), .75f, TEXT("tremor mat"));
		USoundLibrary::PlayAt(this, TEXT("SFX_TremorMat_Tick"), GetActorLocation(), .8f, 1.2f);
		FShelfLifeFX::TickPulse(this, GetActorLocation(), ShelfLifeColors::Berry, 260);
		W->Message(LOCTEXT("MatRattle", "The tremor mat rattles - something will come and look!"), ShelfLifeColors::Berry, 3.f);
	}
}

#undef LOCTEXT_NAMESPACE
