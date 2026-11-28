#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightSmokeTest,
	"Shelfwright.Smoke.ModuleLoaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightSmokeTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Shelfwright module is loaded"), FModuleManager::Get().IsModuleLoaded("Shelfwright"));
	return true;
}
