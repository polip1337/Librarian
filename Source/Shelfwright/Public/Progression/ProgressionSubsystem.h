#pragma once

#include "CoreMinimal.h"
#include "Progression/ProgressionRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "ProgressionSubsystem.generated.h"

class UShelfwrightSaveGame;

/** World wrapper around FProgressionRules: ceremonies, waystones when a zone opens, save data, and the developer grant. */
UCLASS()
class SHELFWRIGHT_API UProgressionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	FProgressionRules& GetRules() { return Rules; }
	const FProgressionRules& GetRules() const { return Rules; }
	bool IsLoaded() const { return bLoaded; }

	bool NotifyBookcaseComplete(FName Bookcase);
	void DeveloperGrantAbility(FName Ability);
	void CaptureSave(UShelfwrightSaveGame* Save) const;
	void ApplySave(const UShelfwrightSaveGame* Save);

private:
	void PublishAbilities();
	void PollZones();

	FProgressionRules Rules;
	TSet<FName> SeenOpenZones;
	bool bLoaded = false;
	bool bSeededZones = false;
};
