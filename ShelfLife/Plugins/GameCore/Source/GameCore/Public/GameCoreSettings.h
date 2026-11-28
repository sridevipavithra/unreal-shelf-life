#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameCoreSettings.generated.h"

class UIKRetargeter;
class UMaterialInterface;
class UStaticMesh;

/**
 * Project-wide asset bindings for GameCore (Project Settings > Game > Game Core, saved to DefaultGame.ini).
 * GameCore code never hard-codes a /Game path: each game points these at its own materials, meshes and folders,
 * which is what lets the plugin move between projects unchanged. An unset entry turns that effect off quietly.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Core"))
class GAMECORE_API UGameCoreSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGameCoreSettings();

	static const UGameCoreSettings& Get() { return *GetDefault<UGameCoreSettings>(); }

	/** Synchronously loads a soft reference; null when it is unset or the asset is missing. */
	template <typename T>
	static T* Load(const TSoftObjectPtr<T>& Asset) { return Asset.IsNull() ? nullptr : Asset.LoadSynchronous(); }

	// ---- FX materials (see ParticleBurstActor, RingPulseActor, AfterimageActor, MeshOverlay)

	/** Additive material for Orb and Streak particles. Reads per-instance custom data: RGB tint + intensity. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> ParticleMaterial;

	/** Lit material for Confetti particles (same custom data layout). */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> ConfettiMaterial;

	/** Mesh drawn for Solid particles (a cog, a pebble...). A cube is used when unset. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UStaticMesh> SolidParticleMesh;

	/** Material applied to every slot of SolidParticleMesh. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> SolidParticleMaterial;

	/** Authored diameter of SolidParticleMesh in cm, so particle Size can be given as a diameter. */
	UPROPERTY(Config, EditAnywhere, Category = "FX", meta = (ClampMin = "1"))
	float SolidParticleMeshDiameter = 100.f;

	/** Ring material. Parameters: Tint, Thickness, Fill, Style, Hand, Radius, Intensity, Fade. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> RingMaterial;

	/** Afterimage (pose ghost) material. Parameters: Tint, Fade, Intensity. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> AfterimageMaterial;

	/** Overlay material for highlights and glows. Parameters: Tint, Charge. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> OverlayMaterial;

	/** Full-screen post-process material driven by UScreenEffectsSubsystem. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> ScreenEffectsMaterial;

	/** Cone mesh for UVisionConeComponent: apex at the origin, opening along +Y, 100 cm long and 100 cm wide. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UStaticMesh> VisionConeMesh;

	/** Vision cone material. Parameters: Tint, Intensity. */
	UPROPERTY(Config, EditAnywhere, Category = "FX")
	TSoftObjectPtr<UMaterialInterface> VisionConeMaterial;

	// ---- UI icons (IconLibrary, AlertBubbleComponent, WorldIconMarker)

	/** Folder that holds icon textures, named <IconTexturePrefix><Name>. */
	UPROPERTY(Config, EditAnywhere, Category = "Icons", meta = (ContentDir))
	FString IconFolder = TEXT("/Game/UI/Icons");

	UPROPERTY(Config, EditAnywhere, Category = "Icons")
	FString IconTexturePrefix = TEXT("T_");

	/** Billboard material for alert bubbles. Parameters: Icon (texture), Tint. */
	UPROPERTY(Config, EditAnywhere, Category = "Icons")
	TSoftObjectPtr<UMaterialInterface> AlertIconMaterial;

	/** Billboard material for world icon markers. Parameters: Icon (texture), Opacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Icons")
	TSoftObjectPtr<UMaterialInterface> WorldIconMaterial;

	// ---- Audio (SoundLibrary)

	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ContentDir))
	FString SoundEffectsFolder = TEXT("/Game/Audio/SFX");

	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ContentDir))
	FString MusicFolder = TEXT("/Game/Audio/Music");

	/** Positional sounds play at full volume within this radius (cm)... */
	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ClampMin = "0"))
	float SoundInnerRadius = 350.f;

	/** ...then fade out over this distance (cm), so in split screen each player mostly hears their own surroundings. */
	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ClampMin = "0"))
	float SoundFalloffDistance = 2200.f;

	// ---- Animation (RetargetedVisualLibrary)

	/** Retargeter used by URetargetPoseAnimInstance when none is set on the instance. */
	UPROPERTY(Config, EditAnywhere, Category = "Animation")
	TSoftObjectPtr<UIKRetargeter> DefaultRetargeter;

	/** Folders searched, in order, for driver animation clips played by name. */
	UPROPERTY(Config, EditAnywhere, Category = "Animation", meta = (ContentDir))
	TArray<FString> DriverClipFolders;

	/** Montage slot that driver clips play in. */
	UPROPERTY(Config, EditAnywhere, Category = "Animation")
	FName DriverClipSlot = TEXT("DefaultSlot");
};
