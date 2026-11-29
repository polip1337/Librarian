#include "Framework/ShelfwrightHUD.h"

#include "Books/Book.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Player/HandStackComponent.h"
#include "Player/InteractionComponent.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelving/LibraryStateSubsystem.h"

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

	// Crosshair: a small plus sign.
	DrawRect(White, CenterX - 8.f, CenterY - 1.f, 16.f, 2.f);
	DrawRect(White, CenterX - 1.f, CenterY - 8.f, 2.f, 16.f);

	const AShelfwrightCharacter* Character = Cast<AShelfwrightCharacter>(GetOwningPawn());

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

	// Help line, bottom left.
	const FString Help = bShowHelp
		? TEXT("WASD move   Shift sprint   Space jump   E pick up / shelve   LMB throw   Q rotate stack   H hints   F1 hide help")
		: TEXT("F1 help");
	DrawText(Help, FLinearColor(1.f, 1.f, 1.f, 0.7f), 16.f, Canvas->ClipY - 32.f, Font);
}
