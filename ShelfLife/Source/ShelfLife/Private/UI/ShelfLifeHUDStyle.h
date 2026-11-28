#pragma once

#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"

/** Shared look of the Slate HUD: light text with a soft drop shadow, one accent colour per toy. */
namespace ShelfLifeHUDStyle
{
	inline const FLinearColor Text(1.f, .97f, .92f, 1.f);
	inline const FLinearColor Soft(1.f, .93f, .82f, .82f);
	inline const FLinearColor Shadow(0.f, 0.f, 0.f, .72f);
	inline const FLinearColor PipColor(1.f, .62f, .25f, 1.f);
	inline const FLinearColor TockColor(.5f, .78f, 1.f, 1.f);
	inline FSlateFontInfo Font(int32 Size, const TCHAR* Weight = TEXT("Bold")) { return FCoreStyle::GetDefaultFontStyle(Weight, Size); }
}
