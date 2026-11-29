#pragma once

#include "CoreMinimal.h"
#include "Books/Book.h"
#include "Core/BookId.h"
#include "Core/RowValidation.h"

/** One book a spell may look at. Shelved books are visible to the test and must be left alone by Assemble. */
struct SHELFWRIGHT_API FSpellSubject
{
	FBookId Id;
	EBookState State = EBookState::Loose;
	FVector Location = FVector::ZeroVector;
	FName RowId;
	int32 Slot = INDEX_NONE;
	bool bHighlighted = false;
};

/** A row Auto-Shelving may fill from loose books. */
struct SHELFWRIGHT_API FSpellShelf
{
	FName Id;
	TArray<ShelfwrightRules::FSeriesSpec> Expected;
	TArray<TOptional<FBookId>> Slots;
};

struct SHELFWRIGHT_API FSpellCastResult
{
	bool bCast = false;
	FString Reason;
	int32 MovedLoose = 0;
	int32 SkippedShelved = 0;
	int32 Highlighted = 0;
	bool bRowValid = false;
	FName GuideRow;
	FString GuideText;
};

/**
 * Keystones, spells, Classic points and keys, waystones, the trolley, the Catalogue and the Recall Stone.
 * Every count, cooldown, radius and speed is read from Data. Automation tests drive this without a world.
 */
struct SHELFWRIGHT_API FProgressionRules
{
	bool Load(const FString& DataDir, FString& OutError);

	void SetClassic(bool bInClassic) { bClassic = bInClassic; }
	bool IsClassic() const { return bClassic; }

	/** Opens the sigil chest for this bookcase. A reward is applied once. A later rank stays sealed until the previous rank is owned. */
	bool NotifyBookcaseComplete(FName Bookcase);

	/** Developer console only. Does not consume a keystone. */
	void DeveloperGrantAbility(FName Ability);

	/** Classic hidden key. Expanded ignores it. */
	bool CollectKey(FName KeyId);

	void NotifyValidRowCount(int32 Count);
	/** Classic: the first time this row is valid, pay skill_points_per_row. */
	void NotifyRowFirstValid(FName RowId);

	/** Classic spends points to buy the next rank. Expanded refuses: ranks come from keystones. */
	bool TryBuySpellLevel(FName SpellId);

	void Tick(float DeltaSeconds);

	bool Cast(FName SpellId, TArray<FSpellSubject>& Books, TArray<FSpellShelf>& Shelves, FName AimedSeries, const FVector& Origin, const FVector& Destination, FSpellCastResult& Out);

	/** Moves up to recall_limit loose books to the pile. Shelved books stay. */
	int32 Recall(TArray<FSpellSubject>& Books, const FVector& Pile);

	bool LoadTrolley(TArray<FSpellSubject>& Books, const FBookId& Id);
	int32 TrolleyCount() const { return Trolley.Num(); }

	void RegisterWaystone(FName Zone);
	bool CanTravel(FName From, FName To) const;

	void SetCatalogueLevel(int32 Level);
	int32 GetCatalogueLevel() const { return CatalogueLevel; }
	FString CatalogueHint(const FString& SectionName, const FString& BookcaseId) const;

	bool HasAbility(FName Ability) const;
	int32 SpellLevel(FName SpellId) const;
	float CooldownRemaining(FName SpellId) const;
	int32 CarryCapacity() const;
	int32 SkillPoints() const { return Points; }
	int32 ValidRows() const { return ValidRowCount; }
	int32 GrantCount() const { return Granted.Num(); }
	bool IsRewardGranted(FName RewardId) const { return Granted.Contains(RewardId); }
	bool IsRewardSealed(FName RewardId) const { return Sealed.Contains(RewardId); }
	bool UsedMajorMagic() const { return bUsedMajorMagic; }
	const FString& GetCeremonyText() const { return CeremonyText; }
	float GetCeremonyRemaining() const { return CeremonyRemaining; }
	float WalkSpeed() const { return Numbers.WalkSpeed; }
	float SprintSpeed() const { return Numbers.SprintSpeed; }
	float JumpZ() const { return HasAbility(FName(TEXT("high_jump"))) ? Numbers.HighJumpZ : Numbers.JumpZ; }
	int32 RewardCount() const { return Rewards.Num(); }
	int32 SpellCount() const { return Spells.Num(); }
	FName RewardIdForBookcase(FName Bookcase) const;
	FName SpellForHotkey(int32 Hotkey) const;
	void SpellReadout(TArray<FString>& OutLines) const;

	void Capture(TArray<FName>& OutAbilities, TArray<FName>& OutSpellIds, TArray<int32>& OutSpellLevels, TArray<FName>& OutGranted, TArray<FName>& OutSealed, TArray<FName>& OutPointRows, TArray<FName>& OutWaystones, TArray<FName>& OutKeys, TArray<FName>& OutTrolley, int32& OutPoints, int32& OutCatalogue, int32& OutValidRows, bool& bOutClassic, bool& bOutMajor) const;
	void Apply(const TArray<FName>& InAbilities, const TArray<FName>& InSpellIds, const TArray<int32>& InSpellLevels, const TArray<FName>& InGranted, const TArray<FName>& InSealed, const TArray<FName>& InPointRows, const TArray<FName>& InWaystones, const TArray<FName>& InKeys, const TArray<FName>& InTrolley, int32 InPoints, int32 InCatalogue, int32 InValidRows, bool bInClassic, bool bInMajor);

	/** Drops owned abilities and spell ranks so a load has to put them back. */
	void ClearOwnedForTest();

private:
	struct FSpellDef
	{
		FName Id;
		float Cooldown = 0.f;
		int32 Hotkey = 0;
		int32 ClassicMax = 5;
		int32 ExpandedMax = 4;
		int32 ClassicUnlockRows = 0;
		bool bMajor = false;
		int32 LooseBooksPerLevel = 0;
		float Radius = 0.f;
	};

	struct FRewardDef
	{
		FName Id;
		FName Bookcase;
		FString Name;
		FString Kind;
		FName Ability;
		FName Spell;
		int32 Rank = 0;
	};

	struct FKeyDef
	{
		FName Id;
		FName Grants;
		bool bClassicOnly = true;
	};

	struct FNumbers
	{
		int32 BaseCarry = 3;
		int32 CarryPlus3 = 3;
		int32 CarryPlus2 = 2;
		int32 RecallLimit = 20;
		int32 TrolleyCapacity = 8;
		float CeremonySeconds = 2.f;
		float InsightSeconds = 8.f;
		int32 SkillPointsPerRow = 1;
		FName FoyerZone = FName(TEXT("Z1"));
		float WalkSpeed = 450.f;
		float SprintSpeed = 700.f;
		float JumpZ = 450.f;
		float HighJumpZ = 700.f;
		TArray<FString> CatalogueLevels;
	};

	const FSpellDef* FindSpell(FName Id) const;
	const FRewardDef* FindRewardByBookcase(FName Bookcase) const;
	int32 MaxLevel(const FSpellDef& Spell) const;
	int32 BookLimit(const FSpellDef& Spell) const;
	bool CanApply(const FRewardDef& Reward) const;
	void ApplyReward(const FRewardDef& Reward);
	void FlushSealed();
	void BeginCeremony(const FString& Text);
	bool SpendCooldown(const FSpellDef& Spell, FSpellCastResult& Out);

	bool bClassic = false;
	bool bUsedMajorMagic = false;
	int32 ValidRowCount = 0;
	int32 Points = 0;
	int32 CatalogueLevel = 0;
	float CeremonyRemaining = 0.f;
	float InsightRemaining = 0.f;
	FString CeremonyText;
	FNumbers Numbers;
	TArray<FSpellDef> Spells;
	TArray<FRewardDef> Rewards;
	TArray<FKeyDef> Keys;
	TMap<FName, int32> Levels;
	TSet<FName> Abilities;
	TSet<FName> Granted;
	TSet<FName> Sealed;
	TSet<FName> PointRows;
	TSet<FName> Waystones;
	TSet<FName> CollectedKeys;
	TArray<FBookId> Trolley;
	TMap<FName, float> CooldownLeft;
};
