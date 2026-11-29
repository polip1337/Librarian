// M7b scenario (-SWSelfTest=M7b) on L_Library. Watches the MetaSound parameters and the Niagara systems.
#include "Dev/SelfTest.h"

#include "Endgame/AtmosphereSubsystem.h"
#include "Endgame/EndgameSubsystem.h"
#include "Shelfwright.h"

namespace
{
	void SWLogM7b(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

void UShelfwrightSelfTestSubsystem::BuildStepsM7b()
{
	AddStep(TEXT("assets"), 1.f, [this](FString& Err)
	{
		const UAtmosphereSubsystem* Air = GetWorld()->GetSubsystem<UAtmosphereSubsystem>();
		const UEndgameSubsystem* Endgame = GetWorld()->GetSubsystem<UEndgameSubsystem>();
		if (!Air || !Endgame || !Endgame->IsLoaded())
		{
			Err = TEXT("atmosphere did not start");
			return false;
		}
		const FAtmosphereMix& Mix = Endgame->GetMix();
		SWLogM7b(FString::Printf(TEXT("bed=%d zones=%d glows=%d completion=%.3f reverb=%.3f gpu=%s frame=%.2fms"),
			Air->HasBed() ? 1 : 0, Air->GetZoneCount(), Air->GetGlowCount(), Mix.Completion, Mix.Reverb, *Air->GetGpuName(), Air->GetFrameMs()));
		if (!Air->HasBed() || Air->GetZoneCount() < 1 || Mix.Reverb <= 0.f)
		{
			Err = TEXT("the MetaSound bed or a zone effect is missing");
			return false;
		}
		return true;
	});

	AddShot(TEXT("01_dust.png"), [this](FString& Err)
	{
		if (AShelfwrightCharacter* Player = GetPlayer())
		{
			PlacePlayer(FVector(200.f, -500.f, 0.f), 20.f, FVector(200.f, 0.f, 160.f));
		}
		const UAtmosphereSubsystem* Air = GetWorld()->GetSubsystem<UAtmosphereSubsystem>();
		SWLogM7b(FString::Printf(TEXT("watch zones=%d frame=%.2fms gpu=%s"), Air->GetZoneCount(), Air->GetFrameMs(), *Air->GetGpuName()));
		return true;
	});
}
