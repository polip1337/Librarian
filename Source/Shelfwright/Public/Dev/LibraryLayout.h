#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LibraryLayout.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class UTextRenderComponent;

/**
 * One per library map. In a game world, BeginPlay builds the greybox from layout_graph.json "placement":
 * a floor slab per zone floor, one empty AShelfRow per placed row, a gate marker for every zone but Z1,
 * a connector marker, and the ten foyer plaques. Nothing is hand-placed.
 */
UCLASS()
class SHELFWRIGHT_API ALibraryLayout : public AActor
{
	GENERATED_BODY()

public:
	ALibraryLayout();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void RefreshLabels();
	UTextRenderComponent* MakeLabel(const FVector& WorldLocation, const FString& Label, float WorldSize, float YawDegrees = 0.f);
	void AddMarker(const FVector& WorldLocation, const FVector& Scale);

	UPROPERTY(VisibleAnywhere, Category = "Layout")
	TObjectPtr<USceneComponent> LayoutRoot;

	UPROPERTY(VisibleAnywhere, Category = "Layout")
	TObjectPtr<UInstancedStaticMeshComponent> Floors;

	UPROPERTY(VisibleAnywhere, Category = "Layout")
	TObjectPtr<UInstancedStaticMeshComponent> Markers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> GateTexts;

	UPROPERTY(Transient)
	TArray<FName> GateZones;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> PlaqueTexts;

	UPROPERTY(Transient)
	TArray<FName> PlaqueZones;

	/** Every runtime label, so connector captions stay referenced after BeginPlay. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> HeldLabels;

	/** Floor slab thickness, cm. The top of the slab is the floor. */
	UPROPERTY(EditAnywhere, Category = "Layout", meta = (ClampMin = "1"))
	float FloorThickness = 20.f;
};
