#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"
#include "GameFramework/Actor.h"
#include "Book.generated.h"

class AShelfRow;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class EBookState : uint8
{
	/** On the floor or flying: simulating physics. */
	Loose,
	/** On the hand stack: hidden, no collision, no physics. */
	Held,
	/** In a shelf slot: no physics, traceable on ECC_Visibility only. */
	Shelved,
	/** Reserved for the delivery trolley; unused in M2. */
	Staged,
	/** Idle member of the book store's actor pool: hidden, no collision, no physics. */
	Pooled
};

/**
 * One physical book: a cube scaled to 20 cm deep (X), 4 cm thick (Y), 28 cm tall (Z). Standing upright, the spine
 * faces +X; the two covers face +Y and -Y.
 */
UCLASS()
class SHELFWRIGHT_API ABook : public AActor
{
	GENERATED_BODY()

public:
	ABook();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Switches physics and collision for the new state (see EBookState). */
	UFUNCTION(BlueprintCallable, Category = "Book")
	void SetBookState(EBookState NewState);

	/**
	 * Sets id, cover colour and title, and refreshes the dynamic material and the text. InCoverColor is the base colour
	 * of the series; CoverColor becomes the base with the deterministic per-book brightness jitter (Core/BookLook.h) and
	 * the cube height gets the deterministic height variation. Calling it again with the same arguments does nothing.
	 */
	UFUNCTION(BlueprintCallable, Category = "Book")
	void ApplyIdentity(FBookId InBookId, FLinearColor InCoverColor, const FString& InTitle);

	/** Makes the book Loose and sets its velocity (cm/s, velocity change, mass independent). */
	UFUNCTION(BlueprintCallable, Category = "Book")
	void Throw(FVector Impulse);

	const FString& GetTitle() const { return Title; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Book", meta = (ExposeOnSpawn = true))
	FBookId BookId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Book")
	EBookState State = EBookState::Loose;

	/** The colour drawn on the cover: the series colour with the per-book jitter applied by ApplyIdentity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Book")
	FLinearColor CoverColor = FLinearColor(0.2f, 0.2f, 0.22f);

	/** Series colour as given to ApplyIdentity, before the jitter. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Book")
	FLinearColor BaseCoverColor = FLinearColor(0.2f, 0.2f, 0.22f);

	/** Deterministic height multiplier (0.92 to 1.08) for this id; thickness is unchanged. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Book")
	float HeightScale = 1.f;

	/** Row and slot while Shelved; maintained by AShelfRow. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Book")
	TObjectPtr<AShelfRow> OwnerRow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Book")
	int32 OwnerSlot = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Book dimensions in centimetres (X depth, Y thickness, Z height). */
	static const FVector BookSize;

private:
	UTextRenderComponent* MakeText(const FName Name, const FVector& WorldOffset, float YawDegrees, float WorldSize);
	void RefreshText();
	void EnsureMaterial();
	void ApplyColorToMaterial();

	UPROPERTY(VisibleAnywhere, Category = "Book")
	FString Title;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> SpineVolumeText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> FrontVolumeText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> FrontTitleText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> BackVolumeText;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> BackTitleText;
};
