#include "Misc/AutomationTest.h"

#include "Books/Book.h"
#include "Core/BookLook.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightSaveRoundTripTest,
	"Shelfwright.Save.RoundTripMemory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightSaveRoundTripTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(777);
	const EBookState States[] = { EBookState::Loose, EBookState::Held, EBookState::Shelved };

	for (int32 Trial = 0; Trial < 20; ++Trial)
	{
		UShelfwrightSaveGame* Original = NewObject<UShelfwrightSaveGame>(GetTransientPackage());
		Original->Version = 1;
		for (int32 i = 0; i < 300; ++i)
		{
			FBookSave& Entry = Original->Books.AddDefaulted_GetRef();
			Entry.Id = FBookId(FName(*FString::Printf(TEXT("S%03d"), Stream.RandRange(1, 307))), Stream.RandRange(1, 12));
			const EBookState State = States[Stream.RandRange(0, 2)];
			Entry.State = static_cast<uint8>(State);
			Entry.Transform = FTransform(
				FRotator(Stream.FRandRange(-180.f, 180.f), Stream.FRandRange(-180.f, 180.f), Stream.FRandRange(-180.f, 180.f)),
				FVector(Stream.FRandRange(-6000.f, 6000.f), Stream.FRandRange(-6000.f, 6000.f), Stream.FRandRange(0.f, 300.f)));
			if (State == EBookState::Shelved)
			{
				Entry.RowId = FName(*FString::Printf(TEXT("Z%d-%dA-B%02d-R%d"), Stream.RandRange(1, 4), Stream.RandRange(1, 9), Stream.RandRange(1, 12), Stream.RandRange(1, 5)));
				Entry.Slot = Stream.RandRange(0, 9);
			}
			else if (State == EBookState::Held)
			{
				Original->HeldOrder.Add(Entry.Id);
			}
		}

		TArray<uint8> Bytes;
		if (!TestTrue(FString::Printf(TEXT("trial %d: SaveGameToMemory"), Trial), UGameplayStatics::SaveGameToMemory(Original, Bytes)))
		{
			return false;
		}
		const UShelfwrightSaveGame* Loaded = Cast<UShelfwrightSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
		if (!TestNotNull(FString::Printf(TEXT("trial %d: LoadGameFromMemory"), Trial), Loaded))
		{
			return false;
		}

		TestEqual(FString::Printf(TEXT("trial %d: version"), Trial), Loaded->Version, Original->Version);
		if (!TestEqual(FString::Printf(TEXT("trial %d: record count"), Trial), Loaded->Books.Num(), Original->Books.Num()))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("trial %d: held order"), Trial), Loaded->HeldOrder == Original->HeldOrder);

		int32 Mismatches = 0;
		for (int32 i = 0; i < Original->Books.Num(); ++i)
		{
			const FBookSave& A = Original->Books[i];
			const FBookSave& B = Loaded->Books[i];
			const bool bSame = A.Id == B.Id
				&& A.State == B.State
				&& A.RowId == B.RowId
				&& A.Slot == B.Slot
				&& A.Transform.GetLocation().Equals(B.Transform.GetLocation(), 0.01)
				&& A.Transform.GetRotation().Equals(B.Transform.GetRotation(), 0.0001)
				&& A.Transform.GetScale3D().Equals(B.Transform.GetScale3D(), 0.0001);
			Mismatches += bSame ? 0 : 1;
		}
		TestEqual(FString::Printf(TEXT("trial %d: mismatching records"), Trial), Mismatches, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightLookDeterministicTest,
	"Shelfwright.Look.Deterministic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightLookDeterministicTest::RunTest(const FString& Parameters)
{
	const FLinearColor Base(0.50f, 0.40f, 0.20f, 1.f);
	const float Limit = 1.f + ShelfwrightLook::JitterFraction + 1.e-4f;
	const float LowLimit = 1.f - ShelfwrightLook::JitterFraction - 1.e-4f;

	TSet<uint32> DistinctColours;
	TSet<uint32> DistinctHeights;
	int32 OutOfRange = 0;
	int32 NotRepeatable = 0;
	int32 Count = 0;
	for (int32 Series = 1; Series <= 40; ++Series)
	{
		for (int32 Volume = 1; Volume <= 10; ++Volume)
		{
			const FBookId Id(FName(*FString::Printf(TEXT("S%03d"), Series)), Volume);
			const FLinearColor Colour = ShelfwrightLook::JitteredColor(Id, Base);
			const float Height = ShelfwrightLook::HeightScale(Id);

			const FLinearColor ColourAgain = ShelfwrightLook::JitteredColor(Id, Base);
			NotRepeatable += (Colour == ColourAgain && Height == ShelfwrightLook::HeightScale(Id)) ? 0 : 1;

			const float Factor = Colour.R / Base.R;
			const bool bUniform = FMath::IsNearlyEqual(Colour.G / Base.G, Factor, 1.e-4f) && FMath::IsNearlyEqual(Colour.B / Base.B, Factor, 1.e-4f);
			OutOfRange += (bUniform && Factor >= LowLimit && Factor <= Limit && Colour.A == Base.A && Height >= LowLimit && Height <= Limit) ? 0 : 1;

			DistinctColours.Add(GetTypeHash(Colour.R));
			DistinctHeights.Add(GetTypeHash(Height));
			++Count;
		}
	}
	TestEqual(TEXT("same id gives the same colour and height"), NotRepeatable, 0);
	TestEqual(TEXT("brightness and height stay within +-8 percent"), OutOfRange, 0);
	TestTrue(TEXT("different ids do not all give one colour"), DistinctColours.Num() > Count / 4);
	TestTrue(TEXT("different ids do not all give one height"), DistinctHeights.Num() > Count / 4);

	// Colour and height are not the same number (independent hash bits).
	const FBookId A(FName(TEXT("S001")), 1);
	const FBookId B(FName(TEXT("S001")), 2);
	TestTrue(TEXT("volumes of a series differ"), ShelfwrightLook::StableHash(A) != ShelfwrightLook::StableHash(B));
	return true;
}
