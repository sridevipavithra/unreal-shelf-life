#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/** A draining ring (time lock / chain hold timer): gold while there's time, pulsing berry in the last stretch. */
class SShelfLifeRadial : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SShelfLifeRadial) {}
		SLATE_ATTRIBUTE(float, Fraction)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
private:
	TAttribute<float> Fraction;
};
