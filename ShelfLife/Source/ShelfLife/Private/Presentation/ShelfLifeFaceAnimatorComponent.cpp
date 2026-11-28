#include "Presentation/ShelfLifeFaceAnimatorComponent.h"

#include "Animation/RetargetedVisualLibrary.h"
#include "Characters/ShelfLifePipAbilityComponent.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Watchwork/ShelfLifeWatchwork.h"

namespace ShelfLife::FaceAnimator::Private
{
	/** Voice lines (LOCTEXT keys) that open with a happy or a surprised face. */
	const TSet<FString>& HappyLines()
	{
		static const TSet<FString> Lines = { TEXT("N3"), TEXT("N4"), TEXT("XC2"), TEXT("XB2"), TEXT("XKY"), TEXT("XTP"), TEXT("XE1"), TEXT("XE2"), TEXT("XG0"), TEXT("XG1") };
		return Lines;
	}

	const TSet<FString>& SurprisedLines()
	{
		static const TSet<FString> Lines = { TEXT("N1"), TEXT("N2"), TEXT("XP1"), TEXT("XL1"), TEXT("XM1"), TEXT("XCA"), TEXT("XGT"), TEXT("XLB") };
		return Lines;
	}

	/** Mouth cells of the painted face atlas (material parameter MouthCell). */
	constexpr int32 MouthClosed = 0;
	constexpr int32 MouthSmall = 1;
	constexpr int32 MouthWide = 2;
	constexpr int32 MouthRound = 3;
}

UShelfLifeFaceAnimatorComponent::UShelfLifeFaceAnimatorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;   // driven by the director
}

void UShelfLifeFaceAnimatorComponent::OnVoiceEnvelope(const USoundWave* Wave, const float Value)
{
	VoiceEnvelope = Value;
	VoiceEnvelopeAge = 0.f;
}

void UShelfLifeFaceAnimatorComponent::Express(bool bPip, bool bTock, int32 EyeCell, float Seconds)
{
	for (FFaceState* Face : { bPip ? &PipFace : nullptr, bTock ? &TockFace : nullptr })
	{
		if (Face)
		{
			Face->Expression = EyeCell;
			Face->ExpressionLeft = Seconds;
		}
	}
}

void UShelfLifeFaceAnimatorComponent::UpdateFaces(float DeltaTime, ACharacter* Pip, AShelfLifeTockCharacter* Tock, const FString& Speaker, const FString& LineKey,
	const UShelfLifeWatchwork* Watchwork)
{
	using namespace ShelfLife::FaceAnimator::Private;
	using namespace ShelfLife::FaceCell;
	if (!Pip || !Tock)
	{
		return;
	}
	TalkClock += DeltaTime;
	VoiceEnvelopeAge += DeltaTime;
	UShelfLifePipAbilityComponent* PipAbilities = Pip->FindComponentByClass<UShelfLifePipAbilityComponent>();

	// Each line opens with a matching expression on the speaker's face.
	if (!LineKey.IsEmpty() && LineKey != LastLineKey)
	{
		const bool bPipSpeaks = Speaker == TEXT("Pip");
		const bool bTockSpeaks = Speaker == TEXT("Tock");
		if (HappyLines().Contains(LineKey))
		{
			Express(bPipSpeaks, bTockSpeaks, EyeHappy, 1.1f);
		}
		else if (SurprisedLines().Contains(LineKey))
		{
			Express(bPipSpeaks, bTockSpeaks, EyeSurprised, 1.4f);
		}
	}
	LastLineKey = LineKey;
	const bool bPipTalks = Speaker == TEXT("Pip");
	const bool bTockTalks = Speaker == TEXT("Tock");
	if (PipAbilities)
	{
		PipAbilities->bTalking = bPipTalks;
	}
	Tock->bTalking = bTockTalks;

	// Game events: key, escape, being watched.
	if (Watchwork)
	{
		auto ReactBoth = [this, PipAbilities, Tock](bool bHappy)
		{
			if (PipAbilities)
			{
				PipAbilities->React(bHappy);
			}
			Tock->React(bHappy);
			Express(true, true, bHappy ? EyeHappy : EyeSurprised, bHappy ? 1.6f : 1.4f);
		};
		if (Watchwork->bKeyTaken && !bLastKeyTaken)
		{
			ReactBoth(true);
		}
		if (Watchwork->bEscaped && !bLastEscaped)
		{
			ReactBoth(true);
		}
		bLastKeyTaken = Watchwork->bKeyTaken;
		bLastEscaped = Watchwork->bEscaped;
		if (Watchwork->GetWatcher(Pip) && PipFace.ExpressionLeft <= 0.f)
		{
			Express(true, Watchwork->IsCarried(Tock), EyeSurprised, .4f);
		}
		if (Watchwork->GetWatcher(Tock) && TockFace.ExpressionLeft <= 0.f)
		{
			Express(false, true, EyeSurprised, .4f);
		}
	}
	UpdateFace(PipFace, URetargetedVisualLibrary::GetVisual(Pip), bPipTalks, DeltaTime);
	UpdateFace(TockFace, Tock->GetMesh(), bTockTalks, DeltaTime);
}

void UShelfLifeFaceAnimatorComponent::UpdateFace(FFaceState& Face, USkeletalMeshComponent* Mesh, bool bTalking, float DeltaTime)
{
	using namespace ShelfLife::FaceAnimator::Private;
	using namespace ShelfLife::FaceCell;
	if (!Mesh)
	{
		return;
	}
	// Eyes: the held expression, else open with a blink every few seconds.
	Face.ExpressionLeft = FMath::Max(0.f, Face.ExpressionLeft - DeltaTime);
	Face.BlinkIn -= DeltaTime;
	if (Face.BlinkIn <= 0.f)
	{
		Face.BlinkLeft = .13f;
		Face.BlinkIn = FMath::FRandRange(2.2f, 5.f);
	}
	Face.BlinkLeft = FMath::Max(0.f, Face.BlinkLeft - DeltaTime);
	const int32 Eye = Face.ExpressionLeft > 0.f ? Face.Expression : (Face.BlinkLeft > 0.f ? EyeBlink : EyeOpen);

	// Mouth: the voice-over's loudness (envelope follower), or a natural-looking flap if no envelope arrives.
	Face.MouthHold -= DeltaTime;
	if (Face.MouthHold <= 0.f)
	{
		int32 Mouth = MouthClosed;
		if (bTalking)
		{
			const float Level = VoiceEnvelopeAge < .25f ? VoiceEnvelope * 3.f
				: FMath::Clamp(.35f + .45f * FMath::PerlinNoise1D(TalkClock * 9.f) + .2f * FMath::Sin(TalkClock * 23.f), 0.f, 1.f);
			Mouth = Level < .12f ? MouthClosed : Level < .3f ? MouthSmall : Level < .55f ? (FMath::RandBool() ? MouthSmall : MouthRound) : MouthWide;
		}
		else if (Face.ExpressionLeft > 0.f && Face.Expression == EyeSurprised)
		{
			Mouth = MouthRound;   // surprised "o"
		}
		Face.Mouth = Mouth;
		Face.MouthHold = bTalking ? .07f : .2f;
	}
	if (Eye != Face.Eye)
	{
		Mesh->SetScalarParameterValueOnMaterials(TEXT("EyeCell"), static_cast<float>(Eye));
	}
	Mesh->SetScalarParameterValueOnMaterials(TEXT("MouthCell"), static_cast<float>(Face.Mouth));
	Face.Eye = Eye;
}
