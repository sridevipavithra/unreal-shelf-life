#include "UI/SShelfLifeRadial.h"

#include "Rendering/DrawElements.h"
#include "ShelfLifeColors.h"

void SShelfLifeRadial::Construct(const FArguments& Args)
{
	Fraction = Args._Fraction;
}

FVector2D SShelfLifeRadial::ComputeDesiredSize(float) const
{
	return FVector2D(44, 44);
}

int32 SShelfLifeRadial::OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const float F = Fraction.Get(-1.f);
	if (F < 0) return Layer;
	const FVector2f Size(Geo.GetLocalSize());
	const FVector2f C = Size * .5f;
	const float R = FMath::Min(Size.X, Size.Y) * .5f - 5.f;
	auto Arc = [&](float From, float To)
	{
		TArray<FVector2f> P;
		const int32 N = FMath::Max(2, FMath::CeilToInt(48 * (To - From)) + 1);
		for (int32 I = 0; I < N; ++I)
		{
			const float A = -UE_HALF_PI + UE_TWO_PI * FMath::Lerp(From, To, float(I) / (N - 1));
			P.Add(C + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R);
		}
		return P;
	};
	FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), Arc(0.f, 1.f), ESlateDrawEffect::None, FLinearColor(0, 0, 0, .5f), true, 8.f);
	const bool bLow = F < .25f;
	const float Pulse = bLow ? .6f + .4f * FMath::Abs(FMath::Sin(FPlatformTime::Seconds() * 10.0)) : 1.f;
	FLinearColor Col = bLow ? FLinearColor(ShelfLifeColors::Berry) : FLinearColor(ShelfLifeColors::Gold);
	Col.A = Pulse;
	if (F > .002f) FSlateDrawElement::MakeLines(Out, Layer + 1, Geo.ToPaintGeometry(), Arc(1.f - F, 1.f), ESlateDrawEffect::None, Col, true, 5.f);
	return Layer + 1;
}
