#include "Misc/AutomationTest.h"

#include "Books/Book.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Flow/FlowRules.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightSaveMigrationTest,
	"Shelfwright.Save.MigrateV1",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightSaveMigrationTest::RunTest(const FString& Parameters)
{
	UShelfwrightSaveGame* Save = NewObject<UShelfwrightSaveGame>(GetTransientPackage());
	Save->Version = 1;
	Save->Books.AddDefaulted();
	Save->Books[0].Id = FBookId(FName(TEXT("S001")), 1);
	Save->Books[0].State = static_cast<uint8>(EBookState::Loose);
	TArray<uint8> Bytes;
	TestTrue(TEXT("write v1"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
	UShelfwrightSaveGame* Loaded = Cast<UShelfwrightSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	TestNotNull(TEXT("read v1"), Loaded);
	if (!Loaded)
	{
		return false;
	}
	TestEqual(TEXT("still version 1 before migration"), Loaded->Version, 1);
	TestTrue(TEXT("migrate"), ShelfFlow::MigrateSave(Loaded));
	TestEqual(TEXT("now version 5"), Loaded->Version, 5);
	TestEqual(TEXT("came from 1"), Loaded->MigratedFrom, 1);
	TestTrue(TEXT("legacy slot is locked"), Loaded->bVariantLocked);
	TestEqual(TEXT("legacy variant"), Loaded->VariantId, FName(TEXT("Expanded")));
	TestEqual(TEXT("book kept"), Loaded->Books.Num(), 1);
	TestEqual(TEXT("book id kept"), Loaded->Books[0].Id.Volume, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightVariantRoundTripTest,
	"Shelfwright.Save.VariantRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightVariantRoundTripTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(42);
	const bool Classics[] = {false, true};
	for (const bool bClassic : Classics)
	{
		UShelfwrightSaveGame* Save = NewObject<UShelfwrightSaveGame>(GetTransientPackage());
		Save->Version = 4;
		Save->bClassic = bClassic;
		Save->bVariantLocked = true;
		Save->VariantId = bClassic ? FName(TEXT("Classic")) : FName(TEXT("Expanded"));
		Save->Abilities.Add(FName(TEXT("sprint")));
		Save->SpellIds.Add(FName(TEXT("sort")));
		Save->SpellLevels.Add(2);
		for (int32 i = 0; i < 40; ++i)
		{
			FBookSave& Entry = Save->Books.AddDefaulted_GetRef();
			Entry.Id = FBookId(FName(*FString::Printf(TEXT("S%03d"), Stream.RandRange(1, 40))), Stream.RandRange(1, 8));
			Entry.State = static_cast<uint8>(EBookState::Loose);
			Entry.Transform = FTransform(FVector(Stream.FRandRange(-100.f, 100.f), 0.f, 10.f));
		}
		TArray<uint8> Bytes;
		TestTrue(TEXT("write"), UGameplayStatics::SaveGameToMemory(Save, Bytes));
		const UShelfwrightSaveGame* Loaded = Cast<UShelfwrightSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
		if (!TestNotNull(TEXT("read"), Loaded))
		{
			return false;
		}
		TestEqual(TEXT("classic flag"), Loaded->bClassic, bClassic);
		TestTrue(TEXT("locked"), Loaded->bVariantLocked);
		TestEqual(TEXT("variant id"), Loaded->VariantId, Save->VariantId);
		TestEqual(TEXT("books"), Loaded->Books.Num(), 40);
		TestEqual(TEXT("spell level"), Loaded->SpellLevels[0], 2);
		FVariantChoice Choice;
		Choice.bLocked = Loaded->bVariantLocked;
		Choice.bClassic = Loaded->bClassic;
		TestFalse(TEXT("cannot switch"), Choice.TryChoose(!bClassic));
		TestTrue(TEXT("same choice still ok"), Choice.TryChoose(bClassic));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightSettingsRoundTripTest,
	"Shelfwright.Settings.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightSettingsRoundTripTest::RunTest(const FString& Parameters)
{
	UShelfwrightUserSettings* Settings = NewObject<UShelfwrightUserSettings>(GetTransientPackage());
	Settings->FieldOfView = 105.f;
	Settings->RenderScale = 75.f;
	Settings->bVignette = false;
	Settings->bHeadBob = true;
	Settings->bInvertMouse = true;
	Settings->bVSync = false;
	Settings->ResolutionX = 1920;
	Settings->ResolutionY = 1080;
	Settings->bTutorialPrompts = false;
	Settings->bAutosave = false;
	Settings->VolumeMaster = 0.4f;
	Settings->VolumeMusic = 0.2f;
	Settings->VolumeEffects = 0.6f;
	Settings->VolumeAmbient = 0.1f;
	Settings->QualityPreset = 1;
	Settings->bQualityChosen = true;
	Settings->TextScale = 1.5f;
	Settings->bReducedMotion = true;
	Settings->bCameraShake = true;
	Settings->bHighContrast = true;
	Settings->bShapeMarkers = true;
	Settings->bSprintToggle = true;
	Settings->bPlacementGhost = false;
	Settings->Sanitize();
	TestEqual(TEXT("shake off when motion is reduced"), Settings->CameraShakeScale(), 0.f);
	TestFalse(TEXT("bob off when motion is reduced"), Settings->HeadBobActive());
	TArray<uint8> Bytes;
	TestTrue(TEXT("write settings"), UGameplayStatics::SaveGameToMemory(Settings, Bytes));
	const UShelfwrightUserSettings* Loaded = Cast<UShelfwrightUserSettings>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("read settings"), Loaded))
	{
		return false;
	}
	TestEqual(TEXT("fov"), Loaded->FieldOfView, 105.f);
	TestEqual(TEXT("scale"), Loaded->RenderScale, 75.f);
	TestFalse(TEXT("vignette"), Loaded->bVignette);
	TestTrue(TEXT("invert"), Loaded->bInvertMouse);
	TestFalse(TEXT("vsync"), Loaded->bVSync);
	TestEqual(TEXT("width"), Loaded->ResolutionX, 1920);
	TestEqual(TEXT("master"), Loaded->VolumeMaster, 0.4f);
	TestEqual(TEXT("music"), Loaded->VolumeMusic, 0.2f);
	TestEqual(TEXT("effects"), Loaded->VolumeEffects, 0.6f);
	TestEqual(TEXT("ambient"), Loaded->VolumeAmbient, 0.1f);
	TestEqual(TEXT("quality"), Loaded->QualityPreset, 1);
	TestEqual(TEXT("text"), Loaded->TextScale, 1.5f);
	TestTrue(TEXT("contrast"), Loaded->bHighContrast);
	TestTrue(TEXT("markers"), Loaded->bShapeMarkers);
	TestFalse(TEXT("ghost"), Loaded->bPlacementGhost);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightRebindTest,
	"Shelfwright.Input.Rebind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightRebindTest::RunTest(const FString& Parameters)
{
	TArray<FActionChord> Chords;
	ShelfFlow::DefaultChords(Chords);
	const FActionChord* Interact = ShelfFlow::FindChord(Chords, FName(TEXT("Interact")));
	TestNotNull(TEXT("interact"), Interact);
	TestEqual(TEXT("default key"), Interact->Keyboard, EKeys::E);
	TestEqual(TEXT("pad glyph"), ShelfFlow::GlyphFor(Interact->Gamepad), FString(TEXT("X")));
	TestEqual(TEXT("jump glyph"), ShelfFlow::GlyphFor(EKeys::Gamepad_FaceButton_Bottom), FString(TEXT("A")));
	TestTrue(TEXT("rebind"), ShelfFlow::RebindKeyboard(Chords, FName(TEXT("Interact")), EKeys::F));
	TestEqual(TEXT("new key"), ShelfFlow::FindChord(Chords, FName(TEXT("Interact")))->Keyboard, EKeys::F);
	TestTrue(TEXT("pad rebind"), ShelfFlow::RebindGamepad(Chords, FName(TEXT("Jump")), EKeys::Gamepad_FaceButton_Right));
	TestEqual(TEXT("jump pad"), ShelfFlow::GlyphFor(ShelfFlow::FindChord(Chords, FName(TEXT("Jump")))->Gamepad), FString(TEXT("B")));

	FAutosaveGate Gate;
	Gate.OnRowCompleted();
	TestTrue(TEXT("queued"), Gate.bQueued);
	TestEqual(TEXT("not yet"), Gate.Saves, 0);
	Gate.NextFrame();
	TestEqual(TEXT("next frame"), Gate.Saves, 1);
	TestFalse(TEXT("cleared"), Gate.bQueued);
	Gate.bEnabled = false;
	Gate.OnRowCompleted();
	TestFalse(TEXT("disabled"), Gate.bQueued);

	const FString English = ShelfFlow::CultureDir(FPaths::ProjectDir(), TEXT("en"));
	TMap<FName, FString> En;
	TMap<FName, FString> Hans;
	TestTrue(TEXT("english loads"), ShelfFlow::LoadStringTable(English, En));
	TestEqual(TEXT("title"), En.FindRef(FName(TEXT("title"))), FString(TEXT("Shelfwright")));
	TestTrue(TEXT("hans loads"), ShelfFlow::LoadStringTable(ShelfFlow::CultureDir(FPaths::ProjectDir(), TEXT("zh-Hans")), Hans));
	TMap<FName, FString> Hant;
	TestTrue(TEXT("hant loads"), ShelfFlow::LoadStringTable(ShelfFlow::CultureDir(FPaths::ProjectDir(), TEXT("zh-Hant")), Hant));
	TMap<FName, FString> Ja;
	TestTrue(TEXT("ja loads"), ShelfFlow::LoadStringTable(ShelfFlow::CultureDir(FPaths::ProjectDir(), TEXT("ja")), Ja));
	TestEqual(TEXT("same keys"), En.Num(), Hans.Num());
	TestTrue(TEXT("stub"), Hans.FindRef(FName(TEXT("new_game"))).Contains(TEXT("[zh-Hans]")));
	TestTrue(TEXT("ja stub"), Ja.FindRef(FName(TEXT("quit"))).Contains(TEXT("[ja]")));
	return true;
}
