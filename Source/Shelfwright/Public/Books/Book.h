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
	Staged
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

	/** Sets id, cover colour and title, and refreshes the dynamic material and the text. */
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Book")
	FLinearColor CoverColor = FLinearColor(0.2f, 0.2f, 0.22f);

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
