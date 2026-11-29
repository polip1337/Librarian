// M3 scenario of the in-game self test (-SWSelfTest=M3, map ending in L_Books). See SelfTest.h.
#include "Dev/SelfTest.h"

#include "Bench/BenchStats.h"
#include "Books/Book.h"
#include "Books/BookStoreSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Core/ShelfwrightSaveGame.h"
#include "Data/BookCatalogSubsystem.h"
#include "Dev/BookHall.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/App.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Player/HandStackComponent.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Shelving/ShelfRow.h"
#include "UObject/Package.h"

namespace
{
	constexpr int32 ExpectedBooks = 3072;
	constexpr int32 ExpectedRows = 400;
	constexpr double WalkSpeedCmPerSecond = 450.0;
	constexpr int32 LaneCount = 10;
	constexpr int32 FirstLaneColumn = 4;
	constexpr double LaneLength = 1500.0;
	constexpr double LaneShift = 300.0;
	constexpr double LaneStartOffsetY = 1350.0;
	constexpr float WalkBudgetP99Ms = 16.7f;
	constexpr int32 MaxAwakeBodies = 300;
	constexpr double RoundTripToleranceCm = 1.0;
	constexpr int32 ClusterSlots = 8;
	constexpr int32 ClusterAttempts = 3;
	constexpr double ClusterSeparationCm = 400.0;
	const TCHAR* const SaveSlotName = TEXT("SelfTestM3");

	void SWLogM3(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}

	FString Ms(float Value)
	{
		return FString::Printf(TEXT("%.3f"), Value);
	}

	void Shuffle(TArray<int32>& Values, FRandomStream& Stream)
	{
		for (int32 i = Values.Num() - 1; i > 0; --i)
		{
			Values.Swap(i, Stream.RandRange(0, i));
		}
	}

	uint32 TextHash(const FString& Text)
	{
		return FCrc::StrCrc32(*Text);
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------------------------

UBookStoreSubsystem* UShelfwrightSelfTestSubsystem::GetStore() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBookStoreSubsystem>() : nullptr;
}

ABookHall* UShelfwrightSelfTestSubsystem::GetHall() const
{
	return HallActor.Get();
}

UShelfwrightSelfTestSubsystem::FStoreSnapshot UShelfwrightSelfTestSubsystem::TakeSnapshot() const
{
	FStoreSnapshot Snapshot;
	const UBookStoreSubsystem* Store = GetStore();
	if (!Store)
	{
		return Snapshot;
	}

	Snapshot.LoosePositions.SetNumZeroed(Store->NumRecords());
	Snapshot.LooseRealised.SetNumZeroed(Store->NumRecords());
	uint32 Hash = 0;
	TArray<FString> HeldIds;
	for (int32 i = 0; i < Store->NumRecords(); ++i)
	{
		const FBookRecord& Record = Store->GetRecord(i);
		Hash = HashCombine(Hash, TextHash(Record.Id.SeriesId.ToString()));
		Hash = HashCombine(Hash, ::GetTypeHash(Record.Id.Volume));
		Hash = HashCombine(Hash, ::GetTypeHash(static_cast<int32>(Record.State)));
		Hash = HashCombine(Hash, TextHash(Record.RowId.ToString()));
		Hash = HashCombine(Hash, ::GetTypeHash(Record.Slot));
		switch (Record.State)
		{
		case EBookState::Loose:
			++Snapshot.Loose;
			Snapshot.LoosePositions[i] = Store->GetCurrentTransform(i).GetLocation();
			Snapshot.LooseRealised[i] = Record.PoolIndex != INDEX_NONE ? 1 : 0;
			break;
		case EBookState::Held:
			++Snapshot.Held;
			break;
		case EBookState::Shelved:
			++Snapshot.Shelved;
			break;
		default:
			break;
		}
	}
	Snapshot.RecordHash = Hash;

	if (const AShelfwrightCharacter* Player = GetPlayer())
	{
		if (Player->HandStack)
		{
			for (const TObjectPtr<ABook>& Book : Player->HandStack->Stack)
			{
				HeldIds.Add(Book ? Book->BookId.ToString() : FString(TEXT("null")));
			}
		}
	}
	Snapshot.HeldStack = FString::Join(HeldIds, TEXT(","));

	if (const ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>())
	{
		Snapshot.ValidRows = State->GetValidRowCount();
		uint32 RowHash = 0;
		State->ForEachRow([&RowHash](AShelfRow& Row)
		{
			RowHash = HashCombine(RowHash, TextHash(Row.RowId.ToString()));
			for (int32 Slot = 0; Slot < Row.Capacity; ++Slot)
			{
				if (Row.IsSlotFilled(Slot))
				{
					RowHash = HashCombine(RowHash, ::GetTypeHash(Slot));
					RowHash = HashCombine(RowHash, TextHash(Row.PlacedIds[Slot].ToString()));
				}
			}
		});
		Snapshot.RowHash = RowHash;
	}
	return Snapshot;
}

FString UShelfwrightSelfTestSubsystem::DescribeSnapshot(const FStoreSnapshot& Snapshot) const
{
	return FString::Printf(TEXT("loose=%d held=%d shelved=%d valid_rows=%d record_hash=%08x row_hash=%08x stack=[%s]"),
		Snapshot.Loose, Snapshot.Held, Snapshot.Shelved, Snapshot.ValidRows, Snapshot.RecordHash, Snapshot.RowHash, *Snapshot.HeldStack);
}

FString UShelfwrightSelfTestSubsystem::CompareSnapshots(const FStoreSnapshot& Before, const FStoreSnapshot& After, double ToleranceCm, double& OutMaxDeviation) const
{
	OutMaxDeviation = 0.0;
	FString Why;
	auto Add = [&Why](const FString& Text)
	{
		Why += (Why.IsEmpty() ? TEXT("") : TEXT("; ")) + Text;
	};

	if (Before.Loose != After.Loose || Before.Held != After.Held || Before.Shelved != After.Shelved)
	{
		Add(FString::Printf(TEXT("counts differ (before %d/%d/%d, after %d/%d/%d loose/held/shelved)"),
			Before.Loose, Before.Held, Before.Shelved, After.Loose, After.Held, After.Shelved));
	}
	if (Before.RecordHash != After.RecordHash)
	{
		Add(TEXT("record hash (id, state, row, slot) differs"));
	}
	if (Before.RowHash != After.RowHash)
	{
		Add(TEXT("row id arrays differ"));
	}
	if (Before.ValidRows != After.ValidRows)
	{
		Add(FString::Printf(TEXT("valid rows %d vs %d"), Before.ValidRows, After.ValidRows));
	}
	if (Before.HeldStack != After.HeldStack)
	{
		Add(FString::Printf(TEXT("hand stack [%s] vs [%s]"), *Before.HeldStack, *After.HeldStack));
	}

	int32 TooFar = 0;
	double NearMax = 0.0;
	double FarMax = 0.0;
	int32 NearCount = 0;
	int32 FarCount = 0;
	if (Before.LoosePositions.Num() == After.LoosePositions.Num())
	{
		for (int32 i = 0; i < Before.LoosePositions.Num(); ++i)
		{
			const FVector& A = Before.LoosePositions[i];
			const FVector& B = After.LoosePositions[i];
			if (A.IsZero() && B.IsZero())
			{
				continue;
			}
			const double Deviation = FVector::Dist(A, B);
			OutMaxDeviation = FMath::Max(OutMaxDeviation, Deviation);
			const bool bNear = After.LooseRealised.IsValidIndex(i) && After.LooseRealised[i] != 0;
			(bNear ? NearMax : FarMax) = FMath::Max(bNear ? NearMax : FarMax, Deviation);
			++(bNear ? NearCount : FarCount);
			TooFar += (Deviation > ToleranceCm) ? 1 : 0;
		}
	}
	else
	{
		Add(TEXT("record count differs"));
	}
	SWLogM3(FString::Printf(TEXT("roundtrip_loose_deviation near_books=%d near_max_cm=%.4f far_books=%d far_max_cm=%.4f"), NearCount, NearMax, FarCount, FarMax));
	if (TooFar > 0)
	{
		Add(FString::Printf(TEXT("%d loose books moved more than %.1f cm (max %.2f cm)"), TooFar, ToleranceCm, OutMaxDeviation));
	}
	return Why;
}

FVector UShelfwrightSelfTestSubsystem::WalkPoint(double Distance, double& OutYaw) const
{
	const ABookHall* Hall = HallActor.Get();
	const FVector Origin = Hall ? Hall->GetActorLocation() : FVector::ZeroVector;
	const double Stride = LaneLength + LaneShift;
	const double Total = LaneCount * LaneLength + (LaneCount - 1) * LaneShift;
	const double D = FMath::Clamp(Distance, 0.0, Total);
	const int32 Lane = FMath::Min(FMath::FloorToInt32(static_cast<float>(D / Stride)), LaneCount - 1);
	const double R = D - Lane * Stride;
	const double LaneX = Origin.X - 150.0 - 300.0 * (FirstLaneColumn + Lane);
	const double Y0 = Origin.Y + LaneStartOffsetY;
	const bool bUp = (Lane % 2) == 0;
	if (R <= LaneLength)
	{
		OutYaw = bUp ? 90.0 : -90.0;
		return FVector(LaneX, bUp ? Y0 + R : Y0 + LaneLength - R, HallFloorZ);
	}
	OutYaw = 180.0;
	return FVector(LaneX - (R - LaneLength), bUp ? Y0 + LaneLength : Y0, HallFloorZ);
}

void UShelfwrightSelfTestSubsystem::BeginWalk()
{
	WalkTime = 0.0;
	bWalking = true;
	WalkFrames.Reset();
	WalkFrameInfo.Reset();
	WalkSwapsPrevious = 0;
	WalkRealisedMax = 0;
	WalkAwakeMax = 0;
	WalkSwapFrameMax = 0.f;
	WalkSwapFrames = 0;
	LastSwapsTotal = GetStore() ? GetStore()->SwapsTotal() : 0;
	if (AShelfwrightCharacter* Player = GetPlayer())
	{
		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Flying);
			Movement->StopMovementImmediately();
		}
	}
}

void UShelfwrightSelfTestSubsystem::TickWalk(float DeltaTime)
{
	AShelfwrightCharacter* Player = GetPlayer();
	const UBookStoreSubsystem* Store = GetStore();
	if (!bWalking || !Player || !Store)
	{
		return;
	}
	WalkTime += DeltaTime;
	double Yaw = 0.0;
	const FVector Point = WalkPoint(WalkTime * WalkSpeedCmPerSecond, Yaw);
	const float HalfHeight = Player->GetCapsuleComponent() ? Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
	Player->SetActorLocation(FVector(Point.X, Point.Y, HallFloorZ + HalfHeight), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* Controller = Player->GetController())
	{
		Controller->SetControlRotation(FRotator(-4.0, Yaw, 0.0));
	}
	Player->SetActorRotation(FRotator(0.0, Yaw, 0.0));

	const float FrameMs = static_cast<float>(FApp::GetDeltaTime() * 1000.0);
	WalkFrames.Add(FrameMs);
	FWalkFrameInfo Info;
	Info.Seconds = static_cast<float>(WalkTime);
	Info.Realised = Store->RealisedBookCount();
	Info.SwapsThisFrame = Store->SwapsTotal() - LastSwapsTotal;
	Info.SwapsPreviousFrame = WalkSwapsPrevious;
	WalkSwapsPrevious = Info.SwapsThisFrame;
	WalkFrameInfo.Add(Info);
	WalkRealisedMax = FMath::Max(WalkRealisedMax, Store->RealisedBookCount());
	WalkAwakeMax = FMath::Max(WalkAwakeMax, Store->AwakeBodyCount());
	if (Store->SwapsTotal() != LastSwapsTotal)
	{
		LastSwapsTotal = Store->SwapsTotal();
		++WalkSwapFrames;
		WalkSwapFrameMax = FMath::Max(WalkSwapFrameMax, FrameMs);
	}
}

void UShelfwrightSelfTestSubsystem::AddCsvRow(const TCHAR* Phase, const FBenchStats& Stats, int32 RealisedMax, int32 AwakeMax, float PickupHitch, const FString& Extra)
{
	CsvRows.Add(FString::Printf(TEXT("hall,%s,%d,%s,%s,%s,%s,%d,%d,%s,%s"), Phase, Stats.Count, *Ms(Stats.Avg), *Ms(Stats.P50),
		*Ms(Stats.P99), *Ms(Stats.Max), RealisedMax, AwakeMax, *Ms(PickupHitch), *Extra));
}

void UShelfwrightSelfTestSubsystem::EndWalk(const TCHAR* Phase)
{
	bWalking = false;
	const FBenchStats Stats = ShelfwrightBench::ComputeStats(WalkFrames);
	const FString Prefix = FString(Phase) == TEXT("walk") ? TEXT("walk") : TEXT("full");
	SWLogM3(FString::Printf(TEXT("%s_frames=%d %s_avg_ms=%.3f %s_p50_ms=%.3f %s_p99_ms=%.3f %s_max_ms=%.3f"),
		*Prefix, Stats.Count, *Prefix, Stats.Avg, *Prefix, Stats.P50, *Prefix, Stats.P99, *Prefix, Stats.Max));
	SWLogM3(FString::Printf(TEXT("%s_realised_max=%d %s_awake_max=%d %s_swap_frames=%d %s_swap_frame_max_ms=%.3f"),
		*Prefix, WalkRealisedMax, *Prefix, WalkAwakeMax, *Prefix, WalkSwapFrames, *Prefix, WalkSwapFrameMax));

	// The 3 slowest frames with what the store did in them, so a swap burst can be told from a cold start.
	TArray<int32> Order;
	for (int32 i = 0; i < WalkFrames.Num(); ++i)
	{
		Order.Add(i);
	}
	Order.Sort([this](int32 A, int32 B) { return WalkFrames[A] > WalkFrames[B]; });
	for (int32 Rank = 0; Rank < FMath::Min(3, Order.Num()); ++Rank)
	{
		const int32 i = Order[Rank];
		const FWalkFrameInfo& Info = WalkFrameInfo[i];
		SWLogM3(FString::Printf(TEXT("%s_slow_frame rank=%d index=%d t=%.2f s ms=%.3f realised=%d swaps_this_frame=%d swaps_previous_frame=%d"),
			*Prefix, Rank + 1, i, Info.Seconds, WalkFrames[i], Info.Realised, Info.SwapsThisFrame, Info.SwapsPreviousFrame));
	}

	// Warm-up: the first WarmUpSeconds of the phase are also reported on their own and left out of the steady numbers.
	TArray<float> Steady;
	float WarmUpMax = 0.f;
	int32 WarmUpFrames = 0;
	for (int32 i = 0; i < WalkFrames.Num(); ++i)
	{
		if (WalkFrameInfo[i].Seconds < WarmUpSeconds)
		{
			WarmUpMax = FMath::Max(WarmUpMax, WalkFrames[i]);
			++WarmUpFrames;
		}
		else
		{
			Steady.Add(WalkFrames[i]);
		}
	}
	const FBenchStats SteadyStats = ShelfwrightBench::ComputeStats(Steady);
	SWLogM3(FString::Printf(TEXT("%s_warmup_frames=%d %s_warmup_max_ms=%.3f %s_steady_frames=%d %s_steady_avg_ms=%.3f %s_steady_p99_ms=%.3f %s_steady_max_ms=%.3f"),
		*Prefix, WarmUpFrames, *Prefix, WarmUpMax, *Prefix, SteadyStats.Count, *Prefix, SteadyStats.Avg, *Prefix, SteadyStats.P99, *Prefix, SteadyStats.Max));

	AddCsvRow(Phase, Stats, WalkRealisedMax, WalkAwakeMax, 0.f,
		FString::Printf(TEXT("swap_frames=%d;swap_frame_max_ms=%.3f;walk_seconds=%.1f"), WalkSwapFrames, WalkSwapFrameMax, WalkTime));
	if (Prefix == TEXT("walk"))
	{
		WalkP99 = Stats.P99;
	}
}

void UShelfwrightSelfTestSubsystem::AimDownAt(const FVector& Target)
{
	AShelfwrightCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	constexpr double Height = 100.0;
	constexpr double PitchDegrees = -89.0;
	constexpr double YawDegrees = 0.0;
	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Flying);
		Movement->StopMovementImmediately();
	}
	// Pitch -89 is not exactly vertical: step back along the view direction so the ray still crosses Target.
	const FVector Forward = FRotator(0.0, YawDegrees, 0.0).Vector();
	const double Back = Height / FMath::Tan(FMath::DegreesToRadians(-PitchDegrees));
	const FVector DesiredEye = Target - Forward * Back + FVector(0.0, 0.0, Height);
	Player->SetActorLocation(DesiredEye, false, nullptr, ETeleportType::TeleportPhysics);
	Player->SetActorLocation(Player->GetActorLocation() + (DesiredEye - Player->GetEyeLocation()), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* Controller = Player->GetController())
	{
		Controller->SetControlRotation(FRotator(PitchDegrees, YawDegrees, 0.0));
	}
	Player->SetActorRotation(FRotator(0.0, YawDegrees, 0.0));
}

void UShelfwrightSelfTestSubsystem::AimAtRowSlot(const AShelfRow& HallRow, int32 SlotIndex, double StandDistance)
{
	const FVector Slot = HallRow.GetSlotWorldLocation(SlotIndex);
	PlacePlayer(Slot + HallRow.GetActorForwardVector() * StandDistance, HallFloorZ, Slot);
}

// ---------------------------------------------------------------------------------------------------------------
// The scenario
// ---------------------------------------------------------------------------------------------------------------

void UShelfwrightSelfTestSubsystem::BuildStepsM3()
{
	// 1. Find the hall and the player, log the starting numbers.
	AddStep(TEXT("hall stats"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		if (!Player)
		{
			Err = TEXT("no AShelfwrightCharacter as player pawn (is the game mode AShelfwrightGameMode?)");
			return false;
		}
		const FString MapName = GetWorld()->GetMapName();
		if (!MapName.EndsWith(TEXT("L_Books")))
		{
			Err = FString::Printf(TEXT("wrong level %s, expected /Game/Shelfwright/Maps/L_Books"), *MapName);
			return false;
		}
		for (TActorIterator<ABookHall> It(GetWorld()); It; ++It)
		{
			HallActor = *It;
			break;
		}
		const ABookHall* Hall = HallActor.Get();
		const UBookStoreSubsystem* Store = GetStore();
		if (!Hall || !Store)
		{
			Err = TEXT("no ABookHall in the level, or no book store subsystem");
			return false;
		}
		HallFloorZ = Hall->GetFloorZ();
		StartLocation = Player->GetActorLocation();
		MeasuredRecords = Store->NumRecords();
		const ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
		SWLogM3(FString::Printf(TEXT("hall records=%d loose=%d rows=%d realised=%d pool_free=%d groups=%d floor_z=%.1f"),
			Store->NumRecords(), Store->CountByState(EBookState::Loose), State ? State->GetRowCount() : -1,
			Store->RealisedBookCount(), Store->PoolFree(), Store->GroupCount(), HallFloorZ));
		if (Store->NumRecords() != ExpectedBooks)
		{
			Err = FString::Printf(TEXT("records=%d, expected %d"), Store->NumRecords(), ExpectedBooks);
			return false;
		}
		FString ColourReport;
		const bool bColoursOk = Store->CheckFarInstanceColours(50, ColourReport);
		SWLogM3(FString::Printf(TEXT("ism_colour_check=%s %s"), bColoursOk ? TEXT("PASS") : TEXT("FAIL"), *ColourReport));
		if (!bColoursOk)
		{
			Failures.Add(FString::Printf(TEXT("ism_colour_check failed: %s"), *ColourReport));
		}
		return true;
	});

	// 2. Walk through the hall (all books loose).
	AddStep(TEXT("walk: go to the start of the path"), 1.5f, [this](FString&)
	{
		double Yaw = 0.0;
		const FVector Start = WalkPoint(0.0, Yaw);
		PlacePlayer(FVector(Start.X, Start.Y, 0.0), HallFloorZ, FVector(Start.X, Start.Y + 500.0, HallFloorZ + 150.0));
		return true;
	});
	AddStep(TEXT("walk: 40 s at 450 cm/s"), 40.5f, [this](FString&)
	{
		BeginWalk();
		PerFrame = [this](float DeltaTime) { TickWalk(DeltaTime); };
		return true;
	});
	AddStep(TEXT("walk: results"), 0.f, [this](FString&)
	{
		EndWalk(TEXT("walk"));
		return true;
	});
	AddShot(TEXT("01_hall_overview.png"), [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		const ABookHall* Hall = GetHall();
		const FBox2D Bounds = Hall->GetHallBounds();
		const FVector2D Centre = (Bounds.Min + Bounds.Max) * 0.5;
		const FVector Camera(Centre.X + 2300.0, Centre.Y, HallFloorZ + 4200.0);
		const FVector Target(Centre.X, Centre.Y, HallFloorZ);
		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Flying);
			Movement->StopMovementImmediately();
		}
		Player->SetActorLocation(Camera - FVector(0.0, 0.0, Player->EyeHeight - 88.0), false, nullptr, ETeleportType::TeleportPhysics);
		const FRotator Look = (Target - Camera).Rotation();
		Player->GetController()->SetControlRotation(Look);
		Player->SetActorRotation(FRotator(0.0, Look.Yaw, 0.0));
		return true;
	});
	AddShot(TEXT("02_walk_aisle.png"), [this](FString&)
	{
		const FVector Origin = GetHall()->GetActorLocation();
		const double X = Origin.X - 150.0 - 300.0 * 6.0;
		const double Y = Origin.Y + 2000.0;
		PlacePlayer(FVector(X, Y, 0.0), HallFloorZ, FVector(X + 40.0, Y + 800.0, HallFloorZ + 150.0));
		return true;
	});

	// 3. Pick up one loose book at scale and shelve it with the real functions.
	AddStep(TEXT("pickup: go to the nearest loose book"), 1.0f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		const UBookStoreSubsystem* Store = GetStore();
		const FVector Here = Player->GetActorLocation();
		double BestDistance = TNumericLimits<double>::Max();
		PickupRecord = INDEX_NONE;
		for (int32 i = 0; i < Store->NumRecords(); ++i)
		{
			if (Store->GetRecord(i).State != EBookState::Loose)
			{
				continue;
			}
			const double Distance = FVector::DistSquared2D(Store->GetCurrentTransform(i).GetLocation(), Here);
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				PickupRecord = i;
			}
		}
		if (PickupRecord == INDEX_NONE)
		{
			Err = TEXT("no loose book");
			return false;
		}
		const FVector Target = Store->GetCurrentTransform(PickupRecord).GetLocation();
		AimDownAt(Target);
		return true;
	});
	AddStep(TEXT("pickup: PickUpAimed, measure 90 frames"), 3.0f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		UBookStoreSubsystem* Store = GetStore();
		const ABook* Book = Store->GetRecord(PickupRecord).Actor.Get();
		if (!Book)
		{
			Err = FString::Printf(TEXT("%s is not realised as an actor after waiting"), *Store->GetRecord(PickupRecord).Id.ToString());
			return false;
		}
		AimDownAt(Book->GetActorLocation());
		PickupFrames.Reset();
		PerFrame = [this](float)
		{
			if (PickupFrames.Num() < 90)
			{
				PickupFrames.Add(static_cast<float>(FApp::GetDeltaTime() * 1000.0));
			}
		};
		if (!Player->PickUpAimed())
		{
			Err = FString::Printf(TEXT("PickUpAimed picked nothing up (target %s)"), *Store->GetRecord(PickupRecord).Id.ToString());
			return false;
		}
		// Whichever book the trace hit is the book that was picked up; the rest of the step follows that record.
		const ABook* Picked = Player->HandStack->Top();
		const int32 PickedRecord = Picked ? Store->FindRecord(Picked->BookId) : INDEX_NONE;
		if (PickedRecord == INDEX_NONE || Store->GetRecord(PickedRecord).State != EBookState::Held || Player->HandStack->Num() != 1)
		{
			Err = TEXT("the picked-up book is not Held in the store or the hand stack is not 1");
			return false;
		}
		if (PickedRecord != PickupRecord)
		{
			SWLogM3(FString::Printf(TEXT("pickup: the trace hit %s instead of the target %s; continuing with the book that was picked up"),
				*Store->GetRecord(PickedRecord).Id.ToString(), *Store->GetRecord(PickupRecord).Id.ToString()));
			PickupRecord = PickedRecord;
		}
		return true;
	});
	AddStep(TEXT("pickup: PlaceAimed in its row"), 0.5f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		UBookStoreSubsystem* Store = GetStore();
		const FBenchStats Stats = ShelfwrightBench::ComputeStats(PickupFrames);
		PickupHitchMs = Stats.Max;
		SWLogM3(FString::Printf(TEXT("pickup_hitch_max_ms=%.3f frames=%d avg_ms=%.3f"), PickupHitchMs, Stats.Count, Stats.Avg));
		AddCsvRow(TEXT("pickup"), Stats, Store->RealisedBookCount(), Store->AwakeBodyCount(), PickupHitchMs, TEXT("frames_after_pickup=90"));

		const ABook* Top = Player->HandStack->Top();
		AShelfRow* Row = (Top && GetHall()) ? GetHall()->RowForSeries(Top->BookId.SeriesId) : nullptr;
		if (!Row)
		{
			Err = TEXT("no row for the held book's series");
			return false;
		}
		const FBookId Id = Top->BookId;
		const int32 Slot = Row->GetExpectedSlot(Id);
		AimAtRowSlot(*Row, Slot, 100.0);
		if (!Player->PlaceAimed())
		{
			Err = FString::Printf(TEXT("PlaceAimed failed for %s in row %s slot %d"), *Id.ToString(), *Row->RowId.ToString(), Slot);
			return false;
		}
		const FBookRecord& Record = Store->GetRecord(PickupRecord);
		SWLogM3(FString::Printf(TEXT("pickup placed %s row=%s slot=%d record_state=%d row_filled=%d"), *Id.ToString(), *Row->RowId.ToString(),
			Slot, static_cast<int32>(Record.State), Row->GetFilledCount()));
		if (Record.State != EBookState::Shelved || Record.RowId != Row->RowId || Record.Slot != Slot || Row->GetFilledCount() != 1)
		{
			Err = TEXT("record is not Shelved in the right slot, or the row does not hold exactly 1 book");
			return false;
		}
		return true;
	});

	// 4. Mixed-state round trip.
	AddStep(TEXT("roundtrip: shelve 3 rows and 300 random books"), 0.5f, [this](FString& Err)
	{
		UBookStoreSubsystem* Store = GetStore();
		const ABookHall* Hall = GetHall();
		const UBookCatalogSubsystem* Catalog = GetWorld()->GetSubsystem<UBookCatalogSubsystem>();
		if (!Catalog || Hall->Rows.IsEmpty())
		{
			Err = TEXT("no catalog or no rows");
			return false;
		}

		// Three complete rows, so valid_rows is not trivially zero.
		TSet<int32> Used;
		int32 CompleteRows = 0;
		for (const int32 RowIndex : { 7, 150, 333 })
		{
			AShelfRow* Row = Hall->Rows.IsValidIndex(RowIndex) ? Hall->Rows[RowIndex].Get() : nullptr;
			const FShelfwrightRowRecord* RowRecord = Row ? Catalog->FindRow(Row->RowId) : nullptr;
			if (!RowRecord)
			{
				continue;
			}
			bool bAll = true;
			for (const FName SeriesId : RowRecord->ExpectedSeries)
			{
				for (const FBookId& Id : Catalog->GetBooksOfSeries(SeriesId))
				{
					const int32 Index = Store->FindRecord(Id);
					const int32 Slot = Row->GetExpectedSlot(Id);
					if (Index == INDEX_NONE || Slot == INDEX_NONE)
					{
						bAll = false;
						continue;
					}
					Used.Add(Index);
					const FBookRecord& Record = Store->GetRecord(Index);
					const bool bAlreadyThere = Record.State == EBookState::Shelved && Record.RowId == Row->RowId && Record.Slot == Slot;
					bAll &= bAlreadyThere || Store->ShelveRecord(Index, Row, Slot);
				}
			}
			CompleteRows += bAll ? 1 : 0;
		}

		TArray<int32> Candidates;
		for (int32 i = 0; i < Store->NumRecords(); ++i)
		{
			if (Store->GetRecord(i).State == EBookState::Loose && !Used.Contains(i))
			{
				Candidates.Add(i);
			}
		}
		FRandomStream Stream(4242);
		Shuffle(Candidates, Stream);
		int32 Shelved = 0;
		for (int32 n = 0; n < Candidates.Num() && Shelved < 300; ++n)
		{
			const FBookId Id = Store->GetRecord(Candidates[n]).Id;
			AShelfRow* Row = Hall->RowForSeries(Id.SeriesId);
			const int32 Slot = Row ? Row->GetExpectedSlot(Id) : INDEX_NONE;
			if (Row && Slot != INDEX_NONE && Store->ShelveRecord(Candidates[n], Row, Slot))
			{
				++Shelved;
			}
		}
		SWLogM3(FString::Printf(TEXT("roundtrip shelved: complete_rows=%d random_books=%d valid_rows=%d"), CompleteRows, Shelved, ValidRowCount()));
		if (Shelved != 300 || CompleteRows != 3)
		{
			Err = FString::Printf(TEXT("could not shelve the test set (random %d/300, complete rows %d/3)"), Shelved, CompleteRows);
			return false;
		}

		// Targets for the pick-up part: loose books at least ClusterSeparationCm apart from each other, so a book thrown
		// at one target cannot land in the view of another. 8 primary targets plus spares for the retries.
		FRandomStream Pick(2024);
		TArray<int32> Loose;
		for (int32 i = 0; i < Store->NumRecords(); ++i)
		{
			if (Store->GetRecord(i).State == EBookState::Loose)
			{
				Loose.Add(i);
			}
		}
		Shuffle(Loose, Pick);
		const FBox2D Bounds = Hall->GetHallBounds();
		ClusterCandidates.Reset();
		ClusterSlotDone.Init(0, ClusterSlots);
		ClusterPicked.Reset();
		for (const int32 Index : Loose)
		{
			const FVector Where = Store->GetCurrentTransform(Index).GetLocation();
			if (Where.X < Bounds.Min.X + 450.0 || Where.X > Bounds.Max.X - 450.0 || Where.Y < Bounds.Min.Y + 450.0 || Where.Y > Bounds.Max.Y - 450.0)
			{
				continue;
			}
			bool bSeparated = true;
			for (const int32 Other : ClusterCandidates)
			{
				if (FVector::Dist2D(Store->GetCurrentTransform(Other).GetLocation(), Where) < ClusterSeparationCm)
				{
					bSeparated = false;
					break;
				}
			}
			if (bSeparated)
			{
				ClusterCandidates.Add(Index);
				if (ClusterCandidates.Num() >= ClusterSlots * ClusterAttempts)
				{
					break;
				}
			}
		}
		SWLogM3(FString::Printf(TEXT("cluster targets: %d well separated loose books (>= %.0f cm apart)"), ClusterCandidates.Num(), ClusterSeparationCm));
		return ClusterCandidates.Num() == ClusterSlots * ClusterAttempts;
	});

	// Slot n takes the first of its candidate targets (n, n + 8, n + 16) that yields a pick-up. Whatever book the trace
	// hits is the book that was picked up: the slot records that one. Later attempts do nothing once the slot is done.
	for (int32 n = 0; n < ClusterSlots; ++n)
	{
		const bool bThrow = n < 5;
		for (int32 Attempt = 0; Attempt < ClusterAttempts; ++Attempt)
		{
			const int32 Candidate = n + ClusterSlots * Attempt;
			AddStep(*FString::Printf(TEXT("roundtrip: go to cluster book %d (try %d)"), n, Attempt + 1), 0.5f, [this, n, Candidate](FString&)
			{
				if (ClusterSlotDone.IsValidIndex(n) && ClusterSlotDone[n])
				{
					NextWaitOverride = 0.f;
					return true;
				}
				AimDownAt(GetStore()->GetCurrentTransform(ClusterCandidates[Candidate]).GetLocation());
				return true;
			});
			AddStep(*FString::Printf(TEXT("roundtrip: cluster book %d %s (try %d)"), n, bThrow ? TEXT("pick up and throw") : TEXT("pick up and hold"), Attempt + 1), 0.1f,
				[this, n, bThrow, Candidate, Attempt](FString& Err)
			{
				if (ClusterSlotDone[n])
				{
					NextWaitOverride = 0.f;
					return true;
				}
				AShelfwrightCharacter* Player = GetPlayer();
				UBookStoreSubsystem* Store = GetStore();
				const int32 Target = ClusterCandidates[Candidate];
				const ABook* TargetBook = Store->GetRecord(Target).Actor.Get();
				bool bPicked = false;
				if (TargetBook)
				{
					AimDownAt(TargetBook->GetActorLocation());
					bPicked = Player->PickUpAimed();
				}
				else
				{
					SWLogM3(FString::Printf(TEXT("cluster slot %d try %d: target %s is not realised"), n, Attempt + 1, *Store->GetRecord(Target).Id.ToString()));
				}
				if (!bPicked)
				{
					if (Attempt + 1 >= ClusterAttempts)
					{
						Err = FString::Printf(TEXT("cluster slot %d: nothing could be picked up after %d different targets"), n, ClusterAttempts);
						return false;
					}
					SWLogM3(FString::Printf(TEXT("cluster slot %d try %d: nothing picked up, trying another target"), n, Attempt + 1));
					return true;
				}

				const ABook* Top = Player->HandStack ? Player->HandStack->Top() : nullptr;
				const int32 Index = Top ? Store->FindRecord(Top->BookId) : INDEX_NONE;
				if (Index == INDEX_NONE || Store->GetRecord(Index).State != EBookState::Held)
				{
					Err = FString::Printf(TEXT("cluster slot %d: the picked-up book is not Held in the store"), n);
					return false;
				}
				if (Index != Target)
				{
					SWLogM3(FString::Printf(TEXT("cluster slot %d: the trace hit %s instead of the target %s; using the book that was picked up"),
						n, *Store->GetRecord(Index).Id.ToString(), *Store->GetRecord(Target).Id.ToString()));
				}
				ClusterSlotDone[n] = 1;
				ClusterPicked.Add(Index);
				if (bThrow)
				{
					// Thrown straight down from 100 cm: it lands next to where it was picked up.
					if (!Player->ThrowTop() || Store->GetRecord(Index).State != EBookState::Loose)
					{
						Err = TEXT("ThrowTop failed or the record is not Loose afterwards");
						return false;
					}
				}
				return true;
			});
		}
	}
	AddStep(TEXT("roundtrip: cluster check"), 0.f, [this](FString& Err)
	{
		const UBookStoreSubsystem* Store = GetStore();
		int32 Held = 0;
		for (const int32 Index : ClusterPicked)
		{
			Held += Store->GetRecord(Index).State == EBookState::Held ? 1 : 0;
		}
		SWLogM3(FString::Printf(TEXT("cluster: picked=%d held=%d (expected 8 picked, 3 held)"), ClusterPicked.Num(), Held));
		if (ClusterPicked.Num() != ClusterSlots || Held != ClusterSlots - 5)
		{
			Err = FString::Printf(TEXT("cluster picked %d books, %d held; expected %d and %d"), ClusterPicked.Num(), Held, ClusterSlots, ClusterSlots - 5);
			return false;
		}
		return true;
	});
	AddStep(TEXT("roundtrip: let the thrown books settle"), 4.0f, [this](FString&)
	{
		SWLogM3(FString::Printf(TEXT("settling: awake=%d"), GetStore()->AwakeBodyCount()));
		return true;
	});
	AddStep(TEXT("roundtrip: snapshot and save"), 0.f, [this](FString& Err)
	{
		UBookStoreSubsystem* Store = GetStore();
		AShelfwrightCharacter* Player = GetPlayer();
		SnapshotBefore = TakeSnapshot();
		CapturePlayerLocation = Player->GetActorLocation();
		CapturePlayerRotation = Player->GetController() ? Player->GetController()->GetControlRotation() : Player->GetActorRotation();
		SWLogM3(FString::Printf(TEXT("snapshot before: %s awake=%d"), *DescribeSnapshot(SnapshotBefore), Store->AwakeBodyCount()));

		UShelfwrightSaveGame* Save = NewObject<UShelfwrightSaveGame>(GetTransientPackage());
		Store->CaptureSave(Save);
		SWLogM3(FString::Printf(TEXT("CaptureSave: %d records, %d held"), Save->Books.Num(), Save->HeldOrder.Num()));
		if (Save->Books.Num() != ExpectedBooks || !Store->SaveToSlot(SaveSlotName))
		{
			Err = TEXT("CaptureSave did not produce 3072 records or SaveToSlot failed");
			return false;
		}
		return true;
	});
	AddStep(TEXT("roundtrip: scramble (throw all, shelve 20, teleport across the hall)"), 1.5f, [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		UBookStoreSubsystem* Store = GetStore();
		const ABookHall* Hall = GetHall();
		while (Player->HandStack->Num() > 0 && Player->ThrowTop())
		{
		}
		TArray<int32> Loose;
		for (int32 i = 0; i < Store->NumRecords(); ++i)
		{
			if (Store->GetRecord(i).State == EBookState::Loose)
			{
				Loose.Add(i);
			}
		}
		FRandomStream Stream(99);
		Shuffle(Loose, Stream);
		int32 Shelved = 0;
		for (int32 n = 0; n < Loose.Num() && Shelved < 20; ++n)
		{
			const FBookId Id = Store->GetRecord(Loose[n]).Id;
			AShelfRow* Row = Hall->RowForSeries(Id.SeriesId);
			const int32 Slot = Row ? Row->GetExpectedSlot(Id) : INDEX_NONE;
			Shelved += (Row && Slot != INDEX_NONE && Store->ShelveRecord(Loose[n], Row, Slot)) ? 1 : 0;
		}

		// The hall corner farthest from where the snapshot was taken.
		const FBox2D Bounds = Hall->GetHallBounds();
		FVector Best = FVector::ZeroVector;
		double BestDistance = -1.0;
		for (const FVector2D& Corner : { FVector2D(Bounds.Min.X + 450.0, Bounds.Min.Y + 450.0), FVector2D(Bounds.Min.X + 450.0, Bounds.Max.Y - 450.0),
			FVector2D(Bounds.Max.X - 450.0, Bounds.Min.Y + 450.0), FVector2D(Bounds.Max.X - 450.0, Bounds.Max.Y - 450.0) })
		{
			const double Distance = FVector::DistSquared2D(FVector(Corner.X, Corner.Y, 0.0), CapturePlayerLocation);
			if (Distance > BestDistance)
			{
				BestDistance = Distance;
				Best = FVector(Corner.X, Corner.Y, 0.0);
			}
		}
		PlacePlayer(Best, HallFloorZ, FVector(Best.X, Best.Y + 500.0, HallFloorZ + 100.0));
		SWLogM3(FString::Printf(TEXT("scramble: shelved %d more, teleported to (%.0f, %.0f)"), Shelved, Best.X, Best.Y));
		return true;
	});
	AddStep(TEXT("roundtrip: scramble (pick up nearby books)"), 0.3f, [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		UBookStoreSubsystem* Store = GetStore();
		int32 PickedUp = 0;
		for (int32 Attempt = 0; Attempt < 2; ++Attempt)
		{
			int32 Best = INDEX_NONE;
			double BestDistance = TNumericLimits<double>::Max();
			for (int32 i = 0; i < Store->NumRecords(); ++i)
			{
				const FBookRecord& Record = Store->GetRecord(i);
				if (Record.State == EBookState::Loose && Record.Actor.IsValid())
				{
					const double Distance = FVector::DistSquared2D(Record.Actor->GetActorLocation(), Player->GetActorLocation());
					if (Distance < BestDistance)
					{
						BestDistance = Distance;
						Best = i;
					}
				}
			}
			if (Best == INDEX_NONE)
			{
				break;
			}
			const FVector Target = Store->GetRecord(Best).Actor->GetActorLocation();
			AimAtPoint(Target, 100.f, Target + FVector(100.0, 0.0, 0.0));
			PickedUp += Player->PickUpAimed() ? 1 : 0;
		}
		SWLogM3(FString::Printf(TEXT("scramble: picked up %d books, holding=%d"), PickedUp, Player->HandStack->Num()));
		return true;
	});
	AddStep(TEXT("roundtrip: check that the scramble changed the store"), 0.f, [this](FString&)
	{
		const FStoreSnapshot Scrambled = TakeSnapshot();
		SWLogM3(FString::Printf(TEXT("snapshot scrambled: %s"), *DescribeSnapshot(Scrambled)));
		if (Scrambled.RecordHash == SnapshotBefore.RecordHash)
		{
			Failures.Add(TEXT("the scramble did not change the store, the round trip proves nothing"));
		}
		return true;
	});
	AddStep(TEXT("roundtrip: LoadFromSlot"), 0.3f, [this](FString&)
	{
		const bool bLoaded = GetStore()->LoadFromSlot(SaveSlotName);
		SWLogM3(FString::Printf(TEXT("LoadFromSlot(%s) -> %d"), SaveSlotName, bLoaded ? 1 : 0));
		if (!bLoaded)
		{
			Failures.Add(TEXT("LoadFromSlot returned false"));
		}
		return true;
	});
	AddStep(TEXT("roundtrip: back to the capture position"), 2.5f, [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		Player->SetActorLocation(CapturePlayerLocation, false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Controller = Player->GetController())
		{
			Controller->SetControlRotation(CapturePlayerRotation);
		}
		Player->SetActorRotation(FRotator(0.0, CapturePlayerRotation.Yaw, 0.0));
		return true;
	});
	AddStep(TEXT("roundtrip: compare"), 0.f, [this](FString&)
	{
		const FStoreSnapshot After = TakeSnapshot();
		double MaxDeviation = 0.0;
		const FString Why = CompareSnapshots(SnapshotBefore, After, RoundTripToleranceCm, MaxDeviation);
		bRoundTripOk = Why.IsEmpty();
		SWLogM3(FString::Printf(TEXT("snapshot after: %s"), *DescribeSnapshot(After)));
		SWLogM3(FString::Printf(TEXT("save_roundtrip=%s max_loose_deviation_cm=%.3f %s"), bRoundTripOk ? TEXT("PASS") : TEXT("FAIL"), MaxDeviation, *Why));
		if (!bRoundTripOk)
		{
			Failures.Add(FString::Printf(TEXT("save round trip failed: %s"), *Why));
		}
		return true;
	});

	// 5. The fully shelved hall.
	AddStep(TEXT("full hall: shelve everything in place"), 1.0f, [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		while (Player->HandStack->Num() > 0 && Player->ThrowTop())
		{
		}
		const int32 Shelved = GetHall()->ShelveAllBooksInPlace();
		FullValidRows = ValidRowCount();
		SWLogM3(FString::Printf(TEXT("full hall: shelved=%d valid_rows=%d"), Shelved, FullValidRows));
		if (FullValidRows != ExpectedRows)
		{
			Failures.Add(FString::Printf(TEXT("valid_rows=%d, expected %d"), FullValidRows, ExpectedRows));
		}
		return true;
	});
	AddStep(TEXT("full walk: go to the start of the path"), 2.0f, [this](FString&)
	{
		double Yaw = 0.0;
		const FVector Start = WalkPoint(0.0, Yaw);
		PlacePlayer(FVector(Start.X, Start.Y, 0.0), HallFloorZ, FVector(Start.X, Start.Y + 500.0, HallFloorZ + 150.0));
		return true;
	});
	AddStep(TEXT("full walk: 20 s at 450 cm/s"), 20.5f, [this](FString&)
	{
		BeginWalk();
		PerFrame = [this](float DeltaTime) { TickWalk(DeltaTime); };
		return true;
	});
	AddStep(TEXT("full walk: results"), 0.f, [this](FString&)
	{
		EndWalk(TEXT("full_walk"));
		return true;
	});
	AddShot(TEXT("03_full_aisle.png"), [this](FString& Err)
	{
		const ABookHall* Hall = GetHall();
		AShelfRow* Row = Hall->Rows.IsEmpty() ? nullptr : Hall->Rows[FMath::Min(Hall->Rows.Num() - 1, Hall->Rows.Num() / 2 + 3)].Get();
		if (!Row)
		{
			Err = TEXT("no row for the screenshot");
			return false;
		}
		ShotRow = Row;
		AimAtRowSlot(*Row, Row->Capacity / 2, 150.0);
		return true;
	});
	AddStep(TEXT("inspect: take one book from the full row"), 0.1f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		const AShelfRow* Row = ShotRow.Get();
		if (!Row)
		{
			Err = TEXT("no row");
			return false;
		}
		const int32 Slot = Row->Capacity / 2;
		AimAtRowSlot(*Row, Slot, 100.0);
		if (!Player->PickUpAimed() || Player->HandStack->Num() != 1)
		{
			Err = FString::Printf(TEXT("could not take the book in slot %d of row %s"), Slot, *Row->RowId.ToString());
			return false;
		}
		Player->SetInspecting(true);
		SWLogM3(FString::Printf(TEXT("inspect: holding %s bInspecting=%d"), *Player->HandStack->Top()->BookId.ToString(), Player->bInspecting ? 1 : 0));
		return true;
	});
	AddShot(TEXT("04_inspect.png"), [this](FString&)
	{
		const AShelfRow* Row = ShotRow.Get();
		if (Row)
		{
			AimAtRowSlot(*Row, Row->Capacity / 2, 150.0);
		}
		return true;
	});

	// 6. CSV, then the verdict.
	AddStep(TEXT("write the CSV"), 0.f, [this](FString&)
	{
		if (AShelfwrightCharacter* Player = GetPlayer())
		{
			Player->SetInspecting(false);
		}
		const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Bench")));
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString Path = FPaths::Combine(Dir, FString::Printf(TEXT("M3_%s.csv"), GIsEditor ? TEXT("pie") : TEXT("standalone")));
		TArray<FString> Lines;
		Lines.Add(TEXT("scene,phase,frames,avg_ms,p50_ms,p99_ms,max_ms,realised_max,awake_max,pickup_hitch_ms,extra"));
		Lines.Append(CsvRows);
		const bool bSaved = FFileHelper::SaveStringArrayToFile(Lines, *Path);
		SWLogM3(FString::Printf(TEXT("csv=%s saved=%d rows=%d"), *Path, bSaved ? 1 : 0, CsvRows.Num()));
		if (!bSaved)
		{
			Failures.Add(TEXT("could not write the CSV"));
		}
		return true;
	});
	AddStep(TEXT("verdict"), 0.f, [this](FString& Err)
	{
		SWLogM3(FString::Printf(TEXT("verdict: records=%d save_roundtrip=%s valid_rows=%d awake_max=%d walk_p99_ms=%.3f budget_ms=%.1f budget_asserted=%d"),
			MeasuredRecords, bRoundTripOk ? TEXT("PASS") : TEXT("FAIL"), FullValidRows, AwakeMaxOverall, WalkP99, WalkBudgetP99Ms, GIsEditor ? 0 : 1));
		if (MeasuredRecords != ExpectedBooks)
		{
			Failures.Add(FString::Printf(TEXT("records=%d, expected %d"), MeasuredRecords, ExpectedBooks));
		}
		if (!bRoundTripOk)
		{
			Failures.AddUnique(TEXT("save round trip did not pass"));
		}
		if (FullValidRows != ExpectedRows)
		{
			Failures.AddUnique(FString::Printf(TEXT("valid_rows=%d, expected %d"), FullValidRows, ExpectedRows));
		}
		if (AwakeMaxOverall > MaxAwakeBodies)
		{
			Failures.Add(FString::Printf(TEXT("awake_max=%d exceeds %d"), AwakeMaxOverall, MaxAwakeBodies));
		}
		if (!GIsEditor && WalkP99 > WalkBudgetP99Ms)
		{
			Failures.Add(FString::Printf(TEXT("walk p99 %.3f ms exceeds the %.1f ms budget"), WalkP99, WalkBudgetP99Ms));
		}
		if (!Failures.IsEmpty())
		{
			Err = FString::Join(Failures, TEXT(" | "));
			return false;
		}
		return true;
	});
}
