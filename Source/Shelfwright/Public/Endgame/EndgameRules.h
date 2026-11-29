#pragma once

#include "CoreMinimal.h"

/** One exit. The player can leave more than once; each exit is recorded and graded again. */
struct SHELFWRIGHT_API FExitRecord
{
	int32 ValidRows = 0;
	int32 ShelvedBooks = 0;
	float ElapsedSeconds = 0.f;
	bool bUsedMajorMagic = false;
	FString Ending;
};

/** What the generated bed and the zone preset are doing right now. */
struct SHELFWRIGHT_API FAtmosphereMix
{
	float Completion = 0.f;
	float Reverb = 0.f;
	float Music = 0.f;
	float Ambience = 0.f;
	float Glow = 0.f;
	float Dust = 1.f;
	float FloorReveal = 0.f;
	float Restoration = 0.f;
	float ZonePitch = 1.f;
	float ZoneWet = 0.f;
	FName Zone;
	bool bChime = false;
};

/**
 * Door, endings, grade and the four D6 exit scenarios. Numbers come from evaluation.json and achievements.json.
 * Automation calls this without a world.
 */
class SHELFWRIGHT_API FEndgameRules
{
public:
	bool Load(const FString& DataDir, FString& OutError);
	bool IsLoaded() const { return bLoaded; }

	int32 TotalBooks() const { return Books; }
	int32 TotalRows() const { return Rows; }

	bool CanOpen(int32 ShelvedBooks) const;
	bool NeedsConfirmation(int32 ValidRows) const;
	FString EndingFor(int32 ValidRows) const;
	FString GradeFor(int32 ValidRows, float Accuracy, float ElapsedSeconds) const;
	float Score(int32 ValidRows, float Accuracy, float ElapsedSeconds) const;

	/** Records an exit when the door is open. A missing confirmation returns false and writes "confirm". */
	bool TryExit(int32 ValidRows, int32 ShelvedBooks, float ElapsedSeconds, bool bUsedMajorMagic, bool bConfirmed, FString& OutEnding, FString& OutError);

	void NotifyValidRows(int32 ValidRows);
	bool UseUltimate(FString& OutError);

	FAtmosphereMix MixFor(int32 ShelvedBooks, int32 ValidRows, FName Zone, bool bChime) const;

	const TArray<FExitRecord>& Exits() const { return ExitLog; }
	const TArray<FString>& Awards() const { return Awarded; }
	bool IsSpecialUnlocked() const { return bSpecialUnlocked; }
	bool WasUltimateUsed() const { return bUltimateUsed; }
	int32 MaxValidRows() const { return MaxValid; }

	void Capture(TArray<int32>& OutValid, TArray<int32>& OutShelved, TArray<float>& OutElapsed, TArray<bool>& OutMagic, TArray<FString>& OutEndings, TArray<FString>& OutAwards, bool& bOutSpecial, bool& bOutUltimate, float& OutElapsedSeconds) const;
	void Apply(const TArray<int32>& InValid, const TArray<int32>& InShelved, const TArray<float>& InElapsed, const TArray<bool>& InMagic, const TArray<FString>& InEndings, const TArray<FString>& InAwards, bool bInSpecial, bool bInUltimate, float InElapsedSeconds);

private:
	struct FAward
	{
		FString Id;
		FString When;
		int32 ValidRows = -1;
		int32 ShelvedBooks = -1;
		int32 ReachRows = -1;
		float ElapsedLessThan = -1.f;
		int32 Magic = -1;
	};

	bool AlreadyAwarded(const FString& Id) const;
	void Award(const FString& Id, TArray<FString>& OutNew);

	bool bLoaded = false;
	int32 Books = 0;
	int32 Rows = 0;
	float SpeedFullSeconds = 10800.f;
	float WeightValid = 0.7f;
	float WeightAccuracy = 0.2f;
	float WeightSpeed = 0.1f;
	float ReverbMin = 0.f;
	float ReverbMax = 1.f;
	float MusicMin = 0.f;
	float MusicMax = 1.f;
	float AmbienceMin = 0.f;
	float AmbienceMax = 1.f;
	float GlowScale = 1.f;
	TArray<TPair<float, FString>> Grades;
	TMap<FName, TPair<float, float>> ZonePresets;
	TArray<FAward> AwardTable;
	TArray<FExitRecord> ExitLog;
	TArray<FString> Awarded;
	int32 MaxValid = 0;
	bool bSpecialUnlocked = false;
	bool bUltimateUsed = false;
	float ElapsedCarry = 0.f;
};
