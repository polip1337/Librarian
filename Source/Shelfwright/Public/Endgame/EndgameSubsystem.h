#pragma once

#include "CoreMinimal.h"
#include "Endgame/EndgameRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "EndgameSubsystem.generated.h"

class UAudioComponent;
class UPointLightComponent;
class USoundWaveProcedural;

/** Live grade, exit door, generated bed and the restoration light. */
UCLASS()
class SHELFWRIGHT_API UEndgameSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	FEndgameRules& GetRules() { return Rules; }
	const FEndgameRules& GetRules() const { return Rules; }
	const FAtmosphereMix& GetMix() const { return Mix; }
	float GetElapsedSeconds() const { return Elapsed; }
	bool IsLoaded() const { return Rules.IsLoaded(); }
	FString GetGrade() const;
	FString GetDoorText() const;
	FString GetLastEnding() const { return LastEnding; }
	bool IsAwaitingConfirmation() const { return bAwaitingConfirmation; }

	/** Uses the live shelved and valid counts. */
	bool RequestExit(bool bConfirmed);
	bool UseUltimate();
	void CaptureSave(class UShelfwrightSaveGame* Save) const;
	void ApplySave(const class UShelfwrightSaveGame* Save);

private:
	void RefreshMix(bool bChime);
	void WriteBed(float DeltaTime);
	FName NearestZone() const;

	FEndgameRules Rules;
	FAtmosphereMix Mix;
	float Elapsed = 0.f;
	int32 LastValid = 0;
	FString LastEnding;
	bool bAwaitingConfirmation = false;
	float Phase = 0.f;

	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> Bed;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BedVoice;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RestorationLight;
};
