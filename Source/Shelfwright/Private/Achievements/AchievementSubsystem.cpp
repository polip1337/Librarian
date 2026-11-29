#include "Achievements/AchievementSubsystem.h"

#include "Core/ShelfwrightSaveGame.h"
#include "Engine/World.h"
#include "Progression/ProgressionSubsystem.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Zones/ZoneGraphData.h"
#include "Zones/ZoneGraphSubsystem.h"

bool UAchievementSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

TStatId UAchievementSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAchievementSubsystem, STATGROUP_Tickables);
}

void UAchievementSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
#if SHELFWRIGHT_WITH_STEAM
	Backend = MakeUnique<FSteamAchievementBackend>();
#else
	Backend = MakeUnique<FLocalAchievementBackend>();
#endif
	FString Error;
	if (!Rules.Load(FZoneGraphData::GetDefaultDataDirectory(), Error))
	{
		UE_LOG(LogShelfwright, Warning, TEXT("Achievements: %s"), *Error);
		return;
	}
	if (const UProgressionSubsystem* Progression = InWorld.GetSubsystem<UProgressionSubsystem>())
	{
		Rules.SetClassic(Progression->IsLoaded() && Progression->GetRules().IsClassic());
	}
	UE_LOG(LogShelfwright, Display, TEXT("Achievements: backend=%s count=%d"), *Backend->Name(), Rules.Awards().Num());
}

void UAchievementSubsystem::Publish(const TArray<FString>& Fresh)
{
	for (const FString& Id : Fresh)
	{
		Backend->Unlock(Id);
		UE_LOG(LogShelfwright, Display, TEXT("SW_ACHIEVEMENT unlock=%s"), *Id);
	}
}

void UAchievementSubsystem::Tick(float DeltaTime)
{
	if (!Rules.IsLoaded() || !Backend)
	{
		return;
	}
	const ULibraryStateSubsystem* Library = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
	const UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
	const UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
	const int32 Valid = Library ? Library->GetValidRowCount() : 0;
	if (Valid != SeenValid)
	{
		SeenValid = Valid;
		Publish(Rules.NotifyValidRows(Valid));
	}
	if (Progression && Progression->IsLoaded())
	{
		Rules.SetClassic(Progression->GetRules().IsClassic());
		TArray<FName> Ids;
		Rules.SpellIds(Ids);
		TMap<FName, int32> Levels;
		uint32 Stamp = 0;
		for (int32 Index = 0; Index < Ids.Num(); ++Index)
		{
			const int32 Level = Progression->GetRules().SpellLevel(Ids[Index]);
			Levels.Add(Ids[Index], Level);
			Stamp = Stamp * 17 + static_cast<uint32>(Level + 1);
		}
		if (Stamp != SeenSpells)
		{
			SeenSpells = Stamp;
			Publish(Rules.NotifySpellLevels(Levels));
		}
		const FName Minors[] = {FName(TEXT("high_jump")), FName(TEXT("sprint")), FName(TEXT("carry_plus_3")), FName(TEXT("carry_plus_2"))};
		int32 MinorCount = 0;
		for (const FName& Minor : Minors)
		{
			MinorCount += Progression->GetRules().HasAbility(Minor) ? 1 : 0;
		}
		if (MinorCount != SeenMinors)
		{
			SeenMinors = MinorCount;
			Publish(Rules.NotifyMinors(MinorCount));
		}
		if (Progression->GetRules().GrantCount() != SeenKeystones)
		{
			SeenKeystones = Progression->GetRules().GrantCount();
			Publish(Rules.NotifyKeystones(SeenKeystones));
		}
	}
	if (Zones)
	{
		int32 Open = 0;
		for (int32 Index = 1; Index <= 10; ++Index)
		{
			Open += Zones->IsZoneOpen(FName(*FString::Printf(TEXT("Z%d"), Index))) ? 1 : 0;
		}
		if (Open != SeenZones)
		{
			SeenZones = Open;
			Publish(Rules.NotifyZones(Open));
		}
	}
	if (Curiosities.Num() != SeenCuriosities)
	{
		SeenCuriosities = Curiosities.Num();
		Publish(Rules.NotifyCuriosities(SeenCuriosities));
	}
}

void UAchievementSubsystem::NoteCuriosity(FName Id)
{
	Curiosities.AddUnique(Id);
}

void UAchievementSubsystem::CaptureSave(UShelfwrightSaveGame* Save) const
{
	if (!Save)
	{
		return;
	}
	Rules.Capture(Save->AwardedIds, Save->bEverValidAtExit);
	Save->CuriosityIds.Reset();
	for (const FName& Id : Curiosities)
	{
		Save->CuriosityIds.Add(Id);
	}
}

void UAchievementSubsystem::ApplySave(const UShelfwrightSaveGame* Save)
{
	if (!Save || Save->Version < 5)
	{
		return;
	}
	Rules.Apply(Save->AwardedIds, Save->Version >= 6 && Save->bEverValidAtExit);
	Rules.SetSpecialUnlocked(Save->bSpecialStageUnlocked);
	Curiosities.Reset();
	for (const FName& Id : Save->CuriosityIds)
	{
		Curiosities.Add(Id);
	}
	if (Backend)
	{
		Backend->Replace(Save->AwardedIds);
	}
	SeenValid = -1;
	SeenSpells = 0;
	SeenMinors = -1;
	SeenZones = -1;
	SeenKeystones = -1;
	SeenCuriosities = -1;
}
