// M4a scenario of the in-game self test (-SWSelfTest=M4a, any map with one ALibraryLayout). See SelfTest.h.
#include "Dev/SelfTest.h"

#include "Books/BookStoreSubsystem.h"
#include "Dev/LibraryLayout.h"
#include "Player/ShelfwrightCharacter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/Paths.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Shelving/ShelfRow.h"
#include "Zones/ZoneGraphSubsystem.h"

namespace
{
	constexpr double SelfTestM4NearLimitCm = 800.0;
	const FName SelfTestM4ZoneZ1(TEXT("Z1"));
	const FName SelfTestM4ZoneZ3(TEXT("Z3"));
	const FName SelfTestM4ZoneZ4(TEXT("Z4"));
	const FName SelfTestM4ZoneZ5(TEXT("Z5"));
	const FName SelfTestM4ZoneZ10(TEXT("Z10"));

	void SWLogM4(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}

	bool SelfTestM4NearestRow(UWorld* World, const FVector& From, FString& OutId, double& OutDistance)
	{
		OutDistance = TNumericLimits<double>::Max();
		OutId.Reset();
		if (!World)
		{
			return false;
		}
		for (TActorIterator<AShelfRow> It(World); It; ++It)
		{
			const double Distance = FVector::Dist(From, It->GetActorLocation());
			if (Distance < OutDistance)
			{
				OutDistance = Distance;
				OutId = It->RowId.ToString();
			}
		}
		return !OutId.IsEmpty() && OutDistance <= SelfTestM4NearLimitCm;
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM4()
{
	AddStep(TEXT("prepare"), 0.f, [this](FString& Err)
	{
		if (!GetPlayer())
		{
			Err = TEXT("no AShelfwrightCharacter as player pawn");
			return false;
		}
		ALibraryLayout* Layout = nullptr;
		for (TActorIterator<ALibraryLayout> It(GetWorld()); It; ++It)
		{
			Layout = *It;
			break;
		}
		if (!Layout)
		{
			Err = TEXT("no ALibraryLayout in the map");
			return false;
		}
		const UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		const ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
		if (!Zones || !State)
		{
			Err = TEXT("zone graph or library state subsystem is missing");
			return false;
		}
		TArray<FString> Kinds;
		Zones->GetGraph().GetConnectorKinds(Kinds);
		SWLogM4(FString::Printf(TEXT("zones=%d rows=%d connectors=%d kinds=%d [%s]"),
			Zones->GetGraph().Zones.Num(), State->GetRowCount(), Zones->GetGraph().Connectors.Num(), Kinds.Num(), *FString::Join(Kinds, TEXT(","))));
		if (Zones->GetGraph().Zones.Num() != 10 || State->GetRowCount() != 400 || Kinds.Num() < 11)
		{
			Err = TEXT("placement counts are not 10 zones, 400 rows and 11 connector kinds");
			return false;
		}
		return true;
	});

	auto Visit = [this](const TCHAR* Shot, FName Zone, const FVector& StandOffset, const FVector& LookOffset)
	{
		const FString File(Shot);
		AddShot(*File, [this, Zone, StandOffset, LookOffset](FString& Err)
		{
			UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
			AShelfwrightCharacter* Player = GetPlayer();
			FVector Anchor;
			if (!Zones || !Player || !Zones->GetZoneAnchor(Zone, Anchor))
			{
				Err = FString::Printf(TEXT("no anchor for %s"), *Zone.ToString());
				return false;
			}
			const FVector Stand = Anchor + StandOffset;
			PlacePlayer(FVector(Stand.X, Stand.Y, 0.f), Anchor.Z + StandOffset.Z, Anchor + LookOffset);
			FString RowId;
			double Distance = 0.0;
			const bool bNear = SelfTestM4NearestRow(GetWorld(), Player->GetActorLocation(), RowId, Distance);
			SWLogM4(FString::Printf(TEXT("nearest %s row=%s distance=%.1f"), *Zone.ToString(), *RowId, Distance));
			if (!bNear)
			{
				Err = FString::Printf(TEXT("no row within %.0f cm of %s (nearest %s at %.1f)"), SelfTestM4NearLimitCm, *Zone.ToString(), *RowId, Distance);
				return false;
			}
			return true;
		});
	};

	AddShot(TEXT("01_foyer.png"), [this](FString& Err)
	{
		UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		AShelfwrightCharacter* Player = GetPlayer();
		if (!Zones || !Player || Zones->GetGraph().Plaques.Num() < 10)
		{
			Err = TEXT("foyer map plaques are missing");
			return false;
		}
		// Middle plaque of the top row, viewed from inside the foyer (south of the north wall).
		const FVector Board = Zones->GetGraph().Plaques[2].Position;
		PlacePlayer(FVector(Board.X, Board.Y - 700.0, 0.0), 0.f, Board + FVector(0.0, 0.0, -40.0));
		FString RowId;
		double Distance = 0.0;
		const bool bNear = SelfTestM4NearestRow(GetWorld(), Player->GetActorLocation(), RowId, Distance);
		SWLogM4(FString::Printf(TEXT("nearest Z1 row=%s distance=%.1f plaques=%d"), *RowId, Distance, Zones->GetGraph().Plaques.Num()));
		if (!bNear)
		{
			Err = FString::Printf(TEXT("no row within %.0f cm of the foyer map (nearest %s at %.1f)"), SelfTestM4NearLimitCm, *RowId, Distance);
			return false;
		}
		return true;
	});
	Visit(TEXT("02_undercroft.png"), SelfTestM4ZoneZ4, FVector::ZeroVector, FVector(400.0, 200.0, 120.0));
	Visit(TEXT("03_tower.png"), SelfTestM4ZoneZ5, FVector::ZeroVector, FVector(400.0, 200.0, 120.0));
	Visit(TEXT("04_archive.png"), SelfTestM4ZoneZ10, FVector::ZeroVector, FVector(400.0, 200.0, 120.0));
	Visit(TEXT("05_gate.png"), SelfTestM4ZoneZ3, FVector(280.0, -80.0, 0.0), FVector(0.0, 0.0, 180.0));

	AddStep(TEXT("gate closed"), 0.f, [this](FString& Err)
	{
		const UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		if (!Zones)
		{
			Err = TEXT("no zone graph");
			return false;
		}
		const bool bOpen = Zones->IsZoneOpen(SelfTestM4ZoneZ3);
		const FString Text = Zones->GetProgressText(SelfTestM4ZoneZ3);
		SWLogM4(FString::Printf(TEXT("zone_open Z3=%d text=%s"), bOpen ? 1 : 0, *Text));
		if (bOpen || Text != TEXT("Locked: 0/20 rows"))
		{
			Err = TEXT("Z3 should start locked at 0/20 rows");
			return false;
		}
		return true;
	});

	AddStep(TEXT("gate opens"), 0.f, [this](FString& Err)
	{
		UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		if (!Zones)
		{
			Err = TEXT("no zone graph");
			return false;
		}
		Zones->SetValidRowCountForTest(20);
		const bool bOpen = Zones->IsZoneOpen(SelfTestM4ZoneZ3);
		SWLogM4(FString::Printf(TEXT("zone_open Z3=%d"), bOpen ? 1 : 0));
		if (!bOpen)
		{
			Err = TEXT("Z3 did not open at 20 valid rows");
			return false;
		}
		return true;
	});

	AddStep(TEXT("gates persist"), 0.3f, [this](FString& Err)
	{
		UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		UBookStoreSubsystem* Store = GetWorld()->GetSubsystem<UBookStoreSubsystem>();
		if (!Zones || !Store)
		{
			Err = TEXT("zone graph or book store is missing");
			return false;
		}
		const bool bSaved = Store->SaveToSlot(TEXT("SelfTestM4"));
		Zones->ResetOpenZonesForTest();
		const bool bClosed = !Zones->IsZoneOpen(SelfTestM4ZoneZ3);
		const bool bLoaded = Store->LoadFromSlot(TEXT("SelfTestM4"));
		const bool bRestored = Zones->IsZoneOpen(SelfTestM4ZoneZ3);
		SWLogM4(FString::Printf(TEXT("zone_open Z3=%d"), bRestored ? 1 : 0));
		Zones->SetValidRowCountForTest(0);
		const bool bStays = Zones->IsZoneOpen(SelfTestM4ZoneZ3);
		SWLogM4(FString::Printf(TEXT("zone_open Z3=%d"), bStays ? 1 : 0));
		const bool bPass = bSaved && bClosed && bLoaded && bRestored && bStays;
		SWLogM4(FString::Printf(TEXT("gates_persist=%s saved=%d reset=%d loaded=%d restored=%d stays=%d"),
			bPass ? TEXT("PASS") : TEXT("FAIL"), bSaved ? 1 : 0, bClosed ? 1 : 0, bLoaded ? 1 : 0, bRestored ? 1 : 0, bStays ? 1 : 0));
		if (!bPass)
		{
			Err = TEXT("gates_persist");
			Failures.Add(Err);
		}
		return true;
	});

	AddStep(TEXT("write placed export"), 0.f, [this](FString& Err)
	{
		const UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
		if (!Zones)
		{
			Err = TEXT("no zone graph");
			return false;
		}
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SelfTest"), TEXT("M4a"), TEXT("placed_graph.json")));
		if (!Zones->WritePlacedExport(Path))
		{
			Err = TEXT("WritePlacedExport failed");
			return false;
		}
		SWLogM4(FString::Printf(TEXT("placed_export=%s"), *Path));
		return true;
	});

	AddStep(TEXT("verdict"), 0.f, [this](FString& Err)
	{
		if (!Failures.IsEmpty())
		{
			Err = FString::Join(Failures, TEXT(" | "));
			return false;
		}
		return true;
	});
}
