#pragma once

#include "CoreMinimal.h"
#include "Endgame/EndgameRules.h"

/** How many row glows and how hard the emitters run at each quality preset (0 low … 3 epic). */
struct SHELFWRIGHT_API FAtmosphereDrive
{
	static int32 GlowCap(int32 QualityPreset);
	static float RateScale(int32 QualityPreset);

	/** Nearest valid-row indices, never more than the cap. */
	static void SelectGlows(const TArray<FVector>& RowLocations, const FVector& Viewer, int32 Cap, TArray<int32>& OutIndices);

	/** A zone light is off until that zone is mostly restored. */
	static float ZoneLight(float Restoration);

	/** Copies the mix onto the MetaSound input names. */
	static void FillParameters(const FAtmosphereMix& Mix, TArray<TPair<FName, float>>& Out);
};
