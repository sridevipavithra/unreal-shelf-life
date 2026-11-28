#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "ShelfLifeColors.h"
#include "ShelfLifeWatchwork.generated.h"

class AActor;
class ACharacter;
class AShelfLifeWindingKey;
class UBoxComponent;
class UObject;

UCLASS()
class SHELFLIFE_API UShelfLifeWatchwork : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static UShelfLifeWatchwork* Get(const UObject* WorldContext);
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UShelfLifeWatchwork, STATGROUP_Tickables); }

	// ---- toys
	TWeakObjectPtr<ACharacter> Pip;
	TWeakObjectPtr<ACharacter> Tock;
	TArray<ACharacter*> GetToys() const;
	bool IsPip(const AActor* Actor) const;
	bool IsTock(const AActor* Actor) const;
	/** Tock riding on Pip counts as part of Pip for sensors. */
	bool IsCarried(const ACharacter* Toy) const;

	// ---- clue ledger
	void ReportStimulus(EShelfLifeStimulus Type, FVector Location, float Confidence, const FString& Source);
	const TArray<FShelfLifeClue>& GetLedger() const { return Ledger; }
	/** Strongest recent clue a device at From could investigate (within Range). */
	bool GetBestClue(FVector From, float Range, FShelfLifeClue& Out) const;
	int32 CountRecentDecoysNear(FVector Location, float Radius, float Seconds) const;

	// ---- gaze shadows (pendulum brake etc.)
	void SetGazeShadow(UBoxComponent* Box, bool bActive);
	bool IsInGazeShadow(FVector Point) const;

	// ---- devices (time lock targets, HUD)
	TArray<TWeakObjectPtr<AActor>> Devices;
	void RegisterDevice(AActor* Device) { Devices.AddUnique(Device); }
	/** Highest alert any device currently shows (for HUD/screen tint). 0..1 */
	float Alertness = 0;
	EShelfLifeDeviceState WorstState = EShelfLifeDeviceState::Scanning;
	float GetSuspicion(const ACharacter* Toy) const;
	void SetSuspicion(const ACharacter* Toy, float Value);
	TMap<TWeakObjectPtr<const ACharacter>, float> Suspicion;
	/** A device saw this toy this frame: raise suspicion (decay happens centrally when nobody sees it). */
	void Notice(ACharacter* Toy, float Amount, const FString& By, const AActor* Source = nullptr);
	/** Which device is watching this toy right now (null when unseen) - drives the HUD threat pointer. */
	const AActor* GetWatcher(const ACharacter* Toy) const;
	FString GetWatcherName(const ACharacter* Toy) const;
	/** Devices report their state every tick; the HUD shows the most alarmed one. */
	void ReportState(EShelfLifeDeviceState State, const FString& Name);
	FString WorstDevice = TEXT("Lensling");

	// ---- objective
	TWeakObjectPtr<AShelfLifeWindingKey> Key;
	bool bKeyTaken = false;
	bool bEscaped = false;
	int32 Catches = 0;
	/** Getting caught ends the run (game over screen + retry) instead of returning the toys to a safe display. */
	bool bCatchEndsRun = false;
	bool bCaught = false;
	/** Guards see nothing while true (intro, cinematic beats, the first moments after control is handed over). */
	bool bHold = false;
	/** Tock's time lock works only once he has picked up the time spring (by the tremor mat). */
	bool bTimeLockUnlocked = false;
	/** Pop-up messages are off (playtest); kept for debugging. */
	bool bShowMessages = false;
	/** When Tock last sprang off Pip's mushroom cap (the only jump high enough for the key). */
	double MushroomJumpAt = -100.0;
	/** One player: Tock always rides on Pip's cap (no put-down, no swap) - his chain / time lock work from there. */
	bool bSolo = true;
	/** Autopilot / smoke test: carrying allowed anywhere. */
	bool bFreeCarry = false;
	FString CaughtBy;
	TWeakObjectPtr<const AActor> CaughtByActor;

	/** Returns a caught toy to the nearest safe display (Docs/04 fairness: never an instant fail). */
	void Catch(ACharacter* Toy, const FString& By);

	// ---- shared time meter (Docs/05): refilled by coordinated actions, not by waiting
	float TimeMeter = 1.f;
	void AddMeter(float Amount, const TCHAR* Why);
	bool SpendMeter(float Amount);

	// ---- HUD messages
	void Message(const FText& Text, FLinearColor Color = ShelfLifeColors::Cream, float Seconds = 3.5f);
	const TArray<FShelfLifeMessage>& GetMessages() const { return Messages; }
	/** Queue a spoken line (voice-over + subtitle in every player's view). */
	void Say(const FString& Speaker, const FText& Text);
	const FShelfLifeLine* CurrentLine() const { return Lines.Num() ? &Lines[0] : nullptr; }
	float GetLineAge() const { return LineAge; }
	TArray<FShelfLifeLine> Lines;
	float LineAge = 0;
	double Now() const;

private:
	TMap<TWeakObjectPtr<ACharacter>, double> SeenAt;
	TMap<TWeakObjectPtr<ACharacter>, double> FirstSeen;
	TMap<TWeakObjectPtr<ACharacter>, FString> SeenBy;
	TMap<TWeakObjectPtr<ACharacter>, TWeakObjectPtr<const AActor>> SeenByActor;
	EShelfLifeDeviceState FrameState = EShelfLifeDeviceState::Scanning;
	FString FrameDevice;
	TArray<FShelfLifeClue> Ledger;
	TArray<TWeakObjectPtr<UBoxComponent>> Shadows;
	TArray<FShelfLifeMessage> Messages;
};
