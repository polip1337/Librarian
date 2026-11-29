#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShelfwrightHUD.generated.h"

class ABook;

/** Canvas-only HUD: crosshair, prompt, counters, held stack, an Inspect panel (I) and a controls help line (F1). No UMG. */
UCLASS()
class SHELFWRIGHT_API AShelfwrightHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void ToggleHelp() { bShowHelp = !bShowHelp; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bShowHelp = true;

private:
	/**
	 * Centred panel for the Inspect key: series title (large), "Volume V of N" and the cover colour word of the top held
	 * book. It never shows the section code or the row.
	 */
	void DrawInspectPanel(const ABook& Book);
};
