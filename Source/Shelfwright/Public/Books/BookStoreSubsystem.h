#pragma once

#include "CoreMinimal.h"
#include "Books/Book.h"
#include "Core/BookId.h"
#include "Subsystems/WorldSubsystem.h"
#include "BookStoreSubsystem.generated.h"

class AShelfRow;
class UBookCatalogSubsystem;
class UInstancedStaticMeshComponent;
class ULibraryStateSubsystem;
class UShelfwrightSaveGame;

/**
 * One book as the store knows it. Every book that exists is a record in one flat array (M0b decision, ENGINE_NOTES.md).
 * Plain data: spells and queries read this array, never physics.
 */
struct FBookRecord
{
	FBookId Id;
	EBookState State = EBookState::Loose;

	/** World transform with unit scale. Loose: where the book lies (stale while an actor simulates it). Shelved: its slot. */
	FTransform Rest;

	/** Row and slot while Shelved, else NAME_None and INDEX_NONE. */
	FName RowId;
	int32 Slot = INDEX_NONE;

	/** Group the record is a member of (see UBookStoreSubsystem), or NoGroup while Held. */
	int32 GroupKey = MIN_int32;

	/** The pooled actor that currently shows the book (realised, or lent to the hand stack while Held). */
	TWeakObjectPtr<ABook> Actor;

	/** Index of Actor in the pool, or INDEX_NONE when the book is only an instance of the far mesh. */
	int32 PoolIndex = INDEX_NONE;

	/** Pool entry that showed this book last; reused first so the text need not be rebuilt. */
	int32 PreferredPool = INDEX_NONE;

	/** Deterministic height multiplier of the id (Core/BookLook.h). */
	float HeightScale = 1.f;

	/**
	 * A Loose book whose Rest is a settled pose (loaded from a save, or released while its body was asleep): it is
	 * realised asleep exactly at Rest and does not move until something disturbs it. False for freshly registered
	 * books, which fall and settle the first time they are realised.
	 */
	bool bAtRest = false;
};

/**
 * Owns all 3,072 books. Far books are instances of ONE instanced static mesh (no physics). Books close to the
 * player are shown by pooled ABook actors, converted by group (a shelf row, or a 300 cm cell of loose books), at most
 * two groups per frame, activated inside 700 cm and released beyond 900 cm. A held book keeps its actor, which is lent
 * from the pool (a reserve of 16 actors is only used when a save is restored).
 *
 * A level without registered books pays nothing: no pool and no instanced mesh are created until the first
 * RegisterBook, and Tick returns at once.
 */
UCLASS()
class SHELFWRIGHT_API UBookStoreSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- Measured design constants ----
	static constexpr int32 PoolSize = 320;
	static constexpr int32 ReserveSize = 16;
	static constexpr int32 MaxGroupsPerFrame = 2;
	static constexpr float ActivationRadius = 700.f;
	static constexpr float DeactivationRadius = 900.f;
	static constexpr float LooseCellSize = 300.f;
	static constexpr int32 NoGroup = MIN_int32;

	// ---- Registration and queries ----

	/** Adds a Loose book at a world transform (scale is ignored) and returns its record index. */
	int32 RegisterBook(const FBookId& Id, const FTransform& LooseRest);

	/** Record index of a book, or INDEX_NONE. */
	int32 FindRecord(const FBookId& Id) const;

	int32 NumRecords() const { return Records.Num(); }
	const FBookRecord& GetRecord(int32 Index) const { return Records[Index]; }
	const TArray<FBookRecord>& GetRecords() const { return Records; }
	int32 CountByState(EBookState State) const;

	/** Where the book is now: the actor's transform while a Loose book is simulated by an actor, else Rest. */
	FTransform GetCurrentTransform(int32 Index) const;

	// ---- Changes made by the store API (no input involved) ----

	/**
	 * Moves a Loose or Shelved book into an empty slot of a row: records the id in the row (so validity is computed
	 * from the id arrays), drops the book's actor if it had one and shows it as an instance until its row is near.
	 * False for a Held book or a slot that is not empty.
	 */
	bool ShelveRecord(int32 RecordIndex, AShelfRow* Row, int32 Slot);

	// ---- Called by the character when the interaction code moves a book ----

	/** The book was pushed on the hand stack. */
	void NotifyPickedUp(ABook* Book);

	/** The book was placed in a slot by AShelfRow::TryPlace. */
	void NotifyPlaced(ABook* Book, FName RowId, int32 Slot);

	/** The book was thrown and now simulates as a Loose book. */
	void NotifyThrown(ABook* Book);

	// ---- Realisation ----

	/** Runs one realisation pass for a viewer at a world location (Tick does this with the player's camera). */
	void UpdateRealisation(const FVector& ViewLocation);

	/** Creates the pending instances now (RegisterBook defers them so 3,072 books are added in one batch). */
	void FlushPendingInstances();

	// ---- Stats for the self test ----
	int32 RealisedBookCount() const;
	int32 AwakeBodyCount() const;
	int32 PoolFree() const { return FreeCount; }
	int32 SwapsTotal() const { return SwapsTotalCount; }
	int32 SwapsLastFrame() const { return SwapsThisFrame; }
	int32 GroupCount() const { return Groups.Num(); }

	/**
	 * Reads back the far mesh's per-instance custom data for NumSamples evenly spread records and compares RGB with
	 * the jittered cover colour (tolerance 0.01). Returns true when all match; Report says what was checked.
	 */
	bool CheckFarInstanceColours(int32 NumSamples, FString& OutReport) const;

	// ---- Save and load (data layer; the interface comes in M6) ----
	void CaptureSave(UShelfwrightSaveGame* OutSave) const;
	bool ApplySave(const UShelfwrightSaveGame* Save);
	bool SaveToSlot(const FString& SlotName) const;
	bool LoadFromSlot(const FString& SlotName);

	/** The row actor registered for a row id, or null. */
	AShelfRow* FindRowActor(FName RowId);

private:
	struct FGroup
	{
		TArray<int32> Records;
		/** How many of Records currently have an actor. */
		int32 RealisedCount = 0;
		FVector2D Centre = FVector2D::ZeroVector;
	};

	// Groups
	int32 LooseKeyFor(const FVector& Location) const;
	int32 RowKeyFor(FName RowId);
	int32 KeyForRecord(const FBookRecord& Record);
	void AddToGroup(int32 RecordIndex, int32 Key);
	void RemoveFromGroup(int32 RecordIndex);
	bool RealiseGroup(int32 Key);
	void ReleaseGroup(int32 Key);
	bool RealiseRecord(int32 RecordIndex, AShelfRow* Row);

	/** Returns the record's actor to the pool: detaches it from its row, parks it, keeps the record's other data. */
	void DropActor(int32 RecordIndex);

	// Pool
	void EnsurePool();
	ABook* AcquireActor(int32 Preferred, bool bAllowReserve, int32& OutIndex);
	void ReturnActor(int32 PoolIndex);
	int32 PoolIndexOf(const ABook* Book) const;
	void ApplyRecordIdentity(ABook& Book, const FBookRecord& Record) const;

	// Far mesh
	void EnsureFarBooks();
	/** Writes the record's instance: visible at Rest while no actor shows the book, else tiny (hidden). */
	void SetInstance(int32 RecordIndex);
	FTransform MakeInstanceTransform(const FBookRecord& Record) const;

	bool GetViewLocation(FVector& OutLocation) const;
	bool NotifyTargetRecord(ABook* Book, int32& OutIndex) const;

	TArray<FBookRecord> Records;
	TMap<FBookId, int32> RecordIndexById;

	TMap<int32, FGroup> Groups;
	TMap<FName, int32> RowKeys;
	TMap<FName, TWeakObjectPtr<AShelfRow>> RowCache;
	int32 RowCacheCount = -1;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ABook>> PoolActors;
	TArray<uint8> PoolIsFree;
	TArray<int32> FreeStack;
	int32 FreeCount = 0;

	UPROPERTY(Transient)
	TObjectPtr<AActor> FarHolder;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> FarBooks;

	UPROPERTY(Transient)
	TObjectPtr<UBookCatalogSubsystem> Catalog;

	UPROPERTY(Transient)
	TObjectPtr<ULibraryStateSubsystem> LibraryState;

	int32 InstancesCreated = 0;
	bool bIsmDirty = false;
	bool bApplyingSave = false;
	int32 SwapsTotalCount = 0;
	int32 SwapsThisFrame = 0;
};
