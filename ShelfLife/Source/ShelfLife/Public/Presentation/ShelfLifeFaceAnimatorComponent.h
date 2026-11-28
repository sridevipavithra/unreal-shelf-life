#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShelfLifeFaceAnimatorComponent.generated.h"

class ACharacter;
class AShelfLifeTockCharacter;
class UShelfLifeWatchwork;
class USkeletalMeshComponent;
class USoundWave;

/** Eye cells of the painted face atlas (material parameter EyeCell). */
namespace ShelfLife::FaceCell
{
	constexpr int32 EyeOpen = 0;
	constexpr int32 EyeBlink = 2;
	constexpr int32 EyeHappy = 3;
	constexpr int32 EyeSurprised = 4;
}

/**
 * Animates Pip's and Tock's painted faces (material parameters EyeCell / MouthCell on the toy meshes): blinks,
 * lip-sync from the voice-over's loudness envelope (with a natural flap when no envelope arrives), an expression
 * that opens each line, and reactions to game events (key taken, escape, being watched).
 */
UCLASS(ClassGroup = (ShelfLife))
class SHELFLIFE_API UShelfLifeFaceAnimatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShelfLifeFaceAnimatorComponent();

	/**
	 * Per frame. Speaker ("Pip" / "Tock" / other) and LineKey identify the line being spoken right now (empty when
	 * nobody talks); the line key picks the opening expression.
	 */
	void UpdateFaces(float DeltaTime, ACharacter* Pip, AShelfLifeTockCharacter* Tock, const FString& Speaker, const FString& LineKey, const UShelfLifeWatchwork* Watchwork);

	/** Holds an eye expression (ShelfLife::FaceCell) on either face for Seconds. */
	void Express(bool bPip, bool bTock, int32 EyeCell, float Seconds);

	/** A new voice line starts: forget the previous line's loudness until its own envelope arrives. */
	void ResetVoiceEnvelope() { VoiceEnvelopeAge = 10.f; }

	/** Bound to the voice-over audio component's envelope: drives the speaking mouth. */
	UFUNCTION()
	void OnVoiceEnvelope(const USoundWave* Wave, const float Value);

private:
	struct FFaceState
	{
		float BlinkIn = 2.f;
		float BlinkLeft = 0.f;
		float MouthHold = 0.f;
		float ExpressionLeft = 0.f;
		int32 Expression = 0;
		int32 Mouth = 0;
		int32 Eye = 0;
	};

	void UpdateFace(FFaceState& Face, USkeletalMeshComponent* Mesh, bool bTalking, float DeltaTime);

	FFaceState PipFace;
	FFaceState TockFace;
	float VoiceEnvelope = 0.f;
	float VoiceEnvelopeAge = 10.f;
	float TalkClock = 0.f;
	FString LastLineKey;
	bool bLastKeyTaken = false;
	bool bLastEscaped = false;
};
