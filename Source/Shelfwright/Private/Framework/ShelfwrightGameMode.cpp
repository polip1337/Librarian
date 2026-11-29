#include "Framework/ShelfwrightGameMode.h"

#include "Framework/ShelfwrightHUD.h"
#include "Player/ShelfwrightCharacter.h"

AShelfwrightGameMode::AShelfwrightGameMode()
{
	DefaultPawnClass = AShelfwrightCharacter::StaticClass();
	HUDClass = AShelfwrightHUD::StaticClass();
}
