#include "Zones/ZoneGates.h"

#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Shelfwright.h"

namespace
{
	FString ZoneGatesAbilityClause(const FString& Ability)
	{
		if (Ability == TEXT("high_jump"))
		{
			return TEXT("need high jump");
		}
		if (Ability == TEXT("sprint"))
		{
			return TEXT("need sprint");
		}
		return FString::Printf(TEXT("need %s"), *Ability.Replace(TEXT("_"), TEXT(" ")));
	}

	void ZoneGatesCollectClauses(const TSharedPtr<FJsonObject>& Cond, const FZoneProgress& Progress, bool& bHasRows, int32& Threshold, TArray<FString>& Extras)
	{
		if (!Cond.IsValid())
		{
			return;
		}
		FString Type;
		if (!Cond->TryGetStringField(TEXT("type"), Type))
		{
			return;
		}
		if (Type == TEXT("RowsCompletedTotal"))
		{
			int32 Count = 0;
			Cond->TryGetNumberField(TEXT("n"), Count);
			bHasRows = true;
			Threshold = FMath::Max(Threshold, Count);
		}
		else if (Type == TEXT("AbilityOwned"))
		{
			FString Ability;
			Cond->TryGetStringField(TEXT("ability"), Ability);
			if (!Progress.OwnedAbilities.Contains(FName(*Ability)))
			{
				Extras.Add(ZoneGatesAbilityClause(Ability));
			}
		}
		else if (Type == TEXT("BookcaseComplete"))
		{
			FString Bookcase;
			Cond->TryGetStringField(TEXT("bookcase"), Bookcase);
			if (!Progress.CompleteBookcases.Contains(FName(*Bookcase)))
			{
				Extras.Add(FString::Printf(TEXT("need case %s"), *Bookcase));
			}
		}
		else if (Type == TEXT("KeystoneBookcasesCompleted"))
		{
			int32 Count = 0;
			Cond->TryGetNumberField(TEXT("n"), Count);
			if (Progress.CompleteKeystoneBookcases < Count)
			{
				Extras.Add(FString::Printf(TEXT("need %d keystone cases"), Count));
			}
		}
		else if (Type == TEXT("And"))
		{
			const TArray<TSharedPtr<FJsonValue>>* Args = nullptr;
			if (Cond->TryGetArrayField(TEXT("args"), Args) && Args)
			{
				for (const TSharedPtr<FJsonValue>& Value : *Args)
				{
					const TSharedPtr<FJsonObject>* Child = nullptr;
					if (Value.IsValid() && Value->TryGetObject(Child) && Child)
					{
						ZoneGatesCollectClauses(*Child, Progress, bHasRows, Threshold, Extras);
					}
				}
			}
		}
	}
}

bool EvaluateGateCondition(const TSharedPtr<FJsonObject>& Cond, const FZoneProgress& Progress)
{
	if (!Cond.IsValid())
	{
		return true;
	}
	FString Type;
	if (!Cond->TryGetStringField(TEXT("type"), Type))
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zone gate condition has no type"));
		return false;
	}
	if (Type == TEXT("RowsCompletedTotal"))
	{
		int32 Count = 0;
		Cond->TryGetNumberField(TEXT("n"), Count);
		return Progress.ValidRows >= Count;
	}
	if (Type == TEXT("AbilityOwned"))
	{
		FString Ability;
		Cond->TryGetStringField(TEXT("ability"), Ability);
		return Progress.OwnedAbilities.Contains(FName(*Ability));
	}
	if (Type == TEXT("BookcaseComplete"))
	{
		FString Bookcase;
		Cond->TryGetStringField(TEXT("bookcase"), Bookcase);
		return Progress.CompleteBookcases.Contains(FName(*Bookcase));
	}
	if (Type == TEXT("KeystoneBookcasesCompleted"))
	{
		int32 Count = 0;
		Cond->TryGetNumberField(TEXT("n"), Count);
		return Progress.CompleteKeystoneBookcases >= Count;
	}
	if (Type == TEXT("And"))
	{
		const TArray<TSharedPtr<FJsonValue>>* Args = nullptr;
		if (!Cond->TryGetArrayField(TEXT("args"), Args) || !Args)
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Args)
		{
			const TSharedPtr<FJsonObject>* Child = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Child) || !Child || !EvaluateGateCondition(*Child, Progress))
			{
				return false;
			}
		}
		return true;
	}
	UE_LOG(LogShelfwright, Error, TEXT("Zone gate unknown condition type %s"), *Type);
	return false;
}

FString FormatZoneProgressText(const TSharedPtr<FJsonObject>& Cond, const FZoneProgress& Progress, bool bForceOpen)
{
	if (bForceOpen || !Cond.IsValid() || EvaluateGateCondition(Cond, Progress))
	{
		return TEXT("Open");
	}
	bool bHasRows = false;
	int32 Threshold = 0;
	TArray<FString> Extras;
	ZoneGatesCollectClauses(Cond, Progress, bHasRows, Threshold, Extras);
	FString Text = bHasRows
		? FString::Printf(TEXT("Locked: %d/%d rows"), Progress.ValidRows, Threshold)
		: TEXT("Locked");
	for (const FString& Extra : Extras)
	{
		Text += TEXT(", ");
		Text += Extra;
	}
	return Text;
}

void FZoneGateTracker::SetCondition(FName Zone, const TSharedPtr<FJsonObject>& Condition)
{
	Conditions.Add(Zone, Condition);
}

void FZoneGateTracker::SetConditionJson(FName Zone, const FString& JsonText)
{
	if (JsonText.IsEmpty() || JsonText == TEXT("null"))
	{
		Conditions.Add(Zone, nullptr);
		return;
	}
	TSharedPtr<FJsonObject> Object;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Object) || !Object.IsValid())
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zone gate %s condition is not a JSON object"), *Zone.ToString());
		TSharedPtr<FJsonObject> Broken = MakeShared<FJsonObject>();
		Broken->SetStringField(TEXT("type"), TEXT("invalid"));
		Conditions.Add(Zone, Broken);
		return;
	}
	Conditions.Add(Zone, Object);
}

void FZoneGateTracker::SetKeystoneBookcases(const TArray<FName>& Bookcases)
{
	Keystones.Reset();
	for (const FName& Id : Bookcases)
	{
		Keystones.Add(Id);
	}
}

void FZoneGateTracker::Evaluate()
{
	for (const TPair<FName, TSharedPtr<FJsonObject>>& Pair : Conditions)
	{
		if (EvaluateGateCondition(Pair.Value, Progress))
		{
			OpenZones.Add(Pair.Key);
		}
	}
	OpenZones.Add(FName(TEXT("Z1")));
}

void FZoneGateTracker::NotifyValidRows(int32 Count)
{
	Progress.ValidRows = Count;
	Evaluate();
}

void FZoneGateTracker::NotifyBookcaseComplete(FName Bookcase, bool bComplete)
{
	if (bComplete)
	{
		Complete.Add(Bookcase);
	}
	else
	{
		Complete.Remove(Bookcase);
	}
	Progress.CompleteBookcases.Reset();
	Progress.CompleteKeystoneBookcases = 0;
	for (const FName& Id : Complete)
	{
		Progress.CompleteBookcases.Add(Id);
		if (Keystones.Contains(Id))
		{
			++Progress.CompleteKeystoneBookcases;
		}
	}
	Evaluate();
}

void FZoneGateTracker::GrantAbility(FName Ability)
{
	if (!Progress.OwnedAbilities.Contains(Ability))
	{
		Progress.OwnedAbilities.Add(Ability);
	}
	Evaluate();
}

void FZoneGateTracker::SetValidRowCountForTest(int32 Count)
{
	NotifyValidRows(Count);
}

bool FZoneGateTracker::IsZoneOpen(FName Zone) const
{
	return OpenZones.Contains(Zone);
}

FString FZoneGateTracker::GetProgressText(FName Zone) const
{
	const TSharedPtr<FJsonObject>* Found = Conditions.Find(Zone);
	const bool bOpen = IsZoneOpen(Zone);
	if (!Found)
	{
		return bOpen ? TEXT("Open") : TEXT("Locked");
	}
	return FormatZoneProgressText(*Found, Progress, bOpen);
}

void FZoneGateTracker::CaptureZones(TArray<FName>& OutOpenZones) const
{
	OutOpenZones.Reset();
	for (const FName& Zone : OpenZones)
	{
		OutOpenZones.Add(Zone);
	}
	OutOpenZones.Sort([](const FName& A, const FName& B)
	{
		return A.ToString() < B.ToString();
	});
}

void FZoneGateTracker::ApplyZones(const TArray<FName>& InOpenZones)
{
	OpenZones.Reset();
	OpenZones.Add(FName(TEXT("Z1")));
	for (const FName& Zone : InOpenZones)
	{
		OpenZones.Add(Zone);
	}
}

void FZoneGateTracker::ResetOpenZonesForTest()
{
	ApplyZones({});
}
