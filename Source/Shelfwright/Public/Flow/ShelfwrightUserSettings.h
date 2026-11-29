#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ShelfwrightUserSettings.generated.h"

/** Player options, separate from the library slot. Version 1 is the M6 set. */
UCLASS()
class SHELFWRIGHT_API UShelfwrightUserSettings : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY()
	int32 Version = CurrentVersion;

	UPROPERTY()
	float FieldOfView = 90.f;

	UPROPERTY()
	float RenderScale = 100.f;

	UPROPERTY()
	bool bVignette = true;

	UPROPERTY()
	bool bHeadBob = false;

	UPROPERTY()
	bool bInvertMouse = false;

	UPROPERTY()
	bool bVSync = true;

	UPROPERTY()
	int32 ResolutionX = 1280;

	UPROPERTY()
	int32 ResolutionY = 720;

	UPROPERTY()
	bool bFullscreen = false;

	UPROPERTY()
	bool bTutorialPrompts = true;

	UPROPERTY()
	bool bAutosave = true;

	UPROPERTY()
	float VolumeMaster = 1.f;

	UPROPERTY()
	float VolumeMusic = 0.8f;

	UPROPERTY()
	float VolumeEffects = 1.f;

	UPROPERTY()
	float VolumeAmbient = 0.7f;

	/** 0 low, 1 medium, 2 high, 3 epic. Chosen on first launch. */
	UPROPERTY()
	int32 QualityPreset = 2;

	UPROPERTY()
	bool bQualityChosen = false;

	UPROPERTY()
	float TextScale = 1.f;

	UPROPERTY()
	bool bReducedMotion = false;

	UPROPERTY()
	bool bCameraShake = true;

	UPROPERTY()
	bool bHighContrast = false;

	/** Shape as well as colour on placement markers. On by default. */
	UPROPERTY()
	bool bShapeMarkers = true;

	UPROPERTY()
	bool bSprintToggle = false;

	UPROPERTY()
	bool bInteractToggle = false;

	UPROPERTY()
	bool bPlacementGhost = true;

	UPROPERTY()
	int32 TutorialStep = 0;

	UPROPERTY()
	TArray<FName> BindActions;

	UPROPERTY()
	TArray<FString> BindKeyboard;

	UPROPERTY()
	TArray<FString> BindGamepad;

	/** Set by New Game before a level travel. Cleared once the slot is written. */
	UPROPERTY()
	bool bPendingNewGame = false;

	UPROPERTY()
	int32 PendingSlot = 0;

	UPROPERTY()
	bool bPendingClassic = false;

	void Sanitize();
	float CameraShakeScale() const;
	bool HeadBobActive() const;
};
