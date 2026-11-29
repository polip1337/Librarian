#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Zones/ZoneGates.h"

namespace
{
	TSharedPtr<FJsonObject> ZoneTestRows(int32 Count)
	{
		TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("type"), TEXT("RowsCompletedTotal"));
		Object->SetNumberField(TEXT("n"), Count);
		return Object;
	}

	TSharedPtr<FJsonObject> ZoneTestAbility(const TCHAR* Ability)
	{
		TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("type"), TEXT("AbilityOwned"));
		Object->SetStringField(TEXT("ability"), Ability);
		return Object;
	}

	TSharedPtr<FJsonObject> ZoneTestBookcase(const TCHAR* Bookcase)
	{
		TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("type"), TEXT("BookcaseComplete"));
		Object->SetStringField(TEXT("bookcase"), Bookcase);
		return Object;
	}

	TSharedPtr<FJsonObject> ZoneTestKeystones(int32 Count)
	{
		TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("type"), TEXT("KeystoneBookcasesCompleted"));
		Object->SetNumberField(TEXT("n"), Count);
		return Object;
	}

	TSharedPtr<FJsonObject> ZoneTestAnd(const TSharedPtr<FJsonObject>& First, const TSharedPtr<FJsonObject>& Second)
	{
		TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("type"), TEXT("And"));
		TArray<TSharedPtr<FJsonValue>> Args;
		Args.Add(MakeShared<FJsonValueObject>(First));
		Args.Add(MakeShared<FJsonValueObject>(Second));
		Object->SetArrayField(TEXT("args"), Args);
		return Object;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightZoneGateEvalTest,
	"Shelfwright.Zones.GateEval",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightZoneGateEvalTest::RunTest(const FString& Parameters)
{
	FZoneProgress Progress;
	TestTrue(TEXT("null condition is open"), EvaluateGateCondition(nullptr, Progress));
	TestEqual(TEXT("null text"), FormatZoneProgressText(nullptr, Progress, false), FString(TEXT("Open")));

	const TSharedPtr<FJsonObject> WestWing = ZoneTestRows(20);
	TestFalse(TEXT("Z3 closed at 0"), EvaluateGateCondition(WestWing, Progress));
	TestEqual(TEXT("Z3 locked string"), FormatZoneProgressText(WestWing, Progress, false), FString(TEXT("Locked: 0/20 rows")));
	Progress.ValidRows = 20;
	TestTrue(TEXT("Z3 open at 20"), EvaluateGateCondition(WestWing, Progress));
	TestEqual(TEXT("Z3 open string"), FormatZoneProgressText(WestWing, Progress, false), FString(TEXT("Open")));
	Progress.ValidRows = 0;
	TestEqual(TEXT("permanently open stays Open"), FormatZoneProgressText(WestWing, Progress, true), FString(TEXT("Open")));

	TSharedPtr<FJsonObject> Unknown = MakeShared<FJsonObject>();
	Unknown->SetStringField(TEXT("type"), TEXT("MadeUp"));
	AddExpectedError(TEXT("Zone gate unknown condition type MadeUp"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("unknown type fails closed"), EvaluateGateCondition(Unknown, Progress));

	const TSharedPtr<FJsonObject> Undercroft = ZoneTestAnd(ZoneTestBookcase(TEXT("Z1-1L-B01")), ZoneTestRows(120));
	TestEqual(TEXT("Z4 needs the case"), FormatZoneProgressText(Undercroft, Progress, false),
		FString(TEXT("Locked: 0/120 rows, need case Z1-1L-B01")));
	Progress.ValidRows = 120;
	Progress.CompleteBookcases.Add(FName(TEXT("Z1-1L-B01")));
	TestTrue(TEXT("Z4 opens when both parts pass"), EvaluateGateCondition(Undercroft, Progress));

	Progress = FZoneProgress();
	Progress.ValidRows = 135;
	const TSharedPtr<FJsonObject> Tower = ZoneTestAnd(ZoneTestAbility(TEXT("high_jump")), ZoneTestRows(135));
	TestEqual(TEXT("Z5 needs high jump"), FormatZoneProgressText(Tower, Progress, false),
		FString(TEXT("Locked: 135/135 rows, need high jump")));
	Progress.OwnedAbilities.Add(FName(TEXT("high_jump")));
	TestTrue(TEXT("Z5 opens with high jump"), EvaluateGateCondition(Tower, Progress));

	Progress = FZoneProgress();
	const TSharedPtr<FJsonObject> Annex = ZoneTestAnd(ZoneTestAbility(TEXT("sprint")), ZoneTestRows(100));
	TestEqual(TEXT("Z9 needs sprint"), FormatZoneProgressText(Annex, Progress, false),
		FString(TEXT("Locked: 0/100 rows, need sprint")));

	Progress.ValidRows = 250;
	const TSharedPtr<FJsonObject> Archive = ZoneTestAnd(ZoneTestRows(250), ZoneTestKeystones(10));
	TestEqual(TEXT("Z10 needs keystones"), FormatZoneProgressText(Archive, Progress, false),
		FString(TEXT("Locked: 250/250 rows, need 10 keystone cases")));
	Progress.CompleteKeystoneBookcases = 10;
	TestTrue(TEXT("Z10 opens at 10 keystones"), EvaluateGateCondition(Archive, Progress));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightZoneOpenStaysOpenTest,
	"Shelfwright.Zones.OpenStaysOpen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightZoneOpenStaysOpenTest::RunTest(const FString& Parameters)
{
	FZoneGateTracker Tracker;
	Tracker.SetCondition(FName(TEXT("Z1")), nullptr);
	Tracker.SetCondition(FName(TEXT("Z3")), ZoneTestRows(20));
	Tracker.Evaluate();

	TestTrue(TEXT("Z1 starts open"), Tracker.IsZoneOpen(FName(TEXT("Z1"))));
	TestFalse(TEXT("Z3 starts closed"), Tracker.IsZoneOpen(FName(TEXT("Z3"))));
	TestEqual(TEXT("locked readout"), Tracker.GetProgressText(FName(TEXT("Z3"))), FString(TEXT("Locked: 0/20 rows")));

	Tracker.SetValidRowCountForTest(20);
	TestTrue(TEXT("Z3 opens at 20 valid rows"), Tracker.IsZoneOpen(FName(TEXT("Z3"))));
	TestEqual(TEXT("open readout"), Tracker.GetProgressText(FName(TEXT("Z3"))), FString(TEXT("Open")));

	TArray<FName> Saved;
	Tracker.CaptureZones(Saved);
	TestTrue(TEXT("capture contains Z3"), Saved.Contains(FName(TEXT("Z3"))));

	Tracker.ResetOpenZonesForTest();
	TestFalse(TEXT("reset closes Z3 without re-evaluating the counter"), Tracker.IsZoneOpen(FName(TEXT("Z3"))));
	TestTrue(TEXT("reset keeps Z1"), Tracker.IsZoneOpen(FName(TEXT("Z1"))));

	Tracker.ApplyZones(Saved);
	TestTrue(TEXT("apply restores Z3"), Tracker.IsZoneOpen(FName(TEXT("Z3"))));

	Tracker.SetValidRowCountForTest(0);
	TestTrue(TEXT("Z3 stays open after the counter drops"), Tracker.IsZoneOpen(FName(TEXT("Z3"))));
	TestEqual(TEXT("stays Open"), Tracker.GetProgressText(FName(TEXT("Z3"))), FString(TEXT("Open")));
	TestEqual(TEXT("counter really dropped"), Tracker.GetProgress().ValidRows, 0);
	return true;
}
