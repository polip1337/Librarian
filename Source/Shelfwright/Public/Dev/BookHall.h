#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BookHall.generated.h"

class AShelfRow;
class UInstancedStaticMeshComponent;
class USceneComponent;

/**
 * Test hall for M3 (books at scale). Place ONE in a map. At BeginPlay, in game worlds only, it reads the catalog,
 * spawns one AShelfRow per rows.json entry on a grid (row i: column i % 20 at x = -column * 300, line i / 20 at
 * y = line * 300, viewer side +X, on a table), and registers every book LOOSE with the book store at deterministic
 * random upright positions between the rows. The hall occupies x in [-5700, 300], y in [-300, 5700] around the actor.
 * It needs a floor at the actor's height (the map provides it) and no other setup.
 */
UCLASS()
class SHELFWRIGHT_API ABookHall : public AActor
{
	GENERATED_BODY()

public:
	ABookHall();

	virtual void BeginPlay() override;

	/**
	 * Moves every book record to its correct row slot through the store API (no input), the worst case for rendering
	 * and swapping. Returns how many books were shelved. Called at BeginPlay when bShelveEverything is set.
	 */
	UFUNCTION(BlueprintCallable, Category = "Hall")
	int32 ShelveAllBooksInPlace();

	/** The row whose expected series include SeriesId, or null. */
	UFUNCTION(BlueprintCallable, Category = "Hall")
	AShelfRow* RowForSeries(FName SeriesId) const;

	/** Hall rectangle in world X/Y (min, max). */
	FBox2D GetHallBounds() const;

	/** World Z of the floor the hall expects (the actor's Z). */
	float GetFloorZ() const { return static_cast<float>(GetActorLocation().Z); }

	/** Shelve everything right after the books are registered. Used by the self test; off in normal play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall")
	bool bShelveEverything = false;

	/** Distance between rows in X and in Y, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall", meta = (ClampMin = "100"))
	float GridPitch = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall", meta = (ClampMin = "1"))
	int32 GridColumns = 20;

	/** Height of the tables that carry the rows, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall", meta = (ClampMin = "20"))
	float TableHeight = 80.f;

	/** Loose books keep this far away from every row footprint, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall")
	float AisleMargin = 60.f;

	/** Loose books start upright (they topple when first simulated). Off: lying flat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hall")
	bool bBooksUpright = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Hall")
	TArray<TObjectPtr<AShelfRow>> Rows;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Hall")
	int32 RegisteredBookCount = 0;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> HallRoot;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Tables;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<AShelfRow>> SeriesRows;

	int32 RowLines = 0;
};
