#include "Assets/SoundLibrary.h"

#include "Components/AudioComponent.h"
#include "GameCoreSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UObject/Package.h"

namespace UE::GameCore::Private
{
	USoundBase* LoadSoundFrom(const FString& Folder, FName Name)
	{
		const FString Asset = Name.ToString();
		return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Folder, *Asset, *Asset), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

USoundAttenuation* USoundLibrary::GetSharedAttenuation()
{
	static TWeakObjectPtr<USoundAttenuation> Cached;
	if (!Cached.IsValid())
	{
		const UGameCoreSettings& Settings = UGameCoreSettings::Get();
		USoundAttenuation* Attenuation = NewObject<USoundAttenuation>(GetTransientPackage(), TEXT("GameCoreSharedAttenuation"));
		Attenuation->AddToRoot();   // shared for the whole session
		Attenuation->Attenuation.bAttenuate = true;
		Attenuation->Attenuation.bSpatialize = true;
		Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		Attenuation->Attenuation.AttenuationShapeExtents = FVector(Settings.SoundInnerRadius);
		Attenuation->Attenuation.FalloffDistance = Settings.SoundFalloffDistance;
		Cached = Attenuation;
	}
	return Cached.Get();
}

USoundBase* USoundLibrary::GetSound(FName Name)
{
	if (Name.IsNone())
	{
		return nullptr;
	}
	static TMap<FName, TWeakObjectPtr<USoundBase>> Cache;
	if (const TWeakObjectPtr<USoundBase>* Hit = Cache.Find(Name); Hit && Hit->IsValid())
	{
		return Hit->Get();
	}
	USoundBase* Sound = UE::GameCore::Private::LoadSoundFrom(UGameCoreSettings::Get().SoundEffectsFolder, Name);
	Cache.Add(Name, Sound);
	return Sound;
}

USoundBase* USoundLibrary::GetMusic(FName Name)
{
	if (Name.IsNone())
	{
		return nullptr;
	}
	USoundBase* Sound = UE::GameCore::Private::LoadSoundFrom(UGameCoreSettings::Get().MusicFolder, Name);
	if (USoundWave* Wave = Cast<USoundWave>(Sound); Wave && Name.ToString().EndsWith(TEXT("_Loop")))
	{
		Wave->bLooping = true;
	}
	return Sound;
}

void USoundLibrary::PlayAt(const UObject* WorldContext, FName Name, FVector Location, float Volume, float Pitch)
{
	if (USoundBase* Sound = GetSound(Name))
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, GetSharedAttenuation());
	}
}

void USoundLibrary::Play2D(const UObject* WorldContext, FName Name, float Volume, float Pitch)
{
	if (USoundBase* Sound = GetSound(Name))
	{
		UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume, Pitch);
	}
}

UAudioComponent* USoundLibrary::PlayLoop(USceneComponent* AttachTo, FName Name, float Volume)
{
	USoundBase* Sound = AttachTo ? GetSound(Name) : nullptr;
	if (!Sound)
	{
		return nullptr;
	}
	if (USoundWave* Wave = Cast<USoundWave>(Sound))
	{
		Wave->bLooping = true;
	}
	return UGameplayStatics::SpawnSoundAttached(Sound, AttachTo, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
		false, Volume, 1.f, 0.f, GetSharedAttenuation(), nullptr, false);
}
