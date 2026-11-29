#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"
#include "Core/RowValidation.h"
#include "GameFramework/Actor.h"
#include "ShelfRow.generated.h"

class ABook;
class AShelfRow;
class UBoxComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRowValidityChanged, AShelfRow*, Row, bool, bValid);

/**
 * One shelf row. Slots run along the actor's local -Y axis (slot 0 at the viewer's left, so volumes read left to right) with a 5 cm pitch (4 cm book plus a 1 cm gap), so a
 * 10-slot row is 50 cm wide. Books stand on the board at local Z = 0 with their spines facing local +X, so a viewer
 * stands on the +X side. The actor origin is the board's top surface at the start of slot 0 (Y = 0; slot 0 spans Y 0 to -5), centred in X.
 */
UCLASS()
class SHELFWRIGHT_API AShelfRow : public AActor
{
	GENERATED_BODY()

public:
	AShelfRow();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * Sets RowId, takes the capacity from the catalog (sum of volumes of the expected series) when the row is known
	 * there, and rebuilds the geometry. BeginPlay calls this with the RowId that is already set. Call it yourself after
	 * SpawnActor if you assign RowId afterwards (SpawnActorDeferred with RowId set before FinishSpawning also works).
	 */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	void InitializeRow(FName InRowId);

	/** Index of the slot nearest to a world point (clamped to the row). */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	int32 SlotFromWorldPoint(FVector WorldPoint) const;

	/** World location of the centre of a book standing in the slot. */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	FVector GetSlotWorldLocation(int32 SlotIndex) const;

	/** World transform (unit scale) of a book standing in the slot; HeightScale raises the centre of a taller or shorter book. */
	FTransform GetSlotWorldTransform(int32 SlotIndex, float HeightScale = 1.f) const;

	/**
	 * Records only the id of a book in an empty slot (no actor): the slot becomes Filled, the row revalidates and
	 * raises OnRowValidityChanged as usual. Used by the book store, which shows the book as an instance or as a pooled
	 * actor that it attaches with AttachRealisedBook.
	 */
	bool PlaceBookId(int32 SlotIndex, const FBookId& Id);

	/** Clears the id of a slot and any actor pointer (the actor is not touched otherwise). True when the slot was filled. */
	bool RemoveBookId(int32 SlotIndex);

	/** Empties every slot (ids and actor pointers) and revalidates once. */
	void ClearAllSlots();

	/**
	 * Makes a pooled actor the visible book of a slot whose id is already recorded: moves it into the slot, sets it
	 * Shelved and stores the pointer. Does NOT change the id arrays and does NOT raise OnRowValidityChanged. False when the
	 * slot is empty or the actor's id differs from the recorded one.
	 */
	bool AttachRealisedBook(int32 SlotIndex, ABook* Book);

	/** Forgets the actor of a slot without touching the id arrays or validity. Returns the actor that was attached. */
	ABook* DetachRealisedBook(int32 SlotIndex);

	/** Puts the book into an empty slot, snaps it there, sets it Shelved and revalidates. */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	bool TryPlace(ABook* Book, int32 SlotIndex);

	/** Removes and returns the book in the slot (state is left to the caller), or nullptr when the slot is empty. */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	ABook* TakeFromSlot(int32 SlotIndex);

	/** The row validation rule (ShelfwrightRules::IsRowValid) against the catalog spec for RowId. */
	UFUNCTION(BlueprintCallable, Category = "Shelf")
	bool IsRowValid() const;

	/** Same as IsRowValid. Inside this class use ::IsValid(Object) for the global null check. */
	bool IsValid() const { return IsRowValid(); }

	UFUNCTION(BlueprintCallable, Category = "Shelf")
	bool IsSlotFilled(int32 SlotIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Shelf")
	ABook* GetBookInSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Shelf")
	int32 GetFilledCount() const;

	/** Slot where the book belongs in this row, or INDEX_NONE. */
	int32 GetExpectedSlot(const FBookId& Book) const;

	/**
	 * Shows or hides the per-slot hint strips. When enabled and HeldTopOrNull is not null, empty slots are gold where
	 * that book belongs and faint red elsewhere. With null, no hints are shown.
	 */
	void SetHintsEnabled(bool bEnabled, const FBookId* HeldTopOrNull);

	/** True once the hint strips exist (they are created lazily, see RefreshVisuals). */
	bool HasHintStrips() const { return HintMeshes.Num() == Capacity; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shelf")
	FName RowId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shelf", meta = (ClampMin = "1", ClampMax = "32"))
	int32 Capacity = 10;

	/** Book ids by slot; meaningful only where Filled is true. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf")
	TArray<FBookId> PlacedIds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf")
	TArray<bool> Filled;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shelf")
	TArray<TObjectPtr<ABook>> SlotBooks;

	UPROPERTY(BlueprintAssignable, Category = "Shelf")
	FOnRowValidityChanged OnRowValidityChanged;

	/** Slot pitch in centimetres. */
	static constexpr float SlotPitch = 5.f;

	/** Height of a book's centre above the board, centimetres. */
	static constexpr float BookCentreHeight = 14.f;

private:
	void EnsureSlotArrays();
	void UpdateLayout();
	void RebuildHints();
	void RefreshVisuals();
	void RecomputeValidity();
	const TArray<ShelfwrightRules::FSeriesSpec>& GetSpec() const;
	float RowLength() const { return Capacity * SlotPitch; }

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RowRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Board;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Marker;

	/** Invisible box that blocks ECC_Visibility so an aimed trace over empty slots still reaches the row. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> SlotVolume;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> HintMeshes;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GoldMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RedMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkerMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BoardMaterial;

	bool bHintsEnabled = true;
	bool bHasHeldTop = false;
	FBookId HeldTop;
	bool bCachedValid = false;
	bool bBegunPlay = false;

	mutable TArray<ShelfwrightRules::FSeriesSpec> CachedSpec;
	mutable FName CachedSpecRowId;
};
