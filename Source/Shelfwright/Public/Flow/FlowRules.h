#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UShelfwrightSaveGame;

/** Current on-disk library save. Version 4 is the slot and variant. Version 5 adds exit records. */
constexpr int32 ShelfwrightSaveVersion = 5;

/** One rebindable action. Axes stay on their default device keys. */
struct SHELFWRIGHT_API FActionChord
{
	FName Action;
	FKey Keyboard;
	FKey Gamepad;
};

/**
 * Pure helpers for slots, rebinding, glyphs, autosave deferral and string tables.
 * Automation calls these without a world.
 */
struct SHELFWRIGHT_API FAutosaveGate
{
	bool bEnabled = true;
	bool bQueued = false;
	int32 Saves = 0;

	void OnRowCompleted();
	void NextFrame();
};

struct SHELFWRIGHT_API FVariantChoice
{
	bool bLocked = false;
	bool bClassic = false;

	/** First call locks the choice. A later call with the other variant fails. */
	bool TryChoose(bool bWantClassic);
};

namespace ShelfFlow
{
	bool MigrateSave(UShelfwrightSaveGame* Save);

	void DefaultChords(TArray<FActionChord>& Out);
	bool RebindKeyboard(TArray<FActionChord>& Chords, FName Action, const FKey& Key);
	bool RebindGamepad(TArray<FActionChord>& Chords, FName Action, const FKey& Key);
	const FActionChord* FindChord(const TArray<FActionChord>& Chords, FName Action);
	FString GlyphFor(const FKey& Key);

	/** key,text rows. Quotes are not used. Returns false when the file is missing. */
	bool LoadStringTable(const FString& Path, TMap<FName, FString>& Out);
	FString CultureDir(const FString& ProjectDir, const FString& Culture);
}
