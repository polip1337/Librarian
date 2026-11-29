#include "Flow/FlowRules.h"

#include "Core/ShelfwrightSaveGame.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void FAutosaveGate::OnRowCompleted()
{
	if (bEnabled)
	{
		bQueued = true;
	}
}

void FAutosaveGate::NextFrame()
{
	if (!bQueued)
	{
		return;
	}
	bQueued = false;
	++Saves;
}

bool FVariantChoice::TryChoose(bool bWantClassic)
{
	if (bLocked)
	{
		return bClassic == bWantClassic;
	}
	bClassic = bWantClassic;
	bLocked = true;
	return true;
}

bool ShelfFlow::MigrateSave(UShelfwrightSaveGame* Save)
{
	if (!Save || Save->Version < 1 || Save->Version > ShelfwrightSaveVersion)
	{
		return false;
	}
	const int32 From = Save->Version;
	if (From < 4)
	{
		Save->bVariantLocked = true;
		if (Save->VariantId.IsNone())
		{
			Save->VariantId = Save->bClassic ? FName(TEXT("Classic")) : FName(TEXT("Expanded"));
		}
		Save->bClassic = Save->VariantId == FName(TEXT("Classic"));
	}
	else if (Save->VariantId.IsNone())
	{
		Save->VariantId = Save->bClassic ? FName(TEXT("Classic")) : FName(TEXT("Expanded"));
	}
	Save->MigratedFrom = From;
	Save->Version = ShelfwrightSaveVersion;
	return true;
}

void ShelfFlow::DefaultChords(TArray<FActionChord>& Out)
{
	Out.Reset();
	auto Add = [&Out](const TCHAR* Name, const FKey& Key, const FKey& Pad)
	{
		FActionChord& Chord = Out.AddDefaulted_GetRef();
		Chord.Action = FName(Name);
		Chord.Keyboard = Key;
		Chord.Gamepad = Pad;
	};
	Add(TEXT("Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom);
	Add(TEXT("Sprint"), EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick);
	Add(TEXT("Interact"), EKeys::E, EKeys::Gamepad_FaceButton_Left);
	Add(TEXT("Throw"), EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger);
	Add(TEXT("RotateStack"), EKeys::Q, EKeys::Gamepad_FaceButton_Top);
	Add(TEXT("Inspect"), EKeys::I, EKeys::Gamepad_RightShoulder);
	Add(TEXT("Undo"), EKeys::Z, EKeys::Gamepad_FaceButton_Right);
	Add(TEXT("WholeRow"), EKeys::G, EKeys::Gamepad_DPad_Down);
	Add(TEXT("Pause"), EKeys::Escape, EKeys::Gamepad_Special_Right);
	Add(TEXT("Hints"), EKeys::H, EKeys::Gamepad_DPad_Up);
	Add(TEXT("Spell1"), EKeys::One, EKeys::Gamepad_DPad_Left);
	Add(TEXT("Spell2"), EKeys::Two, EKeys::Gamepad_DPad_Right);
	Add(TEXT("Spell3"), EKeys::Three, EKeys::Gamepad_LeftShoulder);
	Add(TEXT("Spell4"), EKeys::Four, EKeys::Gamepad_LeftTrigger);
	Add(TEXT("Spell5"), EKeys::Five, EKeys::Gamepad_RightThumbstick);
}

bool ShelfFlow::RebindKeyboard(TArray<FActionChord>& Chords, FName Action, const FKey& Key)
{
	for (FActionChord& Chord : Chords)
	{
		if (Chord.Action == Action)
		{
			Chord.Keyboard = Key;
			return true;
		}
	}
	return false;
}

bool ShelfFlow::RebindGamepad(TArray<FActionChord>& Chords, FName Action, const FKey& Key)
{
	for (FActionChord& Chord : Chords)
	{
		if (Chord.Action == Action)
		{
			Chord.Gamepad = Key;
			return true;
		}
	}
	return false;
}

const FActionChord* ShelfFlow::FindChord(const TArray<FActionChord>& Chords, FName Action)
{
	for (const FActionChord& Chord : Chords)
	{
		if (Chord.Action == Action)
		{
			return &Chord;
		}
	}
	return nullptr;
}

FString ShelfFlow::GlyphFor(const FKey& Key)
{
	const FString Name = Key.GetFName().ToString();
	if (Name == TEXT("Gamepad_FaceButton_Bottom")) return TEXT("A");
	if (Name == TEXT("Gamepad_FaceButton_Right")) return TEXT("B");
	if (Name == TEXT("Gamepad_FaceButton_Left")) return TEXT("X");
	if (Name == TEXT("Gamepad_FaceButton_Top")) return TEXT("Y");
	if (Name == TEXT("Gamepad_LeftShoulder")) return TEXT("LB");
	if (Name == TEXT("Gamepad_RightShoulder")) return TEXT("RB");
	if (Name == TEXT("Gamepad_LeftTrigger")) return TEXT("LT");
	if (Name == TEXT("Gamepad_RightTrigger")) return TEXT("RT");
	if (Name == TEXT("Gamepad_Special_Right")) return TEXT("Menu");
	if (Name == TEXT("Gamepad_Special_Left")) return TEXT("View");
	if (Name == TEXT("Gamepad_DPad_Up")) return TEXT("Up");
	if (Name == TEXT("Gamepad_DPad_Down")) return TEXT("Down");
	if (Name == TEXT("Gamepad_DPad_Left")) return TEXT("Left");
	if (Name == TEXT("Gamepad_DPad_Right")) return TEXT("Right");
	if (Name == TEXT("Gamepad_LeftThumbstick")) return TEXT("L3");
	if (Name == TEXT("Gamepad_RightThumbstick")) return TEXT("R3");
	if (Name == TEXT("LeftMouseButton")) return TEXT("LMB");
	if (Name == TEXT("RightMouseButton")) return TEXT("RMB");
	if (Name == TEXT("LeftShift")) return TEXT("Shift");
	if (Name == TEXT("SpaceBar")) return TEXT("Space");
	return Name;
}

bool ShelfFlow::LoadStringTable(const FString& Path, TMap<FName, FString>& Out)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		return false;
	}
	Out.Reset();
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		if (Line.IsEmpty() || Line.StartsWith(TEXT("#")))
		{
			continue;
		}
		FString Key;
		FString Value;
		if (!Line.Split(TEXT(","), &Key, &Value))
		{
			continue;
		}
		Out.Add(FName(*Key), Value);
	}
	return Out.Num() > 0;
}

FString ShelfFlow::CultureDir(const FString& ProjectDir, const FString& Culture)
{
	return FPaths::Combine(ProjectDir, TEXT("Content/Localization"), Culture, TEXT("Game.csv"));
}
