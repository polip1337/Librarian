#include "Core/RowValidation.h"

namespace ShelfwrightRules
{
	int32 TotalVolumes(const TArray<FSeriesSpec>& Expected)
	{
		int32 Total = 0;
		for (const FSeriesSpec& Spec : Expected)
		{
			Total += FMath::Max(0, Spec.Volumes);
		}
		return Total;
	}

	bool IsRowValid(const TArray<TOptional<FBookId>>& Slots, const TArray<FSeriesSpec>& Expected)
	{
		const int32 Total = TotalVolumes(Expected);
		if (Total <= 0 || Slots.Num() != Total)
		{
			return false;
		}

		int32 SlotIndex = 0;
		for (const FSeriesSpec& Spec : Expected)
		{
			for (int32 Volume = 1; Volume <= Spec.Volumes; ++Volume, ++SlotIndex)
			{
				const TOptional<FBookId>& Slot = Slots[SlotIndex];
				if (!Slot.IsSet() || Slot.GetValue().SeriesId != Spec.Id || Slot.GetValue().Volume != Volume)
				{
					return false;
				}
			}
		}
		return true;
	}

	int32 ExpectedSlotIndex(const FBookId& Book, const TArray<FSeriesSpec>& Expected)
	{
		int32 Offset = 0;
		for (const FSeriesSpec& Spec : Expected)
		{
			if (Spec.Id == Book.SeriesId)
			{
				return (Book.Volume >= 1 && Book.Volume <= Spec.Volumes) ? Offset + Book.Volume - 1 : INDEX_NONE;
			}
			Offset += FMath::Max(0, Spec.Volumes);
		}
		return INDEX_NONE;
	}
}
