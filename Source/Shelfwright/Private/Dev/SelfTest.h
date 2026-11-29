#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SelfTest.generated.h"

class ABook;
class AShelfRow;
class AShelfwrightCharacter;

/**
 * Scripted M2 check for the vertical slice. Active only when the command line has -SWSelfTest=M2.
 * Three seconds after the level starts it drives the real player functions (PickUpAimed, PlaceAimed, RotateStack,
 * ThrowTop; no input events) through: pick up three books, shelve all ten volumes of S001 in order, take them out and
 * shelve them in reverse, swap two volumes, throw one. It logs lines starting with "SW_SELFTEST ", saves screenshots to
 * Saved/SelfTest/M2/, logs "SW_SELFTEST_DONE result=PASS" or "result=FAIL <reason>" and exits.
 * Expected level: /Game/Shelfwright/Maps/L_Slice with one AShelfRow (RowId Z1-1A-B01-R1) and ten loose S001 books.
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
