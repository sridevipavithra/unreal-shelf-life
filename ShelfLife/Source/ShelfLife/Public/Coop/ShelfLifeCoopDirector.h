#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Coop/ShelfLifeInputConfig.h"
#include "ShelfLifeCoopDirector.generated.h"

class ACameraActor;
class ACharacter;
class APlayerController;
class AShelfLifeTockCharacter;
class AShelfLifeWindingKey;
class SWidget;
class UAudioComponent;
class UEnhancedInputComponent;
class UPointLightComponent;
class UShelfLifeCameraRigComponent;
class UShelfLifeFaceAnimatorComponent;
class UShelfLifeInputConfig;
class UShelfLifeInteractorComponent;
class UShelfLifeMusicComponent;
class USkeletalMesh;
class UTexture2D;
struct FShelfLifeLine;
struct FSlateBrush;

/** One line of a toy's objective checklist. */
struct FShelfLifeObjective
{
	FText Text;
	bool bDone = false;
	/** A short how-to under the objective. */
	FText Tip;
	/** Its trigger (usually the cutscene that introduces it) has fired: it is shown only then. */
	bool bReady = true;
};

/**
 * Runs a co-op session of the Clock Gallery in a level that uses the Game Animation Sample game mode:
 *  - turns player 1's sample character into Pip (retargeted motion-matched locomotion + Pip's abilities)
 *  - spawns Tock at the PlayerStart tagged "Tock"; Tab swaps toys solo, P / Start adds player 2 (split screen) as Tock
 *  - owns the session flow: start menu, intro cutscene, encounter beats, objectives, caught / retry
 *  - builds the input (UShelfLifeInputConfig) and one Slate HUD per local player
 * Cameras, faces and music are components (UShelfLifeCameraRigComponent, UShelfLifeFaceAnimatorComponent,
 * UShelfLifeMusicComponent). -ShelfLifeSmoke / -ShelfLifeDemo / -ShelfLifeSplitTest hand the session to automation
 * in the ShelfLifeDev module.
 *
 * Implementation is split by responsibility: ShelfLifeCoopDirector.cpp (session), ...Play.cpp (co-op rules),
 * ...HUD.cpp (HUD queries), ...Objectives.cpp, ...Narrative.cpp, ...Cinematics.cpp.
 */
UCLASS()
class SHELFLIFE_API AShelfLifeCoopDirector : public AActor
{
	GENERATED_BODY()

public:
	AShelfLifeCoopDirector();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Shelf Life")
	TSoftObjectPtr<USkeletalMesh> PipMesh;

	/** Pip's driver character is scaled so its capsule fits the toy (the visible mesh keeps its size). */
	UPROPERTY(EditAnywhere, Category = "Shelf Life")
	float PipActorScale = .5f;

	/** Both toys are drawn at this fraction of their authored size (the shop stays 4x real). */
	UPROPERTY(EditAnywhere, Category = "Shelf Life")
	float ToyScale = .6f;

	UPROPERTY(EditAnywhere, Category = "Shelf Life")
	float PipSpeedScale = .42f;

	/** Both toys' cameras and the detection shake. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf Life")
	TObjectPtr<UShelfLifeCameraRigComponent> CameraRig;

	/** Painted-face animation (blinks, lip-sync, reactions). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf Life")
	TObjectPtr<UShelfLifeFaceAnimatorComponent> FaceAnimator;

	/** Score and room tone. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf Life")
	TObjectPtr<UShelfLifeMusicComponent> Music;

	// ---- session state
	/** Start menu: 1 player (Tab switches toys) or 2 players split screen. */
	bool IsMenu() const { return bMenu; }
	void ChooseMode(bool bTwo);
	int32 NumPlayers() const { return Slots.Num(); }
	bool IsIntro() const { return bIntro; }
	bool IsBeat() const { return bBeat; }
	/** Any camera-owned moment (intro, an encounter beat, the caught screen, the menu): the gameplay HUD hides. */
	bool IsCinematic() const { return bIntro || bBeat || bGameOver || bMenu; }

	/** Launched with -ShelfLifeSmoke, -ShelfLifeDemo or -ShelfLifeSplitTest (automation: no menu, no music, soft catches). */
	bool IsScriptedRun() const { return bSmoke || bDemo || bSplitTest; }
	bool IsSmokeTest() const { return bSmoke; }
	bool IsDemoRun() const { return bDemo; }
	bool IsSplitTest() const { return bSplitTest; }

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnDirectorBeginPlay, AShelfLifeCoopDirector*);
	/** Broadcast at the end of BeginPlay (command-line switches parsed). Development modules attach automation here. */
	static FOnDirectorBeginPlay OnDirectorBeginPlay;

	// ---- caught: freeze, "You were caught", retry (ShelfLifeCoopDirectorCinematics.cpp)
	bool IsGameOver() const { return bGameOver; }
	float GetGameOverAge() const { return GameOverAge; }
	FText GetCaughtText() const;
	/** Reloads the level at the current room, skipping the intro and the beats already seen. */
	void Retry();

	// ---- narrative (ShelfLifeCoopDirectorNarrative.cpp)
	/** A cutscene, a line on screen, or lines waiting: new story moments and objective changes wait for it. */
	bool IsStoryBusy() const;
	/** Who says the current line ("Pip" / "Tock" / other): each split-screen half shows only its own toy's lines. */
	FString SubtitleSpeaker() const;
	FString CurrentIntroSpeaker() const;
	int32 GetIntroIndex() const { return IntroIndex; }
	FText IntroLine() const;
	FText IntroFooter() const;
	const FShelfLifeLine* CurrentLine() const;
	float LineAge() const;
	/** Subtitle for the line being spoken right now (empty when nobody talks). */
	FText Subtitle() const;
	FLinearColor SpeakerColor(const FString& Speaker) const;

	// ---- intro tour (ShelfLifeCoopDirectorCinematics.cpp)
	/** Watchwork tour (first intro line): caption for the device on screen. False when there is none. */
	bool GetTourCaption(FText& Title, FText& Body) const;
	bool IsTourTitle() const { return bIntro && IntroIndex == 0 && IntroAge < TourShot; }
	/** Seconds since the current tour name card slammed in (<0 = not yet). */
	float GetTourCardAge() const;

	// ---- objectives (ShelfLifeCoopDirectorObjectives.cpp)
	/** Pip's or Tock's checklist for the Clock Gallery, derived from the puzzle state. */
	void GetObjectives(bool bTock, TArray<FShelfLifeObjective>& Out) const;

	// ---- co-op rules (ShelfLifeCoopDirectorPlay.cpp)
	/** The key steps are under way (they update live, even during a line). */
	bool IsKeyPhaseLive() const;

	// ---- HUD queries, per local player (ShelfLifeCoopDirectorHUD.cpp)
	FText GetToyName(const APlayerController* PC) const;
	FText GetToySubtitle(const APlayerController* PC) const;
	FString PortraitIcon(const APlayerController* PC) const;
	bool HasKey(const APlayerController* PC) const;
	bool IsTockView(const APlayerController* PC) const;
	bool IsSharedKeyboardP2(const APlayerController* PC) const;
	bool IsActionReady(const APlayerController* PC, EShelfLifeAction Action) const;
	FText ActionCooldownText(const APlayerController* PC, EShelfLifeAction Action) const;
	FString WatchworkDeviceIcon() const;
	FString WatchworkAlertIcon() const;
	FText GetHint(const APlayerController* PC) const;
	FText GetPrompt(const APlayerController* PC) const;
	/** Key shown with the prompt: E use, RMB chain (gamepad: X / RT). */
	FText GetPromptKey(const APlayerController* PC) const;
	float GetSuspicion(const APlayerController* PC) const;
	FText GetWatchworkText() const;
	FLinearColor GetWatchworkColor() const;
	float GetMeter() const;
	FText GetMeterText() const;
	FText GetHelp(const APlayerController* PC) const;
	bool IsHelpVisible() const { return bHelp; }
	/** The device watching this player's toy right now: label, bearing relative to the view (degrees, 0 = straight
	 *  ahead, + = right), suspicion 0..1 and an icon. False when nothing sees them. */
	bool GetThreat(const APlayerController* PC, FText& Label, float& Bearing, float& Level, FString& Icon) const;
	/** Crosshair for whoever controls Tock's chain (Tock, or Pip while Tock rides). */
	bool WantsCrosshair(const APlayerController* PC) const;
	/** The chain target this player would hook right now (null if none in the crosshair). */
	AActor* GetChainLock(const APlayerController* PC) const;
	/** A timed hold in progress (time lock, chain hold on the Lensling): where, and how much is left (1 -> 0). */
	bool GetTimedHold(FVector& At, float& Fraction) const;
	/** A subtle key prompt that comes with a voice line about a mechanic. */
	bool GetMechanicHint(const APlayerController* PC, FText& Key, FText& Text, float& Age) const;
	static FString MessageIcon(const FLinearColor& Color);
	/** Slate brush for an icon texture (cached; the textures are kept alive by the director). */
	const FSlateBrush* IconBrush(const FString& Name, float Size);

private:
	/** One local player: controller, input component, HUD widget, and the pawn it last controlled. */
	struct FSlot
	{
		TWeakObjectPtr<APlayerController> PC;
		TWeakObjectPtr<UEnhancedInputComponent> Input;
		TSharedPtr<SWidget> HUD;
		TWeakObjectPtr<APawn> Pawn;
		bool bTockContext = false;
	};

	/** A "villain intro": the first time a guard (or a key device / an opening gate) comes into view, play stops for a
	 *  short shot of it with its name card and one short line, then control comes straight back. */
	struct FBeat
	{
		TWeakObjectPtr<AActor> Target;
		FName Id;
		FText Title, Body, Line;
		FString Speaker;
		bool bGuard = true;
		float Size = 60.f;
		float MinLength = 3.f;
	};

	// ---- session (ShelfLifeCoopDirector.cpp)
	void Setup();
	void BuildInput();
	void SpawnTock();
	void AddSlot(APlayerController* PC);
	void UpdateSlot(FSlot& Slot);
	void OnAction(TWeakObjectPtr<APlayerController> PC, EShelfLifeAction Action);
	void SwapToy(APlayerController* PC);
	void JoinPlayerTwo();
	AShelfLifeTockCharacter* P2Tock() const;
	void UpdatePipCamera(APlayerController* PC, float Dt);
	void TickMusic();
	void TickFaces(float Dt);
	/** Who is speaking right now and which line (LOCTEXT key); both empty when nobody talks. */
	void GetSpokenLine(FString& OutSpeaker, FString& OutKey) const;
	/** Detection camera shake (replaces alert text): grows while a device watches, jolts on a catch. */
	void TickShake(float Dt);

	TArray<FSlot> Slots;
	TWeakObjectPtr<ACharacter> Pip;
	TWeakObjectPtr<AShelfLifeTockCharacter> Tock;

	UPROPERTY()
	TObjectPtr<UShelfLifeInputConfig> InputConfig;

	/** Tock is drawn smaller than Pip (he rides on Pip's back). */
	UPROPERTY(EditAnywhere, Category = "Shelf Life")
	float TockScale = .45f;

	bool bReady = false;
	bool bHelp = false;
	bool bMenu = false;
	bool bTwoPlayers = false;
	/** Seconds before setup is attempted (the sample spawns its pawn a moment after BeginPlay). */
	float SetupDelay = .3f;
	/** Guards stay blind for this long after control is handed to the players. */
	float GraceLeft = 3.f;

	// ---- automation switches (the automation itself lives in the ShelfLifeDev module, never in Shipping)
	bool bSmoke = false;
	bool bDemo = false;
	bool bSplitTest = false;
	/** Frames the demo run captured (fixed 30 fps game time); the voice-over log is keyed to it. */
	int32 DemoFrame = 0;
	/** A camera an automation component is framing a shot with: Pip's follow camera leaves that view alone. */
	TWeakObjectPtr<AActor> ScriptedCamera;
	/** Set by the split-screen test to aim player 2's camera itself. */
	bool bHoldTockCamera = false;
	friend class UShelfLifeSmokeTestComponent;
	friend class UShelfLifeDemoAutopilotComponent;
	friend class UShelfLifeSplitTestComponent;

	// ---- co-op rules (ShelfLifeCoopDirectorPlay.cpp)
	/** Tock's interactor when he rides on this pawn (Pip) and has a chain target in view - E goes to the chain. */
	UShelfLifeInteractorComponent* RiderChain(const APawn* Pawn) const;
	int32 TockHopState() const;
	static bool IsGrappleOnly(const AActor* Device);
	/** Mushroom jump: Tock springs straight up off Pip's cap and lands back on it. */
	void TickMushroom();
	/** The cap jump is the way to the key: the open cabinet with the key still inside. */
	bool KeyJumpTime() const;
	/** The key, step by step: 0 not yet / done, 1 Tock hops on, 2 Pip walks under the cabinet, 3 Tock jumps and grabs. */
	int32 KeyPhase() const;
	/** Tock rides Pip in the hall before the brake is held - he needs to hop off to chain it. */
	bool NeedHopOff() const;
	/** Pip is by the purple wall (before the hall) - where hopping on is needed. */
	bool AtCrossingWall() const;
	AShelfLifeWindingKey* GrabbableKey() const;
	bool TockHop();
	void TickChainGlow();
	APlayerController* TockAimPC() const;
	static FText LockName(const AActor* Actor);

	bool bMushroom = false;
	float MushroomFromZ = 0.f;
	double MushroomStart = 0.0;
	/** Hop prompts teach once (playtest), then stay out of the way. */
	bool bHopOnTaught = false;
	bool bHopOffTaught = false;
	/** RT grapple / LT let-go prompts teach once (playtest), then stay hidden. */
	bool bGrappleTaught = false;
	bool bReleaseTaught = false;
	bool bEverCarried = false;
	bool bChainTargetInView = false;
	bool bLockTargetInView = false;
	/** What Y would freeze right now - marked in the world (cyan light + sparkles) and named in Tock's prompt. */
	TWeakObjectPtr<AActor> LockTarget;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> LockMarker;
	float LockMarkerClock = 0.f;

	// ---- HUD (ShelfLifeCoopDirectorHUD.cpp)
	/** Key label for a Tock action: the controller button in two-player, the keyboard key solo. */
	FText TockKey(const TCHAR* Keyboard, const TCHAR* Pad) const { return FText::FromString(Slots.Num() > 1 ? Pad : Keyboard); }
	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> IconRefs;
	/** Mechanic hint shown with a line. Pop-up hints are off since playtest round 3 (each objective carries its own
	 *  tip); Hint() is kept as the single place to turn them back on. For: 0 both players, 1 Pip's screen, 2 Tock's. */
	void Hint(const FText& Key, const FText& Text, uint8 For = 0) {}
	FText HintKey, HintText;
	float HintAge = 99.f;
	uint8 HintFor = 0;

	// ---- objectives and guidance (ShelfLifeCoopDirectorObjectives.cpp)
	/** Finds the Clock Gallery's puzzle pieces once (brake, crank, cabinet, shutter, Lensling, gravity wall, gates). */
	void FindPuzzle();
	/** Route progress (which hall the toys have reached) for the checklist. */
	void TickRoute();
	/** Guide wisps stream from each toy to its next objective (or the device being talked about). */
	void TickGuide(float Dt);
	AActor* ObjectiveTarget(bool bTock) const;
	AActor* LineTarget() const;
	/** Whimsical ambient VFX (fairy motes, paw sparkles). */
	void TickWhimsy(float Dt);

	TWeakObjectPtr<AActor> BrakeRef, CrankRef, CabinetRef, ShutterRef, LensRef, ZoneRef;
	TArray<TWeakObjectPtr<AActor>> GateRefs;
	bool bReachedHall = false;
	bool bReachedRun = false;
	bool bPastSentry = false;
	float GuideClock = 0.f;
	float WhimsyClock = 0.f;
	float StepClock = 0.f;

	// ---- narrative / FTUE (ShelfLifeCoopDirectorNarrative.cpp)
	void BuildStory();
	void AdvanceIntro();
	void EndIntro();
	void TickStory(float Dt);
	/** True the first time it is called for Beat (each story moment plays once). */
	bool Once(FName Beat);
	void Say(const FString& Who, const FText& Text);
	/** Plays VO_<Key>_<Speaker> (stopping the previous line); returns its length, 0 if no recording exists. */
	float PlayVoice(const FString& Key, const FString& Speaker);
	bool IsSubtitleUp() const;
	/** Intro staging: hesitant steps, glances and turns while they talk (nobody stands frozen). */
	void StageIntro(float Dt);

	bool bIntro = true;
	int32 IntroIndex = 0;
	float IntroAge = 0.f;
	float StoryClock = 0.f;
	TArray<TPair<FString, FText>> IntroLines;
	TSet<FName> Told;
	UPROPERTY()
	TObjectPtr<UAudioComponent> Voice;
	int32 IntroVoiceIndex = -1;
	float IntroVoiceLength = 0.f;
	FVector PipHome = FVector::ZeroVector;
	FVector TockHome = FVector::ZeroVector;
	FVector StageGoal = FVector::ZeroVector;
	int32 StagedLine = -1;
	bool bStagePip = true;
	FVector EstablishDir = FVector::ZeroVector;
	FRotator PipFacing;
	FRotator TockFacing;

	// ---- cinematics: intro cutscene, Watchwork tour, encounter beats, caught (ShelfLifeCoopDirectorCinematics.cpp)
	void UpdateCinematic(float Dt);
	/** Watchwork tour while the narrator opens: establishing shot, then each guard, the goal and the exit. */
	bool UpdateTour(APlayerController* PC, float Dt);
	/** Lens look for every cutscene shot: shallow depth of field on the subject + vignette. */
	void CineLens(float FocusDistance, float FOV);
	int32 TourIndex() const { return FMath::FloorToInt(IntroAge / TourShot) - 1; }
	void TickBeats(float Dt);
	void StartBeat(const FBeat& B);
	void UpdateBeat(APlayerController* PC, float Dt);
	void EndBeat();
	/** Freezes (or releases) every guard and the toys while a beat or the caught screen holds the camera. */
	void Freeze(bool bOn);
	void TickGameOver(float Dt);

	UPROPERTY()
	TObjectPtr<ACameraActor> CineCam;
	int32 CineShot = -1;
	int32 CineAngle = -1;
	float CineFree = 1.f;
	FVector CineLook = FVector::ZeroVector;
	/** Seconds per tour stop. */
	static constexpr float TourShot = 4.f;
	TArray<TWeakObjectPtr<AActor>> TourStops;
	int32 LastFlashShot = -99;
	int32 TourDirFor = -99;
	FVector TourDir = FVector::ForwardVector;
	bool bBeat = false;
	FBeat Beat;
	float BeatAge = 0.f;
	FVector BeatStartLook = FVector::ZeroVector;
	FVector BeatVantage = FVector::ZeroVector;
	FVector BeatCenter = FVector::ZeroVector;
	FRotator BeatStartRot;
	TSet<FName> SeenBeats;
	TArray<TWeakObjectPtr<AActor>> Frozen;
	bool bGameOver = false;
	bool bRetry = false;
	float GameOverAge = 0.f;
};
