#include "FX/ShelfLifeFX.h"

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
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsSubsystem.h"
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

void FShelfLifeFX::Sparkle(const UObject* Ctx, FVector At, FLinearColor Color, int32 Count, float Radius)
{
	// Playtest: "too many white trail particles - make it cute dust". Fewer, softer, slower puffs that drift up and
	// swell as they fade, tinted by the colour (no bright white bloom, no streaky trails).
	FParticleBurstParams B;
	B.Count = FMath::Max(1, Count / 2);
	B.SpawnRadius = Radius * .8f;
	B.Speed = FVector2D(15, 60);
	B.Life = FVector2D(.7f, 1.3f);
	B.Size = FVector2D(4.f, 8.f);
	B.EndSize = 1.8f;
	B.Color = FMath::Lerp(Color, ShelfLifeColors::Cream, .25f);
	B.EndColor = Color * .55f;
	B.Intensity = .18f;
	B.Gravity = -12;   // drifts up
	B.Drag = 3.f;
	AParticleBurstActor::Burst(Ctx, At, B);
}

void FShelfLifeFX::Click(const UObject* Ctx, FVector At, FVector Normal, FLinearColor Color)
{
	ARingPulseActor::Spawn(Ctx, At, Normal, 6, 80, .35f, Color, 6, .07f, .1f);
	FParticleBurstParams B;
	B.Shape = EParticleShape::Streak;
	B.Count = 14;
	B.Direction = Normal;
	B.Spread = 70;
	B.Speed = FVector2D(150, 420);
	B.Life = FVector2D(.15f, .3f);
	B.Size = FVector2D(2.f, 4.f);
	B.Stretch = .02f;
	B.Color = ShelfLifeColors::Gold;
	B.EndColor = Color;
	B.Drag = 4;
	AParticleBurstActor::Burst(Ctx, At, B);
}

void FShelfLifeFX::Dust(const UObject* Ctx, FVector At, float Radius, int32 Count)
{
	FParticleBurstParams D;
	D.Count = Count;
	D.Direction = FVector::UpVector;
	D.bPlanar = true;
	D.Spread = 12;
	D.Speed = FVector2D(Radius * .6f, Radius * 1.4f);
	D.Life = FVector2D(.4f, .8f);
	D.Size = FVector2D(Radius * .12f, Radius * .22f);
	D.Color = ShelfLifeColors::Cream;
	D.EndColor = ShelfLifeColors::Oak;
	D.Intensity = .08f;
	D.Drag = 3;
	D.EndSize = 1.6f;
	D.SpawnRadius = Radius * .2f;
	AParticleBurstActor::Burst(Ctx, At + FVector(0, 0, 4), D);
}

void FShelfLifeFX::Stomp(const UObject* Ctx, FVector At, float Radius)
{
	// Toy-box "POMF": one crisp golden shock ring and a soft cream wave hugging the floor, puffy dust
	// clouds rolling outward, a pop of paper stars + a few brass cogs hopping up, and warm twinkles.
	ARingPulseActor::Spawn(Ctx, At, FVector::UpVector, 10, Radius, .35f, ShelfLifeColors::Gold, 6, .025f, 0.f, ERingStyle::Plain);
	ARingPulseActor::Spawn(Ctx, At, FVector::UpVector, 5, Radius * .8f, .7f, ShelfLifeColors::Cream, 2.5f, .12f, 0.f, ERingStyle::Plain);
	FParticleBurstParams Puffs;
	Puffs.Count = 18;
	Puffs.Direction = FVector::UpVector;
	Puffs.bPlanar = true;
	Puffs.Spread = 8;
	Puffs.Speed = FVector2D(Radius * .9f, Radius * 1.6f);
	Puffs.Life = FVector2D(.5f, .9f);
	Puffs.Size = FVector2D(14, 24);
	Puffs.Color = ShelfLifeColors::Cream;
	Puffs.EndColor = ShelfLifeColors::Oak;
	Puffs.Intensity = .05f;
	Puffs.Drag = 4.5f;
	Puffs.EndSize = 1.8f;
	Puffs.SpawnRadius = 10;
	AParticleBurstActor::Burst(Ctx, At + FVector(0, 0, 8), Puffs);
	const FLinearColor Paper[] = { ShelfLifeColors::Berry, ShelfLifeColors::Mint, ShelfLifeColors::Gold, ShelfLifeColors::Sky };
	for (const FLinearColor& C : Paper)
	{
		FParticleBurstParams Pop;
		Pop.Shape = EParticleShape::Confetti;
		Pop.Count = 5;
		Pop.Spread = 35;
		Pop.Speed = FVector2D(250, 480);
		Pop.Life = FVector2D(.9f, 1.4f);
		Pop.Size = FVector2D(5, 8);
		Pop.Gravity = -900;
		Pop.Drag = 1.2f;
		Pop.Flutter = 120;
		Pop.EndSize = 1;
		Pop.Color = C;
		Pop.EndColor = C;
		AParticleBurstActor::Burst(Ctx, At + FVector(0, 0, 10), Pop);
	}
	FParticleBurstParams Cogs;
	Cogs.Shape = EParticleShape::Solid;
	Cogs.Count = 5;
	Cogs.Spread = 40;
	Cogs.Speed = FVector2D(220, 420);
	Cogs.Life = FVector2D(.8f, 1.1f);
	Cogs.Size = FVector2D(10, 16);
	Cogs.Gravity = -1300;
	Cogs.Drag = .5f;
	Cogs.EndSize = 1;
	AParticleBurstActor::Burst(Ctx, At + FVector(0, 0, 8), Cogs);
	Sparkle(Ctx, At + FVector(0, 0, 25), ShelfLifeColors::Gold, 16, Radius * .25f);
	if (auto* FX = UScreenEffectsSubsystem::Get(Ctx))
	{
		FX->PulseShockwave(At, .8f);
		FX->Shake(5, .35f);
		FX->KickFOV(-3, .25f);
	}
}

void FShelfLifeFX::Celebrate(const UObject* Ctx, FVector At)
{
	const FLinearColor Colors[] = { ShelfLifeColors::Berry, ShelfLifeColors::Mint, ShelfLifeColors::Gold, ShelfLifeColors::Plum, ShelfLifeColors::Sky };
	for (const FLinearColor& C : Colors)
	{
		FParticleBurstParams Paper;
		Paper.Shape = EParticleShape::Confetti;
		Paper.Count = 22;
		Paper.Direction = FVector::UpVector;
		Paper.Spread = 40;
		Paper.Speed = FVector2D(350, 800);
		Paper.Life = FVector2D(1.8f, 3.f);
		Paper.Size = FVector2D(10, 16);
		Paper.Gravity = -420;
		Paper.Drag = 1.4f;
		Paper.Flutter = 260;
		Paper.EndSize = 1;
		Paper.Color = C;
		Paper.EndColor = C;
		AParticleBurstActor::Burst(Ctx, At, Paper);
	}
	Sparkle(Ctx, At + FVector(0, 0, 60), ShelfLifeColors::Gold, 50, 80);
	ARingPulseActor::Spawn(Ctx, At, FVector::UpVector, 20, 400, 1.f, ShelfLifeColors::Gold, 6, .06f, .03f);
	if (auto* FX = UScreenEffectsSubsystem::Get(Ctx)) FX->Flash(ShelfLifeColors::Gold, .25f);
}

void FShelfLifeFX::Caught(const UObject* Ctx, FVector From, FVector To)
{
	Sparkle(Ctx, From + FVector(0, 0, 40), ShelfLifeColors::Berry, 40, 30);
	ARingPulseActor::Spawn(Ctx, From, FVector::UpVector, 10, 150, .5f, ShelfLifeColors::Berry, 10, .06f, .12f);
	ARingPulseActor::Spawn(Ctx, To, FVector::UpVector, 150, 10, .6f, ShelfLifeColors::Mint, 10, .06f, .12f);
	Sparkle(Ctx, To + FVector(0, 0, 40), ShelfLifeColors::Mint, 30, 30);
	if (auto* FX = UScreenEffectsSubsystem::Get(Ctx))
	{
		FX->Flash(ShelfLifeColors::Berry, .35f);
		FX->Shake(4, .3f);
	}
}

void FShelfLifeFX::TickPulse(const UObject* Ctx, FVector At, FLinearColor Color, float Radius)
{
	ARingPulseActor::Spawn(Ctx, At, FVector::UpVector, Radius * .2f, Radius, .5f, Color, 6, .05f, 0.f);
}
