#include "Misc/AutomationTest.h"

#include "Endgame/AtmosphereDrive.h"
#include "Endgame/EndgameRules.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightAtmosphereFxTest,
	"Shelfwright.Atmosphere.Parameters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightAtmosphereFxTest::RunTest(const FString& Parameters)
{
	FEndgameRules Rules;
	FString Error;
	if (!TestTrue(TEXT("load"), Rules.Load(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), Error)))
	{
		AddError(Error);
		return false;
	}
	const FAtmosphereMix Empty = Rules.MixFor(0, 0, FName(TEXT("Z1")), false);
	const FAtmosphereMix Full = Rules.MixFor(Rules.TotalBooks(), Rules.TotalRows(), FName(TEXT("Z9")), true);
	TArray<TPair<FName, float>> Low;
	TArray<TPair<FName, float>> High;
	FAtmosphereDrive::FillParameters(Empty, Low);
	FAtmosphereDrive::FillParameters(Full, High);
	TestEqual(TEXT("named inputs"), Low.Num(), 6);
	TestTrue(TEXT("completion rises"), High[0].Value > Low[0].Value);
	TestTrue(TEXT("reverb rises"), High[1].Value > Low[1].Value);
	TestTrue(TEXT("music rises"), High[2].Value > Low[2].Value);
	TestEqual(TEXT("chime on"), High[5].Value, 1.f);
	TestEqual(TEXT("chime off"), Low[5].Value, 0.f);
	TestTrue(TEXT("zone pitch differs"), !FMath::IsNearlyEqual(Low[4].Value, High[4].Value));

	TestTrue(TEXT("low cap is smaller"), FAtmosphereDrive::GlowCap(0) < FAtmosphereDrive::GlowCap(3));
	TestTrue(TEXT("low rate is smaller"), FAtmosphereDrive::RateScale(0) < FAtmosphereDrive::RateScale(3));
	TArray<FVector> Rows;
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Rows.Add(FVector(Index * 100.f, 0.f, 0.f));
	}
	TArray<int32> Chosen;
	FAtmosphereDrive::SelectGlows(Rows, FVector::ZeroVector, FAtmosphereDrive::GlowCap(0), Chosen);
	TestEqual(TEXT("glow cap"), Chosen.Num(), FAtmosphereDrive::GlowCap(0));
	TestEqual(TEXT("nearest row"), Chosen[0], 0);
	TestEqual(TEXT("light off"), FAtmosphereDrive::ZoneLight(0.2f), 0.f);
	TestTrue(TEXT("light on"), FAtmosphereDrive::ZoneLight(1.f) > 0.f);
	return true;
}
