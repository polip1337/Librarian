#include "Flow/ShelfwrightFlowSubsystem.h"

#include "AudioDevice.h"
#include "Camera/CameraComponent.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Blueprint/UserWidget.h"
#include "Books/BookStoreSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Flow/ShelfwrightMenuWidget.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Player/ShelfwrightCharacter.h"
#include "Progression/ProgressionSubsystem.h"
#include "Scalability.h"
#include "Shelfwright.h"

bool UShelfwrightFlowSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

TStatId UShelfwrightFlowSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UShelfwrightFlowSubsystem, STATGROUP_Tickables);
}

FString UShelfwrightFlowSubsystem::SlotName(int32 Index) const
{
	return FString::Printf(TEXT("SWSlot%d"), FMath::Clamp(Index, 0, 2));
}

FString UShelfwrightFlowSubsystem::Text(const TCHAR* Key) const
{
	if (const FString* Found = Strings.Find(FName(Key)))
	{
		return *Found;
	}
	return Key;
}

void UShelfwrightFlowSubsystem::SetCulture(const FString& InCulture)
{
	Culture = InCulture;
	const FString Path = ShelfFlow::CultureDir(FPaths::ProjectDir(), Culture);
	if (!ShelfFlow::LoadStringTable(Path, Strings))
	{
		UE_LOG(LogShelfwright, Warning, TEXT("Flow: no string table at %s"), *Path);
	}
}

void UShelfwrightFlowSubsystem::LoadUserSettings()
{
	Settings = Cast<UShelfwrightUserSettings>(UGameplayStatics::LoadGameFromSlot(TEXT("SWUserSettings"), 0));
	if (!Settings)
	{
		Settings = Cast<UShelfwrightUserSettings>(UGameplayStatics::CreateSaveGameObject(UShelfwrightUserSettings::StaticClass()));
	}
	if (Settings)
	{
		Settings->Sanitize();
	}
}

void UShelfwrightFlowSubsystem::LoadChordsFromSettings()
{
	ShelfFlow::DefaultChords(Chords);
	if (!Settings || Settings->BindActions.Num() == 0)
	{
		return;
	}
	const int32 Count = FMath::Min3(Settings->BindActions.Num(), Settings->BindKeyboard.Num(), Settings->BindGamepad.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		ShelfFlow::RebindKeyboard(Chords, Settings->BindActions[Index], FKey(*Settings->BindKeyboard[Index]));
		ShelfFlow::RebindGamepad(Chords, Settings->BindActions[Index], FKey(*Settings->BindGamepad[Index]));
	}
}

void UShelfwrightFlowSubsystem::StoreChordsOnSettings()
{
	if (!Settings)
	{
		return;
	}
	Settings->BindActions.Reset();
	Settings->BindKeyboard.Reset();
	Settings->BindGamepad.Reset();
	for (const FActionChord& Chord : Chords)
	{
		Settings->BindActions.Add(Chord.Action);
		Settings->BindKeyboard.Add(Chord.Keyboard.GetFName().ToString());
		Settings->BindGamepad.Add(Chord.Gamepad.GetFName().ToString());
	}
}

void UShelfwrightFlowSubsystem::SaveUserSettings()
{
	if (!Settings)
	{
		return;
	}
	Settings->Sanitize();
	StoreChordsOnSettings();
	UGameplayStatics::SaveGameToSlot(Settings, TEXT("SWUserSettings"), 0);
}

void UShelfwrightFlowSubsystem::ApplySettings()
{
	if (!Settings)
	{
		return;
	}
	Settings->Sanitize();
	if (IConsoleVariable* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		Scale->Set(Settings->RenderScale, ECVF_SetByGameSetting);
	}
	if (IConsoleVariable* Vignette = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Tonemapper.Quality")))
	{
		Vignette->Set(Settings->bVignette ? 5 : 0, ECVF_SetByGameSetting);
	}
	if (IConsoleVariable* Sync = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
	{
		Sync->Set(Settings->bVSync ? 1 : 0, ECVF_SetByGameSetting);
	}
	if (UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		User->SetScreenResolution(FIntPoint(Settings->ResolutionX, Settings->ResolutionY));
		User->SetFullscreenMode(Settings->bFullscreen ? EWindowMode::Fullscreen : EWindowMode::Windowed);
		User->SetVSyncEnabled(Settings->bVSync);
		User->ApplyResolutionSettings(false);
	}
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.SetFromSingleQualityLevel(Settings->QualityPreset);
	Scalability::SetQualityLevels(Levels);
	if (GEngine)
	{
		if (FAudioDevice* Audio = GEngine->GetMainAudioDeviceRaw())
		{
			Audio->SetTransientPrimaryVolume(Settings->VolumeMaster);
		}
	}
	if (UWorld* World = GetWorld())
	{
		if (AShelfwrightCharacter* Player = Cast<AShelfwrightCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)))
		{
			if (Player->Camera)
			{
				Player->Camera->SetFieldOfView(Settings->FieldOfView);
			}
			Player->RebuildMapping();
		}
	}
}

void UShelfwrightFlowSubsystem::ApplyVariantToProgression()
{
	if (UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>())
	{
		if (Progression->IsLoaded())
		{
			Progression->GetRules().SetClassic(Variant.bClassic);
		}
	}
}

void UShelfwrightFlowSubsystem::EnsureMenu()
{
	if (Menu || !GetWorld())
	{
		return;
	}
	APlayerController* Controller = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!Controller)
	{
		return;
	}
	Menu = CreateWidget<UShelfwrightMenuWidget>(Controller, UShelfwrightMenuWidget::StaticClass());
	if (Menu)
	{
		Menu->AddToViewport(10);
	}
}

void UShelfwrightFlowSubsystem::ShowMenu()
{
	EnsureMenu();
	if (!Settings)
	{
		return;
	}
	Screen = Settings->bQualityChosen ? EFlowScreen::Main : EFlowScreen::Quality;
	if (Menu)
	{
		Menu->SetVisibility(ESlateVisibility::Visible);
		Menu->Rebuild();
	}
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		Controller->SetShowMouseCursor(true);
	}
}

void UShelfwrightFlowSubsystem::HideMenu()
{
	Screen = EFlowScreen::Playing;
	if (Menu)
	{
		Menu->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		Controller->SetShowMouseCursor(false);
		Controller->SetInputMode(FInputModeGameOnly());
	}
}

void UShelfwrightFlowSubsystem::SetScreen(EFlowScreen Next)
{
	Screen = Next;
	if (Menu)
	{
		Menu->Rebuild();
	}
}

void UShelfwrightFlowSubsystem::ChooseQuality(int32 Preset)
{
	if (!Settings)
	{
		return;
	}
	Settings->QualityPreset = Preset;
	Settings->bQualityChosen = true;
	Settings->Sanitize();
	ApplySettings();
	SaveUserSettings();
	SetScreen(EFlowScreen::Main);
}

bool UShelfwrightFlowSubsystem::StartNewGame(bool bClassic, int32 SlotIndex)
{
	if (!Variant.TryChoose(bClassic))
	{
		UE_LOG(LogShelfwright, Warning, TEXT("Flow: variant is locked to %s"), Variant.bClassic ? TEXT("Classic") : TEXT("Expanded"));
		return false;
	}
	ActiveSlot = FMath::Clamp(SlotIndex, 0, 2);
	ApplyVariantToProgression();
	if (UBookStoreSubsystem* Store = GetWorld()->GetSubsystem<UBookStoreSubsystem>())
	{
		Store->SaveToSlot(SlotName(ActiveSlot));
	}
	HideMenu();
	UE_LOG(LogShelfwright, Display, TEXT("SW_FLOW new-game slot=%d classic=%d"), ActiveSlot, bClassic ? 1 : 0);
	return true;
}

bool UShelfwrightFlowSubsystem::SaveActiveSlot()
{
	UBookStoreSubsystem* Store = GetWorld()->GetSubsystem<UBookStoreSubsystem>();
	const bool bSaved = Store && Store->SaveToSlot(SlotName(ActiveSlot));
	UE_LOG(LogShelfwright, Display, TEXT("SW_FLOW save slot=%d ok=%d"), ActiveSlot, bSaved ? 1 : 0);
	return bSaved;
}

bool UShelfwrightFlowSubsystem::LoadSlot(int32 SlotIndex)
{
	UBookStoreSubsystem* Store = GetWorld()->GetSubsystem<UBookStoreSubsystem>();
	ActiveSlot = FMath::Clamp(SlotIndex, 0, 2);
	const bool bLoaded = Store && Store->LoadFromSlot(SlotName(ActiveSlot));
	if (bLoaded)
	{
		if (const UShelfwrightSaveGame* Save = Cast<UShelfwrightSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(ActiveSlot), 0)))
		{
			Variant.bLocked = Save->bVariantLocked;
			Variant.bClassic = Save->bClassic;
		}
		HideMenu();
	}
	UE_LOG(LogShelfwright, Display, TEXT("SW_FLOW load slot=%d ok=%d"), ActiveSlot, bLoaded ? 1 : 0);
	return bLoaded;
}

bool UShelfwrightFlowSubsystem::ContinueGame()
{
	int32 Best = INDEX_NONE;
	FDateTime Latest = FDateTime::MinValue();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FString Name = SlotName(Index);
		if (!UGameplayStatics::DoesSaveGameExist(Name, 0))
		{
			continue;
		}
		const FDateTime When = IFileManager::Get().GetTimeStamp(*(FPaths::ProjectSavedDir() / TEXT("SaveGames") / Name + TEXT(".sav")));
		if (Best == INDEX_NONE || When > Latest)
		{
			Best = Index;
			Latest = When;
		}
	}
	return Best != INDEX_NONE && LoadSlot(Best);
}

void UShelfwrightFlowSubsystem::QueueAutosave()
{
	Autosave.bEnabled = Settings && Settings->bAutosave;
	Autosave.OnRowCompleted();
}

bool UShelfwrightFlowSubsystem::RebindAction(FName Action, const FKey& Key, bool bGamepad)
{
	const bool bOk = bGamepad ? ShelfFlow::RebindGamepad(Chords, Action, Key) : ShelfFlow::RebindKeyboard(Chords, Action, Key);
	if (bOk)
	{
		SaveUserSettings();
		if (AShelfwrightCharacter* Player = Cast<AShelfwrightCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
		{
			Player->RebuildMapping();
		}
	}
	return bOk;
}

FString UShelfwrightFlowSubsystem::GlyphLine() const
{
	const FActionChord* Interact = ShelfFlow::FindChord(Chords, FName(TEXT("Interact")));
	const FActionChord* Jump = ShelfFlow::FindChord(Chords, FName(TEXT("Jump")));
	if (!Interact || !Jump)
	{
		return FString();
	}
	return FString::Printf(TEXT("%s interact   %s jump"), *ShelfFlow::GlyphFor(Interact->Gamepad), *ShelfFlow::GlyphFor(Jump->Gamepad));
}

void UShelfwrightFlowSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	LoadUserSettings();
	LoadChordsFromSettings();
	SetCulture(TEXT("en"));
	Autosave.bEnabled = Settings && Settings->bAutosave;
	ApplySettings();

	FString Mode;
	FParse::Value(FCommandLine::Get(), TEXT("SWSelfTest="), Mode);
	const bool bShow = Mode.IsEmpty() || Mode == TEXT("M6");
	if (bShow)
	{
		ShowMenu();
	}
}

void UShelfwrightFlowSubsystem::Tick(float DeltaTime)
{
	if (!Autosave.bQueued)
	{
		return;
	}
	Autosave.NextFrame();
	SaveActiveSlot();
	UE_LOG(LogShelfwright, Display, TEXT("SW_FLOW autosave slot=%d"), ActiveSlot);
}
