#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AtmosphereSubsystem.generated.h"

class UAudioComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;

/** MetaSound bed and the Niagara row, dust, floor and zone effects. */
UCLASS()
class SHELFWRIGHT_API UAtmosphereSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool HasBed() const { return BedVoice != nullptr; }
	int32 GetGlowCount() const { return Glows.Num(); }
	int32 GetZoneCount() const { return Zones.Num(); }
	float GetFrameMs() const { return FrameMs; }
	FString GetGpuName() const;

private:
	int32 QualityPreset() const;

	UPROPERTY()
	TObjectPtr<USoundBase> Bed;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BedVoice;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> RowGlow;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> DustSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> FloorSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> ZoneSystem;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Dust;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Floor;

	UPROPERTY()
	TArray<TObjectPtr<UNiagaraComponent>> Zones;

	TArray<FName> ZoneIds;

	TMap<TWeakObjectPtr<AActor>, TObjectPtr<UNiagaraComponent>> Glows;
	TMap<FName, FName> RowZone;
	TMap<FName, int32> ZoneTotals;
	float FrameMs = 0.f;
	float LastCompletion = 0.f;
};
