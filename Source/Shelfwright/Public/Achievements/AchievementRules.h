#pragma once

#include "CoreMinimal.h"

/** One row on the achievements screen. Titles are ours; the condition ids match achievements.json. */
struct SHELFWRIGHT_API FAchievementLine
{
	FString Id;
	FString Title;
	FString Detail;
	bool bExtra = false;
	bool bUnlocked = false;
};

/**
 * The twelve achievements plus the three Expanded extras.
 * Tools/shelfwright/achievements.py is the reference. A second call does not award again.
 */
class SHELFWRIGHT_API FAchievementRules
{
public:
	bool Load(const FString& DataDir, FString& OutError);
	bool IsLoaded() const { return bLoaded; }

	void SetClassic(bool bInClassic) { bClassic = bInClassic; }
	bool IsClassic() const { return bClassic; }

	TArray<FString> NotifyValidRows(int32 ValidRows);
	TArray<FString> NotifySpellLevels(const TMap<FName, int32>& Levels);
	TArray<FString> NotifyMinors(int32 Count);
	TArray<FString> NotifyZones(int32 Count);
	TArray<FString> NotifyKeystones(int32 Count);
	TArray<FString> NotifyCuriosities(int32 Count);
	TArray<FString> OnExit(int32 ValidRows, int32 ShelvedBooks, float ElapsedSeconds, bool bUsedMajorMagic);
	TArray<FString> OnUltimate();

	void Lines(TArray<FAchievementLine>& Out) const;
	const TArray<FString>& Awards() const { return Awarded; }
	bool EverValidAtExit() const { return bEverValidExit; }
	bool IsSpecialUnlocked() const { return bSpecialUnlocked; }
	int32 SpellCount() const { return Spells.Num(); }
	void SpellIds(TArray<FName>& Out) const;
	int32 MaxLevel(FName SpellId) const;
	void SetSpecialUnlocked(bool bUnlocked) { bSpecialUnlocked = bUnlocked; }

	void Capture(TArray<FString>& OutAwards, bool& bOutEverValid) const;
	void Apply(const TArray<FString>& InAwards, bool bInEverValid);

private:
	struct FSpellMax
	{
		FName Id;
		int32 ClassicMax = 5;
		int32 ExpandedMax = 4;
	};

	struct FDef
	{
		FString Id;
		FString When;
		FString Title;
		FString Detail;
		FString Kind;
		bool bExtra = false;
		int32 Number = -1;
		int32 Shelved = -1;
		float ElapsedLess = -1.f;
		int32 Magic = -1;
	};

	TArray<FString> Consider(const FString& When, TFunctionRef<bool(const FDef&)> Match);
	bool Allows(const FDef& Def) const;

	bool bLoaded = false;
	bool bClassic = false;
	bool bEverValidExit = false;
	bool bSpecialUnlocked = false;
	int32 MaxValid = 0;
	TArray<FSpellMax> Spells;
	TArray<FDef> Defs;
	TArray<FString> Awarded;
};
