#include "Zones/ZoneGraphSubsystem.h"

#include "Engine/World.h"
#include "Shelfwright.h"
#include "Zones/ZoneGates.h"

bool UZoneGraphSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void UZoneGraphSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const FString DataDir = FZoneGraphData::GetDefaultDataDirectory();
	if (!Graph.Load(DataDir))
	{
		UE_LOG(LogShelfwright, Error, TEXT("Zones: placement failed to load from %s"), *DataDir);
	}
	Gates = new FZoneGateTracker();
	Gates->SetKeystoneBookcases(Graph.KeystoneBookcases);
	for (const FPlacedGate& Gate : Graph.Gates)
	{
		Gates->SetConditionJson(Gate.Zone, Gate.ConditionJson);
	}
	if (Graph.Gates.Num() == 0)
	{
		Gates->SetCondition(FName(TEXT("Z1")), nullptr);
	}
	Gates->Evaluate();
	UE_LOG(LogShelfwright, Log, TEXT("Zones: %d zones, %d bookcases, %d rows, %d connectors, %d kinds"),
		Graph.Zones.Num(), Graph.Bookcases.Num(), Graph.Rows.Num(), Graph.Connectors.Num(), Graph.CountConnectorKinds());
}

void UZoneGraphSubsystem::Deinitialize()
{
	delete Gates;
	Gates = nullptr;
	Super::Deinitialize();
}

bool UZoneGraphSubsystem::IsZoneOpen(FName Zone) const
{
	if (!Gates)
	{
		return Zone == FName(TEXT("Z1"));
	}
	return Gates->IsZoneOpen(Zone);
}

FString UZoneGraphSubsystem::GetProgressText(FName Zone) const
{
	if (!Gates)
	{
		return Zone == FName(TEXT("Z1")) ? TEXT("Open") : TEXT("Locked");
	}
	return Gates->GetProgressText(Zone);
}

FString UZoneGraphSubsystem::GetZoneName(FName Zone) const
{
	if (const FPlacedZone* Found = Graph.FindZone(Zone))
	{
		return Found->Name;
	}
	return Zone.ToString();
}

bool UZoneGraphSubsystem::GetZoneAnchor(FName Zone, FVector& OutAnchor) const
{
	const FPlacedZone* Found = Graph.FindZone(Zone);
	if (!Found)
	{
		return false;
	}
	OutAnchor = Found->Anchor;
	return true;
}

void UZoneGraphSubsystem::NotifyValidRows(int32 Count)
{
	if (Gates)
	{
		Gates->NotifyValidRows(Count);
	}
}

void UZoneGraphSubsystem::NotifyBookcaseComplete(FName Bookcase, bool bComplete)
{
	if (Gates)
	{
		Gates->NotifyBookcaseComplete(Bookcase, bComplete);
	}
}

void UZoneGraphSubsystem::ApplyRewardAbility(FName Ability)
{
	if (Gates)
	{
		Gates->GrantAbility(Ability);
	}
}

void UZoneGraphSubsystem::GrantAbility(FName Ability)
{
	UE_LOG(LogShelfwright, Warning, TEXT("GrantAbility(%s) does nothing. Play grants come from keystones and Classic keys. Developers use Shelfwright.GrantAbility."), *Ability.ToString());
}

void UZoneGraphSubsystem::SetValidRowCountForTest(int32 Count)
{
	if (Gates)
	{
		Gates->SetValidRowCountForTest(Count);
	}
}

void UZoneGraphSubsystem::ResetOpenZonesForTest()
{
	if (Gates)
	{
		Gates->ResetOpenZonesForTest();
	}
}

void UZoneGraphSubsystem::CaptureZones(TArray<FName>& OutOpenZones) const
{
	OutOpenZones.Reset();
	if (Gates)
	{
		Gates->CaptureZones(OutOpenZones);
	}
	else
	{
		OutOpenZones.Add(FName(TEXT("Z1")));
	}
}

void UZoneGraphSubsystem::ApplyZones(const TArray<FName>& OpenZones)
{
	if (Gates)
	{
		Gates->ApplyZones(OpenZones);
	}
}

bool UZoneGraphSubsystem::WritePlacedExport(const FString& Path) const
{
	return Graph.WriteExport(Path);
}
