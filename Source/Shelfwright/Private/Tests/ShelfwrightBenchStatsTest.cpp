#include "Misc/AutomationTest.h"
#include "Bench/BenchStats.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FShelfwrightBenchStatsTest,
	"Shelfwright.Bench.Stats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShelfwrightBenchStatsTest::RunTest(const FString& Parameters)
{
	TArray<float> Samples;
	for (int32 i = 100; i >= 1; --i)
	{
		Samples.Add(static_cast<float>(i)); // deliberately unsorted
	}
	const FBenchStats S = ShelfwrightBench::ComputeStats(Samples);
	TestEqual(TEXT("count"), S.Count, 100);
	TestEqual(TEXT("avg"), S.Avg, 50.5f);
	TestEqual(TEXT("p50"), S.P50, 50.f);
	TestEqual(TEXT("p99"), S.P99, 99.f);
	TestEqual(TEXT("max"), S.Max, 100.f);

	const FBenchStats Empty = ShelfwrightBench::ComputeStats(TArray<float>());
	TestEqual(TEXT("empty count"), Empty.Count, 0);
	TestEqual(TEXT("empty p99"), Empty.P99, 0.f);
	return true;
}
