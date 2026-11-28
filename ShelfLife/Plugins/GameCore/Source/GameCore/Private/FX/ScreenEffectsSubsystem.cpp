#include "FX/ScreenEffectsSubsystem.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameCoreSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace UE::GameCore::Private
{
	constexpr float ShockwaveSeconds = .65f;
}

UScreenEffectsSubsystem* UScreenEffectsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UScreenEffectsSubsystem>() : nullptr;
}

bool UScreenEffectsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void UScreenEffectsSubsystem::EnsureVolume()
{
	if (Volume && Material)
	{
		return;
	}
	UWorld* World = GetWorld();
	UMaterialInterface* Base = UGameCoreSettings::Load(UGameCoreSettings::Get().ScreenEffectsMaterial);
	if (!World || !World->HasBegunPlay() || !Base)
	{
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Volume = World->SpawnActor<APostProcessVolume>(Spawn);
	if (!Volume)
	{
		return;
	}
	Volume->bUnbound = true;
	Volume->Priority = 1000.f;
	Volume->BlendWeight = 1.f;
	Material = UMaterialInstanceDynamic::Create(Base, Volume);
	Volume->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Material));
}

void UScreenEffectsSubsystem::SetEnabled(bool bEnabled)
{
	if (Volume)
	{
		Volume->BlendWeight = bEnabled ? 1.f : 0.f;
	}
}

void UScreenEffectsSubsystem::PulseShockwave(const FVector& WorldLocation, float Strength)
{
	ShockWorld = WorldLocation;
	ShockAge = 0.f;
	ShockStrength = Strength;
}

void UScreenEffectsSubsystem::PulseGravity(float Duration)
{
	GravityAge = 0.f;
	GravityDuration = FMath::Max(.1f, Duration);
}

void UScreenEffectsSubsystem::Flash(const FLinearColor& Color, float Amount)
{
	FlashColor = Color;
	FlashAmount = FMath::Max(FlashAmount, Amount);
}

void UScreenEffectsSubsystem::Shake(float Amplitude, float Duration)
{
	const float Remaining = ShakeAmplitude * FMath::Max(0.f, 1.f - ShakeTime / ShakeDuration);
	if (Amplitude >= Remaining)
	{
		ShakeAmplitude = Amplitude;
		ShakeTime = 0.f;
		ShakeDuration = FMath::Max(.05f, Duration);
	}
}

void UScreenEffectsSubsystem::KickFOV(float Degrees, float Duration)
{
	FOVKick = Degrees;
	FOVAge = 0.f;
	FOVDuration = FMath::Max(.05f, Duration);
}

void UScreenEffectsSubsystem::Tick(float DeltaTime)
{
	using namespace UE::GameCore::Private;
	EnsureVolume();

	// Sustained looks ease toward this frame's strongest request, then the requests reset.
	Speed = FMath::FInterpTo(Speed, SpeedTarget, DeltaTime, SpeedTarget > Speed ? 8.f : 4.f);
	Rewind = FMath::FInterpTo(Rewind, RewindTarget, DeltaTime, 6.f);
	Lock = FMath::FInterpTo(Lock, LockTarget, DeltaTime, 5.f);
	Alert = FMath::FInterpTo(Alert, AlertTarget, DeltaTime, 4.f);
	SpeedTarget = RewindTarget = LockTarget = AlertTarget = 0.f;

	ShockAge += DeltaTime;
	GravityAge += DeltaTime;
	FOVAge += DeltaTime;
	ShakeTime += DeltaTime;
	ShakeClock += DeltaTime;
	FlashAmount = FMath::FInterpTo(FlashAmount, 0.f, DeltaTime, 6.f);

	const float ShockT = FMath::Clamp(ShockAge / ShockwaveSeconds, 0.f, 1.f);
	const float GravityT = FMath::Clamp(GravityAge / GravityDuration, 0.f, 1.f);
	const float Gravity = GravityAge < GravityDuration ? FMath::Sin(GravityT * PI) * (GravityT < .5f ? 1.f : .6f) : 0.f;

	// Shake: decaying sum of incommensurate sines (reads as organic, never loops visibly).
	const float ShakeStrength = ShakeTime < ShakeDuration ? ShakeAmplitude * FMath::Square(1.f - ShakeTime / ShakeDuration) : 0.f;
	ShakeOffset = FVector(0.f, FMath::Sin(ShakeClock * 71.f) + .5f * FMath::Sin(ShakeClock * 133.f), FMath::Sin(ShakeClock * 89.f + 1.3f)) * ShakeStrength;

	// FOV kick: fast attack over the first 20%, eased release.
	const float FOVT = FOVAge / FOVDuration;
	FOVOffset = FOVAge < FOVDuration ? FOVKick * (FOVT < .2f ? FOVT / .2f : FMath::Square(1.f - (FOVT - .2f) / .8f)) : 0.f;

	if (!Material)
	{
		return;
	}
	FVector2D ScreenUV(.5f, .5f);
	if (ShockAge < ShockwaveSeconds)
	{
		if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			int32 Width = 0, Height = 0;
			PC->GetViewportSize(Width, Height);
			FVector2D Screen;
			if (Width > 0 && Height > 0 && PC->ProjectWorldLocationToScreen(ShockWorld, Screen, true))
			{
				ScreenUV = FVector2D(Screen.X / Width, Screen.Y / Height);
			}
		}
	}
	Material->SetScalarParameterValue(TEXT("Speed"), Speed);
	Material->SetScalarParameterValue(TEXT("Rewind"), Rewind);
	Material->SetScalarParameterValue(TEXT("TimeLock"), Lock);
	Material->SetScalarParameterValue(TEXT("Alert"), Alert);
	Material->SetScalarParameterValue(TEXT("Gravity"), Gravity);
	Material->SetScalarParameterValue(TEXT("Shock"), ShockAge < ShockwaveSeconds ? ShockStrength * (1.f - ShockT) : 0.f);
	Material->SetScalarParameterValue(TEXT("ShockRadius"), (1.f - FMath::Pow(1.f - ShockT, 2.f)) * 1.1f);
	Material->SetVectorParameterValue(TEXT("ShockCenter"), FLinearColor(ScreenUV.X, ScreenUV.Y, 0.f, 0.f));
	Material->SetScalarParameterValue(TEXT("Flash"), FlashAmount);
	Material->SetVectorParameterValue(TEXT("FlashColor"), FlashColor);
}
