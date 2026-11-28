#include "Shelfwright.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogShelfwright);

// GameName argument matches the .uproject name (Librarian), not the module name. UNVERIFIED-COMPILE.
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Shelfwright, "Librarian");
