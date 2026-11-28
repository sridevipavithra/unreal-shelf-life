#pragma once

#include "CoreMinimal.h"

class UObject;

/** Themed one-shot effects built from GameCore particles, rings and screen effects. */
struct SHELFLIFE_API FShelfLifeFX
{
	static void Sparkle(const UObject* Ctx, FVector At, FLinearColor Color, int32 Count = 18, float Radius = 20.f);
	static void Click(const UObject* Ctx, FVector At, FVector Normal, FLinearColor Color);
	static void Dust(const UObject* Ctx, FVector At, float Radius, int32 Count = 14);
	static void Stomp(const UObject* Ctx, FVector At, float Radius);
	static void Celebrate(const UObject* Ctx, FVector At);
	static void Caught(const UObject* Ctx, FVector From, FVector To);
	static void TickPulse(const UObject* Ctx, FVector At, FLinearColor Color, float Radius);
};
