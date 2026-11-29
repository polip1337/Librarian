#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

class ABook;
class AShelfRow;

/** What the interaction ray is looking at. */
UENUM(BlueprintType)
enum class EAimTargetKind : uint8
{
	None,
	LooseBook,
	/** A book sitting in a row slot. AimedBook, AimedRow and AimedSlot are all set. */
	ShelvedBook,
	/** An empty slot of a row. AimedRow and AimedSlot are set. */
	EmptySlot
};

/**
 * Traces from the owner's eye 300 cm along the view on ECC_Visibility every tick, classifies the hit and builds
 * the prompt text. UpdateTrace() can also be called directly (the self test does).
 */
UCLASS(ClassGroup = (Shelfwright), meta = (BlueprintSpawnableComponent))
class SHELFWRIGHT_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Re-runs the trace and the classification now. */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void UpdateTrace();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float TraceDistance = 300.f;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	EAimTargetKind TargetKind = EAimTargetKind::None;

	/** The actor the trace hit, or null. */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> HitActor;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<ABook> AimedBook;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AShelfRow> AimedRow;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	int32 AimedSlot = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FText PromptText;
};
