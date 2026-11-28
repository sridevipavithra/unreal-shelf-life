#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Coop/ShelfLifeCoopDirector.h"
#include "Styling/SlateTypes.h"
#include "UI/ShelfLifeHUDStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

class APlayerController;

/**
 * Seamless HUD: no panels behind anything. Light text with a soft drop shadow, white line-art icons in thin
 * outlined frames. Pip's controls sit bottom-left, Tock's bottom-right (solo shows both, the active toy lit;
 * split screen shows each player only their own). Spoken lines appear as plain subtitles.
 */
class SShelfLifeHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShelfLifeHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AShelfLifeCoopDirector>, Director)
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, PC)
	SLATE_END_ARGS()

	/** Shadowed label (the only text style the HUD uses). */
	static TSharedRef<STextBlock> Txt(int32 Size, TAttribute<FText> Value, TAttribute<FSlateColor> Color = FSlateColor(ShelfLifeHUDStyle::Text), const TCHAR* Weight = TEXT("Bold"), float Wrap = 0.f, ETextJustify::Type Justify = ETextJustify::Left);

	void Construct(const FArguments& Args);

	virtual void Tick(const FGeometry& Geometry, const double Time, const float Dt) override;

	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnKeyDown(const FGeometry& InGeometry, const FKeyEvent& Key) override;

	/** Minimal checklist: finished steps ticked and dimmed, the current step bright, later steps hidden. */
	/** Split screen: each half shows only its own toy's avatar; solo shows both. */
	bool AvatarShown(bool bTock) const;

	/** The one thing to do next (the first unfinished step of this player's route). A step that was just finished stays
	 *  up, ticked, for a moment before the next one shows (playtest: "objective switches too fast"). */
	mutable FText ShownObj, ShownTip;
	mutable double ShownDoneAt = 0.0;
	mutable double ShownAt = -10.0;
	float ObjAnim() const;
	float ObjAlpha() const;
	mutable bool bShownDone = false;
	void RefreshObjective() const;
	FText CurrentObjective() const;
	FText CurrentTip() const;

	/** A round portrait: bright with a coloured ring for the toy you control, dimmed for the other. */
	template <typename TIcon>
	TSharedRef<SWidget> Avatar(bool bTock, TIcon& Icon)
	{
		auto Mine = [this, bTock]() { return Director.IsValid() && Director->IsTockView(PC.Get()) == bTock; };
		return SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBox).WidthOverride(64).HeightOverride(64)
				[
					SNew(SBorder).BorderImage(CircleBrush.Get()).Padding(6).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.BorderBackgroundColor_Lambda([Mine, bTock]() { return FSlateColor(Mine() ? (bTock ? ShelfLifeHUDStyle::TockColor : ShelfLifeHUDStyle::PipColor) : FLinearColor(.6f, .6f, .6f, .6f)); })
					.ColorAndOpacity_Lambda([Mine]() { return FLinearColor(1, 1, 1, Mine() ? 1.f : .5f); })
					[Icon([bTock]() { return FString(bTock ? TEXT("Hud_Tock") : TEXT("Hud_Pip")); }, 50)]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
			[
				SNew(SBox).Visibility_Lambda([this, bTock]() { return Director.IsValid() && Director->HasKey(PC.Get()) && Director->IsTockView(PC.Get()) == bTock ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[Icon([]() { return FString(TEXT("Hud_Key")); }, 24)]
			];
	}

	void BuildChecklist(bool bTock, TSharedPtr<SVerticalBox> Box, FString& LastKey);

private:
	TWeakObjectPtr<AShelfLifeCoopDirector> Director;
	TWeakObjectPtr<APlayerController> PC;
	TSharedPtr<FSlateRoundedBoxBrush> FrameBrush, KeyBrush, TrackBrush, GoldBrush, BerryBrush, IntroBrush, CheckedBrush;
	TSharedPtr<FSlateRoundedBoxBrush> RingBrush, DotBrush, LockBrush, ButtonNormal, ButtonHover, CircleBrush;
	FButtonStyle RetryStyle;
	bool bLock = false;
	float LockAge = 0.f;
	FVector2D LockAt = FVector2D::ZeroVector;
	TWeakObjectPtr<AActor> LockTarget;
	bool bTimer = false;
	float TimerFrac = 0.f;
	FVector2D TimerAt = FVector2D::ZeroVector;
	TSharedPtr<SVerticalBox> PipObjectives, TockObjectives;
	FString LastPipKey = TEXT("-"), LastTockKey = TEXT("-");
	float Clock = 0.f;
};
