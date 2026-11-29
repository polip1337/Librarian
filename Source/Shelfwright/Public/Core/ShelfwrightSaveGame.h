#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"
#include "GameFramework/SaveGame.h"
#include "ShelfwrightSaveGame.generated.h"

/** One book as saved: where it is and in which state (EBookState as a byte). */
USTRUCT()
struct SHELFWRIGHT_API FBookSave
{
	GENERATED_BODY()

	UPROPERTY()
	FBookId Id;

	/** EBookState: Loose, Held or Shelved. */
	UPROPERTY()
	uint8 State = 0;

	/** World transform for Loose and Shelved (slot transform) books. Unused for Held. */
	UPROPERTY()
	FTransform Transform;

	/** Row id when Shelved. */
	UPROPERTY()
	FName RowId;

	/** Slot index when Shelved, else INDEX_NONE. */
	UPROPERTY()
	int32 Slot = INDEX_NONE;
};

/**
 * The saved library. Version 1 is books only (M3). Version 2 adds the zones that have been opened.
 * A version 1 save loads with no open zones, which means only the foyer. The user interface comes in M6.
 */
UCLASS()
class SHELFWRIGHT_API UShelfwrightSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 2;

	UPROPERTY()
	TArray<FBookSave> Books;

	/** Ids of the held books, bottom of the hand stack first. */
	UPROPERTY()
	TArray<FBookId> HeldOrder;

	/** Zones whose gates have opened. Empty (including every version 1 save) means only Z1. */
	UPROPERTY()
	TArray<FName> OpenZones;
};
