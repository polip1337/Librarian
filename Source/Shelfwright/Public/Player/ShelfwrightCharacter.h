#pragma once

#include "CoreMinimal.h"
#include "Core/BookId.h"
#include "GameFramework/Character.h"
#include "ShelfwrightCharacter.generated.h"

class ABook;
class UBookStoreSubsystem;
class UCameraComponent;
class UHandStackComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMeshComponent;
class UInteractionComponent;
struct FInputActionValue;
struct FInputActionInstance;

/**
 * First-person player. Input assets (actions and the mapping context) are created at runtime in code, so no binary
 * assets are needed. Every input action also exists as a plain public function for scripted tests.
 */
UCLASS()
class SHELFWRIGHT_API AShelfwrightCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AShelfwrightCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	// ---- Actions (also bound to input) ----

	/**
	 * Interact: takes a loose book, or takes a shelved book from its slot, or places the top held book into the aimed
	 * empty slot of a row. Returns true if something happened.
	 */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool Interact();

	/** Picks up the aimed loose book, or takes the aimed shelved book from its slot, onto the hand stack. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool PickUpAimed();

	/** Places the top held book into the aimed empty slot of a row. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool PlaceAimed();

	/** Pops the top book and throws it along the view. Returns the thrown book, or null with an empty stack. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	ABook* ThrowTop();

	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	void RotateStack();

	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	void ToggleHints();

	/** Inspect key held (default I, gamepad right shoulder): the HUD shows the top held book's details. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	void SetInspecting(bool bInInspecting);

	/** Casts the spell whose hotkey in spells.json is this number (1 to 5). */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool CastSpellHotkey(int32 Hotkey);

	/** Takes every filled slot of the aimed row, until the hand is full. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool PickUpWholeRow();

	/** Reverses the last pickup or placement. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool UndoLast();

	/** Rebuilds the mapping context from the saved chords. */
	void RebuildMapping();

	/** True while the Inspect key is held. The HUD panel also needs at least one held book. */
	UPROPERTY(BlueprintReadOnly, Category = "Shelfwright")
	bool bInspecting = false;

	// ---- Aim ----

	/** Eye position computed from the capsule, so it is valid immediately after a teleport. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	FVector GetEyeLocation() const;

	/** Where the player looks: the control rotation when controlled. */
	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	FRotator GetAimRotation() const;

	UFUNCTION(BlueprintCallable, Category = "Shelfwright")
	bool AreHintsEnabled() const { return bHintsEnabled; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHandStackComponent> HandStack;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractionComponent> Interaction;

	/** Translucent stand-in shown over the aimed empty slot when the ghost setting is on. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlacementGhost;

	/** Eye height above the floor, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float EyeHeight = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 700.f;

	/** Speed of a thrown book along the view, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float ThrowSpeed = 650.f;

	/** Extra upward speed of a thrown book, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float ThrowLift = 120.f;

	/** Distance in front of the camera where a thrown book appears, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float ThrowSpawnDistance = 80.f;

private:
	void BuildInputAssets();
	void MapChords();
	void ApplyMappingContext();
	void RememberUndo(bool bWasPickup, ABook* Book, FName RowId, int32 Slot);
	void UpdateGhost();
	void UpdateHints();
	UBookStoreSubsystem* GetBookStore() const;
	void OnInspectStarted();
	void OnInspectCompleted();

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJumpStarted();
	void OnJumpCompleted();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnInteract();
	void OnThrow();
	void OnSpellAction(const FInputActionInstance& Instance);
	void OnRotateStack();
	void OnToggleHints();
	void OnToggleHelp();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrowAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RotateStackAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleHintsAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleHelpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InspectAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UndoAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WholeRowAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> SpellActions;

	bool bHintsEnabled = true;
	bool bSprintLatched = false;
	bool bUndoValid = false;
	bool bUndoWasPickup = false;
	int32 UndoSlot = INDEX_NONE;
	FName UndoRow;
	TWeakObjectPtr<ABook> UndoBook;
	FTransform UndoLoose;
	float BobTime = 0.f;

	void OnUndo();
	void OnWholeRow();
	void OnPause();

	// Hint cache: rows are only updated when the held top book or the toggle changes.
	bool bHintStatePrimed = false;
	bool bLastHintsEnabled = true;
	bool bLastHadTop = false;
	FBookId LastHintTop;
	double LastHintRefreshTime = -100.0;
	/** Rows that still wait for their hint strips (built a few rows per frame so the first pick-up does not hitch). */
	bool bHintBuildPending = false;
};
