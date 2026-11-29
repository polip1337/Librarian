#include "Core/BookId.h"
#include "Core/RowValidation.h"
#include "Data/BookCatalogSubsystem.h"
#include "HAL/FileManager.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

using ShelfwrightRules::FSeriesSpec;

namespace
{
	const FName S001(TEXT("S001"));
	const FName S002(TEXT("S002"));
	const FName S003(TEXT("S003"));

	/** The books of a row in the correct order, for the given expected series. */
	TArray<FBookId> CorrectBooks(const TArray<FSeriesSpec>& Expected)
	{
		TArray<FBookId> Books;
		for (const FSeriesSpec& Spec : Expected)
		{
			for (int32 Volume = 1; Volume <= Spec.Volumes; ++Volume)
			{
				Books.Add(FBookId(Spec.Id, Volume));
			}
		}
		return Books;
	}

	TArray<TOptional<FBookId>> AsSlots(const TArray<FBookId>& Books)
	{
		TArray<TOptional<FBookId>> Slots;
		for (const FBookId& Book : Books)
		{
			Slots.Emplace(Book);
		}
		return Slots;
	}

	void Shuffle(TArray<FBookId>& Books, FRandomStream& Stream)
	{
		for (int32 i = Books.Num() - 1; i > 0; --i)
		{
			Books.Swap(i, Stream.RandRange(0, i));
		}
	}

	const TArray<FSeriesSpec> SingleSeries = { FSeriesSpec(S001, 10) };
	const TArray<FSeriesSpec> TwoSeries = { FSeriesSpec(S001, 4), FSeriesSpec(S002, 3) };
}

#define ShelfwrightRowTestFlags (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowOrderedTest, "Shelfwright.RowValidation.Ordered", ShelfwrightRowTestFlags)
bool FShelfwrightRowOrderedTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("S001 volumes 1..10 in order are valid"), ShelfwrightRules::IsRowValid(AsSlots(CorrectBooks(SingleSeries)), SingleSeries));
	TestTrue(TEXT("two series in order are valid"), ShelfwrightRules::IsRowValid(AsSlots(CorrectBooks(TwoSeries)), TwoSeries));
	TestFalse(TEXT("no expected series is never valid"), ShelfwrightRules::IsRowValid(TArray<TOptional<FBookId>>(), TArray<FSeriesSpec>()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowReverseFilledTest, "Shelfwright.RowValidation.ReverseFilled", ShelfwrightRowTestFlags)
bool FShelfwrightRowReverseFilledTest::RunTest(const FString& Parameters)
{
	const TArray<FBookId> Correct = CorrectBooks(SingleSeries);
	TArray<TOptional<FBookId>> Slots;
	Slots.SetNum(Correct.Num());

	// Fill slot 9 first, then 8, and so on. Validation reads only the final slot order.
	for (int32 Slot = Correct.Num() - 1; Slot >= 0; --Slot)
	{
		TestFalse(FString::Printf(TEXT("row with slot %d still empty is invalid"), Slot), ShelfwrightRules::IsRowValid(Slots, SingleSeries));
		Slots[Slot] = Correct[Slot];
	}
	TestTrue(TEXT("row filled in reverse with the correct final arrangement is valid"), ShelfwrightRules::IsRowValid(Slots, SingleSeries));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowSwappedTest, "Shelfwright.RowValidation.SwappedVolumes", ShelfwrightRowTestFlags)
bool FShelfwrightRowSwappedTest::RunTest(const FString& Parameters)
{
	TArray<FBookId> Books = CorrectBooks(SingleSeries);
	Books.Swap(2, 3); // volumes 3 and 4
	TestFalse(TEXT("volumes 3 and 4 swapped are invalid"), ShelfwrightRules::IsRowValid(AsSlots(Books), SingleSeries));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowSplitSeriesTest, "Shelfwright.RowValidation.SplitSeries", ShelfwrightRowTestFlags)
bool FShelfwrightRowSplitSeriesTest::RunTest(const FString& Parameters)
{
	TArray<FBookId> SecondFirst;
	for (int32 Volume = 1; Volume <= 3; ++Volume)
	{
		SecondFirst.Add(FBookId(S002, Volume));
	}
	for (int32 Volume = 1; Volume <= 4; ++Volume)
	{
		SecondFirst.Add(FBookId(S001, Volume));
	}
	TestFalse(TEXT("S002 before S001 is invalid for expected [S001, S002]"), ShelfwrightRules::IsRowValid(AsSlots(SecondFirst), TwoSeries));
	TestTrue(TEXT("S001 then S002 is valid"), ShelfwrightRules::IsRowValid(AsSlots(CorrectBooks(TwoSeries)), TwoSeries));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowWrongSectionTest, "Shelfwright.RowValidation.WrongSection", ShelfwrightRowTestFlags)
bool FShelfwrightRowWrongSectionTest::RunTest(const FString& Parameters)
{
	TArray<FBookId> Books = CorrectBooks(SingleSeries);
	Books[5] = FBookId(S003, 6); // a book of a series this row does not expect
	TestFalse(TEXT("one foreign book makes the row invalid"), ShelfwrightRules::IsRowValid(AsSlots(Books), SingleSeries));

	TArray<FBookId> AllForeign;
	for (int32 Volume = 1; Volume <= 10; ++Volume)
	{
		AllForeign.Add(FBookId(S002, Volume));
	}
	TestFalse(TEXT("a complete run of another series is invalid"), ShelfwrightRules::IsRowValid(AsSlots(AllForeign), SingleSeries));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowIncompleteTest, "Shelfwright.RowValidation.IncompleteRow", ShelfwrightRowTestFlags)
bool FShelfwrightRowIncompleteTest::RunTest(const FString& Parameters)
{
	TArray<TOptional<FBookId>> Slots = AsSlots(CorrectBooks(SingleSeries));
	Slots[4].Reset();
	TestFalse(TEXT("one empty slot is invalid"), ShelfwrightRules::IsRowValid(Slots, SingleSeries));

	TArray<TOptional<FBookId>> Short = AsSlots(CorrectBooks(SingleSeries));
	Short.Pop();
	TestFalse(TEXT("a row with too few slots is invalid"), ShelfwrightRules::IsRowValid(Short, SingleSeries));

	TArray<TOptional<FBookId>> Long = AsSlots(CorrectBooks(SingleSeries));
	Long.Emplace(FBookId(S001, 11));
	TestFalse(TEXT("a row with too many slots is invalid"), ShelfwrightRules::IsRowValid(Long, SingleSeries));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightRowRandomTest, "Shelfwright.RowValidation.RandomPermutations", ShelfwrightRowTestFlags)
bool FShelfwrightRowRandomTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(12345);
	int32 IdentityHits = 0;

	for (const TArray<FSeriesSpec>* Spec : { &SingleSeries, &TwoSeries })
	{
		const TArray<FBookId> Identity = CorrectBooks(*Spec);
		for (int32 Round = 0; Round < 500; ++Round)
		{
			TArray<FBookId> Books = Identity;
			Shuffle(Books, Stream);
			const bool bIsIdentity = (Books == Identity);
			IdentityHits += bIsIdentity ? 1 : 0;
			if (ShelfwrightRules::IsRowValid(AsSlots(Books), *Spec) != bIsIdentity)
			{
				AddError(FString::Printf(TEXT("round %d (%d slots): valid=%d but identity=%d"), Round, Books.Num(),
					ShelfwrightRules::IsRowValid(AsSlots(Books), *Spec) ? 1 : 0, bIsIdentity ? 1 : 0));
				return false;
			}
		}
		TestTrue(TEXT("the identity arrangement is valid"), ShelfwrightRules::IsRowValid(AsSlots(Identity), *Spec));
	}
	AddInfo(FString::Printf(TEXT("identity shuffles seen: %d of 1000"), IdentityHits));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightExpectedSlotTest, "Shelfwright.RowValidation.ExpectedSlotIndex", ShelfwrightRowTestFlags)
bool FShelfwrightExpectedSlotTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("S001 volume 1 goes to slot 0"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S001, 1), SingleSeries), 0);
	TestEqual(TEXT("S001 volume 10 goes to slot 9"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S001, 10), SingleSeries), 9);
	TestEqual(TEXT("S001 volume 11 is out of range"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S001, 11), SingleSeries), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("S001 volume 0 is out of range"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S001, 0), SingleSeries), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("an unexpected series has no slot"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S003, 1), SingleSeries), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("second series starts after the first"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S002, 1), TwoSeries), 4);
	TestEqual(TEXT("second series last volume"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S002, 3), TwoSeries), 6);
	TestEqual(TEXT("second series volume 4 is out of range"), ShelfwrightRules::ExpectedSlotIndex(FBookId(S002, 4), TwoSeries), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("BookId ToString"), FBookId(S001, 3).ToString(), FString(TEXT("S001-V03")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShelfwrightCatalogLoadTest, "Shelfwright.Catalog.LoadsData", ShelfwrightRowTestFlags)
bool FShelfwrightCatalogLoadTest::RunTest(const FString& Parameters)
{
	const FString DataDir = UBookCatalogSubsystem::GetDefaultDataDirectory();
	if (!IFileManager::Get().DirectoryExists(*DataDir))
	{
		AddWarning(FString::Printf(TEXT("Data directory %s is missing; catalog test skipped"), *DataDir));
		return true;
	}

	FShelfwrightCatalogData Data;
	TestTrue(TEXT("all three data files load"), UBookCatalogSubsystem::LoadFromDirectory(DataDir, Data));
	TestEqual(TEXT("series count"), Data.Series.Num(), 400);
	TestEqual(TEXT("book count"), Data.Books.Num(), 3072);
	TestEqual(TEXT("row count"), Data.Rows.Num(), 400);

	const FShelfwrightRowRecord* Starter = Data.Rows.FindByPredicate([](const FShelfwrightRowRecord& Row) { return Row.Id == FName(TEXT("Z1-1A-B01-R1")); });
	if (TestNotNull(TEXT("starter row exists"), Starter))
	{
		TestEqual(TEXT("starter capacity"), Starter->Capacity, 10);
		TestEqual(TEXT("starter expects one series"), Starter->ExpectedSeries.Num(), 1);
		TestTrue(TEXT("starter expects S001"), Starter->ExpectedSeries.Contains(S001));
	}
	const FShelfwrightSeriesRecord* Series = Data.Series.FindByPredicate([](const FShelfwrightSeriesRecord& Record) { return Record.Id == FName(TEXT("S001")); });
	if (TestNotNull(TEXT("S001 exists"), Series))
	{
		TestEqual(TEXT("S001 title"), Series->Title, FString(TEXT("Whiskers at the Reading Desk")));
		TestEqual(TEXT("S001 volumes"), Series->Volumes, 10);
	}
	return true;
}
