#include "Presentation/ShelfLifeMusicComponent.h"

#include "Assets/SoundLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

namespace ShelfLife::Music
{
	const FName IntroTheme(TEXT("MUS_Intro_Theme"));
	const FName SneakLoop(TEXT("MUS_Sneak_Loop"));
	const FName EscapeWin(TEXT("MUS_Escape_Win"));
	const FName AlertSting(TEXT("MUS_Alert_Sting"));
	const FName RoomTone(TEXT("AMB_ClockGallery_Loop"));
}

UShelfLifeMusicComponent::UShelfLifeMusicComponent()
{
	PrimaryComponentTick.bCanEverTick = false;   // driven by the director
}

void UShelfLifeMusicComponent::SetTrack(FName Track, float Volume)
{
	if (CurrentTrack == Track)
	{
		return;
	}
	CurrentTrack = Track;
	if (Music)
	{
		Music->FadeOut(1.5f, 0.f);
		Music = nullptr;
	}
	if (USoundBase* Sound = USoundLibrary::GetMusic(Track))
	{
		Music = UGameplayStatics::SpawnSound2D(this, Sound, Volume, 1.f, 0.f, nullptr, false, false);
		if (Music)
		{
			Music->FadeIn(1.5f, Volume);
		}
	}
}

void UShelfLifeMusicComponent::UpdateMusic(const FShelfLifeMusicState& State)
{
	using namespace ShelfLife::Music;
	// Room tone: the clock shop ticking under everything.
	if (!Ambience)
	{
		if (USoundBase* Room = USoundLibrary::GetSound(RoomTone))
		{
			if (USoundWave* Wave = Cast<USoundWave>(Room))
			{
				Wave->bLooping = true;
			}
			Ambience = UGameplayStatics::SpawnSound2D(this, Room, .22f, 1.f, 0.f, nullptr, false, false);
		}
	}
	if (State.bEscaped)
	{
		if (!bWinPlayed)
		{
			bWinPlayed = true;
			SetTrack(EscapeWin, .5f);
		}
		return;
	}
	if (State.bTitle)
	{
		SetTrack(IntroTheme, .35f);
	}
	else
	{
		SetTrack(SneakLoop, .25f);
	}
	if (Music && CurrentTrack == SneakLoop)
	{
		Music->SetVolumeMultiplier(State.bDucked ? .45f : 1.f);
	}
	// A sting when a guard is about to spot someone (not on every flicker of suspicion).
	const double Now = GetWorld()->GetTimeSeconds();
	if (!State.bGameOver && Now - AlertStingAt > AlertStingCooldown && State.WorstSuspicion > AlertStingSuspicion)
	{
		AlertStingAt = Now;
		if (USoundBase* Sting = USoundLibrary::GetMusic(AlertSting))
		{
			UGameplayStatics::PlaySound2D(this, Sting, .5f);
		}
	}
}
