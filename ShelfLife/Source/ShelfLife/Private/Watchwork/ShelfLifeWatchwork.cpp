#include "Watchwork/ShelfLifeWatchwork.h"
#include "Puzzle/ShelfLifeWindingKey.h"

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
#include "FX/ScreenEffectsSubsystem.h"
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
#include "Puzzle/ShelfLifeSafeDisplay.h"
#include "Retargeter/IKRetargeter.h"
#include "ShelfLifeColors.h"
#include "ShelfLifeLog.h"
#include "UObject/ConstructorHelpers.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

UShelfLifeWatchwork* UShelfLifeWatchwork::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UShelfLifeWatchwork>() : nullptr;
}

bool UShelfLifeWatchwork::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

double UShelfLifeWatchwork::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

TArray<ACharacter*> UShelfLifeWatchwork::GetToys() const
{
	TArray<ACharacter*> Out;
	if (Pip.IsValid()) Out.Add(Pip.Get());
	if (Tock.IsValid()) Out.Add(Tock.Get());
	return Out;
}

bool UShelfLifeWatchwork::IsCarried(const ACharacter* Toy) const
{
	return Toy && Toy == Tock.Get() && Pip.IsValid() && Toy->GetAttachParentActor() == Pip.Get();
}

void UShelfLifeWatchwork::Tick(float Dt)
{
	const float T = Now();
	for (int32 I = Ledger.Num() - 1; I >= 0; --I)
	{
		Ledger[I].Confidence -= Dt * .12f;
		if (Ledger[I].Confidence <= .05f) Ledger.RemoveAt(I);
	}
	Messages.RemoveAll([T](const FShelfLifeMessage& M) { return M.Expires < T; });
	// Stale banter is dropped: a queued line that waited over 4 s describes something the players already passed.
	for (int32 I = Lines.Num() - 1; I >= 1; --I)
	{
		if (!Lines[I].bStarted && T - Lines[I].QueuedAt > 4.0) Lines.RemoveAt(I);
	}
	if (Lines.Num())
	{
		LineAge += Dt;
		if (LineAge > Lines[0].Duration)
		{
			Lines.RemoveAt(0);
			LineAge = 0;
		}
	}
	// Suspicion falls for any toy no device is watching; a full meter is a (recoverable) catch.
	for (ACharacter* Toy : GetToys())
	{
		const double* Seen = SeenAt.Find(Toy);
		float S = GetSuspicion(Toy);
		if (!Seen || T - *Seen > .15) S -= Dt * .4f;
		SetSuspicion(Toy, S);
		if (GetSuspicion(Toy) >= 1.f)
		{
			const FString* By = SeenBy.Find(Toy);
			Catch(Toy, By ? *By : TEXT("The Watchwork"));
		}
	}
	float MaxSusp = 0;
	for (const auto& Pair : Suspicion) MaxSusp = FMath::Max(MaxSusp, Pair.Value);
	Alertness = MaxSusp;
	WorstState = FrameState;
	WorstDevice = FrameDevice.IsEmpty() ? TEXT("Lensling") : FrameDevice;
	FrameState = EShelfLifeDeviceState::Dormant;
	FrameDevice.Reset();
	if (auto* FX = UScreenEffectsSubsystem::Get(this))
	{
		FX->RequestAlert(FMath::Clamp((Alertness - .3f) / .7f, 0.f, 1.f));
	}
}

void UShelfLifeWatchwork::ReportStimulus(EShelfLifeStimulus Type, FVector Location, float Confidence, const FString& Source)
{
	FShelfLifeClue Clue;
	Clue.Type = Type;
	Clue.Location = Location;
	Clue.Time = Now();
	Clue.Confidence = FMath::Clamp(Confidence, 0.f, 1.f);
	Clue.Source = Source;
	Ledger.Add(Clue);
	if (Ledger.Num() > 64) Ledger.RemoveAt(0);
	UE_LOG(LogShelfLife, Verbose, TEXT("Watchwork clue %d from %s at %s (%.2f)"), static_cast<int32>(Type), *Source, *Location.ToCompactString(), Confidence);
}

bool UShelfLifeWatchwork::GetBestClue(FVector From, float Range, FShelfLifeClue& Out) const
{
	float Best = 0;
	const float T = Now();
	for (const FShelfLifeClue& C : Ledger)
	{
		if (FVector::Dist(C.Location, From) > Range) continue;
		const float Score = C.Confidence * FMath::Clamp(1.f - (T - C.Time) / 10.f, .1f, 1.f);
		if (Score > Best)
		{
			Best = Score;
			Out = C;
		}
	}
	return Best > .2f;
}

int32 UShelfLifeWatchwork::CountRecentDecoysNear(FVector Location, float Radius, float Seconds) const
{
	int32 N = 0;
	for (const FShelfLifeClue& C : Ledger)
	{
		if (C.Type == EShelfLifeStimulus::Decoy && Now() - C.Time < Seconds && FVector::Dist(C.Location, Location) < Radius) ++N;
	}
	return N;
}

void UShelfLifeWatchwork::SetGazeShadow(UBoxComponent* Box, bool bActive)
{
	if (bActive) Shadows.AddUnique(Box);
	else Shadows.Remove(Box);
}

bool UShelfLifeWatchwork::IsInGazeShadow(FVector Point) const
{
	for (const TWeakObjectPtr<UBoxComponent>& Box : Shadows)
	{
		if (!Box.IsValid()) continue;
		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
		const FVector E = Box->GetUnscaledBoxExtent();
		if (FMath::Abs(Local.X) <= E.X && FMath::Abs(Local.Y) <= E.Y && FMath::Abs(Local.Z) <= E.Z) return true;
	}
	return false;
}

float UShelfLifeWatchwork::GetSuspicion(const ACharacter* Toy) const
{
	const float* V = Suspicion.Find(Toy);
	return V ? *V : 0.f;
}

void UShelfLifeWatchwork::SetSuspicion(const ACharacter* Toy, float Value)
{
	Suspicion.Add(Toy, FMath::Clamp(Value, 0.f, 1.f));
}

void UShelfLifeWatchwork::Notice(ACharacter* Toy, float Amount, const FString& By, const AActor* Source)
{
	if (!Toy || bEscaped || bCaught || bHold) return;
	if (Source && Source->CustomTimeDilation < .01f) return;   // a frozen (time-locked / paused) device sees nothing
	// Grace: the first moment of being seen only warns (the HUD points at the watcher) before it really counts.
	const double* Last = SeenAt.Find(Toy);
	const bool bFresh = !Last || Now() - *Last > .5;
	if (bFresh) FirstSeen.Add(Toy, Now());
	const double* First = FirstSeen.Find(Toy);
	const float Ramp = First ? FMath::Clamp(float(Now() - *First) / .8f, .15f, 1.f) : 1.f;
	SetSuspicion(Toy, GetSuspicion(Toy) + Amount * Ramp);
	SeenAt.Add(Toy, Now());
	SeenBy.Add(Toy, By);
	SeenByActor.Add(Toy, Source);
}

const AActor* UShelfLifeWatchwork::GetWatcher(const ACharacter* Toy) const
{
	const double* Seen = SeenAt.Find(Toy);
	if (!Seen || Now() - *Seen > .25) return nullptr;
	const TWeakObjectPtr<const AActor>* A = SeenByActor.Find(Toy);
	return A ? A->Get() : nullptr;
}

FString UShelfLifeWatchwork::GetWatcherName(const ACharacter* Toy) const
{
	const double* Seen = SeenAt.Find(Toy);
	const FString* By = SeenBy.Find(Toy);
	return Seen && By && Now() - *Seen < .25 ? *By : FString();
}

void UShelfLifeWatchwork::ReportState(EShelfLifeDeviceState State, const FString& Name)
{
	if (static_cast<uint8>(State) >= static_cast<uint8>(FrameState) || FrameDevice.IsEmpty())
	{
		if (static_cast<uint8>(State) > static_cast<uint8>(FrameState) || FrameDevice.IsEmpty()) FrameDevice = Name;
		FrameState = State;
	}
}

void UShelfLifeWatchwork::Catch(ACharacter* Toy, const FString& By)
{
	if (!Toy || bEscaped || bCaught) return;
	if (bCatchEndsRun)
	{
		// Game over (only once the suspicion meter is full): everything stops where it is;
		// the director shows the caught screen and a retry.
		bCaught = true;
		CaughtBy = By;
		CaughtByActor = GetWatcher(Toy);
		++Catches;
		FShelfLifeFX::Caught(this, Toy->GetActorLocation(), Toy->GetActorLocation());
		UE_LOG(LogShelfLife, Log, TEXT("Watchwork: %s caught by %s - run over"), *Toy->GetName(), *By);
		return;
	}
	// A carried Tock goes back with Pip.
	ACharacter* Rider = (IsPip(Toy) && Tock.IsValid() && IsCarried(Tock.Get())) ? Tock.Get() : nullptr;
	const FVector From = Toy->GetActorLocation();
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<AShelfLifeSafeDisplay> It(GetWorld()); It; ++It)
	{
		const float D = FVector::DistSquared(It->GetActorLocation(), From);
		if (D < BestDist) { BestDist = D; Best = *It; }
	}
	if (!Best)
	{
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It) { Best = *It; break; }
	}
	const FVector To = Best ? Best->GetActorLocation() + FVector(0, 0, Toy->GetSimpleCollisionHalfHeight() + 5) : From;
	if (Key.IsValid() && Key->GetCarrier() == Toy)
	{
		Key->Drop(Best ? Best->GetActorLocation() + Best->GetActorForwardVector() * 60 + FVector(0, 0, 10) : From);
		Message(LOCTEXT("KeyDropped", "The winding key fell at the display - grab it again!"), ShelfLifeColors::Gold);
	}
	Toy->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	if (Best) Toy->SetActorRotation(FRotator(0, Best->GetActorRotation().Yaw, 0));
	if (UCharacterMovementComponent* Move = Toy->GetCharacterMovement())
	{
		Move->StopMovementImmediately();
	}
	FShelfLifeFX::Caught(this, From, To);
	for (auto& Pair : Suspicion) Pair.Value = 0;
	++Catches;
	Message(FText::Format(LOCTEXT("Caught", "{0} caught {1}! Back to the safe display."), FText::FromString(By),
		FText::FromString(IsPip(Toy) ? (Rider ? TEXT("Pip and Tock") : TEXT("Pip")) : TEXT("Tock"))), ShelfLifeColors::Berry, 4.f);
	UE_LOG(LogShelfLife, Log, TEXT("Watchwork: %s caught by %s (catch #%d)"), *Toy->GetName(), *By, Catches);
}

void UShelfLifeWatchwork::AddMeter(float Amount, const TCHAR* Why)
{
	const float Before = TimeMeter;
	TimeMeter = FMath::Clamp(TimeMeter + Amount, 0.f, 1.f);
	if (TimeMeter > Before + .01f)
	{
		UE_LOG(LogShelfLife, Verbose, TEXT("Time meter +%.2f (%s) -> %.2f"), TimeMeter - Before, Why, TimeMeter);
	}
}

bool UShelfLifeWatchwork::SpendMeter(float Amount)
{
	if (TimeMeter + KINDA_SMALL_NUMBER < Amount) return false;
	TimeMeter -= Amount;
	return true;
}

void UShelfLifeWatchwork::Say(const FString& Speaker, const FText& Text)
{
	FShelfLifeLine L;
	L.Speaker = Speaker;
	L.Text = Text;
	L.Duration = 2.4f + Text.ToString().Len() * .045f;
	L.Key = FTextInspector::GetKey(Text).Get(FString());
	L.QueuedAt = Now();
	Lines.Add(L);
	UE_LOG(LogShelfLife, Log, TEXT("%s: %s"), *Speaker, *Text.ToString());
}

void UShelfLifeWatchwork::Message(const FText& Text, FLinearColor Color, float Seconds)
{
	// Playtest: "too much info" - no pop-up messages; the voice-over, objectives (with tips) and prompts carry it.
	UE_LOG(LogShelfLife, Verbose, TEXT("[Message] %s"), *Text.ToString());
	if (!bShowMessages) return;
	Messages.RemoveAll([&Text](const FShelfLifeMessage& M) { return M.Text.EqualTo(Text); });
	FShelfLifeMessage M;
	M.Text = Text;
	M.Color = Color;
	M.Expires = Now() + Seconds;
	M.Start = Now();
	Messages.Add(M);
	if (Messages.Num() > 3) Messages.RemoveAt(0);
	UE_LOG(LogShelfLife, Verbose, TEXT("HUD: %s"), *Text.ToString());
}

bool UShelfLifeWatchwork::IsPip(const AActor* Actor) const
{
	return Actor && Actor == Pip.Get();
}

bool UShelfLifeWatchwork::IsTock(const AActor* Actor) const
{
	return Actor && Actor == Tock.Get();
}

#undef LOCTEXT_NAMESPACE
