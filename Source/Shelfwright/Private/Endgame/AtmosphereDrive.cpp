#include "Endgame/AtmosphereDrive.h"

int32 FAtmosphereDrive::GlowCap(int32 QualityPreset)
{
	const int32 Caps[] = {8, 24, 64, 128};
	return Caps[FMath::Clamp(QualityPreset, 0, 3)];
}

float FAtmosphereDrive::RateScale(int32 QualityPreset)
{
	const float Scales[] = {0.35f, 0.55f, 0.8f, 1.f};
	return Scales[FMath::Clamp(QualityPreset, 0, 3)];
}

void FAtmosphereDrive::SelectGlows(const TArray<FVector>& RowLocations, const FVector& Viewer, int32 Cap, TArray<int32>& OutIndices)
{
	OutIndices.Reset();
	if (Cap <= 0 || RowLocations.Num() == 0)
	{
		return;
	}
	TArray<int32> Order;
	Order.Reserve(RowLocations.Num());
	for (int32 Index = 0; Index < RowLocations.Num(); ++Index)
	{
		Order.Add(Index);
	}
	Order.Sort([&](int32 A, int32 B)
	{
		return FVector::DistSquared(RowLocations[A], Viewer) < FVector::DistSquared(RowLocations[B], Viewer);
	});
	const int32 Count = FMath::Min(Cap, Order.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutIndices.Add(Order[Index]);
	}
}

float FAtmosphereDrive::ZoneLight(float Restoration)
{
	return Restoration >= 0.5f ? Restoration : 0.f;
}

void FAtmosphereDrive::FillParameters(const FAtmosphereMix& Mix, TArray<TPair<FName, float>>& Out)
{
	Out.Reset();
	Out.Emplace(FName(TEXT("Completion")), Mix.Completion);
	Out.Emplace(FName(TEXT("Reverb")), Mix.Reverb);
	Out.Emplace(FName(TEXT("Music")), Mix.Music);
	Out.Emplace(FName(TEXT("Ambience")), Mix.Ambience);
	Out.Emplace(FName(TEXT("ZonePitch")), Mix.ZonePitch);
	Out.Emplace(FName(TEXT("Chime")), Mix.bChime ? 1.f : 0.f);
}
