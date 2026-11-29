#include "Flow/ShelfwrightMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Achievements/AchievementSubsystem.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"

void UShelfwrightMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	bBuilt = true;
	Rebuild();
}

void UShelfwrightMenuWidget::AddButton(UVerticalBox* Box, const FString& Label, FName Handler)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(FText::FromString(Label));
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Button->AddChild(Text);
	if (UFunction* Function = FindFunction(Handler))
	{
		FScriptDelegate Delegate;
		Delegate.BindUFunction(this, Handler);
		Button->OnClicked.Add(Delegate);
	}
	Box->AddChild(Button);
}

void UShelfwrightMenuWidget::AddSlider(UVerticalBox* Box, const FString& Label, float Value, FName Handler)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(FText::FromString(Label));
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Box->AddChild(Text);
	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetValue(Value);
	if (UFunction* Function = FindFunction(Handler))
	{
		FScriptDelegate Delegate;
		Delegate.BindUFunction(this, Handler);
		Slider->OnValueChanged.Add(Delegate);
	}
	Box->AddChild(Slider);
}

void UShelfwrightMenuWidget::Rebuild()
{
	if (!WidgetTree)
	{
		return;
	}
	UShelfwrightFlowSubsystem* Flow = GetWorld() ? GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr;
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuBox"));
	WidgetTree->RootWidget = Box;
	if (!Flow)
	{
		return;
	}
	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Title->SetText(FText::FromString(Flow->Text(TEXT("title"))));
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.82f, 0.25f)));
	Box->AddChild(Title);

	switch (Flow->GetScreen())
	{
	case EFlowScreen::Quality:
		AddButton(Box, Flow->Text(TEXT("quality_low")), TEXT("OnQualityLow"));
		AddButton(Box, Flow->Text(TEXT("quality_medium")), TEXT("OnQualityMedium"));
		AddButton(Box, Flow->Text(TEXT("quality_high")), TEXT("OnQualityHigh"));
		AddButton(Box, Flow->Text(TEXT("quality_epic")), TEXT("OnQualityEpic"));
		break;
	case EFlowScreen::Variant:
		AddButton(Box, Flow->Text(TEXT("variant_expanded")), TEXT("OnExpanded"));
		AddButton(Box, Flow->Text(TEXT("variant_classic")), TEXT("OnClassic"));
		AddButton(Box, Flow->Text(TEXT("back")), TEXT("OnBack"));
		break;
	case EFlowScreen::Slots:
		AddButton(Box, Flow->Text(TEXT("slot")) + TEXT(" 1"), TEXT("OnSlot0"));
		AddButton(Box, Flow->Text(TEXT("slot")) + TEXT(" 2"), TEXT("OnSlot1"));
		AddButton(Box, Flow->Text(TEXT("slot")) + TEXT(" 3"), TEXT("OnSlot2"));
		AddButton(Box, Flow->Text(TEXT("back")), TEXT("OnBack"));
		break;
	case EFlowScreen::Achievements:
	{
		TArray<FAchievementLine> Lines;
		if (const UAchievementSubsystem* Board = GetWorld()->GetSubsystem<UAchievementSubsystem>())
		{
			Board->Lines(Lines);
		}
		for (const FAchievementLine& Line : Lines)
		{
			const FString Mark = Line.bUnlocked ? Flow->Text(TEXT("unlocked")) : Flow->Text(TEXT("locked"));
			const FString Extra = Line.bExtra ? FString(TEXT(" ")) + Flow->Text(TEXT("extra")) : FString();
			UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Text->SetText(FText::FromString(FString::Printf(TEXT("%s %s%s — %s"), *Mark, *Line.Title, *Extra, *Line.Detail)));
			Text->SetColorAndOpacity(FSlateColor(Line.bUnlocked ? FLinearColor(1.f, 0.82f, 0.25f) : FLinearColor::White));
			Box->AddChild(Text);
		}
		AddButton(Box, Flow->Text(TEXT("back")), TEXT("OnBack"));
		break;
	}
	case EFlowScreen::Settings:
	{
		const UShelfwrightUserSettings* Settings = Flow->GetSettings();
		const float Fov = Settings ? Settings->FieldOfView : 90.f;
		AddSlider(Box, FString::Printf(TEXT("%s %.0f"), *Flow->Text(TEXT("fov")), Fov), (Fov - 60.f) / 60.f, TEXT("OnFovChanged"));
		AddSlider(Box, Flow->Text(TEXT("vol_master")), Settings ? Settings->VolumeMaster : 1.f, TEXT("OnMasterChanged"));
		AddSlider(Box, Flow->Text(TEXT("vol_music")), Settings ? Settings->VolumeMusic : 1.f, TEXT("OnMusicChanged"));
		AddSlider(Box, Flow->Text(TEXT("vol_effects")), Settings ? Settings->VolumeEffects : 1.f, TEXT("OnEffectsChanged"));
		AddSlider(Box, Flow->Text(TEXT("vol_ambient")), Settings ? Settings->VolumeAmbient : 1.f, TEXT("OnAmbientChanged"));
		AddButton(Box, Flow->Text(TEXT("vignette")), TEXT("OnToggleVignette"));
		AddButton(Box, Flow->Text(TEXT("head_bob")), TEXT("OnToggleBob"));
		AddButton(Box, Flow->Text(TEXT("invert")), TEXT("OnToggleInvert"));
		AddButton(Box, Flow->Text(TEXT("vsync")), TEXT("OnToggleVSync"));
		AddButton(Box, Flow->Text(TEXT("tutorial")), TEXT("OnToggleTutorial"));
		AddButton(Box, Flow->Text(TEXT("autosave")), TEXT("OnToggleAutosave"));
		AddButton(Box, Flow->Text(TEXT("ghost")), TEXT("OnToggleGhost"));
		AddButton(Box, Flow->Text(TEXT("reduced_motion")), TEXT("OnToggleMotion"));
		AddButton(Box, Flow->Text(TEXT("contrast")), TEXT("OnToggleContrast"));
		AddButton(Box, Flow->Text(TEXT("sprint_toggle")), TEXT("OnToggleSprint"));
		AddButton(Box, Flow->GlyphLine(), TEXT("OnBack"));
		AddButton(Box, Flow->Text(TEXT("back")), TEXT("OnBack"));
		break;
	}
	default:
		AddButton(Box, Flow->Text(TEXT("new_game")), TEXT("OnNewGame"));
		AddButton(Box, Flow->Text(TEXT("continue")), TEXT("OnContinue"));
		AddButton(Box, Flow->Text(TEXT("slots")), TEXT("OnSlots"));
		AddButton(Box, Flow->Text(TEXT("settings")), TEXT("OnSettings"));
		AddButton(Box, Flow->Text(TEXT("achievements")), TEXT("OnAchievements"));
		AddButton(Box, Flow->Text(TEXT("quit")), TEXT("OnQuit"));
		break;
	}
}

void UShelfwrightMenuWidget::OnNewGame()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->SetScreen(Flow->IsVariantLocked() ? EFlowScreen::Slots : EFlowScreen::Variant);
	}
}

void UShelfwrightMenuWidget::OnContinue()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->ContinueGame();
	}
}

void UShelfwrightMenuWidget::OnSlots()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->SetScreen(EFlowScreen::Slots);
	}
}

void UShelfwrightMenuWidget::OnAchievements()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->SetScreen(EFlowScreen::Achievements);
	}
}

void UShelfwrightMenuWidget::OnSettings()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->SetScreen(EFlowScreen::Settings);
	}
}

void UShelfwrightMenuWidget::OnQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UShelfwrightMenuWidget::OnExpanded()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->StartNewGame(false, 0);
	}
}

void UShelfwrightMenuWidget::OnClassic()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->StartNewGame(true, 0);
	}
}

void UShelfwrightMenuWidget::OnBack()
{
	if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		Flow->SaveUserSettings();
		Flow->ApplySettings();
		Flow->SetScreen(EFlowScreen::Main);
	}
}

void UShelfwrightMenuWidget::OnQualityLow() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->ChooseQuality(0); }
void UShelfwrightMenuWidget::OnQualityMedium() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->ChooseQuality(1); }
void UShelfwrightMenuWidget::OnQualityHigh() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->ChooseQuality(2); }
void UShelfwrightMenuWidget::OnQualityEpic() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->ChooseQuality(3); }

void UShelfwrightMenuWidget::OnSlot0() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->LoadSlot(0); }
void UShelfwrightMenuWidget::OnSlot1() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->LoadSlot(1); }
void UShelfwrightMenuWidget::OnSlot2() { if (auto* F = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>()) F->LoadSlot(2); }

namespace
{
	UShelfwrightUserSettings* MutableSettings(UWorld* World)
	{
		UShelfwrightFlowSubsystem* Flow = World ? World->GetSubsystem<UShelfwrightFlowSubsystem>() : nullptr;
		return Flow ? Flow->GetSettings() : nullptr;
	}
}

void UShelfwrightMenuWidget::OnToggleVignette() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bVignette = !S->bVignette; }
void UShelfwrightMenuWidget::OnToggleBob() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bHeadBob = !S->bHeadBob; }
void UShelfwrightMenuWidget::OnToggleInvert() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bInvertMouse = !S->bInvertMouse; }
void UShelfwrightMenuWidget::OnToggleVSync() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bVSync = !S->bVSync; }
void UShelfwrightMenuWidget::OnToggleTutorial() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bTutorialPrompts = !S->bTutorialPrompts; }
void UShelfwrightMenuWidget::OnToggleAutosave() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bAutosave = !S->bAutosave; }
void UShelfwrightMenuWidget::OnToggleGhost() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bPlacementGhost = !S->bPlacementGhost; }
void UShelfwrightMenuWidget::OnToggleMotion() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bReducedMotion = !S->bReducedMotion; }
void UShelfwrightMenuWidget::OnToggleContrast() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bHighContrast = !S->bHighContrast; }
void UShelfwrightMenuWidget::OnToggleSprint() { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->bSprintToggle = !S->bSprintToggle; }

void UShelfwrightMenuWidget::OnFovChanged(float Value)
{
	if (UShelfwrightUserSettings* S = MutableSettings(GetWorld()))
	{
		S->FieldOfView = 60.f + Value * 60.f;
	}
}

void UShelfwrightMenuWidget::OnMasterChanged(float Value) { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->VolumeMaster = Value; }
void UShelfwrightMenuWidget::OnMusicChanged(float Value) { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->VolumeMusic = Value; }
void UShelfwrightMenuWidget::OnEffectsChanged(float Value) { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->VolumeEffects = Value; }
void UShelfwrightMenuWidget::OnAmbientChanged(float Value) { if (UShelfwrightUserSettings* S = MutableSettings(GetWorld())) S->VolumeAmbient = Value; }
