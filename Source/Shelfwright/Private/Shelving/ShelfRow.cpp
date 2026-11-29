#include "Shelving/ShelfRow.h"

#include "Books/Book.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ShelfwrightVisuals.h"
#include "Data/BookCatalogSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "UObject/ConstructorHelpers.h"

AShelfRow::AShelfRow()
{
	PrimaryActorTick.bCanEverTick = false;

	RowRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RowRoot"));
	SetRootComponent(RowRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(RowRoot);
	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(RowRoot);
	if (CubeFinder.Succeeded())
	{
		Board->SetStaticMesh(CubeFinder.Object);
		Marker->SetStaticMesh(CubeFinder.Object);
	}

	// The board blocks traces and physics bodies (thrown books land on it) but not the player.
	Board->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Board->SetCollisionObjectType(ECC_WorldStatic);
	Board->SetCollisionResponseToAllChannels(ECR_Ignore);
	Board->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Board->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);

	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetVisibility(false);

	SlotVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("SlotVolume"));
	SlotVolume->SetupAttachment(RowRoot);
	SlotVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SlotVolume->SetCollisionObjectType(ECC_WorldStatic);
	SlotVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	SlotVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SlotVolume->SetCanEverAffectNavigation(false);
	SlotVolume->SetHiddenInGame(true);

	UpdateLayout();
}

void AShelfRow::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Capacity = FMath::Clamp(Capacity, 1, 32);
	UpdateLayout();
}

void AShelfRow::UpdateLayout()
{
	const float Length = RowLength();
	if (Board)
	{
		Board->SetRelativeLocation(FVector(0.f, -Length * 0.5f, -1.f));
		Board->SetRelativeScale3D(FVector(0.24f, Length / 100.f, 0.02f));
	}
	if (Marker)
	{
		Marker->SetRelativeLocation(FVector(0.f, -Length * 0.5f, 36.f));
		Marker->SetRelativeScale3D(FVector(0.05f, Length / 100.f, 0.02f));
	}
	if (SlotVolume)
	{
		SlotVolume->SetRelativeLocation(FVector(0.f, -Length * 0.5f, BookCentreHeight));
		SlotVolume->SetBoxExtent(FVector(10.f, Length * 0.5f, 15.f), false);
	}
}

void AShelfRow::BeginPlay()
{
	Super::BeginPlay();
	bBegunPlay = true;

	BoardMaterial = ShelfwrightVisuals::MakeColorMaterial(this, FLinearColor(0.16f, 0.08f, 0.035f));
	if (BoardMaterial && Board)
	{
		Board->SetMaterial(0, BoardMaterial);
	}
	MarkerMaterial = ShelfwrightVisuals::MakeColorMaterial(this, FLinearColor(0.1f, 1.0f, 0.2f));
	if (MarkerMaterial && Marker)
	{
		Marker->SetMaterial(0, MarkerMaterial);
	}
	GoldMaterial = ShelfwrightVisuals::MakeColorMaterial(this, FLinearColor(1.0f, 0.72f, 0.08f));
	RedMaterial = ShelfwrightVisuals::MakeColorMaterial(this, FLinearColor(0.35f, 0.02f, 0.02f));

	InitializeRow(RowId);

	if (ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>())
	{
		State->RegisterRow(this);
	}
}

void AShelfRow::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		if (ULibraryStateSubsystem* State = World->GetSubsystem<ULibraryStateSubsystem>())
		{
			State->UnregisterRow(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AShelfRow::InitializeRow(FName InRowId)
{
	RowId = InRowId;
	CachedSpecRowId = NAME_None;
	CachedSpec.Reset();

	const TArray<ShelfwrightRules::FSeriesSpec>& Spec = GetSpec();
	if (!Spec.IsEmpty())
	{
		const int32 Total = ShelfwrightRules::TotalVolumes(Spec);
		if (Total != Capacity)
		{
			UE_LOG(LogShelfwright, Log, TEXT("Row %s: capacity %d replaced by %d from the catalog"), *RowId.ToString(), Capacity, Total);
		}
		Capacity = Total;
	}
	else if (!RowId.IsNone())
	{
		UE_LOG(LogShelfwright, Warning, TEXT("Row %s is not in the catalog; it can never be valid"), *RowId.ToString());
	}
	Capacity = FMath::Clamp(Capacity, 1, 32);

	EnsureSlotArrays();
	UpdateLayout();
	if (!HintMeshes.IsEmpty())
	{
		// Hint strips are created on first use (RefreshVisuals): 400 rows would otherwise own thousands of components.
		RebuildHints();
	}
	RecomputeValidity();
	RefreshVisuals();
}

const TArray<ShelfwrightRules::FSeriesSpec>& AShelfRow::GetSpec() const
{
	if (CachedSpec.IsEmpty() || CachedSpecRowId != RowId)
	{
		CachedSpec.Reset();
		CachedSpecRowId = RowId;
		if (const UWorld* World = GetWorld())
		{
			if (const UBookCatalogSubsystem* Catalog = World->GetSubsystem<UBookCatalogSubsystem>())
			{
				Catalog->GetRowSpec(RowId, CachedSpec);
			}
		}
	}
	return CachedSpec;
}

void AShelfRow::EnsureSlotArrays()
{
	Capacity = FMath::Clamp(Capacity, 1, 32);
	if (Filled.Num() != Capacity)
	{
		Filled.SetNumZeroed(Capacity);
	}
	if (PlacedIds.Num() != Capacity)
	{
		PlacedIds.SetNum(Capacity);
	}
	if (SlotBooks.Num() != Capacity)
	{
		SlotBooks.SetNum(Capacity);
	}
}

int32 AShelfRow::SlotFromWorldPoint(FVector WorldPoint) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(WorldPoint);
	return FMath::Clamp(FMath::FloorToInt32(-Local.Y / SlotPitch), 0, FMath::Max(0, Capacity - 1));
}

FVector AShelfRow::GetSlotWorldLocation(int32 SlotIndex) const
{
	return GetActorTransform().TransformPosition(FVector(0.f, -(SlotIndex + 0.5f) * SlotPitch, BookCentreHeight));
}

FTransform AShelfRow::GetSlotWorldTransform(int32 SlotIndex, float HeightScale) const
{
	const FTransform RowTransform = GetActorTransform();
	const FVector Local(0.f, -(SlotIndex + 0.5f) * SlotPitch, BookCentreHeight * HeightScale);
	return FTransform(GetActorQuat(), RowTransform.TransformPosition(Local), FVector::OneVector);
}

bool AShelfRow::PlaceBookId(int32 SlotIndex, const FBookId& Id)
{
	EnsureSlotArrays();
	if (SlotIndex < 0 || SlotIndex >= Capacity || Filled[SlotIndex])
	{
		return false;
	}
	Filled[SlotIndex] = true;
	PlacedIds[SlotIndex] = Id;
	SlotBooks[SlotIndex] = nullptr;
	RecomputeValidity();
	RefreshVisuals();
	return true;
}

bool AShelfRow::RemoveBookId(int32 SlotIndex)
{
	if (!IsSlotFilled(SlotIndex))
	{
		return false;
	}
	if (ABook* Book = SlotBooks[SlotIndex].Get())
	{
		Book->OwnerRow = nullptr;
		Book->OwnerSlot = INDEX_NONE;
	}
	Filled[SlotIndex] = false;
	PlacedIds[SlotIndex] = FBookId();
	SlotBooks[SlotIndex] = nullptr;
	RecomputeValidity();
	RefreshVisuals();
	return true;
}

void AShelfRow::ClearAllSlots()
{
	EnsureSlotArrays();
	for (int32 i = 0; i < Capacity; ++i)
	{
		if (ABook* Book = SlotBooks[i].Get())
		{
			Book->OwnerRow = nullptr;
			Book->OwnerSlot = INDEX_NONE;
		}
		Filled[i] = false;
		PlacedIds[i] = FBookId();
		SlotBooks[i] = nullptr;
	}
	RecomputeValidity();
	RefreshVisuals();
}

bool AShelfRow::AttachRealisedBook(int32 SlotIndex, ABook* Book)
{
	if (!::IsValid(Book) || !IsSlotFilled(SlotIndex) || PlacedIds[SlotIndex] != Book->BookId)
	{
		return false;
	}
	Book->SetBookState(EBookState::Shelved);
	{
		const FTransform SlotTransform = GetSlotWorldTransform(SlotIndex, Book->HeightScale);
		Book->SetActorLocationAndRotation(SlotTransform.GetLocation(), SlotTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	SlotBooks[SlotIndex] = Book;
	Book->OwnerRow = this;
	Book->OwnerSlot = SlotIndex;
	return true;
}

ABook* AShelfRow::DetachRealisedBook(int32 SlotIndex)
{
	if (!SlotBooks.IsValidIndex(SlotIndex))
	{
		return nullptr;
	}
	ABook* Book = SlotBooks[SlotIndex].Get();
	SlotBooks[SlotIndex] = nullptr;
	if (Book && Book->OwnerRow == this && Book->OwnerSlot == SlotIndex)
	{
		Book->OwnerRow = nullptr;
		Book->OwnerSlot = INDEX_NONE;
	}
	return Book;
}

bool AShelfRow::IsSlotFilled(int32 SlotIndex) const
{
	return Filled.IsValidIndex(SlotIndex) && Filled[SlotIndex];
}

ABook* AShelfRow::GetBookInSlot(int32 SlotIndex) const
{
	return IsSlotFilled(SlotIndex) && SlotBooks.IsValidIndex(SlotIndex) ? SlotBooks[SlotIndex].Get() : nullptr;
}

int32 AShelfRow::GetFilledCount() const
{
	int32 Count = 0;
	for (const bool bSlot : Filled)
	{
		Count += bSlot ? 1 : 0;
	}
	return Count;
}

int32 AShelfRow::GetExpectedSlot(const FBookId& Book) const
{
	return ShelfwrightRules::ExpectedSlotIndex(Book, GetSpec());
}

bool AShelfRow::IsRowValid() const
{
	const TArray<ShelfwrightRules::FSeriesSpec>& Spec = GetSpec();
	if (Spec.IsEmpty())
	{
		return false;
	}
	TArray<TOptional<FBookId>> Slots;
	Slots.Reserve(Capacity);
	for (int32 i = 0; i < Capacity; ++i)
	{
		if (IsSlotFilled(i) && PlacedIds.IsValidIndex(i))
		{
			Slots.Emplace(PlacedIds[i]);
		}
		else
		{
			Slots.Emplace();
		}
	}
	return ShelfwrightRules::IsRowValid(Slots, Spec);
}

bool AShelfRow::TryPlace(ABook* Book, int32 SlotIndex)
{
	EnsureSlotArrays();
	if (!::IsValid(Book) || SlotIndex < 0 || SlotIndex >= Capacity || Filled[SlotIndex])
	{
		return false;
	}

	// A book that is still recorded in a slot (here or in another row) leaves it first.
	if (Book->OwnerRow)
	{
		Book->OwnerRow->TakeFromSlot(Book->OwnerSlot);
	}

	Book->SetBookState(EBookState::Shelved);
	{
		const FTransform SlotTransform = GetSlotWorldTransform(SlotIndex, Book->HeightScale);
		Book->SetActorLocationAndRotation(SlotTransform.GetLocation(), SlotTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	}

	Filled[SlotIndex] = true;
	PlacedIds[SlotIndex] = Book->BookId;
	SlotBooks[SlotIndex] = Book;
	Book->OwnerRow = this;
	Book->OwnerSlot = SlotIndex;

	RecomputeValidity();
	RefreshVisuals();
	return true;
}

ABook* AShelfRow::TakeFromSlot(int32 SlotIndex)
{
	if (!IsSlotFilled(SlotIndex))
	{
		return nullptr;
	}
	ABook* Book = SlotBooks[SlotIndex].Get();
	Filled[SlotIndex] = false;
	PlacedIds[SlotIndex] = FBookId();
	SlotBooks[SlotIndex] = nullptr;
	if (Book)
	{
		Book->OwnerRow = nullptr;
		Book->OwnerSlot = INDEX_NONE;
	}

	RecomputeValidity();
	RefreshVisuals();
	return Book;
}

void AShelfRow::SetHintsEnabled(bool bEnabled, const FBookId* HeldTopOrNull)
{
	const bool bHasTop = HeldTopOrNull != nullptr;
	if (bHintsEnabled == bEnabled && bHasHeldTop == bHasTop && (!bHasTop || HeldTop == *HeldTopOrNull))
	{
		return;
	}
	bHintsEnabled = bEnabled;
	bHasHeldTop = bHasTop;
	HeldTop = HeldTopOrNull ? *HeldTopOrNull : FBookId();
	RefreshVisuals();
}

void AShelfRow::RecomputeValidity()
{
	const bool bNow = IsRowValid();
	if (bNow == bCachedValid)
	{
		return;
	}
	bCachedValid = bNow;
	OnRowValidityChanged.Broadcast(this, bNow);
	if (const UWorld* World = GetWorld())
	{
		if (ULibraryStateSubsystem* State = World->GetSubsystem<ULibraryStateSubsystem>())
		{
			State->NotifyRowValidityChanged(this, bNow);
		}
	}
}

void AShelfRow::RebuildHints()
{
	for (UStaticMeshComponent* Hint : HintMeshes)
	{
		if (Hint)
		{
			Hint->DestroyComponent();
		}
	}
	HintMeshes.Reset();
	if (!bBegunPlay || !Board || !Board->GetStaticMesh())
	{
		return;
	}

	for (int32 i = 0; i < Capacity; ++i)
	{
		UStaticMeshComponent* Hint = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Hint->SetStaticMesh(Board->GetStaticMesh());
		Hint->SetupAttachment(RowRoot);
		Hint->SetRelativeLocation(FVector(0.f, -(i + 0.5f) * SlotPitch, 0.2f));
		Hint->SetRelativeScale3D(FVector(0.18f, 0.04f, 0.004f));
		Hint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hint->SetCastShadow(false);
		Hint->SetVisibility(false);
		Hint->RegisterComponent();
		HintMeshes.Add(Hint);
	}
}

void AShelfRow::RefreshVisuals()
{
	if (Marker)
	{
		Marker->SetVisibility(bCachedValid);
	}

	if (bHintsEnabled && bHasHeldTop && HintMeshes.Num() != Capacity)
	{
		RebuildHints();
	}

	const int32 Expected = bHasHeldTop ? GetExpectedSlot(HeldTop) : INDEX_NONE;
	for (int32 i = 0; i < HintMeshes.Num(); ++i)
	{
		UStaticMeshComponent* Hint = HintMeshes[i];
		if (!Hint)
		{
			continue;
		}
		const bool bShow = bHintsEnabled && bHasHeldTop && !IsSlotFilled(i);
		Hint->SetVisibility(bShow);
		if (bShow)
		{
			UMaterialInstanceDynamic* Mat = (i == Expected) ? GoldMaterial.Get() : RedMaterial.Get();
			if (Mat)
			{
				Hint->SetMaterial(0, Mat);
			}
		}
	}
}
