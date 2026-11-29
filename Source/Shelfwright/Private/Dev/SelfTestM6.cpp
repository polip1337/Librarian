// M6 scenario (-SWSelfTest=M6). Opens the menu, locks a variant, and checks settings.
#include "Dev/SelfTest.h"

#include "Flow/FlowRules.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelfwright.h"

namespace
{
	void SWLogM6(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM6()
{
	AddStep(TEXT("menu and strings"), 0.f, [this](FString& Err)
	{
		UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
		if (!Flow || !Flow->GetSettings())
		{
			Err = TEXT("flow did not start");
			return false;
		}
		Flow->SetCulture(TEXT("en"));
		const FString Title = Flow->Text(TEXT("title"));
		Flow->SetCulture(TEXT("zh-Hans"));
		const FString Hans = Flow->Text(TEXT("new_game"));
		Flow->SetCulture(TEXT("en"));
		SWLogM6(FString::Printf(TEXT("title=%s hans=%s screen=%d"), *Title, *Hans, static_cast<int32>(Flow->GetScreen())));
		if (Title != TEXT("Shelfwright") || !Hans.Contains(TEXT("[zh-Hans]")))
		{
			Err = TEXT("string tables did not load");
			return false;
		}
		return true;
	});

	AddStep(TEXT("quality and variant"), 0.f, [this](FString& Err)
	{
		UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
		Flow->ChooseQuality(1);
		const bool bExpanded = Flow->StartNewGame(false, 0);
		const bool bSwitch = Flow->StartNewGame(true, 0);
		SWLogM6(FString::Printf(TEXT("expanded=%d switch=%d locked=%d classic=%d quality=%d"),
			bExpanded ? 1 : 0, bSwitch ? 1 : 0, Flow->IsVariantLocked() ? 1 : 0, Flow->IsClassic() ? 1 : 0,
			Flow->GetSettings()->QualityPreset));
		if (!bExpanded || bSwitch || !Flow->IsVariantLocked() || Flow->IsClassic() || Flow->GetSettings()->QualityPreset != 1)
		{
			Err = TEXT("variant was not locked or quality was not stored");
			return false;
		}
		return true;
	});

	AddStep(TEXT("settings and rebind"), 0.f, [this](FString& Err)
	{
		UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
		AShelfwrightCharacter* Player = GetPlayer();
		Flow->GetSettings()->FieldOfView = 105.f;
		Flow->GetSettings()->VolumeMaster = 0.55f;
		Flow->GetSettings()->bInvertMouse = true;
		Flow->GetSettings()->bPlacementGhost = true;
		Flow->GetSettings()->bHighContrast = true;
		Flow->GetSettings()->TextScale = 1.25f;
		Flow->SaveUserSettings();
		const bool bRebound = Flow->RebindAction(FName(TEXT("Interact")), EKeys::F, false);
		const FActionChord* Chord = ShelfFlow::FindChord(Flow->GetChords(), FName(TEXT("Interact")));
		const UShelfwrightUserSettings* Loaded = Cast<UShelfwrightUserSettings>(UGameplayStatics::LoadGameFromSlot(TEXT("SWUserSettings"), 0));
		SWLogM6(FString::Printf(TEXT("rebind=%d key=%s fov=%s glyphs=%s"), bRebound ? 1 : 0,
			Chord ? *Chord->Keyboard.ToString() : TEXT("none"),
			Loaded ? *FString::SanitizeFloat(Loaded->FieldOfView) : TEXT("missing"),
			*Flow->GlyphLine()));
		if (!bRebound || !Chord || Chord->Keyboard != EKeys::F || !Loaded || !FMath::IsNearlyEqual(Loaded->FieldOfView, 105.f))
		{
			Err = TEXT("settings or rebind did not persist");
			return false;
		}
		if (Player)
		{
			Player->RebuildMapping();
		}
		Flow->ShowMenu();
		return true;
	});

	AddShot(TEXT("01_menu.png"), [this](FString& Err)
	{
		UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
		if (!Flow || Flow->GetScreen() == EFlowScreen::Playing)
		{
			Err = TEXT("menu is not open");
			return false;
		}
		if (AShelfwrightCharacter* Player = GetPlayer())
		{
			PlacePlayer(FVector(200.f, -400.f, 0.f), 0.f, FVector(200.f, 200.f, 80.f));
		}
		SWLogM6(FString::Printf(TEXT("menu screen=%d"), static_cast<int32>(Flow->GetScreen())));
		return true;
	});
}
