#include "Dev/BookHall.h"

#include "Books/BookStoreSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Core/BookLook.h"
#include "Core/ShelfwrightVisuals.h"
#include "Data/BookCatalogSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"
#include "Shelfwright.h"
#include "Shelving/ShelfRow.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double TableHalfWidth = 20.0;
	constexpr double TableEndPadding = 5.0;
}

ABookHall::ABookHall()
{
	PrimaryActorTick.bCanEverTick = false;

	HallRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HallRoot"));
	SetRootComponent(HallRoot);

	Tables = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Tables"));
	Tables->SetupAttachment(HallRoot);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		Tables->SetStaticMesh(CubeFinder.Object);
	}
	Tables->SetMobility(EComponentMobility::Movable);
	Tables->SetCollisionProfileName(TEXT("BlockAll"));
	Tables->SetCastShadow(false);
}

FBox2D ABookHall::GetHallBounds() const
{
	const FVector Origin = GetActorLocation();
	const int32 Lines = FMath::Max(1, RowLines);
	return FBox2D(
		FVector2D(Origin.X - (GridColumns - 1) * GridPitch, Origin.Y - GridPitch),
		FVector2D(Origin.X + GridPitch, Origin.Y + (Lines - 1) * GridPitch));
}

AShelfRow* ABookHall::RowForSeries(FName SeriesId) const
{
	const TObjectPtr<AShelfRow>* Found = SeriesRows.Find(SeriesId);
	return Found ? Found->Get() : nullptr;
}

void ABookHall::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}
	const UBookCatalogSubsystem* Catalog = World->GetSubsystem<UBookCatalogSubsystem>();
	UBookStoreSubsystem* Store = World->GetSubsystem<UBookStoreSubsystem>();
	if (!Catalog || !Store)
	{
		UE_LOG(LogShelfwright, Error, TEXT("BookHall: catalog or book store subsystem is missing"));
		return;
	}
	const FShelfwrightCatalogData& Data = Catalog->GetData();
	const FVector Origin = GetActorLocation();
	const float FloorZ = GetFloorZ();
	const int32 Columns = FMath::Max(1, GridColumns);
	RowLines = FMath::DivideAndRoundUp(Data.Rows.Num(), Columns);

	// ---- Rows on tables ----
	TArray<FBox2D> Footprints;
	Footprints.Reserve(Data.Rows.Num());
	TArray<FTransform> TableTransforms;
	TableTransforms.Reserve(Data.Rows.Num());
	Rows.Reset();
	SeriesRows.Reset();

	for (int32 i = 0; i < Data.Rows.Num(); ++i)
	{
		const FShelfwrightRowRecord& RowRecord = Data.Rows[i];
		const int32 Column = i % Columns;
		const int32 Line = i / Columns;
		const FVector Location(Origin.X - Column * GridPitch, Origin.Y + Line * GridPitch, FloorZ + TableHeight);
		const FTransform RowTransform(FRotator::ZeroRotator, Location);

		AShelfRow* Row = World->SpawnActorDeferred<AShelfRow>(AShelfRow::StaticClass(), RowTransform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Row)
		{
			UE_LOG(LogShelfwright, Error, TEXT("BookHall: could not spawn row %s"), *RowRecord.Id.ToString());
			continue;
		}
		Row->RowId = RowRecord.Id;
		Row->Capacity = FMath::Clamp(RowRecord.Capacity, 1, 32);
		Row->FinishSpawning(RowTransform);
		Rows.Add(Row);
		for (const FName SeriesId : RowRecord.ExpectedSeries)
		{
			if (!SeriesRows.Contains(SeriesId))
			{
				SeriesRows.Add(SeriesId, Row);
			}
		}

		// The row runs from its origin towards -Y for Capacity * pitch; the table carries it with a little overhang.
		const double Length = Row->Capacity * AShelfRow::SlotPitch;
		const double TableHeightCm = FMath::Max(10.0, static_cast<double>(TableHeight) - 2.0);
		TableTransforms.Add(FTransform(FRotator::ZeroRotator,
			FVector(Location.X, Location.Y - Length * 0.5, FloorZ + TableHeightCm * 0.5),
			FVector(TableHalfWidth * 2.0 / 100.0, (Length + TableEndPadding * 2.0) / 100.0, TableHeightCm / 100.0)));
		Footprints.Emplace(
			FVector2D(Location.X - TableHalfWidth - AisleMargin, Location.Y - Length - TableEndPadding - AisleMargin),
			FVector2D(Location.X + TableHalfWidth + AisleMargin, Location.Y + TableEndPadding + AisleMargin));
	}

	if (UMaterialInstanceDynamic* TableMaterial = ShelfwrightVisuals::MakeColorMaterial(this, FLinearColor(0.10f, 0.055f, 0.03f)))
	{
		ShelfwrightVisuals::EnsureInstancedMeshUsage(TableMaterial);
		Tables->SetMaterial(0, TableMaterial);
	}
	Tables->ClearInstances();
	Tables->AddInstances(TableTransforms, false, true);

	// ---- Books: loose, deterministic, between the rows ----
	const FBox2D Bounds = GetHallBounds();
	TMap<FName, FRandomStream> SeriesStreams;
	for (const FShelfwrightBookRecord& Book : Data.Books)
	{
		FRandomStream* Stream = SeriesStreams.Find(Book.Id.SeriesId);
		if (!Stream)
		{
			const int32 Seed = static_cast<int32>(FCrc::StrCrc32(*Book.Id.SeriesId.ToString()));
			Stream = &SeriesStreams.Add(Book.Id.SeriesId, FRandomStream(Seed));
		}

		FVector2D Spot = FVector2D::ZeroVector;
		for (int32 Attempt = 0; Attempt < 200; ++Attempt)
		{
			Spot = FVector2D(Stream->FRandRange(static_cast<float>(Bounds.Min.X), static_cast<float>(Bounds.Max.X)),
				Stream->FRandRange(static_cast<float>(Bounds.Min.Y), static_cast<float>(Bounds.Max.Y)));
			bool bClear = true;
			for (const FBox2D& Footprint : Footprints)
			{
				if (Footprint.IsInside(Spot))
				{
					bClear = false;
					break;
				}
			}
			if (bClear)
			{
				break;
			}
		}

		const float Yaw = Stream->FRandRange(0.f, 360.f);
		const float Height = ShelfwrightLook::HeightScale(Book.Id);
		FTransform Rest;
		if (bBooksUpright)
		{
			Rest = FTransform(FRotator(0.0, Yaw, 0.0), FVector(Spot.X, Spot.Y, FloorZ + 14.f * Height + 2.f));
		}
		else
		{
			Rest = FTransform(FRotator(0.0, Yaw, 90.0), FVector(Spot.X, Spot.Y, FloorZ + 2.5f));
		}
		Store->RegisterBook(Book.Id, Rest);
		++RegisteredBookCount;
	}
	Store->FlushPendingInstances();

	UE_LOG(LogShelfwright, Display, TEXT("BookHall: %d rows, %d books registered loose, hall x %.0f..%.0f y %.0f..%.0f"),
		Rows.Num(), RegisteredBookCount, Bounds.Min.X, Bounds.Max.X, Bounds.Min.Y, Bounds.Max.Y);

	if (bShelveEverything)
	{
		ShelveAllBooksInPlace();
	}
}

int32 ABookHall::ShelveAllBooksInPlace()
{
	UBookStoreSubsystem* Store = GetWorld() ? GetWorld()->GetSubsystem<UBookStoreSubsystem>() : nullptr;
	if (!Store)
	{
		return 0;
	}
	int32 Shelved = 0;
	for (int32 Index = 0; Index < Store->NumRecords(); ++Index)
	{
		const FBookId Id = Store->GetRecord(Index).Id;
		AShelfRow* Row = RowForSeries(Id.SeriesId);
		const int32 Slot = Row ? Row->GetExpectedSlot(Id) : INDEX_NONE;
		if (Row && Slot != INDEX_NONE && Store->ShelveRecord(Index, Row, Slot))
		{
			++Shelved;
		}
	}
	UE_LOG(LogShelfwright, Display, TEXT("BookHall: ShelveAllBooksInPlace shelved %d of %d books"), Shelved, Store->NumRecords());
	return Shelved;
}
