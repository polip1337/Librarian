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

/** The saved library: every book record. The user interface for saving comes in M6; this is the data layer. */
UCLASS()
class SHELFWRIGHT_API UShelfwrightSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	TArray<FBookSave> Books;

	/** Ids of the held books, bottom of the hand stack first. */
	UPROPERTY()
	TArray<FBookId> HeldOrder;
};
