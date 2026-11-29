#include "Framework/ShelfwrightHUD.h"

#include "Books/Book.h"
#include "Data/BookCatalogSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Player/HandStackComponent.h"
#include "Progression/ProgressionSubsystem.h"
#include "Player/InteractionComponent.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Achievements/AchievementSubsystem.h"
#include "Endgame/EndgameSubsystem.h"
#include "Flow/FlowRules.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "Shelving/ShelfRow.h"

void AShelfwrightHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();
	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const FLinearColor White(1.f, 1.f, 1.f, 0.9f);
	const FLinearColor Gold(1.f, 0.82f, 0.25f, 1.f);
	float TextScale = 1.f;
	bool bContrast = false;
	bool bShapes = true;
	FString Tutorial;
	FString Glyphs;
	if (const UWorld* World = GetWorld())
	{
		if (const UShelfwrightFlowSubsystem* Flow = World->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			if (const UShelfwrightUserSettings* Settings = Flow->GetSettings())
			{
				TextScale = Settings->TextScale;
				bContrast = Settings->bHighContrast;
				bShapes = Settings->bShapeMarkers;
				if (Settings->bTutorialPrompts)
				{
					const TCHAR* Keys[] = {TEXT("tut_move"), TEXT("tut_pickup"), TEXT("tut_shelf")};
					const int32 Step = FMath::Clamp(Settings->TutorialStep, 0, 2);
					Tutorial = Flow->Text(Keys[Step]);
				}
			}
			Glyphs = Flow->GlyphLine();
		}
	}
	const float Hair = bContrast ? 4.f : 2.f;
	const AShelfwrightCharacter* Character = Cast<AShelfwrightCharacter>(GetOwningPawn());

	// Crosshair: a small plus sign. High contrast uses a thicker bar and a dark plate.
	if (bContrast)
	{
		DrawRect(FLinearColor::Black, CenterX - 14.f, CenterY - 14.f, 28.f, 28.f);
	}
	DrawRect(White, CenterX - 8.f, CenterY - Hair * 0.5f, 16.f, Hair);
	DrawRect(White, CenterX - Hair * 0.5f, CenterY - 8.f, Hair, 16.f);
	if (bShapes && Character)
	{
		FString Mark = TEXT("triangle");
		if (Character->Interaction && Character->HandStack && Character->HandStack->Top() && Character->Interaction->AimedRow)
		{
			const int32 Expected = Character->Interaction->AimedRow->GetExpectedSlot(Character->HandStack->Top()->BookId);
			Mark = (Expected == Character->Interaction->AimedSlot) ? TEXT("circle") : TEXT("square");
		}
		DrawText(Mark, Gold, CenterX + 18.f, CenterY - 8.f, Font, TextScale);
	}


	// Prompt under the crosshair.
	if (Character && Character->Interaction && !Character->Interaction->PromptText.IsEmpty())
	{
		const FString Prompt = Character->Interaction->PromptText.ToString();
		float Width = 0.f;
		float Height = 0.f;
		GetTextSize(Prompt, Width, Height, Font);
		// Dark plate behind the text so it stays readable over books, and placed well below the crosshair.
		const float PromptY = CenterY + 70.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), CenterX - Width * 0.5f - 8.f, PromptY - 3.f, Width + 16.f, Height + 6.f);
		DrawText(Prompt, Gold, CenterX - Width * 0.5f, PromptY, Font);
	}

	// Counters.
	float Y = 16.f;
	const float X = 16.f;
	const float LineHeight = 22.f;
	if (const UWorld* World = GetWorld())
	{
		if (const ULibraryStateSubsystem* State = World->GetSubsystem<ULibraryStateSubsystem>())
		{
			DrawText(FString::Printf(TEXT("Rows valid: %d / %d"), State->GetValidRowCount(), State->GetRowCount()), White, X, Y, Font);
			Y += LineHeight;
			DrawText(FString::Printf(TEXT("Books on shelves: %d"), State->GetShelvedBookCount()), White, X, Y, Font);
			Y += LineHeight;
		}
		if (const UEndgameSubsystem* Endgame = World->GetSubsystem<UEndgameSubsystem>())
		{
			const FAtmosphereMix& Mix = Endgame->GetMix();
			DrawText(FString::Printf(TEXT("Grade %s  %s"), *Endgame->GetGrade(), *Endgame->GetDoorText()), Gold, X, Y, Font, TextScale);
			Y += LineHeight;
			DrawText(FString::Printf(TEXT("Audio %.0f%%  reverb %.2f  %s"), Mix.Completion * 100.f, Mix.Reverb, *Mix.Zone.ToString()), White, X, Y, Font, TextScale);
			Y += LineHeight;
			if (!Endgame->GetLastEnding().IsEmpty())
			{
				DrawText(FString::Printf(TEXT("Ending: %s"), *Endgame->GetLastEnding()), Gold, X, Y, Font, TextScale);
				Y += LineHeight;
			}
		}
	}

	if (const UWorld* World = GetWorld())
	{
		if (const UProgressionSubsystem* Progression = World->GetSubsystem<UProgressionSubsystem>())
		{
			if (Progression->IsLoaded())
			{
				TArray<FString> Lines;
				Progression->GetRules().SpellReadout(Lines);
				for (const FString& Line : Lines)
				{
					DrawText(Line, Gold, X, Y, Font);
					Y += LineHeight;
				}
			}
		}
	}

	if (Character && Character->HandStack)
	{
		const UHandStackComponent* Hands = Character->HandStack;
		DrawText(FString::Printf(TEXT("Holding: %d / %d"), Hands->Num(), Hands->Capacity), White, X, Y, Font);
		Y += LineHeight;
		// Top first.
		for (int32 i = Hands->Stack.Num() - 1; i >= 0; --i)
		{
			const ABook* Book = Hands->Stack[i];
			if (!Book)
			{
				continue;
			}
			const FString Label = Book->GetTitle().IsEmpty()
				? Book->BookId.ToString()
				: FString::Printf(TEXT("%s, volume %d"), *Book->GetTitle(), Book->BookId.Volume);
			DrawText(FString::Printf(TEXT("%s %s"), (i == Hands->Stack.Num() - 1) ? TEXT(">") : TEXT(" "), *Label), Gold, X + 8.f, Y, Font);
			Y += LineHeight;
		}
	}

	// Inspect panel: only while the key is held and a book is in the hands.
	if (Character && Character->bInspecting && Character->HandStack)
	{
		if (const ABook* Top = Character->HandStack->Top())
		{
			DrawInspectPanel(*Top);
		}
	}

	// Help line, bottom left.
	FString InteractKey = TEXT("E");
	if (const UWorld* World = GetWorld())
	{
		if (const UShelfwrightFlowSubsystem* Flow = World->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			if (const FActionChord* Chord = ShelfFlow::FindChord(Flow->GetChords(), FName(TEXT("Interact"))))
			{
				InteractKey = ShelfFlow::GlyphFor(Chord->Keyboard);
			}
			if (Flow->GetScreen() == EFlowScreen::Achievements)
			{
				DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.92f), 36.f, 36.f, 900.f, 640.f);
				DrawText(Flow->Text(TEXT("achievements")), Gold, 52.f, 48.f, Font, TextScale * 1.3f);
				TArray<FAchievementLine> Board;
				if (const UAchievementSubsystem* Achievements = World->GetSubsystem<UAchievementSubsystem>())
				{
					Achievements->Lines(Board);
				}
				float RowY = 78.f;
				for (const FAchievementLine& Line : Board)
				{
					const FString Mark = Line.bUnlocked ? Flow->Text(TEXT("unlocked")) : Flow->Text(TEXT("locked"));
					const FString Extra = Line.bExtra ? FString(TEXT(" ")) + Flow->Text(TEXT("extra")) : FString();
					DrawText(FString::Printf(TEXT("%s  %s%s — %s"), *Mark, *Line.Title, *Extra, *Line.Detail), Line.bUnlocked ? Gold : White, 52.f, RowY, Font, TextScale * 0.85f);
					RowY += 28.f;
				}
			}
			else if (Flow->GetScreen() != EFlowScreen::Playing)
			{
				DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.92f), 36.f, 36.f, 460.f, 310.f);
				DrawText(Flow->Text(TEXT("title")), Gold, 52.f, 52.f, Font, TextScale * 1.4f);
				DrawText(Flow->Text(TEXT("new_game")), White, 52.f, 100.f, Font, TextScale);
				DrawText(Flow->Text(TEXT("continue")), White, 52.f, 128.f, Font, TextScale);
				DrawText(Flow->Text(TEXT("slots")), White, 52.f, 156.f, Font, TextScale);
				DrawText(Flow->Text(TEXT("settings")), White, 52.f, 184.f, Font, TextScale);
				DrawText(Flow->Text(TEXT("achievements")), White, 52.f, 212.f, Font, TextScale);
				DrawText(Flow->Text(TEXT("quit")), White, 52.f, 240.f, Font, TextScale);
			}
		}
	}
	const FString Help = bShowHelp
		? FString::Printf(TEXT("WASD move   Shift sprint   Space jump   %s pick up / shelve   LMB throw   Q rotate stack   I inspect   H hints   F1 hide help"), *InteractKey)
		: TEXT("F1 help");
	DrawText(Help, FLinearColor(1.f, 1.f, 1.f, 0.7f), 16.f, Canvas->ClipY - 32.f, Font, TextScale);
	if (!Tutorial.IsEmpty())
	{
		DrawText(Tutorial, Gold, 16.f, Canvas->ClipY - 56.f, Font, TextScale);
	}
	if (!Glyphs.IsEmpty())
	{
		DrawText(Glyphs, White, Canvas->ClipX - 280.f, 16.f, Font, TextScale);
	}
}

void AShelfwrightHUD::DrawInspectPanel(const ABook& Book)
{
	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* MediumFont = GEngine->GetMediumFont();

	// Series data from the catalog; the section code and the row are deliberately not read.
	FString Title = Book.GetTitle();
	int32 VolumeCount = 0;
	FString ColourWord;
	if (const UWorld* World = GetWorld())
	{
		if (const UBookCatalogSubsystem* Catalog = World->GetSubsystem<UBookCatalogSubsystem>())
		{
			if (const FShelfwrightSeriesRecord* Series = Catalog->FindSeries(Book.BookId.SeriesId))
			{
				Title = Series->Title;
				VolumeCount = Series->Volumes;
				ColourWord = Series->CoverColor;
			}
		}
	}
	if (Title.IsEmpty())
	{
		Title = Book.BookId.ToString();
	}
	const FString VolumeLine = VolumeCount > 0
		? FString::Printf(TEXT("Volume %d of %d"), Book.BookId.Volume, VolumeCount)
		: FString::Printf(TEXT("Volume %d"), Book.BookId.Volume);
	const FString ColourLine = ColourWord.IsEmpty() ? FString() : FString::Printf(TEXT("Cover: %s"), *ColourWord);

	const float PanelWidth = FMath::Clamp(Canvas->ClipX * 0.46f, 420.f, 900.f);
	const float PanelHeight = FMath::Clamp(Canvas->ClipY * 0.34f, 200.f, 360.f);
	const float Left = Canvas->ClipX * 0.5f - PanelWidth * 0.5f;
	const float Top = Canvas->ClipY * 0.5f - PanelHeight * 0.5f - 40.f;
	const FLinearColor Gold(1.f, 0.82f, 0.25f, 1.f);

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.82f), Left, Top, PanelWidth, PanelHeight);
	DrawRect(Gold, Left, Top, PanelWidth, 3.f);
	DrawRect(Gold, Left, Top + PanelHeight - 3.f, PanelWidth, 3.f);
	DrawRect(Gold, Left, Top, 3.f, PanelHeight);
	DrawRect(Gold, Left + PanelWidth - 3.f, Top, 3.f, PanelHeight);

	// Title: as large as fits.
	float TitleScale = 2.2f;
	float TitleWidth = 0.f;
	float TitleHeight = 0.f;
	GetTextSize(Title, TitleWidth, TitleHeight, LargeFont, TitleScale);
	const float MaxTitleWidth = PanelWidth - 48.f;
	if (TitleWidth > MaxTitleWidth)
	{
		TitleScale = FMath::Max(0.9f, TitleScale * MaxTitleWidth / TitleWidth);
		GetTextSize(Title, TitleWidth, TitleHeight, LargeFont, TitleScale);
	}
	float Y = Top + 28.f;
	DrawText(Title, FLinearColor::White, Left + (PanelWidth - TitleWidth) * 0.5f, Y, LargeFont, TitleScale);
	Y += TitleHeight + 22.f;

	const float LineScale = 1.6f;
	float LineWidth = 0.f;
	float LineHeight = 0.f;
	GetTextSize(VolumeLine, LineWidth, LineHeight, MediumFont, LineScale);
	DrawText(VolumeLine, Gold, Left + (PanelWidth - LineWidth) * 0.5f, Y, MediumFont, LineScale);
	Y += LineHeight + 14.f;

	if (!ColourLine.IsEmpty())
	{
		GetTextSize(ColourLine, LineWidth, LineHeight, MediumFont, LineScale);
		const float Swatch = LineHeight;
		const float TotalWidth = Swatch + 12.f + LineWidth;
		const float StartX = Left + (PanelWidth - TotalWidth) * 0.5f;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 1.f), StartX - 2.f, Y - 2.f, Swatch + 4.f, Swatch + 4.f);
		DrawRect(FLinearColor(Book.CoverColor.R, Book.CoverColor.G, Book.CoverColor.B, 1.f), StartX, Y, Swatch, Swatch);
		DrawText(ColourLine, FLinearColor::White, StartX + Swatch + 12.f, Y, MediumFont, LineScale);
	}
}
