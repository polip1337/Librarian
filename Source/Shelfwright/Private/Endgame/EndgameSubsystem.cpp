#include "Endgame/EndgameSubsystem.h"

#include "Endgame/AtmosphereSubsystem.h"

#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/ProgressionSubsystem.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Sound/SoundWaveProcedural.h"
#include "Zones/ZoneGraphData.h"
#include "Zones/ZoneGraphSubsystem.h"

bool UEndgameSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld();
}

TStatId UEndgameSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEndgameSubsystem, STATGROUP_Tickables);
}

void UEndgameSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FString Error;
	if (!Rules.Load(FZoneGraphData::GetDefaultDataDirectory(), Error))
	{
		UE_LOG(LogShelfwright, Warning, TEXT("Endgame: %s"), *Error);
		return;
	}
	FVector Anchor(200.f, 0.f, 300.f);
	if (const UZoneGraphSubsystem* Zones = InWorld.GetSubsystem<UZoneGraphSubsystem>())
	{
		FVector Found;
		if (Zones->GetZoneAnchor(FName(TEXT("Z1")), Found))
		{
			Anchor = Found + FVector(0.f, 0.f, 180.f);
		}
	}
	AActor* Lamp = InWorld.SpawnActor<AActor>(AActor::StaticClass(), Anchor, FRotator::ZeroRotator);
	RestorationLight = NewObject<UPointLightComponent>(Lamp);
	Lamp->SetRootComponent(RestorationLight);
	RestorationLight->SetMobility(EComponentMobility::Movable);
	RestorationLight->SetCastShadows(false);
	RestorationLight->SetIntensity(0.f);
	RestorationLight->SetSourceRadius(40.f);
	RestorationLight->RegisterComponent();
	Bed = NewObject<USoundWaveProcedural>(this);
	Bed->SetSampleRate(16000);
	Bed->NumChannels = 1;
	Bed->Duration = INDEFINITELY_LOOPING_DURATION;
	Bed->SoundGroup = SOUNDGROUP_Music;
	Bed->bLooping = true;
	BedVoice = UGameplayStatics::SpawnSound2D(&InWorld, Bed, 0.35f, 1.f, 0.f, nullptr, true);
	RefreshMix(false);
	UE_LOG(LogShelfwright, Display, TEXT("Endgame: %d books, %d rows, grade %s"), Rules.TotalBooks(), Rules.TotalRows(), *GetGrade());
}

FString UEndgameSubsystem::GetGrade() const
{
	const float Accuracy = Rules.TotalRows() > 0 ? static_cast<float>(LastValid) / static_cast<float>(Rules.TotalRows()) : 0.f;
	return Rules.GradeFor(LastValid, Accuracy, Elapsed);
}

FString UEndgameSubsystem::GetDoorText() const
{
	if (bAwaitingConfirmation)
	{
		return TEXT("Exit needs confirmation");
	}
	if (!Rules.CanOpen(0) && Mix.Completion < 1.f)
	{
		return TEXT("Exit door closed");
	}
	return Rules.CanOpen(FMath::RoundToInt(Mix.Completion * Rules.TotalBooks())) ? TEXT("Exit door open") : TEXT("Exit door closed");
}

FName UEndgameSubsystem::NearestZone() const
{
	const UZoneGraphSubsystem* Zones = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!Zones || !Pawn)
	{
		return FName(TEXT("Z1"));
	}
	FName Best = FName(TEXT("Z1"));
	double BestDist = TNumericLimits<double>::Max();
	for (int32 Index = 1; Index <= 10; ++Index)
	{
		const FName Id(*FString::Printf(TEXT("Z%d"), Index));
		FVector Anchor;
		if (!Zones->GetZoneAnchor(Id, Anchor))
		{
			continue;
		}
		const double Dist = FVector::DistSquared(Anchor, Pawn->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Id;
		}
	}
	return Best;
}

void UEndgameSubsystem::RefreshMix(bool bChime)
{
	const ULibraryStateSubsystem* Library = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
	const int32 Shelved = Library ? Library->GetShelvedBookCount() : 0;
	LastValid = Library ? Library->GetValidRowCount() : LastValid;
	Mix = Rules.MixFor(Shelved, LastValid, NearestZone(), bChime);
	if (RestorationLight)
	{
		RestorationLight->SetIntensity(2000.f + Mix.Glow * 1500.f + Mix.Restoration * 6000.f);
		RestorationLight->SetLightColor(FLinearColor::LerpUsingHSV(FLinearColor(0.45f, 0.32f, 0.18f), FLinearColor(0.75f, 0.85f, 1.f), Mix.Restoration));
		RestorationLight->SetAttenuationRadius(400.f + Mix.FloorReveal * 2200.f);
	}
}

void UEndgameSubsystem::WriteBed(float DeltaTime)
{
	if (!Bed)
	{
		return;
	}
	const int32 Rate = 16000;
	const int32 Count = FMath::Clamp(FMath::RoundToInt(Rate * DeltaTime), 1, Rate);
	TArray<uint8> Bytes;
	Bytes.SetNumUninitialized(Count * sizeof(int16));
	int16* Samples = reinterpret_cast<int16*>(Bytes.GetData());
	const float Gain = (Mix.Music * 0.25f + (Mix.bChime ? 0.35f : 0.f)) * Mix.ZonePitch;
	const float Tone = 110.f * Mix.ZonePitch * (Mix.bChime ? 4.f : 1.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Phase += Tone / static_cast<float>(Rate);
		if (Phase > 1.f)
		{
			Phase -= 1.f;
		}
		Samples[Index] = static_cast<int16>(FMath::Sin(Phase * 2.f * PI) * Gain * 28000.f);
	}
	Bed->QueueAudio(Bytes.GetData(), Bytes.Num());
}

void UEndgameSubsystem::Tick(float DeltaTime)
{
	if (!Rules.IsLoaded())
	{
		return;
	}
	Elapsed += DeltaTime;
	const int32 Before = LastValid;
	RefreshMix(false);
	const bool bChime = LastValid > Before;
	if (bChime)
	{
		Rules.NotifyValidRows(LastValid);
		Mix.bChime = true;
		UE_LOG(LogShelfwright, Display, TEXT("SW_AUDIO chime valid=%d"), LastValid);
	}
	if (BedVoice)
	{
		BedVoice->SetVolumeMultiplier(Mix.Ambience);
		BedVoice->SetPitchMultiplier(Mix.ZonePitch);
	}
	if (!GetWorld()->GetSubsystem<UAtmosphereSubsystem>() || !GetWorld()->GetSubsystem<UAtmosphereSubsystem>()->HasBed())
	{
		WriteBed(DeltaTime);
	}
	UE_LOG(LogShelfwright, Verbose, TEXT("SW_AUDIO completion=%.3f reverb=%.3f music=%.3f ambience=%.3f zone=%s glow=%.2f dust=%.2f reveal=%.2f"),
		Mix.Completion, Mix.Reverb, Mix.Music, Mix.Ambience, *Mix.Zone.ToString(), Mix.Glow, Mix.Dust, Mix.FloorReveal);
}

bool UEndgameSubsystem::RequestExit(bool bConfirmed)
{
	const ULibraryStateSubsystem* Library = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
	const UProgressionSubsystem* Progression = GetWorld()->GetSubsystem<UProgressionSubsystem>();
	const int32 Shelved = Library ? Library->GetShelvedBookCount() : 0;
	const int32 Valid = Library ? Library->GetValidRowCount() : 0;
	const bool bMagic = Progression && Progression->IsLoaded() && Progression->GetRules().UsedMajorMagic();
	FString Ending;
	FString Error;
	const bool bOk = Rules.TryExit(Valid, Shelved, Elapsed, bMagic, bConfirmed, Ending, Error);
	bAwaitingConfirmation = Error == TEXT("confirm");
	if (bOk)
	{
		LastEnding = Ending;
		bAwaitingConfirmation = false;
		UE_LOG(LogShelfwright, Display, TEXT("SW_EXIT ending=%s valid=%d shelved=%d seconds=%.1f magic=%d exits=%d"),
			*Ending, Valid, Shelved, Elapsed, bMagic ? 1 : 0, Rules.Exits().Num());
	}
	else
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_EXIT blocked=%s"), *Error);
	}
	return bOk;
}

bool UEndgameSubsystem::UseUltimate()
{
	FString Error;
	const bool bOk = Rules.UseUltimate(Error);
	UE_LOG(LogShelfwright, Display, TEXT("SW_ULTIMATE ok=%d error=%s"), bOk ? 1 : 0, *Error);
	return bOk;
}

void UEndgameSubsystem::CaptureSave(UShelfwrightSaveGame* Save) const
{
	if (!Save)
	{
		return;
	}
	Rules.Capture(Save->ExitValidRows, Save->ExitShelvedBooks, Save->ExitElapsed, Save->ExitUsedMagic, Save->ExitEndings,
		Save->AwardedIds, Save->bSpecialStageUnlocked, Save->bUltimateUsed, Save->ElapsedSeconds);
	Save->ElapsedSeconds = Elapsed;
}

void UEndgameSubsystem::ApplySave(const UShelfwrightSaveGame* Save)
{
	if (!Save || Save->Version < 5)
	{
		return;
	}
	Rules.Apply(Save->ExitValidRows, Save->ExitShelvedBooks, Save->ExitElapsed, Save->ExitUsedMagic, Save->ExitEndings,
		Save->AwardedIds, Save->bSpecialStageUnlocked, Save->bUltimateUsed, Save->ElapsedSeconds);
	Elapsed = Save->ElapsedSeconds;
	if (Rules.Exits().Num() > 0)
	{
		LastEnding = Rules.Exits().Last().Ending;
	}
}
