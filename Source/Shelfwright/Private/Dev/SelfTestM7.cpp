// M7 scenario (-SWSelfTest=M7) on L_Library. The live door stays closed; the four endings run on the rules.
#include "Dev/SelfTest.h"

#include "Endgame/EndgameSubsystem.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Misc/Paths.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelfwright.h"

namespace
{
	void SWLogM7(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM7()
{
	AddStep(TEXT("door and mix"), 0.5f, [this](FString& Err)
	{
		if (UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
		{
			Flow->HideMenu();
		}
		UEndgameSubsystem* Endgame = GetWorld()->GetSubsystem<UEndgameSubsystem>();
		if (!Endgame || !Endgame->IsLoaded())
		{
			Err = TEXT("endgame data did not load");
			return false;
		}
		const FAtmosphereMix& Mix = Endgame->GetMix();
		SWLogM7(FString::Printf(TEXT("grade=%s door=%s completion=%.3f reverb=%.3f zone=%s"),
			*Endgame->GetGrade(), *Endgame->GetDoorText(), Mix.Completion, Mix.Reverb, *Mix.Zone.ToString()));
		if (!Endgame->GetDoorText().Contains(TEXT("closed")) || Mix.Completion > 0.01f)
		{
			Err = TEXT("the foyer door should still be closed");
			return false;
		}
		if (!Endgame->RequestExit(true))
		{
			SWLogM7(TEXT("live exit blocked"));
		}
		return true;
	});

	AddStep(TEXT("four endings"), 0.f, [this](FString& Err)
	{
		FEndgameRules& Rules = GetWorld()->GetSubsystem<UEndgameSubsystem>()->GetRules();
		FString Ending;
		FString Error;
		const bool bFired = Rules.TryExit(0, 3072, 5000.f, false, true, Ending, Error);
		const FString Fired = Ending;
		FEndgameRules Passing;
		FString LoadError;
		Passing.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError);
		Passing.TryExit(399, 3072, 5000.f, false, true, Ending, Error);
		const FString Pass = Ending;
		FEndgameRules Fast;
		Fast.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError);
		Fast.TryExit(400, 3072, 10799.f, false, false, Ending, Error);
		const bool bUltimate = Fast.UseUltimate(Error);
		const FString Perfect = Ending;
		FEndgameRules Magic;
		Magic.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), LoadError);
		Magic.TryExit(400, 3072, 10800.f, true, false, Ending, Error);
		SWLogM7(FString::Printf(TEXT("fired=%s passing=%s perfect=%s magic=%s ultimate=%d awards=%d"),
			*Fired, *Pass, *Perfect, *Ending, bUltimate ? 1 : 0, Fast.Awards().Num()));
		if (!bFired || Fired != TEXT("fired") || Pass != TEXT("passing") || Perfect != TEXT("perfect") || Ending != TEXT("perfect") || !bUltimate)
		{
			Err = TEXT("an exit scenario did not match D6");
			return false;
		}
		if (Magic.Awards().Contains(TEXT("ach_efficiency")) || Magic.Awards().Contains(TEXT("ach_antimagic")))
		{
			Err = TEXT("magic over time should not take efficiency or anti-magic");
			return false;
		}
		return true;
	});

	AddShot(TEXT("01_foyer.png"), [this](FString& Err)
	{
		if (AShelfwrightCharacter* Player = GetPlayer())
		{
			PlacePlayer(FVector(200.f, -500.f, 0.f), 0.f, FVector(200.f, 200.f, 160.f));
		}
		const UEndgameSubsystem* Endgame = GetWorld()->GetSubsystem<UEndgameSubsystem>();
		SWLogM7(FString::Printf(TEXT("watch grade=%s audio=%.3f glow=%.2f dust=%.2f"),
			*Endgame->GetGrade(), Endgame->GetMix().Completion, Endgame->GetMix().Glow, Endgame->GetMix().Dust));
		return true;
	});
}
