#pragma once

#include "CoreMinimal.h"
#include "UObject/NameTypes.h"
#include "BookId.generated.h"

/** Identity of one book: the series it belongs to and its volume number (1-based). */
USTRUCT(BlueprintType)
struct SHELFWRIGHT_API FBookId
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Book")
	FName SeriesId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Book")
	int32 Volume = 0;

	FBookId() = default;

	FBookId(FName InSeriesId, int32 InVolume)
		: SeriesId(InSeriesId)
		, Volume(InVolume)
	{
	}

	/** True when a series is named and the volume is positive. */
	bool IsSet() const
	{
		return !SeriesId.IsNone() && Volume > 0;
	}

	bool operator==(const FBookId& Other) const
	{
		return SeriesId == Other.SeriesId && Volume == Other.Volume;
	}

	bool operator!=(const FBookId& Other) const
	{
		return !(*this == Other);
	}

	/** "S001-V03" */
	FString ToString() const
	{
		return FString::Printf(TEXT("%s-V%02d"), *SeriesId.ToString(), Volume);
	}
};

FORCEINLINE uint32 GetTypeHash(const FBookId& Id)
{
	return HashCombine(GetTypeHash(Id.SeriesId), ::GetTypeHash(Id.Volume));
}
