#include "UI/SShelfLifeHUD.h"

#include "Characters/ShelfLifePipAbilityComponent.h"
#include "Characters/ShelfLifeTockCharacter.h"
#include "Characters/ShelfLifeWindUpDecoy.h"
#include "FX/ShelfLifeFX.h"
#include "Interaction/ShelfLifeInteractable.h"
#include "Interaction/ShelfLifeInteractorComponent.h"
#include "Puzzle/ShelfLifeCrank.h"
#include "Puzzle/ShelfLifeGate.h"
#include "Puzzle/ShelfLifeGravityZone.h"
#include "Puzzle/ShelfLifeKeyCabinet.h"
#include "Puzzle/ShelfLifeLaserLever.h"
#include "Puzzle/ShelfLifeLaserTrap.h"
#include "Puzzle/ShelfLifePendulumBrake.h"
#include "Puzzle/ShelfLifeSafeDisplay.h"
#include "Puzzle/ShelfLifeShutter.h"
#include "Puzzle/ShelfLifeShutterHandle.h"
#include "Puzzle/ShelfLifeTimeSpring.h"
#include "Puzzle/ShelfLifeWindingKey.h"
#include "ShelfLifeColors.h"
#include "Time/ShelfLifeRewindComponent.h"
#include "Time/ShelfLifeTimePowers.h"
#include "Watchwork/ShelfLifeLenslingCamera.h"
#include "Watchwork/ShelfLifeSensorPuck.h"
#include "Watchwork/ShelfLifeStealthLibrary.h"
#include "Watchwork/ShelfLifeTremorMat.h"
#include "Watchwork/ShelfLifeWatchwork.h"
#include "Watchwork/ShelfLifeWatchworkTypes.h"
#include "GameFramework/Character.h"
#include "Animation/RetargetPoseAnimInstance.h"
#include "Animation/RetargetedVisualLibrary.h"
#include "Assets/IconLibrary.h"
#include "Assets/SoundLibrary.h"
#include "FX/AfterimageActor.h"
#include "FX/AlertBubbleComponent.h"
#include "FX/ParticleBurstActor.h"
#include "FX/RingPulseActor.h"
#include "FX/ScreenEffectsCameraModifier.h"
#include "FX/ScreenEffectsSubsystem.h"
#include "FX/VisionConeComponent.h"
#include "FX/WorldIconMarker.h"
#include "Props/SwingingPropActor.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/PlatformMisc.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SLeafWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "UI/SShelfLifeRadial.h"

#define LOCTEXT_NAMESPACE "ShelfLife"

TSharedRef<STextBlock> SShelfLifeHUD::Txt(int32 Size, TAttribute<FText> Value, TAttribute<FSlateColor> Color, const TCHAR* Weight, float Wrap, ETextJustify::Type Justify)
{
	return SNew(STextBlock).Font(ShelfLifeHUDStyle::Font(Size, Weight)).Text(Value).ColorAndOpacity(Color)
		.WrapTextAt(Wrap).Justification(Justify)
		.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(ShelfLifeHUDStyle::Shadow);
}

void SShelfLifeHUD::Construct(const FArguments& Args)
{
	using namespace ShelfLifeHUDStyle;
	Director = Args._Director;
	PC = Args._PC;
	FrameBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, .14f), 12.f, FLinearColor(1.f, .97f, .92f, .9f), 2.f);
	KeyBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, .18f), 5.f, FLinearColor(1.f, .97f, .92f, .85f), 1.5f);
	TrackBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, .25f), 4.f, FLinearColor(1.f, .97f, .92f, .7f), 1.2f);
	GoldBrush = MakeShared<FSlateRoundedBoxBrush>(ShelfLifeColors::Gold, 3.f);
	BerryBrush = MakeShared<FSlateRoundedBoxBrush>(ShelfLifeColors::Berry, 3.f);
	IntroBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, 1.f), 0.f);
	CheckedBrush = MakeShared<FSlateRoundedBoxBrush>(ShelfLifeColors::Gold, 3.f, FLinearColor(1.f, .97f, .92f, .85f), 1.5f);
	RingBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, 0), 11.f, FLinearColor::White, 2.f);
	CircleBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(.06f, .04f, .08f, .6f), 32.f, FLinearColor::White, 2.5f);
	DotBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, 2.f);
	LockBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, 0), 29.f, FLinearColor::White, 3.f);
	ButtonNormal = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0, 0, 0, .35f), 10.f, FLinearColor(ShelfLifeColors::Gold), 2.f);
	ButtonHover = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(.25f, .12f, .02f, .6f), 10.f, FLinearColor(1.f, .9f, .5f, 1.f), 3.f);
	RetryStyle = FButtonStyle().SetNormal(*ButtonNormal).SetHovered(*ButtonHover).SetPressed(*ButtonHover)
		.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
	auto D = [this]() { return Director.Get(); };
	auto Icon = [this](TFunction<FString()> Name, float Size)
	{
		return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			[
				SNew(SImage).Image_Lambda([this, Name, Size]() { return Director.IsValid() ? Director->IconBrush(Name(), Size) : nullptr; })
			];
	};
	auto Lambda = [](TFunction<FText()> F) { return TAttribute<FText>::CreateLambda(MoveTemp(F)); };

	// ---- ability bars
	struct FSlotDef { const TCHAR* Icon; EShelfLifeAction Action; const TCHAR* Key; const TCHAR* P2Key; };
	const FSlotDef PipSlots[] = { { TEXT("Ab_Interact"), EShelfLifeAction::Interact, TEXT("E"), TEXT("E") },
		{ TEXT("Ab_Stomp"), EShelfLifeAction::Ability, TEXT("X"), TEXT("X") }, { TEXT("Ab_Dodge"), EShelfLifeAction::Dodge, TEXT("V"), TEXT("V") },
	};   // (chain and time lock are Tock's - Pip never uses them)
	const FSlotDef TockSlots[] = { { TEXT("Ab_Chain"), EShelfLifeAction::Chain, TEXT("RMB"), TEXT("U") },
		{ TEXT("Ab_Brace"), EShelfLifeAction::Ability, TEXT("X"), TEXT("O") }, { TEXT("Ab_TimeLock"), EShelfLifeAction::TimeLock, TEXT("Q"), TEXT("Y") },
	};
	auto AddSlot = [this, &Icon, &Lambda](TSharedRef<SHorizontalBox> Bar, const FSlotDef& Def)
	{
		const FString IconName = Def.Icon;
		const EShelfLifeAction Action = Def.Action;
		const FString Key = Def.Key, P2Key = Def.P2Key;
		Bar->AddSlot().AutoWidth().Padding(5, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
					.ColorAndOpacity_Lambda([this, Action]() { return FLinearColor(1, 1, 1, Director.IsValid() && !Director->IsActionReady(PC.Get(), Action) ? .35f : 1.f); })
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SBox).WidthOverride(54).HeightOverride(54)[SNew(SBorder).BorderImage(FrameBrush.Get())]]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Icon([IconName]() { return IconName; }, 38)]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					Txt(16, Lambda([this, Action]() { return Director.IsValid() ? Director->ActionCooldownText(PC.Get(), Action) : FText::GetEmpty(); }))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
			[
				Txt(11, Lambda([this, Key, P2Key]() { return FText::FromString(Director.IsValid() && Director->IsSharedKeyboardP2(PC.Get()) ? P2Key : Key); }),
					FSlateColor(ShelfLifeHUDStyle::Soft))
			]
		];
	};
	TSharedRef<SHorizontalBox> PipBar = SNew(SHorizontalBox);
	TSharedRef<SHorizontalBox> TockBar = SNew(SHorizontalBox);
	for (const FSlotDef& S : PipSlots) AddSlot(PipBar, S);
	for (const FSlotDef& S : TockSlots) AddSlot(TockBar, S);
	// Solo: both bars, the toy you're driving lit. Split screen: each player sees only their own toy's bar.
	auto BarVisibility = [this, D](bool bTock)
	{
		if (!D() || D()->IsCinematic() || !D()->IsHelpVisible()) return EVisibility::Collapsed;   // H shows / hides the controls
		return D()->NumPlayers() > 1 && D()->IsTockView(PC.Get()) != bTock ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
	};
	auto BarOpacity = [this, D](bool bTock) { return FLinearColor(1, 1, 1, D() && D()->IsTockView(PC.Get()) == bTock ? 1.f : .38f); };
	auto BarTitle = [this, D](bool bTock)
	{
		const bool bActive = D() && D()->IsTockView(PC.Get()) == bTock;
		const FString Name = bTock ? TEXT("TOCK") : TEXT("PIP");
		return FText::FromString(bActive || !D() || D()->NumPlayers() > 1 ? Name : Name + TEXT("   Tab"));
	};
	auto MakeBar = [&](bool bTock, TSharedRef<SHorizontalBox> Bar)
	{
		return SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
			.Visibility_Lambda([BarVisibility, bTock]() { return BarVisibility(bTock); })
			.ColorAndOpacity_Lambda([BarOpacity, bTock]() { return BarOpacity(bTock); })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(bTock ? HAlign_Right : HAlign_Left).Padding(6, 0, 6, 6)
				[Txt(12, Lambda([BarTitle, bTock]() { return BarTitle(bTock); }), FSlateColor(bTock ? TockColor : PipColor))]
				+ SVerticalBox::Slot().AutoHeight()[Bar]
			];
	};

	ChildSlot
	[
		SNew(SOverlay)
		.RenderTransform_Lambda([D]() { return FSlateRenderTransform(FScale2D(D() && D()->NumPlayers() > 1 && !D()->IsCinematic() ? .8f : 1.f)); })
		// ---- top-left (playtest): just the two toys as round avatars (the one you control bright), and the
		//      current objective under them. No names, taglines, meter labels or full checklist.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 18)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([D]() { return D() && !D()->IsCinematic() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
				[SNew(SBox).Visibility_Lambda([this]() { return AvatarShown(false) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Avatar(false, Icon)]]
				+ SHorizontalBox::Slot().AutoWidth()
				[SNew(SBox).Visibility_Lambda([this]() { return AvatarShown(true) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Avatar(true, Icon)]]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 8, 0, 0)
			[Txt(10, Lambda([this, D]() { return D() && D()->IsHelpVisible() ? D()->GetHelp(PC.Get()) : FText::GetEmpty(); }), FSlateColor(Soft), TEXT("Regular"))]
		]
		// (full checklists kept for split screen only: each player sees their own under their avatar row)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(28, 150, 0, 0)
		[
			SAssignNew(PipObjectives, SVerticalBox).Visibility(EVisibility::Collapsed)
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 28, 28, 0)
		[
			SAssignNew(TockObjectives, SVerticalBox).Visibility(EVisibility::Collapsed)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 8)
		[
			SNew(SBox).Visibility_Lambda([D]() { return D() && !D()->IsCinematic() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[Txt(9, Lambda([this, D]() { return D() ? D()->GetHint(PC.Get()) : FText::GetEmpty(); }), FSlateColor(FLinearColor(1.f, .93f, .82f, .55f)), TEXT("Regular"))]
		]
		// ---- threat pointer: the watching device's icon circles the screen centre toward where it is,
		//      plus a wordless detection meter (fills as it grows suspicious; the camera shakes with it)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(48).HeightOverride(48)
			.Visibility_Lambda([this, D]() { FText L; float B, V; FString I; return D() && D()->GetThreat(PC.Get(), L, B, V, I) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransform_Lambda([this, D]()
			{
				FText L; float B = 0, V = 0; FString I;
				if (D()) D()->GetThreat(PC.Get(), L, B, V, I);
				const float R = FMath::DegreesToRadians(B);
				return FSlateRenderTransform(FVector2D(FMath::Sin(R) * 210.f, -FMath::Cos(R) * 150.f));
			})
			[
				SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
				.ColorAndOpacity_Lambda([this, D]() { FText L; float B, V = 0; FString I; if (D()) D()->GetThreat(PC.Get(), L, B, V, I);
					return FMath::Lerp(FLinearColor::White, ShelfLifeColors::Berry, FMath::Clamp(V * 1.5f, 0.f, 1.f)) * FLinearColor(1, 1, 1, .6f + .4f * FMath::Abs(FMath::Sin(Clock * 6.f))); })
				[Icon([this, D]() { FText L; float B, V; FString I; return D() && D()->GetThreat(PC.Get(), L, B, V, I) ? I : FString(); }, 48)]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0, 200, 0, 0))
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([this, D]() { FText L; float B, V; FString I; return D() && D()->GetThreat(PC.Get(), L, B, V, I) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBox).WidthOverride(240).HeightOverride(10)[SNew(SBorder).BorderImage(TrackBrush.Get())]]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(2, 0)
				[
					SNew(SBox).HeightOverride(6).WidthOverride_Lambda([this, D]() { FText L; float B, V = 0; FString I; if (D()) D()->GetThreat(PC.Get(), L, B, V, I); return FOptionalSize(236.f * V); })
					[SNew(SBorder).BorderImage(BerryBrush.Get())]
				]
			]
		]
		// ---- interaction prompt
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0, 0, 0, 210))
		[
			SNew(SHorizontalBox)
			.RenderTransformPivot(FVector2D(.5f, .5f))
			.RenderTransform_Lambda([this]() { return FSlateRenderTransform(FScale2D(1.f + .025f * FMath::Sin(Clock * 4.f))); })
			.Visibility_Lambda([this, D]() { return D() && !D()->IsCinematic() && !D()->GetPrompt(PC.Get()).IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(KeyBrush.Get()).Padding(FMargin(8, 1))
				[Txt(14, Lambda([this, D]() { return D() ? D()->GetPromptKey(PC.Get()) : FText::GetEmpty(); }))]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0)
			[Icon([this, D]() { return D() && D()->IsTockView(PC.Get()) ? FString(TEXT("Ab_Chain")) : FString(TEXT("Ab_Interact")); }, 26)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[Txt(17, Lambda([this, D]() { return D() ? D()->GetPrompt(PC.Get()) : FText::GetEmpty(); }))]
		]
		// ---- ability bars: Pip bottom-left, Tock bottom-right
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(24, 0, 0, 22)[MakeBar(false, PipBar)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 24, 22)[MakeBar(true, TockBar)]
		// ---- objective: bottom-left of each player's half, with a checkbox (playtest)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(28, 0, 0, 104))
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([this, D]() { return D() && !D()->IsCinematic() && !CurrentObjective().IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			// New objective: slides in from the left with a little overshoot and a pop, so the change is noticed.
			.RenderTransformPivot(FVector2D(0.f, .5f))
			.RenderTransform_Lambda([this]()
			{
				CurrentObjective();
				if (bShownDone)   // done: a happy pop, then slide out to the left
				{
					const float Age = float(FPlatformTime::Seconds() - ShownDoneAt);
					const float Out = FMath::Clamp((Age - 1.2f) / .4f, 0.f, 1.f);
					const float Pop = 1.f + .12f * FMath::Sin(FMath::Clamp(Age / .35f, 0.f, 1.f) * PI);
					return FSlateRenderTransform(FScale2D(Pop), FVector2D(-120.f * Out * Out, 0.f));
				}
				const float T = ObjAnim();
				const float Ease = 1.f - FMath::Pow(1.f - T, 3.f);
				const float Pop = 1.f + .25f * FMath::Sin(T * PI) * (1.f - T * .5f);
				const float Breathe = 1.f + .025f * FMath::Sin(float(FPlatformTime::Seconds()) * 3.2f) * T;   // slow scale up/down
				return FSlateRenderTransform(FScale2D(Pop * Breathe), FVector2D(-60.f * (1.f - Ease), 0.f));
			})
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 4, 10, 0)
			[
				SNew(SBox).WidthOverride(18).HeightOverride(18)
				[
					SNew(SBorder).BorderImage(KeyBrush.Get()).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0)
					.BorderBackgroundColor_Lambda([this]() { CurrentObjective(); FLinearColor C = bShownDone ? FLinearColor(.2f, .95f, .3f) : FLinearColor::White; C.A = ObjAlpha(); return FSlateColor(C); })
					[
						SNew(STextBlock).Font(Font(13, TEXT("Bold"))).ColorAndOpacity(FSlateColor(FLinearColor(0.03f, 0.03f, 0.03f, 1)))
						.Text_Lambda([this]() { CurrentObjective(); return bShownDone ? FText::FromString(TEXT("\u2713")) : FText::GetEmpty(); })
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(Font(16, TEXT("Bold")))
					.ColorAndOpacity_Lambda([this]()
					{
						CurrentObjective();
						if (bShownDone) { FLinearColor G(.2f, .95f, .3f); G.A = ObjAlpha(); return FSlateColor(G); }   // done: green
						const float T = ObjAnim();   // flashes white-gold as it arrives, fading in
						FLinearColor C = FMath::Lerp(FLinearColor::White, ShelfLifeColors::Gold, T);
						C.A = ObjAlpha();
						return FSlateColor(C);
					})
					.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .9f))
					.Text_Lambda([this]() { return CurrentObjective(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
				[
					SNew(STextBlock).Font(Font(12, TEXT("Regular"))).ColorAndOpacity(FSlateColor(ShelfLifeColors::Cream))
					.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .9f))
					.Visibility_Lambda([this]() { return CurrentTip().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
					.Text_Lambda([this]() { return CurrentTip(); })
				]
			]
		]
		// ---- subtitles (voice-over): plain shadowed text, bottom-centre
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(40, 0, 40, 26))
		[
			// Bottom-middle, two lines. Never during a cutscene (it has its own caption bar); in split screen only on
			// the screen of the toy who's speaking (playtest: the same line showed on both halves).
			SNew(SBox).MaxDesiredWidth(620)
			.Visibility_Lambda([this, D]()
			{
				if (!D() || D()->IsCinematic() || D()->Subtitle().IsEmpty()) return EVisibility::Collapsed;
				if (D()->NumPlayers() > 1)
				{
					const FString Who = D()->SubtitleSpeaker();
					const bool bMineTock = PC.IsValid() && Cast<AShelfLifeTockCharacter>(PC->GetPawn()) != nullptr;
					if ((Who == TEXT("Tock") && !bMineTock) || (Who == TEXT("Pip") && bMineTock)) return EVisibility::Collapsed;
				}
				return EVisibility::HitTestInvisible;
			})
			[
				SNew(STextBlock).Font(Font(18, TEXT("Regular"))).ColorAndOpacity(Text).WrapTextAt(600.f).Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1.5f, 1.5f)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .85f))
				.Text_Lambda([D]() { return D() ? D()->Subtitle() : FText::GetEmpty(); })
			]
		]
		// ---- Watchwork tour caption (device name + the one rule that matters)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(70, 0, 0, 170)
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([D]() { FText T, B; return D() && D()->GetTourCaption(T, B) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransformPivot(FVector2D(0.f, .5f))
			.RenderTransform_Lambda([D]() { const float A = D() ? FMath::Max(0.f, D()->GetTourCardAge()) : 1.f; return FSlateRenderTransform(FScale2D(1.f + .6f * FMath::Exp(-A * 12.f))); })
			+ SVerticalBox::Slot().AutoHeight()
			[Txt(40, Lambda([D]() { FText T, B; if (D()) D()->GetTourCaption(T, B); return T; }), FSlateColor(ShelfLifeColors::Gold))]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
			[Txt(16, Lambda([D]() { FText T, B; if (D()) D()->GetTourCaption(T, B); return B; }), FSlateColor(Text), TEXT("Regular"), 620.f)]
		]
		// ---- intro cutscene: letterbox bars, title over the opening shot, the spoken line in the lower bar
		+ SOverlay::Slot().VAlign(VAlign_Top)
		[
			SNew(SBox).HeightOverride(96).Visibility_Lambda([D]() { return D() && D()->IsCinematic() && !D()->IsGameOver() && !D()->IsMenu() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[SNew(SBorder).BorderImage(IntroBrush.Get())]
		]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)
		[
			SNew(SBox).HeightOverride(132).Visibility_Lambda([D]() { return D() && D()->IsCinematic() && !D()->IsGameOver() && !D()->IsMenu() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(IntroBrush.Get()).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[Txt(20, Lambda([D]() { return !D() ? FText::GetEmpty() : D()->IsIntro() ? D()->IntroLine() : D()->Subtitle(); }), FSlateColor(Text), TEXT("Regular"), 900.f, ETextJustify::Center)]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)
					[Txt(10, Lambda([D]() { return !D() ? FText::GetEmpty() : D()->IsIntro() ? D()->IntroFooter() : (D()->IsBeat() ? LOCTEXT("BeatFooter", "E  continue") : FText::GetEmpty()); }), FSlateColor(FLinearColor(1.f, .93f, .82f, .5f)), TEXT("Regular"))]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 160)
		[
			SNew(SVerticalBox)
			// Playtest: no title card - the opening is just the narrator's subtitle and voice.
			.Visibility(EVisibility::Collapsed)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[Txt(54, LOCTEXT("Title", "SHELF LIFE"), FSlateColor(ShelfLifeColors::Gold))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[Txt(15, LOCTEXT("Subtitle", "Night ten at Bellwether's Curiosities - the Clock Gallery"), FSlateColor(Soft), TEXT("Italic"))]
		]
		// ---- chain crosshair: a small ring at the centre; a lock ring snaps onto the brass target the chain would hook
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(22).HeightOverride(22)
			.Visibility_Lambda([this, D]() { return D() && D()->WantsCrosshair(PC.Get()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(RingBrush.Get()).Padding(0)
				.BorderBackgroundColor_Lambda([this]() { return FSlateColor(bLock ? FLinearColor(ShelfLifeColors::Gold) : FLinearColor(1, 1, 1, .75f)); })
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[SNew(SBox).WidthOverride(4).HeightOverride(4)[SNew(SBorder).BorderImage(DotBrush.Get())]]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(58).HeightOverride(58)
			.Visibility_Lambda([this]() { return bLock ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransformPivot(FVector2D(.5f, .5f))
			.RenderTransform_Lambda([this]()
			{
				const float Snap = 1.f + .8f * FMath::Exp(-LockAge * 10.f) + .06f * FMath::Sin(Clock * 6.f);
				return FSlateRenderTransform(FScale2D(Snap), LockAt);
			})
			[SNew(SBorder).BorderImage(LockBrush.Get()).BorderBackgroundColor(FSlateColor(ShelfLifeColors::Gold))]
		]
		// ---- timed hold: a draining ring over whatever is time-locked / chain-held
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(44).HeightOverride(44)   // smaller (playtest), with the seconds left inside
			.Visibility_Lambda([this]() { return bTimer ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransform_Lambda([this]() { return FSlateRenderTransform(TimerAt); })
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SShelfLifeRadial).Fraction_Lambda([this]() { return bTimer ? TimerFrac : -1.f; })]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(13, TEXT("Bold"))).ColorAndOpacity(FSlateColor(FLinearColor::White))
					.ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .9f))
					.Text_Lambda([this]()
					{
						const UShelfLifeTimePowers* TP = UShelfLifeTimePowers::Get(Director.Get());
						return TP && TP->GetLocked() ? FText::AsNumber(FMath::CeilToInt(TP->GetLockRemaining())) : FText::GetEmpty();
					})
				]
			]
		]
		// ---- mechanic hint: a subtle key prompt with the line that teaches it (fades after a few seconds)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0, 0, 0, 256))
		[
			SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
			.Visibility_Lambda([this, D]() { FText K, T; float A; return D() && D()->GetMechanicHint(PC.Get(), K, T, A) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.ColorAndOpacity_Lambda([this, D]() { FText K, T; float A = 0; if (D()) D()->GetMechanicHint(PC.Get(), K, T, A); return FLinearColor(1, 1, 1, FMath::Clamp(A * 3.f, 0.f, 1.f) * FMath::Clamp((6.f - A) / .8f, 0.f, 1.f) * .85f); })
			[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(KeyBrush.Get()).Padding(FMargin(7, 1))
				[Txt(12, Lambda([this, D]() { FText K, T; float A; if (D()) D()->GetMechanicHint(PC.Get(), K, T, A); return K; }))]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0)
			[Txt(13, Lambda([this, D]() { FText K, T; float A; if (D()) D()->GetMechanicHint(PC.Get(), K, T, A); return T; }), FSlateColor(Soft), TEXT("Regular"))]
			]
		]
		// ---- start menu: 1 or 2 players
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(IntroBrush.Get()).Padding(0)
			.Visibility_Lambda([D]() { return D() && D()->IsMenu() ? EVisibility::Visible : EVisibility::Collapsed; })
			.BorderBackgroundColor(FSlateColor(FLinearColor(.04f, .02f, .06f, .7f)))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[Txt(64, LOCTEXT("MenuTitle", "SHELF LIFE"), FSlateColor(ShelfLifeColors::Gold))]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 34, 0, 0)
				[
					SNew(SButton).ButtonStyle(&RetryStyle).ContentPadding(FMargin(40, 12))
					.OnClicked_Lambda([D]() { if (D()) D()->ChooseMode(false); return FReply::Handled(); })
					[Txt(22, LOCTEXT("Menu1P", "1 PLAYER"), FSlateColor(ShelfLifeColors::Gold))]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
				[Txt(11, LOCTEXT("Menu1PSub2", "You play both Pip and Tock - Tab to switch"), FSlateColor(FLinearColor(1.f, .93f, .82f, .6f)), TEXT("Regular"))]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 18, 0, 0)
				[
					SNew(SButton).ButtonStyle(&RetryStyle).ContentPadding(FMargin(40, 12))
					.OnClicked_Lambda([D]() { if (D()) D()->ChooseMode(true); return FReply::Handled(); })
					[Txt(22, LOCTEXT("Menu2P", "2 PLAYERS"), FSlateColor(ShelfLifeColors::Gold))]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
				[Txt(11, LOCTEXT("Menu2PSub2", "Split screen"), FSlateColor(FLinearColor(1.f, .93f, .82f, .6f)), TEXT("Regular"))]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 22, 0, 0)
				[Txt(11, LOCTEXT("MenuKeys", "1 / 2 on the keyboard, or (A) on the controller for 2 players"), FSlateColor(FLinearColor(1.f, .93f, .82f, .45f)), TEXT("Regular"))]
			]
		]
		// ---- caught: the run is over - dim, a title that slams in, and a retry button
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(IntroBrush.Get()).Padding(0)
			.Visibility_Lambda([D]() { return D() && D()->IsGameOver() ? EVisibility::Visible : EVisibility::Collapsed; })
			.BorderBackgroundColor_Lambda([D]() { return FSlateColor(FLinearColor(.08f, 0.f, .03f, FMath::Clamp((D() ? D()->GetGameOverAge() : 0.f) * .9f, 0.f, .62f))); })
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
				.ColorAndOpacity_Lambda([D]() { return FLinearColor(1, 1, 1, FMath::Clamp(((D() ? D()->GetGameOverAge() : 0.f) - .35f) * 3.f, 0.f, 1.f)); })
				[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBox).RenderTransformPivot(FVector2D(.5f, .5f))
					.RenderTransform_Lambda([D]() { const float A = FMath::Max(0.f, (D() ? D()->GetGameOverAge() : 0.f) - .35f); return FSlateRenderTransform(FScale2D(1.f + 1.2f * FMath::Exp(-A * 9.f))); })
					[Txt(72, LOCTEXT("CaughtTitle", "CAUGHT!"), FSlateColor(ShelfLifeColors::Berry))]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 30, 0, 0)
				[
					SNew(SButton).ButtonStyle(&RetryStyle).ContentPadding(FMargin(34, 10))
					.OnClicked_Lambda([D]() { if (D()) D()->Retry(); return FReply::Handled(); })
					[Txt(22, LOCTEXT("Retry", "RETRY"), FSlateColor(ShelfLifeColors::Gold))]
				]
				]
			]
		]
	];
}

void SShelfLifeHUD::Tick(const FGeometry& Geometry, const double Time, const float Dt)
{
	SCompoundWidget::Tick(Geometry, Time, Dt);
	Clock += Dt;
	if (!Director.IsValid()) return;
	BuildChecklist(false, PipObjectives, LastPipKey);
	BuildChecklist(true, TockObjectives, LastTockKey);
	// Chain lock ring: project the target into this player's view (offset from the screen centre, in local units).
	AActor* Lock = Director->GetChainLock(PC.Get());
	const AShelfLifeInteractable* Hook = Cast<AShelfLifeInteractable>(Lock);
	FVector2D Screen;
	ULocalPlayer* LP = PC.IsValid() ? PC->GetLocalPlayer() : nullptr;
	bLock = false;
	if (Hook && LP && LP->ViewportClient && PC->ProjectWorldLocationToScreen(Hook->GetFocusLocation(), Screen, true))
	{
		FVector2D VP;
		LP->ViewportClient->GetViewportSize(VP);
		VP *= FVector2D(LP->Size);
		if (VP.X > 1 && VP.Y > 1)
		{
			bLock = true;
			LockAt = (Screen / VP - FVector2D(.5f, .5f)) * Geometry.GetLocalSize();
		}
	}
	if (Lock != LockTarget.Get()) { LockTarget = Lock; LockAge = 0; }
	// Timed hold ring, projected like the lock ring.
	bTimer = false;
	FVector HoldAt;
	if (LP && LP->ViewportClient && Director->GetTimedHold(HoldAt, TimerFrac) && PC->ProjectWorldLocationToScreen(HoldAt, Screen, true))
	{
		FVector2D VP;
		LP->ViewportClient->GetViewportSize(VP);
		VP *= FVector2D(LP->Size);
		if (VP.X > 1 && VP.Y > 1)
		{
			bTimer = true;
			TimerAt = (Screen / VP - FVector2D(.5f, .5f)) * Geometry.GetLocalSize();
		}
	}
	LockAge += Dt;
}

bool SShelfLifeHUD::SupportsKeyboardFocus() const
{
	return true;
}

FReply SShelfLifeHUD::OnKeyDown(const FGeometry& InGeometry, const FKeyEvent& Key)
{
	if (Director.IsValid() && Director->IsMenu())
	{
		const FKey K = Key.GetKey();
		if (K == EKeys::One || K == EKeys::NumPadOne) { Director->ChooseMode(false); return FReply::Handled(); }
		if (K == EKeys::Two || K == EKeys::NumPadTwo || K == EKeys::Gamepad_FaceButton_Bottom) { Director->ChooseMode(true); return FReply::Handled(); }
	}
	if (Director.IsValid() && Director->IsGameOver())
	{
		const FKey K = Key.GetKey();
		if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::E || K == EKeys::Gamepad_FaceButton_Bottom || K == EKeys::Gamepad_FaceButton_Left)
		{
			Director->Retry();
			return FReply::Handled();
		}
	}
	return FReply::Unhandled();
}

bool SShelfLifeHUD::AvatarShown(bool bTock) const
{
	return !Director.IsValid() || Director->NumPlayers() < 2 || Director->IsTockView(PC.Get()) == bTock;
}

float SShelfLifeHUD::ObjAnim() const
{
	CurrentObjective();
	return FMath::Clamp(float(FPlatformTime::Seconds() - ShownAt) / .45f, 0.f, 1.f);
}

float SShelfLifeHUD::ObjAlpha() const
{
	CurrentObjective();
	if (bShownDone) return 1.f - FMath::Clamp((float(FPlatformTime::Seconds() - ShownDoneAt) - 1.2f) / .4f, 0.f, 1.f);
	return FMath::Clamp(ObjAnim() * 2.5f, 0.f, 1.f);
}

void SShelfLifeHUD::RefreshObjective() const
{
	if (!Director.IsValid()) { ShownObj = FText::GetEmpty(); return; }
	if (Director->IsStoryBusy() && !bShownDone && !Director->IsKeyPhaseLive()) return;   // update after the line / cutscene (the key steps stay live)
	TArray<FShelfLifeObjective> List;
	Director->GetObjectives(PC.IsValid() && Cast<AShelfLifeTockCharacter>(PC->GetPawn()) != nullptr, List);   // the toy you're playing
	const FShelfLifeObjective* Next = nullptr;
	for (const FShelfLifeObjective& O : List) if (!O.bDone) { Next = &O; break; }
	const double Now = FPlatformTime::Seconds();
	// Not triggered yet: nothing on screen (after the finished one has had its tick).
	const FText NextText = Next ? (Next->bReady ? Next->Text : FText::GetEmpty()) : LOCTEXT("ObjDone", "Escape!");
	bool bWasDone = bShownDone;
	for (const FShelfLifeObjective& O : List) if (O.bDone && O.Text.EqualTo(ShownObj)) bWasDone = true;
	if (!ShownObj.IsEmpty() && !ShownObj.EqualTo(NextText) && bWasDone)
	{
		if (!bShownDone) { bShownDone = true; ShownDoneAt = Now; }   // the shown step was just finished
		if (Now - ShownDoneAt < 1.6) return;                           // ticked (1.2 s), then it slides out (0.4 s)
	}
	bShownDone = false;
	if (!ShownObj.EqualTo(NextText)) ShownAt = Now;   // a new step: play the entry animation
	ShownObj = NextText;
	ShownTip = Next ? Next->Tip : FText::GetEmpty();
}

FText SShelfLifeHUD::CurrentObjective() const
{
	RefreshObjective();
	return ShownObj;
}

FText SShelfLifeHUD::CurrentTip() const
{
	return FText::GetEmpty();   // playtest: objectives only, no tip line under them
}

void SShelfLifeHUD::BuildChecklist(bool bTock, TSharedPtr<SVerticalBox> Box, FString& LastKey)
{
	TArray<FShelfLifeObjective> List;
	Director->GetObjectives(bTock, List);
	FString Key;
	for (const FShelfLifeObjective& O : List) Key += O.bDone ? TEXT("1") : TEXT("0");
	if (Key == LastKey || !Box.IsValid()) return;
	LastKey = Key;
	Box->ClearChildren();
	const FLinearColor Accent = bTock ? ShelfLifeHUDStyle::TockColor : ShelfLifeHUDStyle::PipColor;
	Box->AddSlot().AutoHeight().HAlign(bTock ? HAlign_Right : HAlign_Left).Padding(0, 0, 0, 6)
	[Txt(11, bTock ? LOCTEXT("TockObj", "TOCK") : LOCTEXT("PipObj", "PIP"), FSlateColor(Accent))];
	bool bShownCurrent = false;
	for (const FShelfLifeObjective& O : List)
	{
		if (!O.bDone && bShownCurrent) break;
		const bool bCurrent = !O.bDone;
		bShownCurrent |= bCurrent;
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		TSharedRef<SBox> Box2 = SNew(SBox).WidthOverride(13).HeightOverride(13)[SNew(SBorder).BorderImage(O.bDone ? CheckedBrush.Get() : KeyBrush.Get())];
		TSharedRef<STextBlock> Label = Txt(bCurrent ? 14 : 11, O.Text, FSlateColor(FLinearColor(1.f, .97f, .92f, bCurrent ? 1.f : .45f)), bCurrent ? TEXT("Bold") : TEXT("Regular"));
		if (bTock)
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label];
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0)[Box2];
		}
		else
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[Box2];
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label];
		}
		Box->AddSlot().AutoHeight().HAlign(bTock ? HAlign_Right : HAlign_Left).Padding(0, 2)[Row];
	}
}

#undef LOCTEXT_NAMESPACE
