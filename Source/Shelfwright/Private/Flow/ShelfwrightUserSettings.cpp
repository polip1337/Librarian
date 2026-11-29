#include "Flow/ShelfwrightUserSettings.h"

void UShelfwrightUserSettings::Sanitize()
{
	Version = CurrentVersion;
	FieldOfView = FMath::Clamp(FieldOfView, 60.f, 120.f);
	RenderScale = FMath::Clamp(RenderScale, 50.f, 200.f);
	ResolutionX = FMath::Clamp(ResolutionX, 640, 7680);
	ResolutionY = FMath::Clamp(ResolutionY, 480, 4320);
	VolumeMaster = FMath::Clamp(VolumeMaster, 0.f, 1.f);
	VolumeMusic = FMath::Clamp(VolumeMusic, 0.f, 1.f);
	VolumeEffects = FMath::Clamp(VolumeEffects, 0.f, 1.f);
	VolumeAmbient = FMath::Clamp(VolumeAmbient, 0.f, 1.f);
	QualityPreset = FMath::Clamp(QualityPreset, 0, 3);
	TextScale = FMath::Clamp(TextScale, 0.75f, 2.f);
	TutorialStep = FMath::Max(0, TutorialStep);
	PendingSlot = FMath::Clamp(PendingSlot, 0, 2);
}

float UShelfwrightUserSettings::CameraShakeScale() const
{
	return (bReducedMotion || !bCameraShake) ? 0.f : 1.f;
}

bool UShelfwrightUserSettings::HeadBobActive() const
{
	return bHeadBob && !bReducedMotion;
}
