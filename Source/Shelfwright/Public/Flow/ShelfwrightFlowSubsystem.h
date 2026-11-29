#pragma once

#include "CoreMinimal.h"
#include "Flow/FlowRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "ShelfwrightFlowSubsystem.generated.h"

class UShelfwrightMenuWidget;
class UShelfwrightUserSettings;

UENUM()
enum class EFlowScreen : uint8
{
	Quality,
	Main,
	Variant,
	Slots,
	Settings,
	Achievements,
	Playing
};

/** Menu, slots, settings and the deferred autosave. One per game world. */
UCLASS()
class SHELFWRIGHT_API UShelfwrightFlowSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UShelfwrightUserSettings* GetSettings() const { return Settings; }
	EFlowScreen GetScreen() const { return Screen; }
	int32 GetActiveSlot() const { return ActiveSlot; }
	bool IsVariantLocked() const { return Variant.bLocked; }
	bool IsClassic() const { return Variant.bClassic; }
	const TArray<FActionChord>& GetChords() const { return Chords; }
	FString Text(const TCHAR* Key) const;

	void ShowMenu();
	void HideMenu();
	void SetScreen(EFlowScreen Next);
	void ChooseQuality(int32 Preset);
	bool StartNewGame(bool bClassic, int32 SlotIndex);
	bool ContinueGame();
	bool SaveActiveSlot();
	bool LoadSlot(int32 SlotIndex);
	void QueueAutosave();
	bool RebindAction(FName Action, const FKey& Key, bool bGamepad);
	void ApplySettings();
	void SaveUserSettings();
	void SetCulture(const FString& Culture);
	FString SlotName(int32 Index) const;
	FString GlyphLine() const;

	FAutosaveGate Autosave;

private:
	void LoadUserSettings();
	void LoadChordsFromSettings();
	void StoreChordsOnSettings();
	void ApplyVariantToProgression();
	void EnsureMenu();

	UPROPERTY()
	TObjectPtr<UShelfwrightUserSettings> Settings;

	UPROPERTY()
	TObjectPtr<UShelfwrightMenuWidget> Menu;

	TArray<FActionChord> Chords;
	TMap<FName, FString> Strings;
	FVariantChoice Variant;
	EFlowScreen Screen = EFlowScreen::Main;
	int32 ActiveSlot = 0;
	FString Culture = TEXT("en");
};
