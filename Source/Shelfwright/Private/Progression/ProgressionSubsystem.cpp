#include "Progression/ProgressionSubsystem.h"

#include "Core/ShelfwrightSaveGame.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Shelfwright.h"
#include "Zones/ZoneGraphData.h"
#include "Zones/ZoneGraphSubsystem.h"

namespace
{
	void ShelfwrightDevGrant(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 1)
		{
			UE_LOG(LogShelfwright, Warning, TEXT("Shelfwright.GrantAbility needs an ability id"));
			return;
		}
		if (UProgressionSubsystem* Progression = World->GetSubsystem<UProgressionSubsystem>())
		{
			Progression->DeveloperGrantAbility(FName(*Args[0]));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GShelfwrightGrantAbility(
		TEXT("Shelfwright.GrantAbility"),
		TEXT("Developer only. Grants an ability without a keystone or a Classic key."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShelfwrightDevGrant));
}

bool UProgressionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void UProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString Error;
	bLoaded = Rules.Load(FZoneGraphData::GetDefaultDataDirectory(), Error);
	if (!bLoaded)
	{
		UE_LOG(LogShelfwright, Error, TEXT("Progression: %s"), *Error);
	}
	else
	{
		UE_LOG(LogShelfwright, Log, TEXT("Progression: %d rewards, %d spells"), Rules.RewardCount(), Rules.SpellCount());
	}
}

void UProgressionSubsystem::Tick(float DeltaTime)
{
	Rules.Tick(DeltaTime);
	PollZones();
}

TStatId UProgressionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UProgressionSubsystem, STATGROUP_Tickables);
}

void UProgressionSubsystem::PublishAbilities()
{
	UWorld* World = GetWorld();
	UZoneGraphSubsystem* Zones = World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
	if (!Zones)
	{
		return;
	}
	static const FName Ids[] = {
		FName(TEXT("high_jump")), FName(TEXT("sprint")), FName(TEXT("carry_plus_3")),
		FName(TEXT("carry_plus_2")), FName(TEXT("waystone_network")), FName(TEXT("book_trolley"))
	};
	for (const FName& Id : Ids)
	{
		if (Rules.HasAbility(Id))
		{
			Zones->ApplyRewardAbility(Id);
		}
	}
}

void UProgressionSubsystem::PollZones()
{
	UWorld* World = GetWorld();
	UZoneGraphSubsystem* Zones = World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
	if (!Zones)
	{
		return;
	}
	TArray<FName> Open;
	Zones->CaptureZones(Open);
	if (!bSeededZones)
	{
		for (const FName& Zone : Open)
		{
			SeenOpenZones.Add(Zone);
			Rules.RegisterWaystone(Zone);
		}
		bSeededZones = true;
		return;
	}
	for (const FName& Zone : Open)
	{
		if (SeenOpenZones.Contains(Zone))
		{
			continue;
		}
		SeenOpenZones.Add(Zone);
		Rules.RegisterWaystone(Zone);
		UE_LOG(LogShelfwright, Display, TEXT("SW_CEREMONY zone %s"), *Zone.ToString());
	}
}

bool UProgressionSubsystem::NotifyBookcaseComplete(FName Bookcase)
{
	UWorld* World = GetWorld();
	if (UZoneGraphSubsystem* Zones = World ? World->GetSubsystem<UZoneGraphSubsystem>() : nullptr)
	{
		Zones->NotifyBookcaseComplete(Bookcase, true);
	}
	const bool bNew = Rules.NotifyBookcaseComplete(Bookcase);
	if (bNew)
	{
		PublishAbilities();
		UE_LOG(LogShelfwright, Display, TEXT("SW_CEREMONY %s"), *Rules.GetCeremonyText());
	}
	return bNew;
}

void UProgressionSubsystem::DeveloperGrantAbility(FName Ability)
{
	Rules.DeveloperGrantAbility(Ability);
	PublishAbilities();
}

void UProgressionSubsystem::CaptureSave(UShelfwrightSaveGame* Save) const
{
	if (!Save)
	{
		return;
	}
	Rules.Capture(Save->Abilities, Save->SpellIds, Save->SpellLevels, Save->GrantedRewards, Save->SealedRewards,
		Save->PointRows, Save->Waystones, Save->CollectedKeys, Save->TrolleySeries, Save->SkillPoints,
		Save->CatalogueLevel, Save->ValidRows, Save->bClassic, Save->bUsedMajorMagic);
}

void UProgressionSubsystem::ApplySave(const UShelfwrightSaveGame* Save)
{
	if (!Save || Save->Version < 3)
	{
		return;
	}
	Rules.Apply(Save->Abilities, Save->SpellIds, Save->SpellLevels, Save->GrantedRewards, Save->SealedRewards,
		Save->PointRows, Save->Waystones, Save->CollectedKeys, Save->TrolleySeries, Save->SkillPoints,
		Save->CatalogueLevel, Save->ValidRows, Save->bClassic, Save->bUsedMajorMagic);
	PublishAbilities();
	bSeededZones = false;
}
