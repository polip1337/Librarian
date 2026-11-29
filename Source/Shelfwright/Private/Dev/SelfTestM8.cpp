// M8 scenario (-SWSelfTest=M8). The board is shown on the menu and the twelve conditions run on a copy.
#include "Dev/SelfTest.h"

#include "Achievements/AchievementSubsystem.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Misc/Paths.h"
#include "Shelfwright.h"

namespace
{
	void SWLogM8(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM8()
{
	AddStep(TEXT("board"), 0.4f, [this](FString& Err)
	{
		UAchievementSubsystem* Board = GetWorld()->GetSubsystem<UAchievementSubsystem>();
		UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>();
		if (!Board || !Board->GetRules().IsLoaded() || !Flow)
		{
			Err = TEXT("achievement board did not load");
			return false;
		}
		Board->GetRules().NotifyValidRows(1);
		Flow->ShowMenu();
		Flow->SetScreen(EFlowScreen::Achievements);
		int32 Unlocked = 0;
		TArray<FAchievementLine> Lines;
		Board->Lines(Lines);
		for (const FAchievementLine& Line : Lines)
		{
			Unlocked += Line.bUnlocked ? 1 : 0;
		}
		SWLogM8(FString::Printf(TEXT("lines=%d unlocked=%d backend=%s"), Lines.Num(), Unlocked, *Board->GetBackend().Name()));
		if (Lines.Num() < 12 || Unlocked < 1 || Board->GetBackend().Name() != TEXT("local"))
		{
			Err = TEXT("the screen should list the board on the local backend");
			return false;
		}
		return true;
	});

	AddStep(TEXT("both variants"), 0.f, [this](FString& Err)
	{
		auto Run = [](bool bClassic, FString& OutError) -> bool
		{
			FAchievementRules Rules;
			FString LoadError;
			if (!Rules.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError))
			{
				OutError = LoadError;
				return false;
			}
			Rules.SetClassic(bClassic);
			Rules.NotifyValidRows(400);
			TArray<FName> Ids;
			Rules.SpellIds(Ids);
			TMap<FName, int32> Peak;
			for (const FName& Id : Ids)
			{
				Peak.Add(Id, bClassic ? 5 : 4);
			}
			Rules.NotifySpellLevels(Peak);
			Rules.NotifyMinors(4);
			const TArray<FString> Fast = Rules.OnExit(400, 3072, 10799.f, false);
			const bool bPile = Rules.OnUltimate().Contains(TEXT("ach_overtime"));
			FAchievementRules Fired;
			Fired.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError);
			Fired.SetClassic(bClassic);
			const bool bFired = Fired.OnExit(0, 3072, 20.f, false).Contains(TEXT("ach_fired"));
			Fired.OnExit(0, 3072, 20.f, false);
			FAchievementRules Blocked;
			Blocked.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError);
			Blocked.SetClassic(bClassic);
			Blocked.OnExit(1, 3072, 10.f, false);
			const bool bBlocked = Blocked.OnExit(0, 3072, 20.f, false).Num() == 0;
			const bool bExtra = Rules.NotifyZones(10).Contains(TEXT("ach_cartographer"));
			SWLogM8(FString::Printf(TEXT("classic=%d fast=%d pile=%d fired=%d blocked=%d extra=%d"),
				bClassic ? 1 : 0, Fast.Num(), bPile ? 1 : 0, bFired ? 1 : 0, bBlocked ? 1 : 0, bExtra ? 1 : 0));
			if (!Fast.Contains(TEXT("ach_efficiency")) || !Fast.Contains(TEXT("ach_antimagic")) || !bPile || !bFired || !bBlocked)
			{
				return false;
			}
			return bClassic ? !bExtra : bExtra;
		};
		FString ClassicError;
		FString ExpandedError;
		if (!Run(false, ExpandedError) || !Run(true, ClassicError))
		{
			Err = TEXT("a variant missed a condition");
			return false;
		}
		return true;
	});

	AddShot(TEXT("01_board.png"), [this](FString& Err)
	{
		if (AShelfwrightCharacter* Player = GetPlayer())
		{
			PlacePlayer(FVector(200.f, -400.f, 0.f), 0.f, FVector(200.f, 200.f, 160.f));
		}
		return true;
	});
}
