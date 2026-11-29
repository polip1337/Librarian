#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShelfwrightMenuWidget.generated.h"

class UVerticalBox;

/** C++ menu. No widget blueprint, so the layout stays in text. */
UCLASS()
class SHELFWRIGHT_API UShelfwrightMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Rebuild();

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void OnNewGame();
	UFUNCTION()
	void OnContinue();
	UFUNCTION()
	void OnSlots();
	UFUNCTION()
	void OnSettings();
	UFUNCTION()
	void OnAchievements();
	UFUNCTION()
	void OnQuit();
	UFUNCTION()
	void OnExpanded();
	UFUNCTION()
	void OnClassic();
	UFUNCTION()
	void OnBack();
	UFUNCTION()
	void OnQualityLow();
	UFUNCTION()
	void OnQualityMedium();
	UFUNCTION()
	void OnQualityHigh();
	UFUNCTION()
	void OnQualityEpic();
	UFUNCTION()
	void OnSlot0();
	UFUNCTION()
	void OnSlot1();
	UFUNCTION()
	void OnSlot2();
	UFUNCTION()
	void OnToggleVignette();
	UFUNCTION()
	void OnToggleBob();
	UFUNCTION()
	void OnToggleInvert();
	UFUNCTION()
	void OnToggleVSync();
	UFUNCTION()
	void OnToggleTutorial();
	UFUNCTION()
	void OnToggleAutosave();
	UFUNCTION()
	void OnToggleGhost();
	UFUNCTION()
	void OnToggleMotion();
	UFUNCTION()
	void OnToggleContrast();
	UFUNCTION()
	void OnToggleSprint();
	UFUNCTION()
	void OnFovChanged(float Value);
	UFUNCTION()
	void OnMasterChanged(float Value);
	UFUNCTION()
	void OnMusicChanged(float Value);
	UFUNCTION()
	void OnEffectsChanged(float Value);
	UFUNCTION()
	void OnAmbientChanged(float Value);

	void AddButton(UVerticalBox* Box, const FString& Label, FName Handler);
	void AddSlider(UVerticalBox* Box, const FString& Label, float Value, FName Handler);

	bool bBuilt = false;
};
