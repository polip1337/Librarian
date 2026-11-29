#include "Achievements/AchievementRules.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace AchievementJson
{
	bool Read(const FString& Path, TSharedPtr<FJsonValue>& Out)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Out) && Out.IsValid();
	}
}

bool FAchievementRules::Load(const FString& DataDir, FString& OutError)
{
	TSharedPtr<FJsonValue> AchValue;
	TSharedPtr<FJsonValue> SpellValue;
	if (!AchievementJson::Read(DataDir / TEXT("achievements.json"), AchValue) || !AchievementJson::Read(DataDir / TEXT("spells.json"), SpellValue))
	{
		OutError = TEXT("achievements or spells json missing");
		return false;
	}
	Spells.Reset();
	for (const TSharedPtr<FJsonValue>& Item : SpellValue->AsArray())
	{
		const TSharedPtr<FJsonObject> Object = Item->AsObject();
		FSpellMax& Spell = Spells.AddDefaulted_GetRef();
		Spell.Id = FName(*Object->GetStringField(TEXT("id")));
		Spell.ClassicMax = static_cast<int32>(Object->GetNumberField(TEXT("classic_max_level")));
		Spell.ExpandedMax = static_cast<int32>(Object->GetNumberField(TEXT("expanded_max_level")));
	}
	Defs.Reset();
	for (const TSharedPtr<FJsonValue>& Item : AchValue->AsArray())
	{
		const TSharedPtr<FJsonObject> Object = Item->AsObject();
		const TSharedPtr<FJsonObject> Condition = Object->GetObjectField(TEXT("condition"));
		FDef& Def = Defs.AddDefaulted_GetRef();
		Def.Id = Object->GetStringField(TEXT("id"));
		Def.When = Object->GetStringField(TEXT("award"));
		Def.Title = Object->HasField(TEXT("title")) ? Object->GetStringField(TEXT("title")) : Def.Id;
		Def.Detail = Object->HasField(TEXT("detail")) ? Object->GetStringField(TEXT("detail")) : Def.Title;
		Def.bExtra = Object->HasField(TEXT("extra")) && Object->GetBoolField(TEXT("extra"));
		Def.Kind = Condition->GetStringField(TEXT("kind"));
		if (Condition->HasField(TEXT("n")))
		{
			Def.Number = static_cast<int32>(Condition->GetNumberField(TEXT("n")));
		}
		if (Condition->HasField(TEXT("valid_rows")))
		{
			Def.Number = static_cast<int32>(Condition->GetNumberField(TEXT("valid_rows")));
		}
		if (Condition->HasField(TEXT("shelved_books")))
		{
			Def.Shelved = static_cast<int32>(Condition->GetNumberField(TEXT("shelved_books")));
		}
		if (Condition->HasField(TEXT("elapsed_seconds_lt")))
		{
			Def.ElapsedLess = static_cast<float>(Condition->GetNumberField(TEXT("elapsed_seconds_lt")));
		}
		if (Condition->HasField(TEXT("used_major_magic")))
		{
			Def.Magic = Condition->GetBoolField(TEXT("used_major_magic")) ? 1 : 0;
		}
	}
	bLoaded = Defs.Num() >= 12 && Spells.Num() == 5;
	if (!bLoaded)
	{
		OutError = TEXT("achievement table did not load");
	}
	return bLoaded;
}

void FAchievementRules::SpellIds(TArray<FName>& Out) const
{
	Out.Reset();
	for (const FSpellMax& Spell : Spells)
	{
		Out.Add(Spell.Id);
	}
}

int32 FAchievementRules::MaxLevel(FName SpellId) const
{
	for (const FSpellMax& Spell : Spells)
	{
		if (Spell.Id == SpellId)
		{
			return bClassic ? Spell.ClassicMax : Spell.ExpandedMax;
		}
	}
	return 0;
}

bool FAchievementRules::Allows(const FDef& Def) const
{
	return !(Def.bExtra && bClassic);
}

TArray<FString> FAchievementRules::Consider(const FString& When, TFunctionRef<bool(const FDef&)> Match)
{
	TArray<FString> Fresh;
	for (const FDef& Def : Defs)
	{
		if (Def.When != When || Awarded.Contains(Def.Id) || !Allows(Def) || !Match(Def))
		{
			continue;
		}
		Awarded.Add(Def.Id);
		Fresh.Add(Def.Id);
	}
	return Fresh;
}

TArray<FString> FAchievementRules::NotifyValidRows(int32 ValidRows)
{
	MaxValid = FMath::Max(MaxValid, ValidRows);
	return Consider(TEXT("on_reach"), [this](const FDef& Def)
	{
		return Def.Kind == TEXT("valid_rows_reached") && Def.Number >= 0 && MaxValid >= Def.Number;
	});
}

TArray<FString> FAchievementRules::NotifySpellLevels(const TMap<FName, int32>& Levels)
{
	int32 Unlocked = 0;
	bool bAllMax = Spells.Num() > 0;
	for (const FSpellMax& Spell : Spells)
	{
		const int32 Level = Levels.FindRef(Spell.Id);
		if (Level >= 1)
		{
			++Unlocked;
		}
		if (Level < (bClassic ? Spell.ClassicMax : Spell.ExpandedMax))
		{
			bAllMax = false;
		}
	}
	TArray<FString> Fresh = Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("spells_unlocked") && Def.Number >= 0 && Unlocked >= Def.Number;
	});
	Fresh.Append(Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("all_spells_max_level") && bAllMax;
	}));
	return Fresh;
}

TArray<FString> FAchievementRules::NotifyMinors(int32 Count)
{
	return Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("minor_abilities_owned") && Count >= Def.Number;
	});
}

TArray<FString> FAchievementRules::NotifyZones(int32 Count)
{
	return Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("zones_opened") && Count >= Def.Number;
	});
}

TArray<FString> FAchievementRules::NotifyKeystones(int32 Count)
{
	return Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("keystones_granted") && Count >= Def.Number;
	});
}

TArray<FString> FAchievementRules::NotifyCuriosities(int32 Count)
{
	return Consider(TEXT("on_reach"), [&](const FDef& Def)
	{
		return Def.Kind == TEXT("curiosities_found") && Count >= Def.Number;
	});
}

TArray<FString> FAchievementRules::OnExit(int32 ValidRows, int32 ShelvedBooks, float ElapsedSeconds, bool bUsedMajorMagic)
{
	TArray<FString> Fresh = Consider(TEXT("on_exit"), [&](const FDef& Def)
	{
		if (Def.Kind != TEXT("exit"))
		{
			return false;
		}
		bool bOk = (Def.Number < 0 || Def.Number == ValidRows) && (Def.Shelved < 0 || ShelvedBooks >= Def.Shelved);
		if (Def.ElapsedLess >= 0.f)
		{
			bOk = bOk && ElapsedSeconds < Def.ElapsedLess;
		}
		if (Def.Magic >= 0)
		{
			bOk = bOk && (bUsedMajorMagic ? 1 : 0) == Def.Magic;
		}
		if (Def.Number == 0 && bEverValidExit)
		{
			bOk = false;
		}
		return bOk;
	});
	if (ValidRows == 400)
	{
		bSpecialUnlocked = true;
	}
	if (ValidRows > 0)
	{
		bEverValidExit = true;
	}
	NotifyValidRows(ValidRows);
	return Fresh;
}

TArray<FString> FAchievementRules::OnUltimate()
{
	if (!bSpecialUnlocked)
	{
		return {};
	}
	return Consider(TEXT("on_ultimate"), [](const FDef& Def)
	{
		return Def.Kind == TEXT("special_stage_ultimate_used");
	});
}

void FAchievementRules::Lines(TArray<FAchievementLine>& Out) const
{
	Out.Reset();
	for (const FDef& Def : Defs)
	{
		FAchievementLine& Line = Out.AddDefaulted_GetRef();
		Line.Id = Def.Id;
		Line.Title = Def.Title;
		Line.Detail = Def.Detail;
		Line.bExtra = Def.bExtra;
		Line.bUnlocked = Awarded.Contains(Def.Id);
	}
}

void FAchievementRules::Capture(TArray<FString>& OutAwards, bool& bOutEverValid) const
{
	OutAwards = Awarded;
	bOutEverValid = bEverValidExit;
}

void FAchievementRules::Apply(const TArray<FString>& InAwards, bool bInEverValid)
{
	Awarded = InAwards;
	bEverValidExit = bInEverValid;
	bSpecialUnlocked = Awarded.Contains(TEXT("ach_grand")) || bEverValidExit;
}
