#include "Progression/ProgressionRules.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Shelfwright.h"

namespace ProgressionJson
{
	bool ReadArray(const FString& Path, TArray<TSharedPtr<FJsonValue>>& Out)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Out);
	}

	bool ReadObject(const FString& Path, TSharedPtr<FJsonObject>& Out)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Out) && Out.IsValid();
	}

	FString Str(const FJsonObject& Object, const TCHAR* Field)
	{
		FString Value;
		Object.TryGetStringField(Field, Value);
		return Value;
	}

	int32 IntOf(const FJsonObject& Object, const TCHAR* Field)
	{
		int32 Value = 0;
		Object.TryGetNumberField(Field, Value);
		return Value;
	}

	double Num(const FJsonObject& Object, const TCHAR* Field)
	{
		double Value = 0.0;
		Object.TryGetNumberField(Field, Value);
		return Value;
	}
}

bool FProgressionRules::Load(const FString& DataDir, FString& OutError)
{
	TArray<TSharedPtr<FJsonValue>> SpellJson;
	TArray<TSharedPtr<FJsonValue>> RewardJson;
	TArray<TSharedPtr<FJsonValue>> KeyJson;
	TSharedPtr<FJsonObject> NumbersJson;
	if (!ProgressionJson::ReadArray(DataDir / TEXT("spells.json"), SpellJson)
		|| !ProgressionJson::ReadArray(DataDir / TEXT("rewards.json"), RewardJson)
		|| !ProgressionJson::ReadArray(DataDir / TEXT("keys.json"), KeyJson)
		|| !ProgressionJson::ReadObject(DataDir / TEXT("progression.json"), NumbersJson))
	{
		OutError = TEXT("progression data failed to load");
		return false;
	}
	Spells.Reset();
	for (const TSharedPtr<FJsonValue>& Value : SpellJson)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		if (!Object)
		{
			continue;
		}
		FSpellDef Spell;
		Spell.Id = FName(*ProgressionJson::Str(*Object, TEXT("id")));
		Spell.Cooldown = static_cast<float>(ProgressionJson::Num(*Object, TEXT("cooldown_s")));
		Spell.Hotkey = ProgressionJson::IntOf(*Object, TEXT("hotkey"));
		Spell.ClassicMax = ProgressionJson::IntOf(*Object, TEXT("classic_max_level"));
		Spell.ExpandedMax = ProgressionJson::IntOf(*Object, TEXT("expanded_max_level"));
		Spell.ClassicUnlockRows = ProgressionJson::IntOf(*Object, TEXT("classic_unlock_rows"));
		Object->TryGetBoolField(TEXT("major"), Spell.bMajor);
		Spell.LooseBooksPerLevel = ProgressionJson::IntOf(*Object, TEXT("loose_books_per_level"));
		Spell.Radius = static_cast<float>(ProgressionJson::Num(*Object, TEXT("radius_cm")));
		Spells.Add(Spell);
	}
	Rewards.Reset();
	for (const TSharedPtr<FJsonValue>& Value : RewardJson)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		if (!Object)
		{
			continue;
		}
		FRewardDef Reward;
		Reward.Id = FName(*ProgressionJson::Str(*Object, TEXT("id")));
		Reward.Bookcase = FName(*ProgressionJson::Str(*Object, TEXT("bookcase")));
		Reward.Name = ProgressionJson::Str(*Object, TEXT("name"));
		Reward.Kind = ProgressionJson::Str(*Object, TEXT("kind"));
		Reward.Ability = FName(*ProgressionJson::Str(*Object, TEXT("ability")));
		Reward.Spell = FName(*ProgressionJson::Str(*Object, TEXT("spell")));
		Reward.Rank = ProgressionJson::IntOf(*Object, TEXT("rank"));
		Rewards.Add(Reward);
	}
	Keys.Reset();
	for (const TSharedPtr<FJsonValue>& Value : KeyJson)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		if (!Object)
		{
			continue;
		}
		FKeyDef Key;
		Key.Id = FName(*ProgressionJson::Str(*Object, TEXT("id")));
		Key.Grants = FName(*ProgressionJson::Str(*Object, TEXT("grants")));
		Object->TryGetBoolField(TEXT("classic_only"), Key.bClassicOnly);
		Keys.Add(Key);
	}
	Numbers.BaseCarry = ProgressionJson::IntOf(*NumbersJson, TEXT("base_carry"));
	Numbers.CarryPlus3 = ProgressionJson::IntOf(*NumbersJson, TEXT("carry_plus_3"));
	Numbers.CarryPlus2 = ProgressionJson::IntOf(*NumbersJson, TEXT("carry_plus_2"));
	Numbers.RecallLimit = ProgressionJson::IntOf(*NumbersJson, TEXT("recall_limit"));
	Numbers.TrolleyCapacity = ProgressionJson::IntOf(*NumbersJson, TEXT("trolley_capacity"));
	Numbers.CeremonySeconds = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("ceremony_seconds")));
	Numbers.InsightSeconds = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("insight_highlight_seconds")));
	Numbers.SkillPointsPerRow = ProgressionJson::IntOf(*NumbersJson, TEXT("skill_points_per_row"));
	Numbers.FoyerZone = FName(*ProgressionJson::Str(*NumbersJson, TEXT("foyer_zone")));
	Numbers.WalkSpeed = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("walk_speed")));
	Numbers.SprintSpeed = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("sprint_speed")));
	Numbers.JumpZ = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("jump_z")));
	Numbers.HighJumpZ = static_cast<float>(ProgressionJson::Num(*NumbersJson, TEXT("high_jump_z")));
	Numbers.CatalogueLevels.Reset();
	const TArray<TSharedPtr<FJsonValue>>* CatalogueJson = nullptr;
	if (NumbersJson->TryGetArrayField(TEXT("catalogue_levels"), CatalogueJson))
	{
		for (const TSharedPtr<FJsonValue>& Value : *CatalogueJson)
		{
			Numbers.CatalogueLevels.Add(Value->AsString());
		}
	}
	if (Spells.Num() != 5 || Rewards.Num() != 26 || Keys.Num() != 4)
	{
		OutError = FString::Printf(TEXT("expected 5 spells, 26 rewards and 4 keys, got %d %d %d"), Spells.Num(), Rewards.Num(), Keys.Num());
		return false;
	}
	return true;
}

const FProgressionRules::FSpellDef* FProgressionRules::FindSpell(FName Id) const
{
	for (const FSpellDef& Spell : Spells)
	{
		if (Spell.Id == Id)
		{
			return &Spell;
		}
	}
	return nullptr;
}

const FProgressionRules::FRewardDef* FProgressionRules::FindRewardByBookcase(FName Bookcase) const
{
	for (const FRewardDef& Reward : Rewards)
	{
		if (Reward.Bookcase == Bookcase)
		{
			return &Reward;
		}
	}
	return nullptr;
}

FName FProgressionRules::SpellForHotkey(int32 Hotkey) const
{
	for (const FSpellDef& Spell : Spells)
	{
		if (Spell.Hotkey == Hotkey)
		{
			return Spell.Id;
		}
	}
	return NAME_None;
}

void FProgressionRules::SpellReadout(TArray<FString>& OutLines) const
{
	OutLines.Reset();
	for (const FSpellDef& Spell : Spells)
	{
		OutLines.Add(FString::Printf(TEXT("%d %s L%d  %.0fs"), Spell.Hotkey, *Spell.Id.ToString(), SpellLevel(Spell.Id), CooldownRemaining(Spell.Id)));
	}
	if (CeremonyRemaining > 0.f)
	{
		OutLines.Add(CeremonyText);
	}
	OutLines.Add(FString::Printf(TEXT("Carry %d  Trolley %d/%d  Points %d"), CarryCapacity(), Trolley.Num(), Numbers.TrolleyCapacity, Points));
}

FName FProgressionRules::RewardIdForBookcase(FName Bookcase) const
{
	const FRewardDef* Reward = FindRewardByBookcase(Bookcase);
	return Reward ? Reward->Id : NAME_None;
}

int32 FProgressionRules::MaxLevel(const FSpellDef& Spell) const
{
	return bClassic ? Spell.ClassicMax : Spell.ExpandedMax;
}

int32 FProgressionRules::SpellLevel(FName SpellId) const
{
	const int32* Found = Levels.Find(SpellId);
	return Found ? *Found : 0;
}

int32 FProgressionRules::BookLimit(const FSpellDef& Spell) const
{
	const int32 Level = SpellLevel(Spell.Id);
	if (Level <= 0)
	{
		return 0;
	}
	if (Spell.LooseBooksPerLevel <= 0)
	{
		return MAX_int32;
	}
	return Spell.LooseBooksPerLevel * Level;
}

bool FProgressionRules::HasAbility(FName Ability) const
{
	return Abilities.Contains(Ability);
}

int32 FProgressionRules::CarryCapacity() const
{
	int32 Capacity = Numbers.BaseCarry;
	if (HasAbility(FName(TEXT("carry_plus_3"))))
	{
		Capacity += Numbers.CarryPlus3;
	}
	if (HasAbility(FName(TEXT("carry_plus_2"))))
	{
		Capacity += Numbers.CarryPlus2;
	}
	return Capacity;
}

float FProgressionRules::CooldownRemaining(FName SpellId) const
{
	const float* Found = CooldownLeft.Find(SpellId);
	return Found ? *Found : 0.f;
}

void FProgressionRules::BeginCeremony(const FString& Text)
{
	CeremonyText = Text;
	CeremonyRemaining = Numbers.CeremonySeconds;
}

void FProgressionRules::Tick(float DeltaSeconds)
{
	CeremonyRemaining = FMath::Max(0.f, CeremonyRemaining - DeltaSeconds);
	InsightRemaining = FMath::Max(0.f, InsightRemaining - DeltaSeconds);
	for (TPair<FName, float>& Pair : CooldownLeft)
	{
		Pair.Value = FMath::Max(0.f, Pair.Value - DeltaSeconds);
	}
}

bool FProgressionRules::CanApply(const FRewardDef& Reward) const
{
	if (Reward.Kind == TEXT("minor") || Reward.Kind == TEXT("utility"))
	{
		return true;
	}
	const int32 Level = SpellLevel(Reward.Spell);
	return Reward.Rank == Level + 1;
}

void FProgressionRules::FlushSealed()
{
	bool bProgress = true;
	while (bProgress)
	{
		bProgress = false;
		TArray<FName> Pending = Sealed.Array();
		for (const FName& Id : Pending)
		{
			const FRewardDef* Reward = nullptr;
			for (const FRewardDef& Candidate : Rewards)
			{
				if (Candidate.Id == Id)
				{
					Reward = &Candidate;
					break;
				}
			}
			if (Reward && CanApply(*Reward))
			{
				Sealed.Remove(Id);
				ApplyReward(*Reward);
				bProgress = true;
			}
		}
	}
}

void FProgressionRules::ApplyReward(const FRewardDef& Reward)
{
	Granted.Add(Reward.Id);
	if (Reward.Kind == TEXT("minor") || Reward.Kind == TEXT("utility"))
	{
		Abilities.Add(Reward.Ability);
		BeginCeremony(FString::Printf(TEXT("Sigil chest: %s grants %s"), *Reward.Name, *Reward.Ability.ToString()));
	}
	else
	{
		Levels.Add(Reward.Spell, Reward.Rank);
		BeginCeremony(FString::Printf(TEXT("Sigil chest: %s grants %s %d"), *Reward.Name, *Reward.Spell.ToString(), Reward.Rank));
	}
	FlushSealed();
}

bool FProgressionRules::NotifyBookcaseComplete(FName Bookcase)
{
	const FRewardDef* Reward = FindRewardByBookcase(Bookcase);
	if (!Reward)
	{
		return false;
	}
	if (Granted.Contains(Reward->Id) || Sealed.Contains(Reward->Id))
	{
		return false;
	}
	if (!CanApply(*Reward))
	{
		Sealed.Add(Reward->Id);
		BeginCeremony(FString::Printf(TEXT("Sigil chest sealed: %s waits for the previous rank"), *Reward->Name));
		return true;
	}
	ApplyReward(*Reward);
	return true;
}

void FProgressionRules::DeveloperGrantAbility(FName Ability)
{
	Abilities.Add(Ability);
	UE_LOG(LogShelfwright, Display, TEXT("SW_DEV grant %s"), *Ability.ToString());
}

bool FProgressionRules::CollectKey(FName KeyId)
{
	const FKeyDef* Key = nullptr;
	for (const FKeyDef& Candidate : Keys)
	{
		if (Candidate.Id == KeyId)
		{
			Key = &Candidate;
			break;
		}
	}
	if (!Key || CollectedKeys.Contains(KeyId))
	{
		return false;
	}
	if (Key->bClassicOnly && !bClassic)
	{
		return false;
	}
	CollectedKeys.Add(KeyId);
	Abilities.Add(Key->Grants);
	BeginCeremony(FString::Printf(TEXT("Hidden key grants %s"), *Key->Grants.ToString()));
	return true;
}

void FProgressionRules::NotifyValidRowCount(int32 Count)
{
	ValidRowCount = Count;
}

void FProgressionRules::NotifyRowFirstValid(FName RowId)
{
	if (!bClassic || PointRows.Contains(RowId))
	{
		return;
	}
	PointRows.Add(RowId);
	Points += Numbers.SkillPointsPerRow;
}

bool FProgressionRules::TryBuySpellLevel(FName SpellId)
{
	if (!bClassic)
	{
		return false;
	}
	const FSpellDef* Spell = FindSpell(SpellId);
	if (!Spell)
	{
		return false;
	}
	const int32 Level = SpellLevel(SpellId);
	const int32 Next = Level + 1;
	if (Next > MaxLevel(*Spell) || ValidRowCount < Spell->ClassicUnlockRows || Points < Next)
	{
		return false;
	}
	Points -= Next;
	Levels.Add(SpellId, Next);
	BeginCeremony(FString::Printf(TEXT("Skill points buy %s %d"), *SpellId.ToString(), Next));
	return true;
}

bool FProgressionRules::SpendCooldown(const FSpellDef& Spell, FSpellCastResult& Out)
{
	if (SpellLevel(Spell.Id) < 1)
	{
		Out.Reason = TEXT("locked");
		return false;
	}
	if (CooldownRemaining(Spell.Id) > 0.f)
	{
		Out.Reason = TEXT("cooldown");
		return false;
	}
	CooldownLeft.Add(Spell.Id, Spell.Cooldown);
	if (Spell.bMajor)
	{
		bUsedMajorMagic = true;
	}
	Out.bCast = true;
	return true;
}

bool FProgressionRules::Cast(FName SpellId, TArray<FSpellSubject>& Books, TArray<FSpellShelf>& Shelves, FName AimedSeries, const FVector& Origin, const FVector& Destination, FSpellCastResult& Out)
{
	const FSpellDef* Spell = FindSpell(SpellId);
	if (!Spell)
	{
		Out.Reason = TEXT("unknown spell");
		return false;
	}
	if (!SpendCooldown(*Spell, Out))
	{
		return false;
	}
	const int32 Limit = BookLimit(*Spell);
	if (SpellId == FName(TEXT("sort")))
	{
		TArray<int32> Chosen;
		for (int32 Index = 0; Index < Books.Num() && Chosen.Num() < Limit; ++Index)
		{
			if (Books[Index].State == EBookState::Loose)
			{
				Chosen.Add(Index);
			}
		}
		TArray<FSpellSubject> Sorted;
		for (int32 Index : Chosen)
		{
			Sorted.Add(Books[Index]);
		}
		Sorted.Sort([](const FSpellSubject& Left, const FSpellSubject& Right)
		{
			if (Left.Id.SeriesId != Right.Id.SeriesId)
			{
				return Left.Id.SeriesId.LexicalLess(Right.Id.SeriesId);
			}
			return Left.Id.Volume < Right.Id.Volume;
		});
		for (int32 Slot = 0; Slot < Chosen.Num(); ++Slot)
		{
			Books[Chosen[Slot]] = Sorted[Slot];
		}
		Out.MovedLoose = Chosen.Num();
		return true;
	}
	if (SpellId == FName(TEXT("shelf_guide")))
	{
		for (const FSpellShelf& Shelf : Shelves)
		{
			for (const ShelfwrightRules::FSeriesSpec& Spec : Shelf.Expected)
			{
				if (Spec.Id == AimedSeries)
				{
					Out.GuideRow = Shelf.Id;
					Out.GuideText = Shelf.Id.ToString();
					return true;
				}
			}
		}
		Out.Reason = TEXT("no shelf");
		Out.bCast = false;
		CooldownLeft.Add(SpellId, 0.f);
		return false;
	}
	if (SpellId == FName(TEXT("insight")))
	{
		for (FSpellSubject& Book : Books)
		{
			if (Book.Id.SeriesId != AimedSeries || Book.State != EBookState::Loose)
			{
				continue;
			}
			if (Spell->Radius > 0.f && FVector::Dist(Book.Location, Origin) > Spell->Radius)
			{
				continue;
			}
			Book.bHighlighted = true;
			++Out.Highlighted;
		}
		InsightRemaining = Numbers.InsightSeconds;
		return true;
	}
	if (SpellId == FName(TEXT("assemble")))
	{
		int32 Moved = 0;
		for (FSpellSubject& Book : Books)
		{
			if (Book.Id.SeriesId != AimedSeries)
			{
				continue;
			}
			if (Book.State == EBookState::Shelved)
			{
				++Out.SkippedShelved;
				continue;
			}
			if (Book.State != EBookState::Loose || Moved >= Limit)
			{
				continue;
			}
			if (Spell->Radius > 0.f && FVector::Dist(Book.Location, Origin) > Spell->Radius)
			{
				continue;
			}
			const FVector Before = Book.Location;
			Book.Location = Destination;
			if (!Before.Equals(Book.Location, 0.1f))
			{
				++Moved;
			}
			else
			{
				++Moved;
			}
		}
		Out.MovedLoose = Moved;
		return true;
	}
	if (SpellId == FName(TEXT("auto_shelving")))
	{
		for (FSpellShelf& Shelf : Shelves)
		{
			if (ShelfwrightRules::IsRowValid(Shelf.Slots, Shelf.Expected))
			{
				continue;
			}
			int32 Placed = 0;
			TArray<FBookId> Wanted;
			for (const ShelfwrightRules::FSeriesSpec& Spec : Shelf.Expected)
			{
				for (int32 Volume = 1; Volume <= Spec.Volumes; ++Volume)
				{
					Wanted.Add(FBookId(Spec.Id, Volume));
				}
			}
			if (Shelf.Slots.Num() < Wanted.Num())
			{
				Shelf.Slots.SetNum(Wanted.Num());
			}
			for (int32 Slot = 0; Slot < Wanted.Num() && Placed < Limit; ++Slot)
			{
				if (Shelf.Slots[Slot].IsSet())
				{
					continue;
				}
				for (FSpellSubject& Book : Books)
				{
					if (Book.State == EBookState::Loose && Book.Id == Wanted[Slot])
					{
						Book.State = EBookState::Shelved;
						Book.RowId = Shelf.Id;
						Book.Slot = Slot;
						Shelf.Slots[Slot] = Book.Id;
						++Placed;
						break;
					}
				}
			}
			Out.MovedLoose += Placed;
			Out.bRowValid = ShelfwrightRules::IsRowValid(Shelf.Slots, Shelf.Expected);
			if (Out.bRowValid)
			{
				return true;
			}
		}
		return true;
	}
	Out.Reason = TEXT("no effect");
	Out.bCast = false;
	return false;
}

int32 FProgressionRules::Recall(TArray<FSpellSubject>& Books, const FVector& Pile)
{
	int32 Moved = 0;
	for (FSpellSubject& Book : Books)
	{
		if (Book.State != EBookState::Loose || Moved >= Numbers.RecallLimit)
		{
			continue;
		}
		Book.Location = Pile + FVector(0.f, static_cast<float>(Moved) * 8.f, 0.f);
		++Moved;
	}
	return Moved;
}

bool FProgressionRules::LoadTrolley(TArray<FSpellSubject>& Books, const FBookId& Id)
{
	if (!HasAbility(FName(TEXT("book_trolley"))) || Trolley.Num() >= Numbers.TrolleyCapacity)
	{
		return false;
	}
	for (FSpellSubject& Book : Books)
	{
		if (Book.Id == Id && Book.State == EBookState::Loose)
		{
			Book.State = EBookState::Staged;
			Trolley.Add(Id);
			return true;
		}
	}
	return false;
}

void FProgressionRules::RegisterWaystone(FName Zone)
{
	Waystones.Add(Zone);
}

bool FProgressionRules::CanTravel(FName From, FName To) const
{
	return HasAbility(FName(TEXT("waystone_network"))) && Waystones.Contains(From) && Waystones.Contains(To);
}

void FProgressionRules::SetCatalogueLevel(int32 Level)
{
	const int32 MaxLevelIndex = FMath::Max(0, Numbers.CatalogueLevels.Num() - 1);
	CatalogueLevel = FMath::Clamp(Level, 0, MaxLevelIndex);
}

FString FProgressionRules::CatalogueHint(const FString& SectionName, const FString& BookcaseId) const
{
	if (!Numbers.CatalogueLevels.IsValidIndex(CatalogueLevel) || Numbers.CatalogueLevels[CatalogueLevel] == TEXT("off"))
	{
		return FString();
	}
	if (Numbers.CatalogueLevels[CatalogueLevel] == TEXT("section"))
	{
		return SectionName;
	}
	return SectionName + TEXT(" ") + BookcaseId;
}

void FProgressionRules::Capture(TArray<FName>& OutAbilities, TArray<FName>& OutSpellIds, TArray<int32>& OutSpellLevels, TArray<FName>& OutGranted, TArray<FName>& OutSealed, TArray<FName>& OutPointRows, TArray<FName>& OutWaystones, TArray<FName>& OutKeys, TArray<FName>& OutTrolley, int32& OutPoints, int32& OutCatalogue, int32& OutValidRows, bool& bOutClassic, bool& bOutMajor) const
{
	OutAbilities = Abilities.Array();
	OutSpellIds.Reset();
	OutSpellLevels.Reset();
	for (const TPair<FName, int32>& Pair : Levels)
	{
		OutSpellIds.Add(Pair.Key);
		OutSpellLevels.Add(Pair.Value);
	}
	OutGranted = Granted.Array();
	OutSealed = Sealed.Array();
	OutPointRows = PointRows.Array();
	OutWaystones = Waystones.Array();
	OutKeys = CollectedKeys.Array();
	OutTrolley.Reset();
	for (const FBookId& Id : Trolley)
	{
		OutTrolley.Add(Id.SeriesId);
	}
	OutPoints = Points;
	OutCatalogue = CatalogueLevel;
	OutValidRows = ValidRowCount;
	bOutClassic = bClassic;
	bOutMajor = bUsedMajorMagic;
}

void FProgressionRules::ClearOwnedForTest()
{
	Abilities.Reset();
	Levels.Reset();
	Granted.Reset();
	Sealed.Reset();
}

void FProgressionRules::Apply(const TArray<FName>& InAbilities, const TArray<FName>& InSpellIds, const TArray<int32>& InSpellLevels, const TArray<FName>& InGranted, const TArray<FName>& InSealed, const TArray<FName>& InPointRows, const TArray<FName>& InWaystones, const TArray<FName>& InKeys, const TArray<FName>& InTrolley, int32 InPoints, int32 InCatalogue, int32 InValidRows, bool bInClassic, bool bInMajor)
{
	Abilities.Reset();
	for (const FName& Id : InAbilities)
	{
		Abilities.Add(Id);
	}
	Levels.Reset();
	for (int32 Index = 0; Index < InSpellIds.Num() && Index < InSpellLevels.Num(); ++Index)
	{
		Levels.Add(InSpellIds[Index], InSpellLevels[Index]);
	}
	Granted.Reset();
	for (const FName& Id : InGranted)
	{
		Granted.Add(Id);
	}
	Sealed.Reset();
	for (const FName& Id : InSealed)
	{
		Sealed.Add(Id);
	}
	PointRows.Reset();
	for (const FName& Id : InPointRows)
	{
		PointRows.Add(Id);
	}
	Waystones.Reset();
	for (const FName& Id : InWaystones)
	{
		Waystones.Add(Id);
	}
	CollectedKeys.Reset();
	for (const FName& Id : InKeys)
	{
		CollectedKeys.Add(Id);
	}
	Trolley.Reset();
	for (const FName& Series : InTrolley)
	{
		Trolley.Add(FBookId(Series, 1));
	}
	Points = InPoints;
	CatalogueLevel = InCatalogue;
	ValidRowCount = InValidRows;
	bClassic = bInClassic;
	bUsedMajorMagic = bInMajor;
}
