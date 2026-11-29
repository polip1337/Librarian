#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"
#include "Misc/Optional.h"

/**
 * Pure row rules (PLAN 5.3). No UObject, no world, no engine state: automation tests call these directly.
 *
 * valid(row) := every slot is filled
 *            && slot order equals the concatenation, over Expected, of volumes 1..N of each series
 *            && Slots.Num() equals the total volume count.
 */
namespace ShelfwrightRules
{
	struct FSeriesSpec
	{
		FName Id;
		int32 Volumes = 0;

		FSeriesSpec() = default;
		FSeriesSpec(FName InId, int32 InVolumes)
			: Id(InId)
			, Volumes(InVolumes)
		{
		}
	};

	/** Sum of Volumes over Expected. */
	SHELFWRIGHT_API int32 TotalVolumes(const TArray<FSeriesSpec>& Expected);

	/** Whether the slot arrangement is a complete, correctly ordered run of the expected series. */
	SHELFWRIGHT_API bool IsRowValid(const TArray<TOptional<FBookId>>& Slots, const TArray<FSeriesSpec>& Expected);

	/** The slot the book belongs in, or INDEX_NONE when its series is not expected or the volume is out of range. */
	SHELFWRIGHT_API int32 ExpectedSlotIndex(const FBookId& Book, const TArray<FSeriesSpec>& Expected);
}
