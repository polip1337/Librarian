#include "Endgame/EndgameRules.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace EndgameJson
{
	bool ReadFile(const FString& Path, TSharedPtr<FJsonValue>& Out)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Out) && Out.IsValid();
	}

	double Num(const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, double Fallback = 0.0)
	{
		return Object.IsValid() && Object->HasField(Key) ? Object->GetNumberField(Key) : Fallback;
	}
}

bool FEndgameRules::Load(const FString& DataDir, FString& OutError)
{
	TSharedPtr<FJsonValue> EvalValue;
	TSharedPtr<FJsonValue> AchValue;
	if (!EndgameJson::ReadFile(DataDir / TEXT("evaluation.json"), EvalValue) || !EndgameJson::ReadFile(DataDir / TEXT("achievements.json"), AchValue))
	{
		OutError = TEXT("evaluation or achievements json missing");
		return false;
	}
	const TSharedPtr<FJsonObject> Eval = EvalValue->AsObject();
	const TSharedPtr<FJsonObject> Air = Eval.IsValid() ? Eval->GetObjectField(TEXT("atmosphere")) : nullptr;
	const TSharedPtr<FJsonObject> Weights = Eval.IsValid() ? Eval->GetObjectField(TEXT("weights")) : nullptr;
	if (!Air.IsValid() || !Weights.IsValid())
	{
		OutError = TEXT("evaluation json has no atmosphere or weights");
		return false;
	}
	Books = static_cast<int32>(EndgameJson::Num(Air, TEXT("total_books")));
	Rows = static_cast<int32>(EndgameJson::Num(Air, TEXT("total_rows")));
	SpeedFullSeconds = static_cast<float>(EndgameJson::Num(Air, TEXT("speed_full_seconds"), 10800.0));
	WeightValid = static_cast<float>(EndgameJson::Num(Weights, TEXT("valid_rows")));
	WeightAccuracy = static_cast<float>(EndgameJson::Num(Weights, TEXT("placement_accuracy")));
	WeightSpeed = static_cast<float>(EndgameJson::Num(Weights, TEXT("speed")));
	ReverbMin = static_cast<float>(EndgameJson::Num(Air, TEXT("reverb_min")));
	ReverbMax = static_cast<float>(EndgameJson::Num(Air, TEXT("reverb_max")));
	MusicMin = static_cast<float>(EndgameJson::Num(Air, TEXT("music_min")));
	MusicMax = static_cast<float>(EndgameJson::Num(Air, TEXT("music_max")));
	AmbienceMin = static_cast<float>(EndgameJson::Num(Air, TEXT("ambience_min")));
	AmbienceMax = static_cast<float>(EndgameJson::Num(Air, TEXT("ambience_max")));
	GlowScale = static_cast<float>(EndgameJson::Num(Air, TEXT("glow")));
	Grades.Reset();
	for (const TSharedPtr<FJsonValue>& Item : Eval->GetArrayField(TEXT("grades")))
	{
		const TSharedPtr<FJsonObject> Grade = Item->AsObject();
		Grades.Add(TPair<float, FString>(static_cast<float>(Grade->GetNumberField(TEXT("min"))), Grade->GetStringField(TEXT("grade"))));
	}
	Grades.Sort([](const TPair<float, FString>& A, const TPair<float, FString>& B) { return A.Key > B.Key; });
	ZonePresets.Reset();
	for (const TSharedPtr<FJsonValue>& Item : Air->GetArrayField(TEXT("zone_presets")))
	{
		const TSharedPtr<FJsonObject> Zone = Item->AsObject();
		ZonePresets.Add(FName(*Zone->GetStringField(TEXT("id"))),
			TPair<float, float>(static_cast<float>(Zone->GetNumberField(TEXT("pitch"))), static_cast<float>(Zone->GetNumberField(TEXT("wet")))));
	}
	AwardTable.Reset();
	for (const TSharedPtr<FJsonValue>& Item : AchValue->AsArray())
	{
		const TSharedPtr<FJsonObject> Object = Item->AsObject();
		const TSharedPtr<FJsonObject> Condition = Object->GetObjectField(TEXT("condition"));
		FAward& Spec = AwardTable.AddDefaulted_GetRef();
		Spec.Id = Object->GetStringField(TEXT("id"));
		Spec.When = Object->GetStringField(TEXT("award"));
		if (Condition->HasField(TEXT("valid_rows")))
		{
			Spec.ValidRows = static_cast<int32>(Condition->GetNumberField(TEXT("valid_rows")));
		}
		if (Condition->HasField(TEXT("shelved_books")))
		{
			Spec.ShelvedBooks = static_cast<int32>(Condition->GetNumberField(TEXT("shelved_books")));
		}
		if (Condition->HasField(TEXT("n")) && Condition->GetStringField(TEXT("kind")) == TEXT("valid_rows_reached"))
		{
			Spec.ReachRows = static_cast<int32>(Condition->GetNumberField(TEXT("n")));
		}
		if (Condition->HasField(TEXT("elapsed_seconds_lt")))
		{
			Spec.ElapsedLessThan = static_cast<float>(Condition->GetNumberField(TEXT("elapsed_seconds_lt")));
		}
		if (Condition->HasField(TEXT("used_major_magic")))
		{
			Spec.Magic = Condition->GetBoolField(TEXT("used_major_magic")) ? 1 : 0;
		}
	}
	bLoaded = Books == 3072 && Rows == 400 && Grades.Num() >= 2 && AwardTable.Num() >= 4;
	if (!bLoaded)
	{
		OutError = TEXT("endgame data did not load the expected counts");
	}
	return bLoaded;
}

bool FEndgameRules::CanOpen(int32 ShelvedBooks) const
{
	return ShelvedBooks == Books;
}

bool FEndgameRules::NeedsConfirmation(int32 ValidRows) const
{
	return ValidRows < Rows;
}

FString FEndgameRules::EndingFor(int32 ValidRows) const
{
	if (ValidRows == Rows)
	{
		return TEXT("perfect");
	}
	return ValidRows == 0 ? TEXT("fired") : TEXT("passing");
}

float FEndgameRules::Score(int32 ValidRows, float Accuracy, float ElapsedSeconds) const
{
	const float Valid = Rows > 0 ? static_cast<float>(ValidRows) / static_cast<float>(Rows) : 0.f;
	const float Speed = SpeedFullSeconds > 0.f ? FMath::Clamp(1.f - ElapsedSeconds / SpeedFullSeconds, 0.f, 1.f) : 0.f;
	return WeightValid * Valid + WeightAccuracy * FMath::Clamp(Accuracy, 0.f, 1.f) + WeightSpeed * Speed;
}

FString FEndgameRules::GradeFor(int32 ValidRows, float Accuracy, float ElapsedSeconds) const
{
	const float Value = Score(ValidRows, Accuracy, ElapsedSeconds);
	for (const TPair<float, FString>& Grade : Grades)
	{
		if (Value >= Grade.Key)
		{
			return Grade.Value;
		}
	}
	return TEXT("D");
}

bool FEndgameRules::AlreadyAwarded(const FString& Id) const
{
	return Awarded.Contains(Id);
}

void FEndgameRules::Award(const FString& Id, TArray<FString>& OutNew)
{
	if (!AlreadyAwarded(Id))
	{
		Awarded.Add(Id);
		OutNew.Add(Id);
	}
}

void FEndgameRules::NotifyValidRows(int32 ValidRows)
{
	MaxValid = FMath::Max(MaxValid, ValidRows);
	TArray<FString> Fresh;
	for (const FAward& Spec : AwardTable)
	{
		if (Spec.When == TEXT("on_reach") && Spec.ReachRows >= 0 && MaxValid >= Spec.ReachRows)
		{
			this->Award(Spec.Id, Fresh);
		}
	}
}

bool FEndgameRules::TryExit(int32 ValidRows, int32 ShelvedBooks, float ElapsedSeconds, bool bUsedMajorMagic, bool bConfirmed, FString& OutEnding, FString& OutError)
{
	if (!CanOpen(ShelvedBooks))
	{
		OutError = TEXT("closed");
		return false;
	}
	if (NeedsConfirmation(ValidRows) && !bConfirmed)
	{
		OutError = TEXT("confirm");
		return false;
	}
	FExitRecord& Record = ExitLog.AddDefaulted_GetRef();
	Record.ValidRows = ValidRows;
	Record.ShelvedBooks = ShelvedBooks;
	Record.ElapsedSeconds = ElapsedSeconds;
	Record.bUsedMajorMagic = bUsedMajorMagic;
	Record.Ending = EndingFor(ValidRows);
	OutEnding = Record.Ending;
	ElapsedCarry = ElapsedSeconds;
	if (ValidRows == Rows)
	{
		bSpecialUnlocked = true;
	}
	NotifyValidRows(ValidRows);
	TArray<FString> Fresh;
	for (const FAward& Spec : AwardTable)
	{
		if (Spec.When != TEXT("on_exit") || AlreadyAwarded(Spec.Id))
		{
			continue;
		}
		bool bOk = (Spec.ValidRows < 0 || Spec.ValidRows == ValidRows) && (Spec.ShelvedBooks < 0 || ShelvedBooks >= Spec.ShelvedBooks);
		if (Spec.ElapsedLessThan >= 0.f)
		{
			bOk = bOk && ElapsedSeconds < Spec.ElapsedLessThan;
		}
		if (Spec.Magic >= 0)
		{
			bOk = bOk && (bUsedMajorMagic ? 1 : 0) == Spec.Magic;
		}
		if (bOk)
		{
			this->Award(Spec.Id, Fresh);
		}
	}
	OutError.Reset();
	return true;
}

bool FEndgameRules::UseUltimate(FString& OutError)
{
	if (!bSpecialUnlocked)
	{
		OutError = TEXT("locked");
		return false;
	}
	bUltimateUsed = true;
	TArray<FString> Fresh;
	for (const FAward& Spec : AwardTable)
	{
		if (Spec.When == TEXT("on_ultimate"))
		{
			this->Award(Spec.Id, Fresh);
		}
	}
	OutError.Reset();
	return true;
}

FAtmosphereMix FEndgameRules::MixFor(int32 ShelvedBooks, int32 ValidRows, FName Zone, bool bChime) const
{
	FAtmosphereMix Mix;
	Mix.Completion = Books > 0 ? FMath::Clamp(static_cast<float>(ShelvedBooks) / static_cast<float>(Books), 0.f, 1.f) : 0.f;
	Mix.Reverb = FMath::Lerp(ReverbMin, ReverbMax, Mix.Completion);
	Mix.Music = FMath::Lerp(MusicMin, MusicMax, Mix.Completion);
	Mix.Ambience = FMath::Lerp(AmbienceMin, AmbienceMax, Mix.Completion);
	Mix.Glow = (Rows > 0 ? static_cast<float>(ValidRows) / static_cast<float>(Rows) : 0.f) * GlowScale;
	Mix.Dust = 1.f - Mix.Completion;
	Mix.FloorReveal = Mix.Completion;
	Mix.Restoration = Mix.Completion;
	Mix.Zone = Zone;
	Mix.bChime = bChime;
	if (const TPair<float, float>* Preset = ZonePresets.Find(Zone))
	{
		Mix.ZonePitch = Preset->Key;
		Mix.ZoneWet = Preset->Value;
	}
	return Mix;
}

void FEndgameRules::Capture(TArray<int32>& OutValid, TArray<int32>& OutShelved, TArray<float>& OutElapsed, TArray<bool>& OutMagic, TArray<FString>& OutEndings, TArray<FString>& OutAwards, bool& bOutSpecial, bool& bOutUltimate, float& OutElapsedSeconds) const
{
	OutValid.Reset();
	OutShelved.Reset();
	OutElapsed.Reset();
	OutMagic.Reset();
	OutEndings.Reset();
	for (const FExitRecord& Record : ExitLog)
	{
		OutValid.Add(Record.ValidRows);
		OutShelved.Add(Record.ShelvedBooks);
		OutElapsed.Add(Record.ElapsedSeconds);
		OutMagic.Add(Record.bUsedMajorMagic);
		OutEndings.Add(Record.Ending);
	}
	OutAwards = Awarded;
	bOutSpecial = bSpecialUnlocked;
	bOutUltimate = bUltimateUsed;
	OutElapsedSeconds = ElapsedCarry;
}

void FEndgameRules::Apply(const TArray<int32>& InValid, const TArray<int32>& InShelved, const TArray<float>& InElapsed, const TArray<bool>& InMagic, const TArray<FString>& InEndings, const TArray<FString>& InAwards, bool bInSpecial, bool bInUltimate, float InElapsedSeconds)
{
	ExitLog.Reset();
	const int32 Count = FMath::Min(InValid.Num(), FMath::Min(InShelved.Num(), FMath::Min(InElapsed.Num(), InMagic.Num())));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FExitRecord& Record = ExitLog.AddDefaulted_GetRef();
		Record.ValidRows = InValid[Index];
		Record.ShelvedBooks = InShelved[Index];
		Record.ElapsedSeconds = InElapsed[Index];
		Record.bUsedMajorMagic = InMagic[Index];
		Record.Ending = InEndings.IsValidIndex(Index) ? InEndings[Index] : EndingFor(Record.ValidRows);
		MaxValid = FMath::Max(MaxValid, Record.ValidRows);
	}
	Awarded = InAwards;
	bSpecialUnlocked = bInSpecial;
	bUltimateUsed = bInUltimate;
	ElapsedCarry = InElapsedSeconds;
}
