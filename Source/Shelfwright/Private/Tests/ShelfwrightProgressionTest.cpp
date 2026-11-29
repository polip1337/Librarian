#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Progression/ProgressionRules.h"

namespace
{
	FSpellSubject ProgBook(const TCHAR* Series, int32 Volume, EBookState State, const FVector& At)
	{
		FSpellSubject Book;
		Book.Id = FBookId(FName(Series), Volume);
		Book.State = State;
		Book.Location = At;
		return Book;
	}

	bool LoadTestRules(FProgressionRules& Rules, FString& Error)
	{
		return Rules.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), Error);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightProgressionRewardsTest,
	"Shelfwright.Progression.Rewards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightProgressionRewardsTest::RunTest(const FString& Parameters)
{
	FProgressionRules Rules;
	FString Error;
	if (!TestTrue(TEXT("load"), LoadTestRules(Rules, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("26 keystones"), Rules.RewardCount(), 26);
	TestEqual(TEXT("5 spells"), Rules.SpellCount(), 5);
	TestEqual(TEXT("sort bookcase"), Rules.RewardIdForBookcase(FName(TEXT("Z1-1A-B01"))), FName(TEXT("K01")));
	TestEqual(TEXT("auto bookcase"), Rules.RewardIdForBookcase(FName(TEXT("Z6-2C-B01"))), FName(TEXT("K14")));

	TestTrue(TEXT("high jump once"), Rules.NotifyBookcaseComplete(FName(TEXT("Z1-1L-B01"))));
	TestTrue(TEXT("owns high jump"), Rules.HasAbility(FName(TEXT("high_jump"))));
	TestFalse(TEXT("second chest does nothing"), Rules.NotifyBookcaseComplete(FName(TEXT("Z1-1L-B01"))));
	TestEqual(TEXT("still one grant"), Rules.GrantCount(), 1);

	TestTrue(TEXT("rank 2 seals"), Rules.NotifyBookcaseComplete(FName(TEXT("Z7-2G-B01"))));
	TestEqual(TEXT("sort still locked"), Rules.SpellLevel(FName(TEXT("sort"))), 0);
	TestTrue(TEXT("sealed"), Rules.IsRewardSealed(FName(TEXT("K15"))));
	TestTrue(TEXT("unlock sort"), Rules.NotifyBookcaseComplete(FName(TEXT("Z1-1A-B01"))));
	TestEqual(TEXT("sort reaches 2"), Rules.SpellLevel(FName(TEXT("sort"))), 2);
	TestTrue(TEXT("sealed reward granted"), Rules.IsRewardGranted(FName(TEXT("K15"))));
	TestFalse(TEXT("not sealed anymore"), Rules.IsRewardSealed(FName(TEXT("K15"))));

	const int32 Grants = Rules.GrantCount();
	Rules.DeveloperGrantAbility(FName(TEXT("sprint")));
	TestTrue(TEXT("developer sprint"), Rules.HasAbility(FName(TEXT("sprint"))));
	TestEqual(TEXT("developer grant is not a keystone"), Rules.GrantCount(), Grants);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightProgressionSpellsTest,
	"Shelfwright.Progression.Spells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightProgressionSpellsTest::RunTest(const FString& Parameters)
{
	FProgressionRules Rules;
	FString Error;
	if (!TestTrue(TEXT("load"), LoadTestRules(Rules, Error)))
	{
		return false;
	}
	Rules.NotifyBookcaseComplete(FName(TEXT("Z1-1A-B01")));
	Rules.NotifyBookcaseComplete(FName(TEXT("Z1-1K-B01")));
	Rules.NotifyBookcaseComplete(FName(TEXT("Z3-1I-B01")));
	Rules.NotifyBookcaseComplete(FName(TEXT("Z2-1M-B01")));
	Rules.NotifyBookcaseComplete(FName(TEXT("Z6-2C-B01")));

	TArray<FSpellSubject> SortBooks;
	SortBooks.Add(ProgBook(TEXT("S2"), 2, EBookState::Loose, FVector::ZeroVector));
	SortBooks.Add(ProgBook(TEXT("S2"), 1, EBookState::Loose, FVector::ZeroVector));
	SortBooks.Add(ProgBook(TEXT("S1"), 1, EBookState::Shelved, FVector(9.f, 0.f, 0.f)));
	TArray<FSpellShelf> NoShelves;
	FSpellCastResult Result;
	TestTrue(TEXT("sort casts"), Rules.Cast(FName(TEXT("sort")), SortBooks, NoShelves, NAME_None, FVector::ZeroVector, FVector::ZeroVector, Result));
	TestEqual(TEXT("sort first"), SortBooks[0].Id.Volume, 1);
	TestEqual(TEXT("sort second"), SortBooks[1].Id.Volume, 2);
	TestEqual(TEXT("shelved stayed"), SortBooks[2].State, EBookState::Shelved);
	Result = FSpellCastResult();
	TestFalse(TEXT("sort on cooldown"), Rules.Cast(FName(TEXT("sort")), SortBooks, NoShelves, NAME_None, FVector::ZeroVector, FVector::ZeroVector, Result));
	TestEqual(TEXT("cooldown reason"), Result.Reason, FString(TEXT("cooldown")));
	Rules.Tick(5.f);
	Result = FSpellCastResult();
	TestTrue(TEXT("sort ready again"), Rules.Cast(FName(TEXT("sort")), SortBooks, NoShelves, NAME_None, FVector::ZeroVector, FVector::ZeroVector, Result));

	TArray<FSpellSubject> AssembleBooks;
	const FVector ShelvedAt(40.f, 0.f, 0.f);
	AssembleBooks.Add(ProgBook(TEXT("S9"), 1, EBookState::Shelved, ShelvedAt));
	AssembleBooks.Add(ProgBook(TEXT("S9"), 2, EBookState::Loose, FVector(10.f, 0.f, 0.f)));
	const FVector Dest(500.f, 0.f, 0.f);
	Result = FSpellCastResult();
	TestTrue(TEXT("assemble casts"), Rules.Cast(FName(TEXT("assemble")), AssembleBooks, NoShelves, FName(TEXT("S9")), FVector::ZeroVector, Dest, Result));
	TestEqual(TEXT("assemble skipped the shelf"), Result.SkippedShelved, 1);
	TestTrue(TEXT("shelved book did not move"), AssembleBooks[0].Location.Equals(ShelvedAt, 0.1f));
	TestEqual(TEXT("shelved state"), AssembleBooks[0].State, EBookState::Shelved);
	TestTrue(TEXT("loose book moved"), AssembleBooks[1].Location.Equals(Dest, 0.1f));
	TestTrue(TEXT("major magic"), Rules.UsedMajorMagic());

	TArray<FSpellSubject> InsightBooks;
	InsightBooks.Add(ProgBook(TEXT("S3"), 1, EBookState::Loose, FVector(100.f, 0.f, 0.f)));
	InsightBooks.Add(ProgBook(TEXT("S3"), 2, EBookState::Shelved, FVector(100.f, 0.f, 0.f)));
	InsightBooks.Add(ProgBook(TEXT("S4"), 1, EBookState::Loose, FVector(100.f, 0.f, 0.f)));
	InsightBooks.Add(ProgBook(TEXT("S3"), 3, EBookState::Loose, FVector(5000.f, 0.f, 0.f)));
	Result = FSpellCastResult();
	TestTrue(TEXT("insight casts"), Rules.Cast(FName(TEXT("insight")), InsightBooks, NoShelves, FName(TEXT("S3")), FVector::ZeroVector, FVector::ZeroVector, Result));
	TestTrue(TEXT("near loose highlighted"), InsightBooks[0].bHighlighted);
	TestFalse(TEXT("shelved not highlighted"), InsightBooks[1].bHighlighted);
	TestFalse(TEXT("other series not highlighted"), InsightBooks[2].bHighlighted);
	TestFalse(TEXT("outside radius not highlighted"), InsightBooks[3].bHighlighted);

	TArray<FSpellShelf> Shelves;
	FSpellShelf& Shelf = Shelves.AddDefaulted_GetRef();
	Shelf.Id = FName(TEXT("Z1-1A-B01-R1"));
	Shelf.Expected.Add(ShelfwrightRules::FSeriesSpec(FName(TEXT("S7")), 2));
	Shelf.Slots.SetNum(2);
	TArray<FSpellSubject> RowBooks;
	RowBooks.Add(ProgBook(TEXT("S7"), 2, EBookState::Loose, FVector::ZeroVector));
	RowBooks.Add(ProgBook(TEXT("S7"), 1, EBookState::Loose, FVector::ZeroVector));
	RowBooks.Add(ProgBook(TEXT("S7"), 3, EBookState::Shelved, FVector(3.f, 0.f, 0.f)));
	Result = FSpellCastResult();
	TestTrue(TEXT("auto casts"), Rules.Cast(FName(TEXT("auto_shelving")), RowBooks, Shelves, NAME_None, FVector::ZeroVector, FVector::ZeroVector, Result));
	TestTrue(TEXT("auto row valid"), Result.bRowValid);
	TestEqual(TEXT("shelved extra stayed"), RowBooks[2].State, EBookState::Shelved);

	FSpellShelf Guide;
	Guide.Id = FName(TEXT("Z2-1M-B01-R1"));
	Guide.Expected.Add(ShelfwrightRules::FSeriesSpec(FName(TEXT("S9")), 2));
	TArray<FSpellShelf> GuideShelves;
	GuideShelves.Add(Guide);
	Rules.Tick(20.f);
	Result = FSpellCastResult();
	TestTrue(TEXT("guide casts"), Rules.Cast(FName(TEXT("shelf_guide")), RowBooks, GuideShelves, FName(TEXT("S9")), FVector::ZeroVector, FVector::ZeroVector, Result));
	TestEqual(TEXT("guide row"), Result.GuideRow, FName(TEXT("Z2-1M-B01-R1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightProgressionVariantsTest,
	"Shelfwright.Progression.Variants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightProgressionVariantsTest::RunTest(const FString& Parameters)
{
	FProgressionRules Expanded;
	FString Error;
	if (!TestTrue(TEXT("load expanded"), LoadTestRules(Expanded, Error)))
	{
		return false;
	}
	TestFalse(TEXT("expanded ignores hidden keys"), Expanded.CollectKey(FName(TEXT("key_sprint"))));
	TestFalse(TEXT("expanded has no sprint"), Expanded.HasAbility(FName(TEXT("sprint"))));
	TestFalse(TEXT("expanded cannot buy ranks"), Expanded.TryBuySpellLevel(FName(TEXT("sort"))));
	Expanded.NotifyBookcaseComplete(FName(TEXT("Z3-1H-B01")));
	Expanded.RegisterWaystone(FName(TEXT("Z1")));
	Expanded.RegisterWaystone(FName(TEXT("Z3")));
	TestTrue(TEXT("waystone travel"), Expanded.CanTravel(FName(TEXT("Z1")), FName(TEXT("Z3"))));
	TestFalse(TEXT("waystone without the far pad"), Expanded.CanTravel(FName(TEXT("Z1")), FName(TEXT("Z9"))));
	Expanded.NotifyBookcaseComplete(FName(TEXT("Z6-2D-B01")));
	TArray<FSpellSubject> TrolleyBooks;
	TrolleyBooks.Add(ProgBook(TEXT("S1"), 1, EBookState::Loose, FVector::ZeroVector));
	TestTrue(TEXT("trolley takes a loose book"), Expanded.LoadTrolley(TrolleyBooks, FBookId(FName(TEXT("S1")), 1)));
	TestEqual(TEXT("trolley staged"), TrolleyBooks[0].State, EBookState::Staged);
	TestEqual(TEXT("carry is the base"), Expanded.CarryCapacity(), 3);
	Expanded.NotifyBookcaseComplete(FName(TEXT("Z2-1G-B01")));
	Expanded.NotifyBookcaseComplete(FName(TEXT("Z5-1B-B01")));
	TestEqual(TEXT("carry 3+3+2"), Expanded.CarryCapacity(), 8);

	TArray<FSpellSubject> RecallBooks;
	RecallBooks.Add(ProgBook(TEXT("S1"), 1, EBookState::Shelved, FVector(80.f, 0.f, 0.f)));
	for (int32 Volume = 1; Volume <= 3; ++Volume)
	{
		RecallBooks.Add(ProgBook(TEXT("S2"), Volume, EBookState::Loose, FVector(1000.f, 0.f, 0.f)));
	}
	const FVector Pile(1.f, 2.f, 3.f);
	TestEqual(TEXT("recall moves loose only"), Expanded.Recall(RecallBooks, Pile), 3);
	TestTrue(TEXT("shelved not recalled"), RecallBooks[0].Location.Equals(FVector(80.f, 0.f, 0.f), 0.1f));

	TestEqual(TEXT("catalogue off"), Expanded.CatalogueHint(TEXT("Hexes"), TEXT("Z4-1C-B01")), FString());
	Expanded.SetCatalogueLevel(1);
	TestEqual(TEXT("catalogue section"), Expanded.CatalogueHint(TEXT("Hexes"), TEXT("Z4-1C-B01")), FString(TEXT("Hexes")));
	Expanded.SetCatalogueLevel(2);
	TestEqual(TEXT("catalogue bookcase"), Expanded.CatalogueHint(TEXT("Hexes"), TEXT("Z4-1C-B01")), FString(TEXT("Hexes Z4-1C-B01")));

	FProgressionRules Classic;
	if (!TestTrue(TEXT("load classic"), LoadTestRules(Classic, Error)))
	{
		return false;
	}
	Classic.SetClassic(true);
	TestTrue(TEXT("classic key"), Classic.CollectKey(FName(TEXT("key_sprint"))));
	TestTrue(TEXT("classic sprint"), Classic.HasAbility(FName(TEXT("sprint"))));
	TestFalse(TEXT("key once"), Classic.CollectKey(FName(TEXT("key_sprint"))));
	Classic.NotifyRowFirstValid(FName(TEXT("R1")));
	Classic.NotifyRowFirstValid(FName(TEXT("R1")));
	TestEqual(TEXT("one point for one row"), Classic.SkillPoints(), 1);
	Classic.NotifyValidRowCount(2);
	TestFalse(TEXT("sort locked at 2 rows"), Classic.TryBuySpellLevel(FName(TEXT("sort"))));
	Classic.NotifyValidRowCount(3);
	for (int32 Row = 0; Row < 2; ++Row)
	{
		Classic.NotifyRowFirstValid(*FString::Printf(TEXT("R%d"), Row + 2));
	}
	TestTrue(TEXT("buy sort 1"), Classic.TryBuySpellLevel(FName(TEXT("sort"))));
	TestEqual(TEXT("sort level 1"), Classic.SpellLevel(FName(TEXT("sort"))), 1);
	TestEqual(TEXT("point spent"), Classic.SkillPoints(), 2);

	TArray<FName> Abilities, SpellIds, Granted, Sealed, PointRows, Waystones, Keys, Trolley;
	TArray<int32> SpellLevels;
	int32 Points = 0, Catalogue = 0, Valid = 0;
	bool bClassic = false, bMajor = false;
	Classic.Capture(Abilities, SpellIds, SpellLevels, Granted, Sealed, PointRows, Waystones, Keys, Trolley, Points, Catalogue, Valid, bClassic, bMajor);
	FProgressionRules Restored;
	TestTrue(TEXT("restore load"), LoadTestRules(Restored, Error));
	Restored.Apply(Abilities, SpellIds, SpellLevels, Granted, Sealed, PointRows, Waystones, Keys, Trolley, Points, Catalogue, Valid, bClassic, bMajor);
	TestTrue(TEXT("restored classic"), Restored.IsClassic());
	TestTrue(TEXT("restored sprint"), Restored.HasAbility(FName(TEXT("sprint"))));
	TestEqual(TEXT("restored sort"), Restored.SpellLevel(FName(TEXT("sort"))), 1);
	TestEqual(TEXT("restored points"), Restored.SkillPoints(), 2);
	return true;
}
