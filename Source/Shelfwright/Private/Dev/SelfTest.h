#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SelfTest.generated.h"

class ABook;
struct FBenchStats;
class ABookHall;
class AShelfRow;
class AShelfwrightCharacter;
class UBookStoreSubsystem;

/**
 * Scripted M2 check for the vertical slice. Active only when the command line has -SWSelfTest=M2.
 * Three seconds after the level starts it drives the real player functions (PickUpAimed, PlaceAimed, RotateStack,
 * ThrowTop; no input events) through: pick up three books, shelve all ten volumes of S001 in order, take them out and
 * shelve them in reverse, swap two volumes, throw one. It logs lines starting with "SW_SELFTEST ", saves screenshots to
 * Saved/SelfTest/M2/, logs "SW_SELFTEST_DONE result=PASS" or "result=FAIL <reason>" and exits.
 * Expected level: /Game/Shelfwright/Maps/L_Slice with one AShelfRow (RowId Z1-1A-B01-R1) and ten loose S001 books.
 *
 * -SWSelfTest=M3 runs the "books at scale" scenario (SelfTestM3.cpp) on a map whose name ends in L_Books (one ABookHall):
 * walk through the hall with 3,072 loose books, pick up and shelve one, a mixed-state save and load round trip, the
 * fully shelved hall, an Inspect screenshot, and a CSV in Saved/Bench/.
 *
 * -SWSelfTest=M4a runs the greybox zone graph (SelfTestM4.cpp) on any map that has one ALibraryLayout: teleport to
 * Z1, Z4, Z5 and Z10, open the Z3 gate, and round-trip that open zone through a save.
 *
 * -SWSelfTest=M5 runs progression (SelfTestM5.cpp) on L_Library: one keystone grant, a spell cooldown, Assemble
 * leaving shelved books, and a save that keeps the opened gate and the spell rank.
 */
UCLASS()
class UShelfwrightSelfTestSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FStep
	{
		FString Name;
		float WaitAfter = 0.f;
		TFunction<bool(FString&)> Run;
	};

	void AddStep(const TCHAR* Name, float WaitAfter, TFunction<bool(FString&)> Run);
	void AddShot(const TCHAR* FileName, TFunction<bool(FString&)> Setup);
	void BuildSteps();
	void BuildStepsM3();
	void BuildStepsM4();
	void BuildStepsM5();
	void BuildStepsM6();
	void BuildStepsM7();
	void BuildStepsM7b();
	void BuildStepsM8();
	void Finish();
	void Fail(const FString& Reason);

	// Helpers (all act on the real gameplay classes).
	AShelfwrightCharacter* GetPlayer() const;
	ABook* FindBook(FName SeriesId, int32 Volume) const;
	float FindFloorZ(const FVector& Around, float Fallback) const;
	void PlacePlayer(const FVector& StandXY, float FloorZ, const FVector& LookTarget);
	void AimAtPoint(const FVector& Target, float StandDistance, const FVector& ApproachFrom);
	void AimAtSlot(int32 SlotIndex);
	bool EnsureBookOnTop(ABook& Book, FString& Err);
	bool TakeFromSlotToHand(int32 SlotIndex, FString& Err);
	bool PlaceTopInSlot(int32 SlotIndex, FString& Err);
	FString DescribeStack() const;
	int32 ValidRowCount() const;
	FVector RowCentre() const;
	void RequestShot(const FString& FileName);

	// ---- M3 (SelfTestM3.cpp) ----
	struct FStoreSnapshot
	{
		int32 Loose = 0;
		int32 Held = 0;
		int32 Shelved = 0;
		int32 ValidRows = 0;
		/** Hash of (id, state, row id, slot) of every record, in record order. */
		uint32 RecordHash = 0;
		/** Hash of the id arrays of every row. */
		uint32 RowHash = 0;
		/** Held ids, bottom of the hand stack first. */
		FString HeldStack;
		/** Position of every Loose record by record index (zero for the others). */
		TArray<FVector> LoosePositions;
		/** 1 where the Loose record had an actor when the snapshot was taken. */
		TArray<uint8> LooseRealised;
	};

	UBookStoreSubsystem* GetStore() const;
	ABookHall* GetHall() const;
	FStoreSnapshot TakeSnapshot() const;
	FString CompareSnapshots(const FStoreSnapshot& Before, const FStoreSnapshot& After, double ToleranceCm, double& OutMaxDeviation) const;
	FString DescribeSnapshot(const FStoreSnapshot& Snapshot) const;
	FVector WalkPoint(double Distance, double& OutYaw) const;
	void BeginWalk();
	void TickWalk(float DeltaTime);
	void EndWalk(const TCHAR* Phase);
	void AddCsvRow(const TCHAR* Phase, const FBenchStats& Stats, int32 RealisedMax, int32 AwakeMax, float PickupHitchMs, const FString& Extra);
	void AimAtRowSlot(const AShelfRow& HallRow, int32 SlotIndex, double StandDistance);
	/** Eye 100 cm straight above Target, looking down (pitch -89): the first thing the interaction trace hits is the book at Target. */
	void AimDownAt(const FVector& Target);
	/** A step can set this to replace its WaitAfter (e.g. 0 when it had nothing to do). */
	float NextWaitOverride = -1.f;

	/** Runs every tick while a step waits (the walk uses it); cleared when the next step starts. */
	TFunction<void(float)> PerFrame;
	FString ScenarioMode;
	float TimeoutLimit = 240.f;

	TWeakObjectPtr<ABookHall> HallActor;
	float HallFloorZ = 0.f;
	TArray<FString> Failures;
	TArray<FString> CsvRows;

	// Walk
	double WalkTime = 0.0;
	double WalkDuration = 0.0;
	bool bWalking = false;
	TArray<float> WalkFrames;
	/** What the store was doing in each measured frame (parallel to WalkFrames). */
	struct FWalkFrameInfo
	{
		float Seconds = 0.f; // since the phase started
		int32 Realised = 0;
		int32 SwapsThisFrame = 0; // groups realised or released since the previous self-test tick
		int32 SwapsPreviousFrame = 0;
	};
	TArray<FWalkFrameInfo> WalkFrameInfo;
	/** Frames before this many seconds are reported separately as warm-up (see EndWalk). */
	static constexpr float WarmUpSeconds = 2.f;
	int32 WalkSwapsPrevious = 0;
	int32 WalkRealisedMax = 0;
	int32 WalkAwakeMax = 0;
	float WalkSwapFrameMax = 0.f;
	int32 WalkSwapFrames = 0;
	int32 LastSwapsTotal = 0;
	float WalkP99 = 0.f;
	int32 AwakeMaxOverall = 0;

	// Pickup
	int32 PickupRecord = INDEX_NONE;
	TArray<float> PickupFrames;
	float PickupHitchMs = 0.f;

	// Round trip
	/** Well separated loose books (>= 400 cm apart): 8 primary targets then spares for the retries. */
	TArray<int32> ClusterCandidates;
	/** Per slot 0..7 of the cluster: filled once a book was picked up for it (whichever book that was). */
	TArray<uint8> ClusterSlotDone;
	/** Records actually picked up for the cluster, in order. */
	TArray<int32> ClusterPicked;
	FStoreSnapshot SnapshotBefore;
	FVector CapturePlayerLocation = FVector::ZeroVector;
	FRotator CapturePlayerRotation = FRotator::ZeroRotator;
	bool bRoundTripOk = false;
	int32 FullValidRows = -1;
	int32 MeasuredRecords = 0;
	TWeakObjectPtr<AShelfRow> ShotRow;

	TArray<FStep> Steps;
	int32 NextStep = 0;
	float StepTimer = 0.f;
	float TotalTime = 0.f;
	bool bStarted = false;
	bool bDone = false;

	FVector StartLocation = FVector::ZeroVector;
	float RowFloorZ = 0.f;
	FVector ThrowStart = FVector::ZeroVector;
	TWeakObjectPtr<AShelfRow> Row;
	TWeakObjectPtr<ABook> ThrownBook;
	TArray<FString> ShotFiles;
};
