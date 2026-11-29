#pragma once

#include "CoreMinimal.h"
#include "Achievements/AchievementBackend.h"
#include "Achievements/AchievementRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "AchievementSubsystem.generated.h"

/** Per-slot board. The local backend is used whenever Steam is compiled out. */
UCLASS()
class SHELFWRIGHT_API UAchievementSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	FAchievementRules& GetRules() { return Rules; }
	const FAchievementRules& GetRules() const { return Rules; }
	IAchievementBackend& GetBackend() { return *Backend; }
	void Lines(TArray<FAchievementLine>& Out) const { Rules.Lines(Out); }
	void NoteCuriosity(FName Id);
	void CaptureSave(class UShelfwrightSaveGame* Save) const;
	void ApplySave(const class UShelfwrightSaveGame* Save);

private:
	void Publish(const TArray<FString>& Fresh);

	FAchievementRules Rules;
	TUniquePtr<IAchievementBackend> Backend;
	TArray<FName> Curiosities;
	int32 SeenValid = -1;
	int32 SeenMinors = -1;
	int32 SeenZones = -1;
	int32 SeenKeystones = -1;
	int32 SeenCuriosities = -1;
	uint32 SeenSpells = 0;
};
