#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LibraryStateSubsystem.generated.h"

class AShelfRow;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRowValid, AShelfRow*, Row);

/** Counters for the HUD and the hook for later reward systems. Rows register themselves at BeginPlay. */
UCLASS()
class SHELFWRIGHT_API ULibraryStateSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	void RegisterRow(AShelfRow* Row);
	void UnregisterRow(AShelfRow* Row);

	/** Called by a row when its validity flips. Raises OnRowValid when it became valid. */
	void NotifyRowValidityChanged(AShelfRow* Row, bool bNowValid);

	UFUNCTION(BlueprintCallable, Category = "Library")
	int32 GetRowCount() const;

	UFUNCTION(BlueprintCallable, Category = "Library")
	int32 GetValidRowCount() const;

	/** Books currently sitting in slots, over all registered rows. */
	UFUNCTION(BlueprintCallable, Category = "Library")
	int32 GetShelvedBookCount() const;

	/** Calls Visitor for every live registered row. */
	void ForEachRow(TFunctionRef<void(AShelfRow&)> Visitor) const;

	UPROPERTY(BlueprintAssignable, Category = "Library")
	FOnRowValid OnRowValid;

private:
	TArray<TWeakObjectPtr<AShelfRow>> Rows;
};
