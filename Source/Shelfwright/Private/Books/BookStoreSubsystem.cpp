#include "Books/BookStoreSubsystem.h"

#include "Algo/Sort.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/BookLook.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Core/ShelfwrightVisuals.h"
#include "Data/BookCatalogSubsystem.h"
#include "Flow/FlowRules.h"
#include "Achievements/AchievementSubsystem.h"
#include "Endgame/EndgameSubsystem.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Player/HandStackComponent.h"
#include "Progression/ProgressionSubsystem.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Shelving/ShelfRow.h"
#include "Zones/ZoneGraphSubsystem.h"

namespace
{
	const TCHAR* const FarBookMaterialPath = TEXT("/Game/Shelfwright/Books/M_Book_ISM");

	FLinearColor BaseColorFor(const UBookCatalogSubsystem* Catalog, const FBookId& Id)
	{
		if (Catalog)
		{
			if (const FShelfwrightSeriesRecord* Series = Catalog->FindSeries(Id.SeriesId))
			{
				return ShelfwrightVisuals::CoverColorFromName(Series->CoverColor);
			}
		}
		return ShelfwrightVisuals::CoverColorFromName(FString());
	}

	FTransform UnitScaleTransform(const FTransform& In)
	{
		return FTransform(In.GetRotation().GetNormalized(), In.GetLocation(), FVector::OneVector);
	}
}

bool UBookStoreSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

void UBookStoreSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Catalog = Collection.InitializeDependency<UBookCatalogSubsystem>();
	LibraryState = Collection.InitializeDependency<ULibraryStateSubsystem>();
}

TStatId UBookStoreSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBookStoreSubsystem, STATGROUP_Tickables);
}

// ---------------------------------------------------------------------------------------------------------------
// Tick and realisation
// ---------------------------------------------------------------------------------------------------------------

bool UBookStoreSubsystem::GetViewLocation(FVector& OutLocation) const
{
	const UWorld* World = GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Controller)
	{
		return false;
	}
	FRotator Rotation;
	Controller->GetPlayerViewPoint(OutLocation, Rotation);
	return true;
}

void UBookStoreSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SwapsThisFrame = 0;
	if (Records.IsEmpty())
	{
		return;
	}

	FlushPendingInstances();
	FVector View;
	if (GetViewLocation(View))
	{
		UpdateRealisation(View);
	}
	if (bIsmDirty && FarBooks)
	{
		FarBooks->MarkRenderStateDirty();
		bIsmDirty = false;
	}
}

void UBookStoreSubsystem::UpdateRealisation(const FVector& ViewLocation)
{
	const FVector2D View(ViewLocation.X, ViewLocation.Y);
	const double Activate2 = FMath::Square(static_cast<double>(ActivationRadius));
	const double Deactivate2 = FMath::Square(static_cast<double>(DeactivationRadius));

	TArray<TPair<double, int32>> ToRelease;
	TArray<TPair<double, int32>> ToRealise;
	for (const TPair<int32, FGroup>& Pair : Groups)
	{
		const FGroup& Group = Pair.Value;
		const double Distance2 = FVector2D::DistSquared(Group.Centre, View);
		if (Group.RealisedCount > 0 && Distance2 > Deactivate2)
		{
			ToRelease.Emplace(Distance2, Pair.Key);
		}
		else if (Group.RealisedCount < Group.Records.Num() && Distance2 < Activate2)
		{
			ToRealise.Emplace(Distance2, Pair.Key);
		}
	}

	int32 Budget = MaxGroupsPerFrame;

	// Releases first so the pool has room, farthest group first.
	if (!ToRelease.IsEmpty())
	{
		Algo::Sort(ToRelease, [](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key > B.Key; });
		for (const TPair<double, int32>& Entry : ToRelease)
		{
			if (Budget <= 0)
			{
				break;
			}
			ReleaseGroup(Entry.Value);
			--Budget;
		}
	}

	// Then realise the nearest groups that the pool can supply completely.
	if (Budget > 0 && !ToRealise.IsEmpty())
	{
		Algo::Sort(ToRealise, [](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		for (const TPair<double, int32>& Entry : ToRealise)
		{
			if (Budget <= 0)
			{
				break;
			}
			if (RealiseGroup(Entry.Value))
			{
				--Budget;
			}
		}
	}
}

bool UBookStoreSubsystem::RealiseGroup(int32 Key)
{
	const FGroup* Group = Groups.Find(Key);
	if (!Group || Group->Records.IsEmpty())
	{
		return false;
	}

	int32 Missing = 0;
	for (const int32 RecordIndex : Group->Records)
	{
		Missing += (Records[RecordIndex].PoolIndex == INDEX_NONE) ? 1 : 0;
	}
	if (Missing == 0 || FreeCount - ReserveSize < Missing)
	{
		return false;
	}

	AShelfRow* Row = nullptr;
	if (Key < 0)
	{
		Row = FindRowActor(Records[Group->Records[0]].RowId);
		if (!Row)
		{
			return false;
		}
	}

	// RealiseRecord does not add or remove group members, so the array can be walked directly.
	for (const int32 RecordIndex : Group->Records)
	{
		RealiseRecord(RecordIndex, Row);
	}
	++SwapsTotalCount;
	++SwapsThisFrame;
	return true;
}

bool UBookStoreSubsystem::RealiseRecord(int32 RecordIndex, AShelfRow* Row)
{
	FBookRecord& Record = Records[RecordIndex];
	if (Record.PoolIndex != INDEX_NONE)
	{
		return true;
	}

	int32 PoolIndex = INDEX_NONE;
	ABook* Book = AcquireActor(Record.PreferredPool, false, PoolIndex);
	if (!Book)
	{
		return false;
	}

	ApplyRecordIdentity(*Book, Record);
	Record.Actor = Book;
	Record.PoolIndex = PoolIndex;
	Record.PreferredPool = PoolIndex;
	if (FGroup* Group = Groups.Find(Record.GroupKey))
	{
		++Group->RealisedCount;
	}

	if (Record.State == EBookState::Shelved)
	{
		if (!Row || !Row->AttachRealisedBook(Record.Slot, Book))
		{
			UE_LOG(LogShelfwright, Warning, TEXT("BookStore: cannot attach %s to row %s slot %d"), *Record.Id.ToString(), *Record.RowId.ToString(), Record.Slot);
			DropActor(RecordIndex);
			return false;
		}
	}
	else
	{
		// Location and rotation only: the actor's root is the scaled cube, so SetActorTransform would reset its size.
		Book->SetActorLocationAndRotation(Record.Rest.GetLocation(), Record.Rest.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		Book->SetBookState(EBookState::Loose);
		if (UStaticMeshComponent* Mesh = Book->Mesh)
		{
			Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			if (Record.bAtRest)
			{
				// The body now simulates: put it back exactly on the saved pose, still, and asleep.
				Book->SetActorLocationAndRotation(Record.Rest.GetLocation(), Record.Rest.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
				Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
				Mesh->PutAllRigidBodiesToSleep();
			}
		}
	}
	SetInstance(RecordIndex);
	return true;
}

void UBookStoreSubsystem::DropActor(int32 RecordIndex)
{
	FBookRecord& Record = Records[RecordIndex];
	if (Record.PoolIndex == INDEX_NONE)
	{
		return;
	}
	if (Record.GroupKey != NoGroup)
	{
		if (FGroup* Group = Groups.Find(Record.GroupKey))
		{
			Group->RealisedCount = FMath::Max(0, Group->RealisedCount - 1);
		}
	}
	if (ABook* Book = Record.Actor.Get())
	{
		if (Book->OwnerRow)
		{
			Book->OwnerRow->DetachRealisedBook(Book->OwnerSlot);
		}
		Book->SetBookState(EBookState::Pooled);
	}
	ReturnActor(Record.PoolIndex);
	Record.Actor.Reset();
	Record.PoolIndex = INDEX_NONE;
}

void UBookStoreSubsystem::ReleaseGroup(int32 Key)
{
	const FGroup* Group = Groups.Find(Key);
	if (!Group)
	{
		return;
	}
	const TArray<int32> Members = Group->Records;

	TArray<TPair<int32, int32>> Moves;
	for (const int32 RecordIndex : Members)
	{
		FBookRecord& Record = Records[RecordIndex];
		if (Record.PoolIndex == INDEX_NONE)
		{
			continue;
		}
		if (Record.State == EBookState::Loose)
		{
			if (const ABook* Book = Record.Actor.Get())
			{
				Record.Rest = UnitScaleTransform(Book->GetActorTransform());
				Record.bAtRest = Book->Mesh && !Book->Mesh->RigidBodyIsAwake();
			}
		}
		DropActor(RecordIndex);
		SetInstance(RecordIndex);
		if (Record.State == EBookState::Loose)
		{
			const int32 NewKey = LooseKeyFor(Record.Rest.GetLocation());
			if (NewKey != Key)
			{
				Moves.Emplace(RecordIndex, NewKey);
			}
		}
	}

	// A loose book that came to rest in another cell joins that cell's group.
	for (const TPair<int32, int32>& Move : Moves)
	{
		RemoveFromGroup(Move.Key);
		AddToGroup(Move.Key, Move.Value);
	}
	++SwapsTotalCount;
	++SwapsThisFrame;
}

// ---------------------------------------------------------------------------------------------------------------
// Groups
// ---------------------------------------------------------------------------------------------------------------

int32 UBookStoreSubsystem::LooseKeyFor(const FVector& Location) const
{
	const int32 Ix = FMath::FloorToInt32(static_cast<float>(Location.X / LooseCellSize));
	const int32 Iy = FMath::FloorToInt32(static_cast<float>(Location.Y / LooseCellSize));
	return ((Ix & 0x7FFF) << 15) | (Iy & 0x7FFF);
}

int32 UBookStoreSubsystem::RowKeyFor(FName RowId)
{
	if (const int32* Existing = RowKeys.Find(RowId))
	{
		return *Existing;
	}
	const int32 Key = -(RowKeys.Num() + 1);
	RowKeys.Add(RowId, Key);
	return Key;
}

int32 UBookStoreSubsystem::KeyForRecord(const FBookRecord& Record)
{
	return Record.State == EBookState::Shelved ? RowKeyFor(Record.RowId) : LooseKeyFor(Record.Rest.GetLocation());
}

void UBookStoreSubsystem::AddToGroup(int32 RecordIndex, int32 Key)
{
	FBookRecord& Record = Records[RecordIndex];
	FGroup& Group = Groups.FindOrAdd(Key);
	if (Group.Records.IsEmpty() && Group.RealisedCount == 0)
	{
		const FVector Location = Record.Rest.GetLocation();
		if (Key >= 0)
		{
			Group.Centre = FVector2D((FMath::FloorToDouble(Location.X / LooseCellSize) + 0.5) * LooseCellSize,
				(FMath::FloorToDouble(Location.Y / LooseCellSize) + 0.5) * LooseCellSize);
		}
		else
		{
			Group.Centre = FVector2D(Location.X, Location.Y);
		}
	}
	Group.Records.Add(RecordIndex);
	Record.GroupKey = Key;
	if (Record.PoolIndex != INDEX_NONE)
	{
		++Group.RealisedCount;
	}
}

void UBookStoreSubsystem::RemoveFromGroup(int32 RecordIndex)
{
	FBookRecord& Record = Records[RecordIndex];
	if (Record.GroupKey == NoGroup)
	{
		return;
	}
	if (FGroup* Group = Groups.Find(Record.GroupKey))
	{
		Group->Records.RemoveSingleSwap(RecordIndex, EAllowShrinking::No);
		if (Record.PoolIndex != INDEX_NONE)
		{
			Group->RealisedCount = FMath::Max(0, Group->RealisedCount - 1);
		}
	}
	Record.GroupKey = NoGroup;
}

// ---------------------------------------------------------------------------------------------------------------
// Pool
// ---------------------------------------------------------------------------------------------------------------

void UBookStoreSubsystem::EnsurePool()
{
	UWorld* World = GetWorld();
	if (!PoolActors.IsEmpty() || !World)
	{
		return;
	}
	const int32 Total = PoolSize + ReserveSize;
	PoolActors.Reserve(Total);
	PoolIsFree.Init(1, Total);
	FreeStack.Reserve(Total * 4);
	// Unit scale: the spawn scale is multiplied with the cube's own root scale.
	const FTransform Parking(FRotator::ZeroRotator, FVector(0.0, 0.0, -50000.0), FVector::OneVector);
	for (int32 i = 0; i < Total; ++i)
	{
		ABook* Book = World->SpawnActorDeferred<ABook>(ABook::StaticClass(), Parking, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Book)
		{
			UE_LOG(LogShelfwright, Error, TEXT("BookStore: could not spawn pool actor %d"), i);
			PoolIsFree[i] = 0;
			PoolActors.Add(nullptr);
			continue;
		}
		Book->State = EBookState::Pooled;
		Book->FinishSpawning(Parking);
		PoolActors.Add(Book);
		FreeStack.Add(i);
	}
	FreeCount = FreeStack.Num();
	UE_LOG(LogShelfwright, Log, TEXT("BookStore: pool of %d actors (%d reserve) created"), FreeCount, ReserveSize);
}

ABook* UBookStoreSubsystem::AcquireActor(int32 Preferred, bool bAllowReserve, int32& OutIndex)
{
	OutIndex = INDEX_NONE;
	const int32 Needed = bAllowReserve ? 1 : ReserveSize + 1;
	if (FreeCount < Needed)
	{
		return nullptr;
	}

	if (PoolActors.IsValidIndex(Preferred) && PoolIsFree[Preferred])
	{
		OutIndex = Preferred;
	}
	else
	{
		while (!FreeStack.IsEmpty())
		{
			const int32 Candidate = FreeStack.Pop(EAllowShrinking::No);
			if (PoolIsFree[Candidate])
			{
				OutIndex = Candidate;
				break;
			}
		}
	}
	if (OutIndex == INDEX_NONE)
	{
		return nullptr;
	}
	PoolIsFree[OutIndex] = 0;
	--FreeCount;
	return PoolActors[OutIndex].Get();
}

void UBookStoreSubsystem::ReturnActor(int32 PoolIndex)
{
	if (!PoolActors.IsValidIndex(PoolIndex) || PoolIsFree[PoolIndex])
	{
		return;
	}
	PoolIsFree[PoolIndex] = 1;
	++FreeCount;
	FreeStack.Add(PoolIndex);

	// Taking a preferred entry leaves a stale copy on the stack; rebuild when the stack grows too long.
	if (FreeStack.Num() > PoolActors.Num() * 4)
	{
		FreeStack.Reset();
		for (int32 i = 0; i < PoolActors.Num(); ++i)
		{
			if (PoolIsFree[i])
			{
				FreeStack.Add(i);
			}
		}
	}
}

int32 UBookStoreSubsystem::PoolIndexOf(const ABook* Book) const
{
	return PoolActors.IndexOfByKey(Book);
}

void UBookStoreSubsystem::ApplyRecordIdentity(ABook& Book, const FBookRecord& Record) const
{
	FString Title;
	if (Catalog)
	{
		if (const FShelfwrightSeriesRecord* Series = Catalog->FindSeries(Record.Id.SeriesId))
		{
			Title = Series->Title;
		}
	}
	Book.ApplyIdentity(Record.Id, BaseColorFor(Catalog, Record.Id), Title);
}

// ---------------------------------------------------------------------------------------------------------------
// Far books: one instanced static mesh
// ---------------------------------------------------------------------------------------------------------------

void UBookStoreSubsystem::EnsureFarBooks()
{
	UWorld* World = GetWorld();
	if (FarBooks || !World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FarHolder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!FarHolder)
	{
		UE_LOG(LogShelfwright, Error, TEXT("BookStore: cannot spawn the holder of the far books"));
		return;
	}
#if WITH_EDITOR
	FarHolder->SetActorLabel(TEXT("FarBooks"));
#endif

	USceneComponent* Root = NewObject<USceneComponent>(FarHolder, TEXT("Root"));
	FarHolder->SetRootComponent(Root);
	Root->RegisterComponent();

	UInstancedStaticMeshComponent* Comp = NewObject<UInstancedStaticMeshComponent>(FarHolder, TEXT("FarBooks"));
	Comp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, FarBookMaterialPath, nullptr, LOAD_Quiet | LOAD_NoWarn);
	if (!Material)
	{
		UE_LOG(LogShelfwright, Warning, TEXT("BookStore: %s did not load; far books use the engine basic shape material (no per-instance colour)"), FarBookMaterialPath);
		Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (Material)
	{
		ShelfwrightVisuals::EnsureInstancedMeshUsage(Material);
		Comp->SetMaterial(0, Material);
	}
	// Movable, not Static: the M0b bench measured this design with movable instances that are updated in place.
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetCastShadow(false);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetGenerateOverlapEvents(false);
	Comp->SetCanEverAffectNavigation(false);
	Comp->SetNumCustomDataFloats(3);
	Comp->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	Comp->RegisterComponent();
	FarHolder->AddInstanceComponent(Comp);
	FarBooks = Comp;
}

FTransform UBookStoreSubsystem::MakeInstanceTransform(const FBookRecord& Record) const
{
	const bool bVisible = Record.PoolIndex == INDEX_NONE;
	const FVector Scale = bVisible
		? FVector(ABook::BookSize.X / 100.0, ABook::BookSize.Y / 100.0, ABook::BookSize.Z * Record.HeightScale / 100.0)
		: FVector(0.0001);
	return FTransform(Record.Rest.GetRotation(), Record.Rest.GetLocation(), Scale);
}

void UBookStoreSubsystem::SetInstance(int32 RecordIndex)
{
	if (!FarBooks || RecordIndex >= InstancesCreated)
	{
		return; // not created yet: FlushPendingInstances uses the current record
	}
	FarBooks->UpdateInstanceTransform(RecordIndex, MakeInstanceTransform(Records[RecordIndex]), true, false, true);
	bIsmDirty = true;
}

void UBookStoreSubsystem::FlushPendingInstances()
{
	if (InstancesCreated >= Records.Num())
	{
		return;
	}
	EnsureFarBooks();
	if (!FarBooks)
	{
		InstancesCreated = Records.Num();
		return;
	}
	if (FarBooks->GetInstanceCount() != InstancesCreated)
	{
		UE_LOG(LogShelfwright, Error, TEXT("BookStore: far mesh has %d instances, expected %d"), FarBooks->GetInstanceCount(), InstancesCreated);
	}

	const int32 First = InstancesCreated;
	TArray<FTransform> Transforms;
	Transforms.Reserve(Records.Num() - First);
	for (int32 i = First; i < Records.Num(); ++i)
	{
		Transforms.Add(MakeInstanceTransform(Records[i]));
	}
	FarBooks->PreAllocateInstancesMemory(Transforms.Num());
	FarBooks->AddInstances(Transforms, false, true, false);

	for (int32 i = First; i < Records.Num(); ++i)
	{
		const FLinearColor Colour = ShelfwrightLook::JitteredColor(Records[i].Id, BaseColorFor(Catalog, Records[i].Id));
		const float Data[3] = { Colour.R, Colour.G, Colour.B };
		FarBooks->SetCustomData(i, MakeArrayView(Data, 3), false);
	}
	InstancesCreated = Records.Num();
	bIsmDirty = true;
}

bool UBookStoreSubsystem::CheckFarInstanceColours(int32 NumSamples, FString& OutReport) const
{
	if (!FarBooks)
	{
		OutReport = TEXT("no far mesh");
		return false;
	}
	if (FarBooks->NumCustomDataFloats != 3 || FarBooks->GetInstanceCount() != Records.Num()
		|| FarBooks->PerInstanceSMCustomData.Num() != Records.Num() * 3)
	{
		OutReport = FString::Printf(TEXT("far mesh layout wrong: floats_per_instance=%d instances=%d custom_data_floats=%d records=%d"),
			FarBooks->NumCustomDataFloats, FarBooks->GetInstanceCount(), FarBooks->PerInstanceSMCustomData.Num(), Records.Num());
		return false;
	}
	NumSamples = FMath::Clamp(NumSamples, 1, Records.Num());
	int32 Bad = 0;
	float MaxError = 0.f;
	FString FirstBad;
	for (int32 s = 0; s < NumSamples; ++s)
	{
		const int32 i = static_cast<int32>(static_cast<int64>(s) * Records.Num() / NumSamples);
		const FLinearColor Want = ShelfwrightLook::JitteredColor(Records[i].Id, BaseColorFor(Catalog, Records[i].Id));
		const float* Have = &FarBooks->PerInstanceSMCustomData[i * 3];
		const float Error = FMath::Max3(FMath::Abs(Have[0] - Want.R), FMath::Abs(Have[1] - Want.G), FMath::Abs(Have[2] - Want.B));
		MaxError = FMath::Max(MaxError, Error);
		if (Error > 0.01f)
		{
			if (Bad == 0)
			{
				FirstBad = FString::Printf(TEXT("record %d has (%.3f %.3f %.3f), wanted (%.3f %.3f %.3f)"),
					i, Have[0], Have[1], Have[2], Want.R, Want.G, Want.B);
			}
			++Bad;
		}
	}
	const UMaterialInterface* FarMaterial = FarBooks->GetMaterial(0);
	const bool bUsageFlag = FarMaterial && FarMaterial->GetMaterial() && FarMaterial->GetMaterial()->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes);
	OutReport = FString::Printf(TEXT("samples=%d bad=%d max_error=%.5f instanced_usage_flag=%d material=%s %s"), NumSamples, Bad, MaxError,
		bUsageFlag ? 1 : 0, FarMaterial ? *FarMaterial->GetPathName() : TEXT("none"), *FirstBad);
	return Bad == 0 && bUsageFlag;
}

// ---------------------------------------------------------------------------------------------------------------
// Registration, queries, store API
// ---------------------------------------------------------------------------------------------------------------

int32 UBookStoreSubsystem::RegisterBook(const FBookId& Id, const FTransform& LooseRest)
{
	if (const int32* Existing = RecordIndexById.Find(Id))
	{
		return *Existing;
	}
	EnsurePool();

	const int32 Index = Records.AddDefaulted();
	FBookRecord& Record = Records[Index];
	Record.Id = Id;
	Record.State = EBookState::Loose;
	Record.Rest = UnitScaleTransform(LooseRest);
	Record.HeightScale = ShelfwrightLook::HeightScale(Id);
	RecordIndexById.Add(Id, Index);
	AddToGroup(Index, LooseKeyFor(Record.Rest.GetLocation()));
	return Index;
}

int32 UBookStoreSubsystem::FindRecord(const FBookId& Id) const
{
	const int32* Index = RecordIndexById.Find(Id);
	return Index ? *Index : INDEX_NONE;
}

int32 UBookStoreSubsystem::CountByState(EBookState State) const
{
	int32 Count = 0;
	for (const FBookRecord& Record : Records)
	{
		Count += (Record.State == State) ? 1 : 0;
	}
	return Count;
}

FTransform UBookStoreSubsystem::GetCurrentTransform(int32 Index) const
{
	const FBookRecord& Record = Records[Index];
	if (Record.State == EBookState::Loose && Record.PoolIndex != INDEX_NONE)
	{
		if (const ABook* Book = Record.Actor.Get())
		{
			return UnitScaleTransform(Book->GetActorTransform());
		}
	}
	return Record.Rest;
}

AShelfRow* UBookStoreSubsystem::FindRowActor(FName RowId)
{
	if (const TWeakObjectPtr<AShelfRow>* Cached = RowCache.Find(RowId))
	{
		if (AShelfRow* Row = Cached->Get())
		{
			return Row;
		}
	}
	if (!LibraryState)
	{
		return nullptr;
	}
	const int32 RowCount = LibraryState->GetRowCount();
	if (RowCount != RowCacheCount || RowCache.Contains(RowId))
	{
		RowCache.Reset();
		RowCacheCount = RowCount;
		LibraryState->ForEachRow([this](AShelfRow& Row)
		{
			RowCache.Add(Row.RowId, &Row);
		});
	}
	const TWeakObjectPtr<AShelfRow>* Found = RowCache.Find(RowId);
	return Found ? Found->Get() : nullptr;
}

bool UBookStoreSubsystem::ShelveRecord(int32 RecordIndex, AShelfRow* Row, int32 Slot)
{
	if (!Records.IsValidIndex(RecordIndex) || !::IsValid(Row) || Slot < 0 || Slot >= Row->Capacity || Row->IsSlotFilled(Slot))
	{
		return false;
	}
	FBookRecord& Record = Records[RecordIndex];
	if (Record.State == EBookState::Held)
	{
		return false;
	}

	DropActor(RecordIndex);
	RemoveFromGroup(RecordIndex);
	if (Record.State == EBookState::Shelved)
	{
		if (AShelfRow* OldRow = FindRowActor(Record.RowId))
		{
			OldRow->RemoveBookId(Record.Slot);
		}
	}
	if (!Row->PlaceBookId(Slot, Record.Id))
	{
		// Cannot happen after the checks above; keep the record consistent as a loose book where it was.
		Record.State = EBookState::Loose;
		Record.RowId = NAME_None;
		Record.Slot = INDEX_NONE;
		AddToGroup(RecordIndex, LooseKeyFor(Record.Rest.GetLocation()));
		SetInstance(RecordIndex);
		return false;
	}

	Record.State = EBookState::Shelved;
	Record.RowId = Row->RowId;
	Record.Slot = Slot;
	Record.Rest = Row->GetSlotWorldTransform(Slot, Record.HeightScale);
	AddToGroup(RecordIndex, RowKeyFor(Row->RowId));
	SetInstance(RecordIndex);
	return true;
}

bool UBookStoreSubsystem::NotifyTargetRecord(ABook* Book, int32& OutIndex) const
{
	OutIndex = INDEX_NONE;
	if (!::IsValid(Book) || bApplyingSave)
	{
		return false;
	}
	OutIndex = FindRecord(Book->BookId);
	if (OutIndex == INDEX_NONE)
	{
		return false;
	}
	const FBookRecord& Record = Records[OutIndex];
	return Record.PoolIndex != INDEX_NONE && Record.Actor.Get() == Book;
}

void UBookStoreSubsystem::NotifyPickedUp(ABook* Book)
{
	int32 Index;
	if (!NotifyTargetRecord(Book, Index))
	{
		return;
	}
	FBookRecord& Record = Records[Index];
	RemoveFromGroup(Index);
	Record.State = EBookState::Held;
	Record.RowId = NAME_None;
	Record.Slot = INDEX_NONE;
}

void UBookStoreSubsystem::NotifyPlaced(ABook* Book, FName RowId, int32 Slot)
{
	int32 Index;
	if (!NotifyTargetRecord(Book, Index))
	{
		return;
	}
	FBookRecord& Record = Records[Index];
	RemoveFromGroup(Index);
	Record.State = EBookState::Shelved;
	Record.RowId = RowId;
	Record.Slot = Slot;
	const AShelfRow* Row = Book->OwnerRow ? Book->OwnerRow.Get() : FindRowActor(RowId);
	Record.Rest = Row ? Row->GetSlotWorldTransform(Slot, Record.HeightScale) : UnitScaleTransform(Book->GetActorTransform());
	AddToGroup(Index, RowKeyFor(RowId));
}

void UBookStoreSubsystem::NotifyThrown(ABook* Book)
{
	int32 Index;
	if (!NotifyTargetRecord(Book, Index))
	{
		return;
	}
	FBookRecord& Record = Records[Index];
	RemoveFromGroup(Index);
	Record.State = EBookState::Loose;
	Record.RowId = NAME_None;
	Record.Slot = INDEX_NONE;
	Record.Rest = UnitScaleTransform(Book->GetActorTransform());
	AddToGroup(Index, LooseKeyFor(Record.Rest.GetLocation()));
}

// ---------------------------------------------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------------------------------------------

int32 UBookStoreSubsystem::RealisedBookCount() const
{
	int32 Count = 0;
	for (const TPair<int32, FGroup>& Pair : Groups)
	{
		Count += Pair.Value.RealisedCount;
	}
	return Count;
}

int32 UBookStoreSubsystem::AwakeBodyCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<ABook>& Actor : PoolActors)
	{
		const ABook* Book = Actor.Get();
		if (Book && Book->Mesh && Book->Mesh->IsSimulatingPhysics() && Book->Mesh->RigidBodyIsAwake())
		{
			++Count;
		}
	}
	return Count;
}

// ---------------------------------------------------------------------------------------------------------------
// Save and load
// ---------------------------------------------------------------------------------------------------------------

void UBookStoreSubsystem::CaptureSave(UShelfwrightSaveGame* OutSave) const
{
	if (!OutSave)
	{
		return;
	}
	OutSave->Version = ShelfwrightSaveVersion;
	OutSave->MigratedFrom = 0;
	if (const UWorld* FlowWorld = GetWorld())
	{
		if (const UShelfwrightFlowSubsystem* Flow = FlowWorld->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			OutSave->bVariantLocked = Flow->IsVariantLocked();
			OutSave->bClassic = Flow->IsClassic();
			OutSave->VariantId = Flow->IsClassic() ? FName(TEXT("Classic")) : FName(TEXT("Expanded"));
			OutSave->SlotLabel = Flow->SlotName(Flow->GetActiveSlot());
		}
	}
	OutSave->Books.Reset();
	OutSave->HeldOrder.Reset();
	OutSave->OpenZones.Reset();
	if (const UWorld* World = GetWorld())
	{
		if (const UZoneGraphSubsystem* Zones = World->GetSubsystem<UZoneGraphSubsystem>())
		{
			Zones->CaptureZones(OutSave->OpenZones);
		}
		if (const UProgressionSubsystem* Progression = World->GetSubsystem<UProgressionSubsystem>())
		{
			Progression->CaptureSave(OutSave);
		}
		if (const UEndgameSubsystem* Endgame = World->GetSubsystem<UEndgameSubsystem>())
		{
			Endgame->CaptureSave(OutSave);
		}
		if (const UAchievementSubsystem* Achievements = World->GetSubsystem<UAchievementSubsystem>())
		{
			Achievements->CaptureSave(OutSave);
		}
	}
	OutSave->Books.Reserve(Records.Num());
	for (int32 i = 0; i < Records.Num(); ++i)
	{
		const FBookRecord& Record = Records[i];
		FBookSave& Entry = OutSave->Books.AddDefaulted_GetRef();
		Entry.Id = Record.Id;
		Entry.State = static_cast<uint8>(Record.State);
		Entry.Transform = GetCurrentTransform(i);
		Entry.RowId = Record.RowId;
		Entry.Slot = Record.Slot;
	}
	if (const AShelfwrightCharacter* Player = Cast<AShelfwrightCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
	{
		if (Player->HandStack)
		{
			for (const TObjectPtr<ABook>& Book : Player->HandStack->Stack)
			{
				if (Book)
				{
					OutSave->HeldOrder.Add(Book->BookId);
				}
			}
		}
	}
}

bool UBookStoreSubsystem::ApplySave(const UShelfwrightSaveGame* Save)
{
	UShelfwrightSaveGame* Mutable = const_cast<UShelfwrightSaveGame*>(Save);
	if (!ShelfFlow::MigrateSave(Mutable))
	{
		UE_LOG(LogShelfwright, Warning, TEXT("BookStore: ApplySave rejected (null or version %d)"), Save ? Save->Version : -1);
		return false;
	}
	TGuardValue<bool> Guard(bApplyingSave, true);
	bool bOk = true;

	FlushPendingInstances();
	AShelfwrightCharacter* Player = Cast<AShelfwrightCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));

	// (a) Nobody holds anything; every actor goes back to the pool, held ones included (they are lent pool actors).
	if (Player && Player->HandStack && !Player->HandStack->Stack.IsEmpty())
	{
		Player->HandStack->Stack.Reset();
		Player->HandStack->OnStackChanged.Broadcast();
	}
	for (int32 i = 0; i < Records.Num(); ++i)
	{
		DropActor(i);
	}

	// (b) Rows are emptied; (e) below places the shelved ids again and recomputes validity.
	if (LibraryState)
	{
		LibraryState->ForEachRow([](AShelfRow& Row) { Row.ClearAllSlots(); });
	}
	Groups.Reset();
	for (FBookRecord& Record : Records)
	{
		Record.GroupKey = NoGroup;
	}

	// (c) Take every record from the save.
	TBitArray<> Seen(false, Records.Num());
	for (const FBookSave& Entry : Save->Books)
	{
		const int32 Index = FindRecord(Entry.Id);
		if (Index == INDEX_NONE)
		{
			UE_LOG(LogShelfwright, Warning, TEXT("BookStore: save contains unknown book %s"), *Entry.Id.ToString());
			bOk = false;
			continue;
		}
		Seen[Index] = true;
		FBookRecord& Record = Records[Index];
		const EBookState Saved = static_cast<EBookState>(Entry.State);
		Record.State = (Saved == EBookState::Shelved || Saved == EBookState::Held) ? Saved : EBookState::Loose;
		Record.Rest = UnitScaleTransform(Entry.Transform);
		Record.bAtRest = (Record.State == EBookState::Loose); // a loaded book stays exactly where it was saved until disturbed
		Record.RowId = Entry.RowId;
		Record.Slot = Entry.Slot;
	}
	for (int32 i = 0; i < Records.Num(); ++i)
	{
		if (!Seen[i])
		{
			UE_LOG(LogShelfwright, Warning, TEXT("BookStore: book %s is missing from the save; it becomes loose"), *Records[i].Id.ToString());
			Records[i].State = EBookState::Loose;
			Records[i].bAtRest = false;
			Records[i].RowId = NAME_None;
			Records[i].Slot = INDEX_NONE;
			bOk = false;
		}
	}

	TArray<int32> HeldRecords;
	for (int32 i = 0; i < Records.Num(); ++i)
	{
		FBookRecord& Record = Records[i];
		if (Record.State == EBookState::Held)
		{
			HeldRecords.Add(i);
			continue;
		}
		if (Record.State == EBookState::Shelved)
		{
			AShelfRow* Row = FindRowActor(Record.RowId);
			if (Row && Row->PlaceBookId(Record.Slot, Record.Id))
			{
				Record.Rest = Row->GetSlotWorldTransform(Record.Slot, Record.HeightScale);
				AddToGroup(i, RowKeyFor(Record.RowId));
				continue;
			}
			UE_LOG(LogShelfwright, Warning, TEXT("BookStore: cannot re-shelve %s in %s slot %d; it becomes loose"), *Record.Id.ToString(), *Record.RowId.ToString(), Record.Slot);
			Record.State = EBookState::Loose;
			Record.RowId = NAME_None;
			Record.Slot = INDEX_NONE;
			bOk = false;
		}
		AddToGroup(i, LooseKeyFor(Record.Rest.GetLocation()));
	}

	// Held books return to the hand stack in the saved order (bottom first); what does not fit becomes loose near the player.
	TArray<int32> Ordered;
	for (const FBookId& HeldId : Save->HeldOrder)
	{
		const int32 Index = FindRecord(HeldId);
		if (HeldRecords.Contains(Index) && !Ordered.Contains(Index))
		{
			Ordered.Add(Index);
		}
	}
	for (const int32 Index : HeldRecords)
	{
		Ordered.AddUnique(Index);
	}

	int32 DroppedNearPlayer = 0;
	for (const int32 Index : Ordered)
	{
		FBookRecord& Record = Records[Index];
		bool bHeld = false;
		if (Player && Player->HandStack && !Player->HandStack->IsFull())
		{
			int32 PoolIndex = INDEX_NONE;
			if (ABook* Book = AcquireActor(Record.PreferredPool, true, PoolIndex))
			{
				ApplyRecordIdentity(*Book, Record);
				Record.Actor = Book;
				Record.PoolIndex = PoolIndex;
				Record.PreferredPool = PoolIndex;
				if (Player->HandStack->Push(Book))
				{
					bHeld = true;
				}
				else
				{
					DropActor(Index);
				}
			}
		}
		if (bHeld)
		{
			Record.RowId = NAME_None;
			Record.Slot = INDEX_NONE;
			continue;
		}

		// Loose near the player (or at the saved transform when there is no player).
		Record.State = EBookState::Loose;
		Record.RowId = NAME_None;
		Record.Slot = INDEX_NONE;
		if (Player)
		{
			const FRotator Aim = Player->GetAimRotation();
			const FVector Spot = Player->GetEyeLocation() + FRotator(0.0, Aim.Yaw, 0.0).Vector() * 120.0
				+ FVector(0.0, 0.0, 10.0 * DroppedNearPlayer);
			Record.Rest = FTransform(FRotator(0.0, Aim.Yaw + 90.0, 0.0), Spot, FVector::OneVector);
		}
		Record.bAtRest = false; // dropped in the air: it has to fall
		++DroppedNearPlayer;
		AddToGroup(Index, LooseKeyFor(Record.Rest.GetLocation()));
	}

	// (d) Every instance follows its record again.
	for (int32 i = 0; i < Records.Num(); ++i)
	{
		SetInstance(i);
	}
	bIsmDirty = true;

	// Version 1 leaves OpenZones empty, and an empty list means only the foyer.
	if (UWorld* World = GetWorld())
	{
		if (UZoneGraphSubsystem* Zones = World->GetSubsystem<UZoneGraphSubsystem>())
		{
			Zones->ApplyZones(Save->OpenZones);
		}
		if (UProgressionSubsystem* Progression = World->GetSubsystem<UProgressionSubsystem>())
		{
			Progression->ApplySave(Save);
		}
		if (UEndgameSubsystem* Endgame = World->GetSubsystem<UEndgameSubsystem>())
		{
			Endgame->ApplySave(Save);
		}
		if (UAchievementSubsystem* Achievements = World->GetSubsystem<UAchievementSubsystem>())
		{
			Achievements->ApplySave(Save);
		}
	}
	return bOk;
}

bool UBookStoreSubsystem::SaveToSlot(const FString& SlotName) const
{
	UShelfwrightSaveGame* Save = Cast<UShelfwrightSaveGame>(UGameplayStatics::CreateSaveGameObject(UShelfwrightSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}
	CaptureSave(Save);
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}

bool UBookStoreSubsystem::LoadFromSlot(const FString& SlotName)
{
	const UShelfwrightSaveGame* Save = Cast<UShelfwrightSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	return Save && ApplySave(Save);
}
