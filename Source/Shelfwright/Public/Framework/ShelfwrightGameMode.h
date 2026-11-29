#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShelfwrightGameMode.generated.h"

/** Default pawn is the first-person AShelfwrightCharacter, HUD is AShelfwrightHUD. */
UCLASS()
class SHELFWRIGHT_API AShelfwrightGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShelfwrightGameMode();
};
