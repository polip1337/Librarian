#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UObject;

/** Shared look helpers for books and rows. Placeholder visuals: engine cube and one colour-parameter material. */
namespace ShelfwrightVisuals
{
	/** Material with a vector parameter named "Color" (created in the editor by the operator). */
	extern SHELFWRIGHT_API const TCHAR* const BookMaterialPath;

	/** Name of the vector parameter every look material is expected to expose. */
	extern SHELFWRIGHT_API const FName ColorParameterName;

	/**
	 * Loads BookMaterialPath. If it cannot be loaded, falls back to /Engine/BasicShapes/BasicShapeMaterial
	 * (which has no "Color" parameter, so everything renders in the fallback colour) and logs a warning once.
	 */
	SHELFWRIGHT_API UMaterialInterface* LoadBaseMaterial();

	/** Dynamic instance of LoadBaseMaterial with the "Color" parameter set. Returns nullptr when no material loads. */
	SHELFWRIGHT_API UMaterialInstanceDynamic* MakeColorMaterial(UObject* Outer, const FLinearColor& Color);

	/**
	 * Makes sure the material's base UMaterial has the usage flag for instanced static meshes. Without the flag the engine
	 * silently renders the default grey material on any ISM ("missing usage flag InstancedStaticMeshes" in the log).
	 * The real fix is the flag saved in the asset (Tools/create_slice_assets.py). In editor builds this sets the flag in
	 * memory and recompiles, so the editor binary and the self test still render correctly; in cooked builds it can only
	 * warn. Returns true when the flag is set afterwards.
	 */
	SHELFWRIGHT_API bool EnsureInstancedMeshUsage(UMaterialInterface* Material);

	/** Maps a cover colour word from Data/series.json (white, green, brown, grey, ...) to a colour. Unknown words give grey. */
	SHELFWRIGHT_API FLinearColor CoverColorFromName(const FString& Name);
}
