#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShelfwrightHUD.generated.h"

/** Canvas-only HUD: crosshair, prompt, counters, held stack and a controls help line (F1). No UMG. */
UCLASS()
class SHELFWRIGHT_API AShelfwrightHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void ToggleHelp() { bShowHelp = !bShowHelp; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bShowHelp = true;
};
