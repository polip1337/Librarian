#include "Endgame/AtmosphereSubsystem.h"

#include "Components/AudioComponent.h"
#include "Endgame/AtmosphereDrive.h"
#include "Endgame/EndgameSubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Flow/ShelfwrightFlowSubsystem.h"
#include "Flow/ShelfwrightUserSettings.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Shelfwright.h"
#include "Shelving/ShelfRow.h"
#include "Sound/SoundBase.h"
#include "Zones/ZoneGraphSubsystem.h"

bool UAtmosphereSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

TStatId UAtmosphereSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAtmosphereSubsystem, STATGROUP_Tickables);
}

FString UAtmosphereSubsystem::GetGpuName() const
{
	return FPlatformMisc::GetPrimaryGPUBrand();
}

int32 UAtmosphereSubsystem::QualityPreset() const
{
	if (const UShelfwrightFlowSubsystem* Flow = GetWorld()->GetSubsystem<UShelfwrightFlowSubsystem>())
	{
		if (const UShelfwrightUserSettings* Settings = Flow->GetSettings())
		{
			return Settings->QualityPreset;
		}
	}
	return 2;
}

void UAtmosphereSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Bed = LoadObject<USoundBase>(nullptr, TEXT("/Game/Shelfwright/Audio/MS_LibraryBed.MS_LibraryBed"));
	RowGlow = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Shelfwright/FX/NS_RowGlow.NS_RowGlow"));
	DustSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Shelfwright/FX/NS_Dust.NS_Dust"));
	FloorSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Shelfwright/FX/NS_FloorReveal.NS_FloorReveal"));
	ZoneSystem = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Shelfwright/FX/NS_ZoneRestore.NS_ZoneRestore"));
	if (Bed)
	{
		BedVoice = UGameplayStatics::SpawnSound2D(&InWorld, Bed, 0.4f, 1.f, 0.f, nullptr, true, false);
	}
	if (const UZoneGraphSubsystem* Graph = InWorld.GetSubsystem<UZoneGraphSubsystem>())
	{
		for (const FPlacedRow& Row : Graph->GetGraph().Rows)
		{
			RowZone.Add(Row.Id, Row.Zone);
			ZoneTotals.FindOrAdd(Row.Zone)++;
		}
		for (const FPlacedZone& Zone : Graph->GetGraph().Zones)
		{
			if (!ZoneSystem)
			{
				break;
			}
			UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(&InWorld, ZoneSystem, Zone.Anchor + FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None, true);
			if (Component)
			{
				Component->SetVariableFloat(TEXT("User.Restoration"), 0.f);
				Zones.Add(Component);
				ZoneIds.Add(Zone.Id);
			}
		}
	}
	const FVector Origin = FVector(200.f, 0.f, 80.f);
	if (DustSystem)
	{
		Dust = UNiagaraFunctionLibrary::SpawnSystemAtLocation(&InWorld, DustSystem, Origin, FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None, true);
	}
	if (FloorSystem)
	{
		Floor = UNiagaraFunctionLibrary::SpawnSystemAtLocation(&InWorld, FloorSystem, Origin, FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None, true);
	}
	UE_LOG(LogShelfwright, Display, TEXT("SW_FX bed=%d glow=%d dust=%d floor=%d zones=%d gpu=%s"),
		Bed ? 1 : 0, RowGlow ? 1 : 0, Dust ? 1 : 0, Floor ? 1 : 0, Zones.Num(), *GetGpuName());
}

void UAtmosphereSubsystem::Tick(float DeltaTime)
{
	FrameMs = FrameMs * 0.9f + DeltaTime * 1000.f * 0.1f;
	const UEndgameSubsystem* Endgame = GetWorld()->GetSubsystem<UEndgameSubsystem>();
	if (!Endgame || !Endgame->IsLoaded())
	{
		return;
	}
	const FAtmosphereMix& Mix = Endgame->GetMix();
	const int32 Preset = QualityPreset();
	const float Scale = FAtmosphereDrive::RateScale(Preset);
	if (IConsoleVariable* NiagaraQuality = IConsoleManager::Get().FindConsoleVariable(TEXT("fx.Niagara.QualityLevel")))
	{
		NiagaraQuality->Set(Preset, ECVF_SetByGameSetting);
	}
	if (BedVoice)
	{
		TArray<TPair<FName, float>> Parameters;
		FAtmosphereDrive::FillParameters(Mix, Parameters);
		for (const TPair<FName, float>& Parameter : Parameters)
		{
			BedVoice->SetFloatParameter(Parameter.Key, Parameter.Value);
		}
		BedVoice->SetVolumeMultiplier(FMath::Max(0.05f, Mix.Ambience) * Scale);
	}
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const FVector Viewer = Pawn ? Pawn->GetActorLocation() : FVector(200.f, 0.f, 160.f);
	if (Dust)
	{
		Dust->SetWorldLocation(Viewer);
		Dust->SetVariableFloat(TEXT("User.SpawnRate"), Mix.Dust * 40.f * Scale);
	}
	if (Floor)
	{
		const float Reveal = FMath::Max(0.f, Mix.Completion - LastCompletion);
		LastCompletion = Mix.Completion;
		Floor->SetWorldLocation(Viewer - FVector(0.f, 0.f, 80.f));
		Floor->SetVariableFloat(TEXT("User.Reveal"), (Mix.FloorReveal + Reveal * 8.f) * Scale);
	}

	TArray<AShelfRow*> ValidRows;
	TArray<FVector> Locations;
	TMap<FName, int32> ZoneValid;
	for (TActorIterator<AShelfRow> It(GetWorld()); It; ++It)
	{
		if (!It->IsRowValid())
		{
			continue;
		}
		ValidRows.Add(*It);
		Locations.Add(It->GetActorLocation());
		if (const FName* Zone = RowZone.Find(It->RowId))
		{
			ZoneValid.FindOrAdd(*Zone)++;
		}
	}
	TArray<int32> Chosen;
	FAtmosphereDrive::SelectGlows(Locations, Viewer, FAtmosphereDrive::GlowCap(Preset), Chosen);
	TSet<AActor*> Keep;
	for (int32 Index : Chosen)
	{
		AShelfRow* Row = ValidRows[Index];
		Keep.Add(Row);
		if (!Glows.Contains(Row) && RowGlow)
		{
			UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAttached(RowGlow, Row->GetRootComponent(), NAME_None, FVector(0.f, 0.f, 30.f), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
			if (Component)
			{
				Component->SetVariableLinearColor(TEXT("User.Color"), FLinearColor(0.25f, 0.45f, 1.f));
				Glows.Add(Row, Component);
			}
		}
	}
	for (auto It = Glows.CreateIterator(); It; ++It)
	{
		if (!Keep.Contains(It.Key().Get()))
		{
			if (It.Value())
			{
				It.Value()->DestroyComponent();
			}
			It.RemoveCurrent();
		}
	}
	for (int32 Index = 0; Index < Zones.Num(); ++Index)
	{
		const FName ZoneId = ZoneIds.IsValidIndex(Index) ? ZoneIds[Index] : NAME_None;
		const int32 Total = ZoneTotals.FindRef(ZoneId);
		const float Restoration = Total > 0 ? static_cast<float>(ZoneValid.FindRef(ZoneId)) / static_cast<float>(Total) : 0.f;
		if (Zones[Index])
		{
			Zones[Index]->SetVariableFloat(TEXT("User.Dust"), (1.f - Restoration) * Scale);
			Zones[Index]->SetVariableFloat(TEXT("User.Light"), FAtmosphereDrive::ZoneLight(Restoration) * Scale);
		}
	}
}
