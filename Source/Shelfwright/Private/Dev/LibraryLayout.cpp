#include "Dev/LibraryLayout.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Data/BookCatalogSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Shelfwright.h"
#include "Shelving/ShelfRow.h"
#include "UObject/ConstructorHelpers.h"
#include "Zones/ZoneGraphSubsystem.h"

ALibraryLayout::ALibraryLayout()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;

	LayoutRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LayoutRoot"));
	SetRootComponent(LayoutRoot);

	Floors = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Floors"));
	Floors->SetupAttachment(LayoutRoot);
	Markers = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Markers"));
	Markers->SetupAttachment(LayoutRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		Floors->SetStaticMesh(CubeFinder.Object);
		Markers->SetStaticMesh(CubeFinder.Object);
	}
	Floors->SetMobility(EComponentMobility::Movable);
	Floors->SetCollisionProfileName(TEXT("BlockAll"));
	Floors->SetCastShadow(false);
	Markers->SetMobility(EComponentMobility::Movable);
	Markers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Markers->SetCastShadow(false);
}

void ALibraryLayout::AddMarker(const FVector& WorldLocation, const FVector& Scale)
{
	const FTransform World(FRotator::ZeroRotator, WorldLocation, Scale);
	Markers->AddInstance(World.GetRelativeTransform(Markers->GetComponentTransform()));
}

UTextRenderComponent* ALibraryLayout::MakeLabel(const FVector& WorldLocation, const FString& Label, float WorldSize, float YawDegrees)
{
	UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
	Text->SetupAttachment(LayoutRoot);
	Text->RegisterComponent();
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetTextRenderColor(FColor(240, 236, 220));
	Text->SetWorldSize(WorldSize);
	// Yaw -90 points the text's +X toward -Y, into the foyer from the north wall.
	Text->SetWorldLocationAndRotation(WorldLocation, FRotator(0.f, YawDegrees, 0.f));
	Text->SetText(FText::FromString(Label));
	HeldLabels.Add(Text);
	return Text;
}

void ALibraryLayout::RefreshLabels()
{
	const UZoneGraphSubsystem* Zones = GetWorld() ? GetWorld()->GetSubsystem<UZoneGraphSubsystem>() : nullptr;
	if (!Zones)
	{
		return;
	}
	for (int32 Index = 0; Index < GateTexts.Num() && Index < GateZones.Num(); ++Index)
	{
		if (GateTexts[Index])
		{
			GateTexts[Index]->SetText(FText::FromString(Zones->GetProgressText(GateZones[Index])));
		}
	}
	for (int32 Index = 0; Index < PlaqueTexts.Num() && Index < PlaqueZones.Num(); ++Index)
	{
		if (PlaqueTexts[Index])
		{
			FString Compact = Zones->GetProgressText(PlaqueZones[Index]);
			Compact.ReplaceInline(TEXT("Locked: "), TEXT(""));
			Compact.ReplaceInline(TEXT(" rows"), TEXT(""));
			Compact.ReplaceInline(TEXT(", need high jump"), TEXT(" jump"));
			Compact.ReplaceInline(TEXT(", need sprint"), TEXT(" sprint"));
			Compact.ReplaceInline(TEXT(", need case "), TEXT(" "));
			Compact.ReplaceInline(TEXT(", need 10 keystone cases"), TEXT(" stones"));
			const FString Line = PlaqueZones[Index].ToString() + TEXT("  ") + Compact;
			PlaqueTexts[Index]->SetText(FText::FromString(Line));
		}
	}
}

void ALibraryLayout::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshLabels();
}

void ALibraryLayout::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		SetActorTickEnabled(false);
		return;
	}
	UZoneGraphSubsystem* Zones = World->GetSubsystem<UZoneGraphSubsystem>();
	const UBookCatalogSubsystem* Catalog = World->GetSubsystem<UBookCatalogSubsystem>();
	if (!Zones || !Catalog)
	{
		UE_LOG(LogShelfwright, Error, TEXT("LibraryLayout: zone graph or catalog subsystem is missing"));
		return;
	}
	const FZoneGraphData& Graph = Zones->GetGraph();
	const float Thickness = FMath::Max(1.f, FloorThickness);

	Floors->ClearInstances();
	Markers->ClearInstances();
	for (const FPlacedZone& Zone : Graph.Zones)
	{
		const FVector Size = Zone.AabbMax - Zone.AabbMin;
		const FVector Scale(FMath::Max(Size.X, 1.0) / 100.0, FMath::Max(Size.Y, 1.0) / 100.0, Thickness / 100.0);
		for (float FloorZ : Zone.FloorZ)
		{
			const FVector Centre(
				(Zone.AabbMin.X + Zone.AabbMax.X) * 0.5,
				(Zone.AabbMin.Y + Zone.AabbMax.Y) * 0.5,
				FloorZ - Thickness * 0.5);
			const FTransform WorldXform(FRotator::ZeroRotator, Centre, Scale);
			Floors->AddInstance(WorldXform.GetRelativeTransform(Floors->GetComponentTransform()));
		}
		if (Zone.Id != FName(TEXT("Z1")))
		{
			const FVector Marker = Zone.Anchor + FVector(0.0, 0.0, 160.0);
			AddMarker(Marker, FVector(0.5, 0.5, 0.5));
			const FString Caption = Zones->GetProgressText(Zone.Id);
			GateZones.Add(Zone.Id);
			GateTexts.Add(MakeLabel(Marker + FVector(0.0, 0.0, 50.0), Caption, 28.f));
		}
	}

	int32 SpawnedRows = 0;
	for (const FPlacedRow& Row : Graph.Rows)
	{
		const FTransform RowTransform(FRotator::ZeroRotator, Row.Position);
		AShelfRow* Spawned = World->SpawnActorDeferred<AShelfRow>(AShelfRow::StaticClass(), RowTransform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Spawned)
		{
			UE_LOG(LogShelfwright, Error, TEXT("LibraryLayout: could not spawn row %s"), *Row.Id.ToString());
			continue;
		}
		// RowId is what AShelfRow::InitializeRow uses to pull section, expected series and capacity from the catalog,
		// the same path ABookHall uses. Capacity is set first so the board exists before BeginPlay replaces it.
		Spawned->RowId = Row.Id;
		if (const FShelfwrightRowRecord* Record = Catalog->FindRow(Row.Id))
		{
			Spawned->Capacity = FMath::Clamp(Record->Capacity, 1, 32);
		}
		Spawned->FinishSpawning(RowTransform);
		++SpawnedRows;
	}

	for (const FPlacedConnector& Connector : Graph.Connectors)
	{
		AddMarker(Connector.Position + FVector(0.0, 0.0, 40.0), FVector(0.25, 0.25, 0.25));
		MakeLabel(Connector.Position + FVector(0.0, 0.0, 70.0), Connector.Kind, 18.f);
	}
	for (const FPlacedPlaque& Plaque : Graph.Plaques)
	{
		AddMarker(Plaque.Position, FVector(0.4, 0.15, 0.3));
		// Zone id plus the gate line. Full names overlap at the 180 cm plaque pitch.
		PlaqueZones.Add(Plaque.Zone);
		PlaqueTexts.Add(MakeLabel(Plaque.Position + FVector(0.0, -40.0, 0.0), Plaque.Zone.ToString(), 14.f, -90.f));
	}

	RefreshLabels();
	UE_LOG(LogShelfwright, Display, TEXT("SW_LAYOUT zones=%d bookcases=%d rows=%d connectors=%d kinds=%d"),
		Graph.Zones.Num(), Graph.Bookcases.Num(), SpawnedRows, Graph.Connectors.Num(), Graph.CountConnectorKinds());
}
