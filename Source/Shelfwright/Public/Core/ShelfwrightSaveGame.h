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
 * The saved library. Version 1 is books only (M3). Version 2 adds opened zones.
 * Version 3 adds progression: abilities, spell ranks, keystone grants, Classic points and waystones.
 * Version 4 adds the slot label, the locked variant and the migration source version.
 * Version 5 adds exit records, awards and the Special Stage flag.
 * Version 6 adds the run flag for an earlier exit that already had an ordered shelf, and the odd finds.
 * A version 1 save loads with no open zones, which means only the foyer. Older saves load with no rewards.
 * ShelfFlow::MigrateSave brings any version 1–5 save up to 6 before it is applied. Empty exit fields stay empty.
 */
UCLASS()
class SHELFWRIGHT_API UShelfwrightSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 6;

	/** Version this object had before the last migration. 0 means it was written at the current version. */
	UPROPERTY()
	int32 MigratedFrom = 0;

	UPROPERTY()
	FString SlotLabel;

	/** Set when New Game chooses Expanded or Classic. Later saves keep it. */
	UPROPERTY()
	bool bVariantLocked = false;

	UPROPERTY()
	FName VariantId;

	/** Exit history. Parallel arrays, one entry per exit. Version 5. */
	UPROPERTY()
	TArray<int32> ExitValidRows;

	UPROPERTY()
	TArray<int32> ExitShelvedBooks;

	UPROPERTY()
	TArray<float> ExitElapsed;

	UPROPERTY()
	TArray<bool> ExitUsedMagic;

	UPROPERTY()
	TArray<FString> ExitEndings;

	UPROPERTY()
	TArray<FString> AwardedIds;

	UPROPERTY()
	bool bSpecialStageUnlocked = false;

	UPROPERTY()
	bool bUltimateUsed = false;

	UPROPERTY()
	float ElapsedSeconds = 0.f;

	/** True after any exit whose valid-row count was above zero. Blocks Sent home. Version 6. */
	UPROPERTY()
	bool bEverValidAtExit = false;

	UPROPERTY()
	TArray<FName> CuriosityIds;

	UPROPERTY()
	TArray<FBookSave> Books;

	/** Ids of the held books, bottom of the hand stack first. */
	UPROPERTY()
	TArray<FBookId> HeldOrder;

	/** Zones whose gates have opened. Empty (including every version 1 save) means only Z1. */
	UPROPERTY()
	TArray<FName> OpenZones;

	UPROPERTY()
	TArray<FName> Abilities;

	UPROPERTY()
	TArray<FName> SpellIds;

	UPROPERTY()
	TArray<int32> SpellLevels;

	UPROPERTY()
	TArray<FName> GrantedRewards;

	UPROPERTY()
	TArray<FName> SealedRewards;

	UPROPERTY()
	TArray<FName> PointRows;

	UPROPERTY()
	TArray<FName> Waystones;

	UPROPERTY()
	TArray<FName> CollectedKeys;

	UPROPERTY()
	TArray<FName> TrolleySeries;

	UPROPERTY()
	int32 SkillPoints = 0;

	UPROPERTY()
	int32 CatalogueLevel = 0;

	UPROPERTY()
	int32 ValidRows = 0;

	UPROPERTY()
	bool bClassic = false;

	UPROPERTY()
	bool bUsedMajorMagic = false;
};
