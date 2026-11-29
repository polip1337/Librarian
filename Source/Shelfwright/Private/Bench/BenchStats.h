#pragma once

#include "CoreMinimal.h"
#include "Algo/Sort.h"

/** Frame-time statistics for the M0b and M0c spikes. Pure functions so automation tests can call them. */
struct FBenchStats
{
	int32 Count = 0;
	float Avg = 0.f;
	float P50 = 0.f;
	/** 99th percentile frame time in ms. The "1% low" frame rate is 1000 / P99. */
	float P99 = 0.f;
	float Max = 0.f;
};

namespace ShelfwrightBench
{
	/** Nearest-rank percentile on a sorted array: index = ceil(p * n) - 1. */
	inline float PercentileSorted(const TArray<float>& Sorted, float P)
	{
		if (Sorted.IsEmpty())
		{
			return 0.f;
		}
		const int32 Index = FMath::Clamp(FMath::CeilToInt(P * Sorted.Num()) - 1, 0, Sorted.Num() - 1);
		return Sorted[Index];
	}

	inline FBenchStats ComputeStats(TArray<float> Samples)
	{
		FBenchStats Out;
		Out.Count = Samples.Num();
		if (Samples.IsEmpty())
		{
			return Out;
		}
		Algo::Sort(Samples);
		double Sum = 0.0;
		for (const float S : Samples)
		{
			Sum += S;
		}
		Out.Avg = static_cast<float>(Sum / Samples.Num());
		Out.P50 = PercentileSorted(Samples, 0.50f);
		Out.P99 = PercentileSorted(Samples, 0.99f);
		Out.Max = Samples.Last();
		return Out;
	}
}
