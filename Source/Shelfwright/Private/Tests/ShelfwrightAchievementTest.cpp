#include "Misc/AutomationTest.h"

#include "Achievements/AchievementBackend.h"
#include "Achievements/AchievementRules.h"
#include "Misc/Paths.h"

namespace
{
	bool LoadBoard(FAchievementRules& Rules, bool bClassic, FString& Error)
	{
		const bool bOk = Rules.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), Error);
		Rules.SetClassic(bClassic);
		return bOk;
	}

	TMap<FName, int32> Levels(const FAchievementRules& Rules, int32 Level)
	{
		TArray<FName> Ids;
		Rules.SpellIds(Ids);
		TMap<FName, int32> Out;
		for (const FName& Id : Ids)
		{
			Out.Add(Id, Level);
		}
		return Out;
	}

	bool RunTwelve(FAutomationTestBase& Test, bool bClassic)
	{
		FAchievementRules Rules;
		FString Error;
		if (!Test.TestTrue(TEXT("load"), LoadBoard(Rules, bClassic, Error)))
		{
			Test.AddError(Error);
			return false;
		}
		Test.TestEqual(TEXT("twelve plus extras"), Rules.Awards().Num(), 0);
		Test.TestTrue(TEXT("first"), Rules.NotifyValidRows(1).Contains(TEXT("ach_first_row")));
		Test.TestEqual(TEXT("no double"), Rules.NotifyValidRows(1).Num(), 0);
		const TArray<FString> Rest = Rules.NotifyValidRows(400);
		Test.TestTrue(TEXT("fifty"), Rest.Contains(TEXT("ach_intermediate")));
		Test.TestTrue(TEXT("two hundred"), Rest.Contains(TEXT("ach_veteran")));
		Test.TestTrue(TEXT("whole library"), Rest.Contains(TEXT("ach_grand")));
		const TArray<FString> One = Rules.NotifySpellLevels(Levels(Rules, 1));
		Test.TestTrue(TEXT("one spell"), One.Contains(TEXT("ach_novice_mage")));
		Test.TestTrue(TEXT("five spells"), One.Contains(TEXT("ach_sage")));
		if (bClassic)
		{
			Test.TestFalse(TEXT("rank 4 is short of classic"), Rules.NotifySpellLevels(Levels(Rules, 4)).Contains(TEXT("ach_archmage")));
			Test.TestTrue(TEXT("classic peak"), Rules.NotifySpellLevels(Levels(Rules, 5)).Contains(TEXT("ach_archmage")));
		}
		else
		{
			Test.TestTrue(TEXT("expanded peak"), Rules.NotifySpellLevels(Levels(Rules, 4)).Contains(TEXT("ach_archmage")));
		}
		Test.TestEqual(TEXT("three talents"), Rules.NotifyMinors(3).Num(), 0);
		Test.TestTrue(TEXT("four talents"), Rules.NotifyMinors(4).Contains(TEXT("ach_life_hack")));
		const TArray<FString> Fast = Rules.OnExit(400, 3072, 10799.f, false);
		Test.TestTrue(TEXT("before the bell"), Fast.Contains(TEXT("ach_efficiency")));
		Test.TestTrue(TEXT("quiet working"), Fast.Contains(TEXT("ach_antimagic")));
		Test.TestTrue(TEXT("last pile"), Rules.OnUltimate().Contains(TEXT("ach_overtime")));
		Test.TestEqual(TEXT("ultimate once"), Rules.OnUltimate().Num(), 0);
		Test.TestFalse(TEXT("not sent home"), Rules.Awards().Contains(TEXT("ach_fired")));

		FAchievementRules Magic;
		Test.TestTrue(TEXT("load magic"), LoadBoard(Magic, bClassic, Error));
		Magic.NotifyValidRows(400);
		Test.TestEqual(TEXT("magic and late"), Magic.OnExit(400, 3072, 10800.f, true).Num(), 0);
		FAchievementRules Later;
		Test.TestTrue(TEXT("load later"), LoadBoard(Later, bClassic, Error));
		Later.OnExit(1, 3072, 10.f, false);
		Test.TestTrue(TEXT("ever valid"), Later.EverValidAtExit());
		Test.TestEqual(TEXT("sent home blocked"), Later.OnExit(0, 3072, 20.f, false).Num(), 0);
		FAchievementRules Fired;
		Test.TestTrue(TEXT("load fired"), LoadBoard(Fired, bClassic, Error));
		Test.TestTrue(TEXT("sent home"), Fired.OnExit(0, 3072, 20.f, false).Contains(TEXT("ach_fired")));
		Test.TestEqual(TEXT("fired once"), Fired.OnExit(0, 3072, 20.f, false).Num(), 0);

		FAchievementRules Extra;
		Test.TestTrue(TEXT("load extra"), LoadBoard(Extra, bClassic, Error));
		const TArray<FString> Zones = Extra.NotifyZones(10);
		const TArray<FString> Keys = Extra.NotifyKeystones(26);
		const TArray<FString> Finds = Extra.NotifyCuriosities(10);
		if (bClassic)
		{
			Test.TestEqual(TEXT("classic wings"), Zones.Num(), 0);
			Test.TestEqual(TEXT("classic sigils"), Keys.Num(), 0);
			Test.TestEqual(TEXT("classic finds"), Finds.Num(), 0);
		}
		else
		{
			Test.TestTrue(TEXT("every wing"), Zones.Contains(TEXT("ach_cartographer")));
			Test.TestTrue(TEXT("every sigil"), Keys.Contains(TEXT("ach_keystones")));
			Test.TestTrue(TEXT("every find"), Finds.Contains(TEXT("ach_curious")));
		}
		TArray<FAchievementLine> Lines;
		Rules.Lines(Lines);
		Test.TestTrue(TEXT("screen has the board"), Lines.Num() >= 12);
		Test.TestTrue(TEXT("a line is unlocked"), Lines[0].bUnlocked || Rules.Awards().Num() > 0);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightAchievementBoardTest,
	"Shelfwright.Achievements.Board",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightAchievementBoardTest::RunTest(const FString& Parameters)
{
	if (!RunTwelve(*this, false) || !RunTwelve(*this, true))
	{
		return false;
	}
	FLocalAchievementBackend Local;
	Local.Unlock(TEXT("ach_first_row"));
	Local.Unlock(TEXT("ach_first_row"));
	TestEqual(TEXT("local once"), Local.Count(), 1);
	TestTrue(TEXT("local has it"), Local.IsUnlocked(TEXT("ach_first_row")));
	TestEqual(TEXT("local name"), Local.Name(), FString(TEXT("local")));
	FAchievementRules SlotA;
	FAchievementRules SlotB;
	FString Error;
	TestTrue(TEXT("slot load"), LoadBoard(SlotA, false, Error) && LoadBoard(SlotB, true, Error));
	SlotA.NotifyValidRows(1);
	TArray<FString> Awards;
	bool bEver = false;
	SlotA.Capture(Awards, bEver);
	TestEqual(TEXT("other slot empty"), SlotB.Awards().Num(), 0);
	SlotB.Apply(Awards, bEver);
	TestTrue(TEXT("slot copies"), SlotB.Awards().Contains(TEXT("ach_first_row")));
	return true;
}
