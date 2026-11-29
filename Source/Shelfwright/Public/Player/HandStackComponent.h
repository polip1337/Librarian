#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HandStackComponent.generated.h"

class ABook;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHandStackChanged);

/** The books the player carries. The top of the stack is the last element. */
UCLASS(ClassGroup = (Shelfwright), meta = (BlueprintSpawnableComponent))
class SHELFWRIGHT_API UHandStackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Adds a book on top and sets it Held. False when the stack is full or the book is null. */
	UFUNCTION(BlueprintCallable, Category = "HandStack")
	bool Push(ABook* Book);

	/** Removes and returns the top book (it stays Held until the caller changes its state), or nullptr. */
	UFUNCTION(BlueprintCallable, Category = "HandStack")
	ABook* Pop();

	UFUNCTION(BlueprintCallable, Category = "HandStack")
	ABook* Top() const;

	/** Moves the top book to the bottom, so the next one is on top. Does nothing with fewer than two books. */
	UFUNCTION(BlueprintCallable, Category = "HandStack")
	void RotateStack();

	UFUNCTION(BlueprintCallable, Category = "HandStack")
	int32 Num() const { return Stack.Num(); }

	UFUNCTION(BlueprintCallable, Category = "HandStack")
	bool IsFull() const { return Stack.Num() >= Capacity; }

	/** How many books fit. Raised by abilities later. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HandStack", meta = (ClampMin = "1"))
	int32 Capacity = 3;

	/** Bottom first, top last. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HandStack")
	TArray<TObjectPtr<ABook>> Stack;

	UPROPERTY(BlueprintAssignable, Category = "HandStack")
	FOnHandStackChanged OnStackChanged;
};
