#include "Misc/AutomationTest.h"

#include "Endgame/EndgameRules.h"
#include "Misc/Paths.h"

namespace
{
	bool LoadEndgame(FEndgameRules& Rules, FString& Error)
	{
		return Rules.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), Error);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightEndgameScenariosTest,
	"Shelfwright.Endgame.Scenarios",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightEndgameScenariosTest::RunTest(const FString& Parameters)
{
	FEndgameRules Rules;
	FString Error;
	if (!TestTrue(TEXT("load"), LoadEndgame(Rules, Error)))
	{
		AddError(Error);
		return false;
	}
	TestFalse(TEXT("door closed"), Rules.CanOpen(3071));
	TestTrue(TEXT("door open"), Rules.CanOpen(3072));
	TestTrue(TEXT("confirm 399"), Rules.NeedsConfirmation(399));
	TestFalse(TEXT("no confirm 400"), Rules.NeedsConfirmation(400));
	TestEqual(TEXT("grade S"), Rules.GradeFor(400, 1.f, 0.f), FString(TEXT("S")));
	TestEqual(TEXT("grade D"), Rules.GradeFor(0, 0.f, 20000.f), FString(TEXT("D")));

	const FAtmosphereMix Empty = Rules.MixFor(0, 0, FName(TEXT("Z1")), false);
	const FAtmosphereMix Full = Rules.MixFor(3072, 400, FName(TEXT("Z9")), false);
	TestEqual(TEXT("empty completion"), Empty.Completion, 0.f);
	TestEqual(TEXT("full completion"), Full.Completion, 1.f);
	TestTrue(TEXT("reverb rises"), Full.Reverb > Empty.Reverb);
	TestTrue(TEXT("music rises"), Full.Music > Empty.Music);
	TestTrue(TEXT("dust falls"), Full.Dust < Empty.Dust);
	TestTrue(TEXT("reveal rises"), Full.FloorReveal > Empty.FloorReveal);
	TestNotEqual(TEXT("zone pitch"), Empty.ZonePitch, Full.ZonePitch);

	FString Ending;
	TestFalse(TEXT("refuse loose"), Rules.TryExit(400, 3071, 10.f, false, true, Ending, Error));
	TestEqual(TEXT("closed"), Error, FString(TEXT("closed")));
	TestFalse(TEXT("ask first"), Rules.TryExit(0, 3072, 5000.f, false, false, Ending, Error));
	TestEqual(TEXT("confirm"), Error, FString(TEXT("confirm")));
	TestEqual(TEXT("no record yet"), Rules.Exits().Num(), 0);

	TestTrue(TEXT("fired exit"), Rules.TryExit(0, 3072, 5000.f, false, true, Ending, Error));
	TestEqual(TEXT("fired"), Ending, FString(TEXT("fired")));
	TestTrue(TEXT("fired award"), Rules.Awards().Contains(TEXT("ach_fired")));
	TestFalse(TEXT("no stage"), Rules.IsSpecialUnlocked());
	const int32 AwardsAfterFired = Rules.Awards().Num();
	TestTrue(TEXT("second exit"), Rules.TryExit(0, 3072, 5000.f, false, true, Ending, Error));
	TestEqual(TEXT("still fired"), Ending, FString(TEXT("fired")));
	TestEqual(TEXT("no double award"), Rules.Awards().Num(), AwardsAfterFired);
	TestEqual(TEXT("two records"), Rules.Exits().Num(), 2);

	FEndgameRules Passing;
	TestTrue(TEXT("load passing"), LoadEndgame(Passing, Error));
	TestTrue(TEXT("399"), Passing.TryExit(399, 3072, 5000.f, false, true, Ending, Error));
	TestEqual(TEXT("passing"), Ending, FString(TEXT("passing")));
	TestFalse(TEXT("399 no stage"), Passing.IsSpecialUnlocked());
	TestFalse(TEXT("399 no fired award"), Passing.Awards().Contains(TEXT("ach_fired")));

	FEndgameRules Fast;
	TestTrue(TEXT("load fast"), LoadEndgame(Fast, Error));
	TestFalse(TEXT("ultimate locked"), Fast.UseUltimate(Error));
	TestTrue(TEXT("fast exit"), Fast.TryExit(400, 3072, 10799.f, false, false, Ending, Error));
	TestEqual(TEXT("perfect fast"), Ending, FString(TEXT("perfect")));
	TestTrue(TEXT("stage"), Fast.IsSpecialUnlocked());
	TestTrue(TEXT("efficiency"), Fast.Awards().Contains(TEXT("ach_efficiency")));
	TestTrue(TEXT("antimagic"), Fast.Awards().Contains(TEXT("ach_antimagic")));
	TestTrue(TEXT("ultimate"), Fast.UseUltimate(Error));
	TestTrue(TEXT("overtime"), Fast.Awards().Contains(TEXT("ach_overtime")));
	TestTrue(TEXT("ultimate once"), Fast.UseUltimate(Error));
	TestEqual(TEXT("one overtime"), Fast.Awards().FilterByPredicate([](const FString& Id) { return Id == TEXT("ach_overtime"); }).Num(), 1);

	FEndgameRules Magic;
	TestTrue(TEXT("load magic"), LoadEndgame(Magic, Error));
	TestTrue(TEXT("magic exit"), Magic.TryExit(400, 3072, 10800.f, true, false, Ending, Error));
	TestEqual(TEXT("perfect magic"), Ending, FString(TEXT("perfect")));
	TestTrue(TEXT("stage from magic exit"), Magic.IsSpecialUnlocked());
	TestFalse(TEXT("no efficiency"), Magic.Awards().Contains(TEXT("ach_efficiency")));
	TestFalse(TEXT("no antimagic"), Magic.Awards().Contains(TEXT("ach_antimagic")));
	return true;
}
