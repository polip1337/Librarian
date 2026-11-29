#include "Dev/SelfTest.h"

#include "Books/Book.h"
#include "Books/BookStoreSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Player/HandStackComponent.h"
#include "Player/ShelfwrightCharacter.h"
#include "Shelfwright.h"
#include "Shelving/LibraryStateSubsystem.h"
#include "Shelving/ShelfRow.h"
#include "UnrealClient.h"

namespace
{
	const FName SeriesS001(TEXT("S001"));
	constexpr int32 SelfTestVolumeCount = 10;
	constexpr float StartDelaySeconds = 3.f;
	constexpr float TimeoutSeconds = 240.f;
	constexpr float ShotWaitSeconds = 1.2f;
	constexpr float SettleSeconds = 0.5f;

	void SWLogCore(const FString& Message)
	{
		UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST %s"), *Message);
	}
}

bool UShelfwrightSelfTestSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	FString Mode;
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld()
		&& FParse::Value(FCommandLine::Get(), TEXT("SWSelfTest="), Mode)
		&& (Mode == TEXT("M2") || Mode == TEXT("M3") || Mode == TEXT("M4a") || Mode == TEXT("M5") || Mode == TEXT("M6") || Mode == TEXT("M7") || Mode == TEXT("M7b") || Mode == TEXT("M8"));
}

TStatId UShelfwrightSelfTestSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UShelfwrightSelfTestSubsystem, STATGROUP_Tickables);
}

void UShelfwrightSelfTestSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FParse::Value(FCommandLine::Get(), TEXT("SWSelfTest="), ScenarioMode);
	if (ScenarioMode == TEXT("M3"))
	{
		TimeoutLimit = 900.f;
	}
	else if (ScenarioMode == TEXT("M4a"))
	{
		TimeoutLimit = 180.f;
	}
	else
	{
		TimeoutLimit = TimeoutSeconds;
	}
	SWLogCore(FString::Printf(TEXT("armed map=%s mode=%s, starts in %.0f s"), *InWorld.GetMapName(), *ScenarioMode, StartDelaySeconds));
}

void UShelfwrightSelfTestSubsystem::Tick(float DeltaTime)
{
	if (bDone)
	{
		return;
	}
	TotalTime += DeltaTime;
	if (TotalTime > TimeoutLimit)
	{
		Fail(TEXT("timeout"));
		return;
	}
	if (!bStarted)
	{
		if (TotalTime < StartDelaySeconds)
		{
			return;
		}
		bStarted = true;
		BuildSteps();
		StepTimer = 0.f;
	}

	if (ScenarioMode == TEXT("M3"))
	{
		AwakeMaxOverall = FMath::Max(AwakeMaxOverall, GetStore() ? GetStore()->AwakeBodyCount() : 0);
	}

	StepTimer -= DeltaTime;
	if (StepTimer > 0.f)
	{
		if (PerFrame)
		{
			PerFrame(DeltaTime);
		}
		return;
	}
	PerFrame = nullptr;
	if (NextStep >= Steps.Num())
	{
		Finish();
		return;
	}

	FStep& Step = Steps[NextStep++];
	SWLogCore(FString::Printf(TEXT("step %d/%d %s"), NextStep, Steps.Num(), *Step.Name));
	FString Error;
	if (!Step.Run(Error))
	{
		Fail(FString::Printf(TEXT("%s: %s"), *Step.Name, *Error));
		return;
	}
	StepTimer = (NextWaitOverride >= 0.f) ? NextWaitOverride : Step.WaitAfter;
	NextWaitOverride = -1.f;
}

// In the editor (PIE) the driver script stops the editor; calling RequestExit from inside PIE crashed it at shutdown.
static void ExitIfStandalone()
{
	if (!GIsEditor)
	{
		FPlatformMisc::RequestExit(false);
	}
}

void UShelfwrightSelfTestSubsystem::Fail(const FString& Reason)
{
	if (bDone)
	{
		return;
	}
	bDone = true;
	UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST_DONE result=FAIL %s"), *Reason);
	ExitIfStandalone();
}

void UShelfwrightSelfTestSubsystem::Finish()
{
	bDone = true;
	int32 Missing = 0;
	for (const FString& File : ShotFiles)
	{
		const bool bExists = IFileManager::Get().FileExists(*File);
		Missing += bExists ? 0 : 1;
		SWLogCore(FString::Printf(TEXT("screenshot %s exists=%d"), *FPaths::GetCleanFilename(File), bExists ? 1 : 0));
	}
	SWLogCore(FString::Printf(TEXT("screenshots_missing=%d"), Missing));
	UE_LOG(LogShelfwright, Display, TEXT("SW_SELFTEST_DONE result=PASS"));
	ExitIfStandalone();
}

// ---------------------------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------------------------

AShelfwrightCharacter* UShelfwrightSelfTestSubsystem::GetPlayer() const
{
	return Cast<AShelfwrightCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
}

ABook* UShelfwrightSelfTestSubsystem::FindBook(FName SeriesId, int32 Volume) const
{
	for (TActorIterator<ABook> It(GetWorld()); It; ++It)
	{
		if (It->BookId.SeriesId == SeriesId && It->BookId.Volume == Volume)
		{
			return *It;
		}
	}
	return nullptr;
}

float UShelfwrightSelfTestSubsystem::FindFloorZ(const FVector& Around, float Fallback) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShelfwrightSelfTestFloor), false);
	if (const AActor* Player = GetPlayer())
	{
		Params.AddIgnoredActor(Player);
	}
	for (TActorIterator<ABook> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	for (TActorIterator<AShelfRow> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Around + FVector(0.0, 0.0, 150.0), Around - FVector(0.0, 0.0, 1500.0), ECC_Visibility, Params))
	{
		return static_cast<float>(Hit.ImpactPoint.Z);
	}
	return Fallback;
}

void UShelfwrightSelfTestSubsystem::PlacePlayer(const FVector& StandXY, float FloorZ, const FVector& LookTarget)
{
	AShelfwrightCharacter* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	const float HalfHeight = Player->GetCapsuleComponent() ? Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		// Flying mode has no gravity, so a teleported player stays exactly where it was put.
		Movement->SetMovementMode(MOVE_Flying);
		Movement->StopMovementImmediately();
	}
	Player->SetActorLocation(FVector(StandXY.X, StandXY.Y, FloorZ + HalfHeight), false, nullptr, ETeleportType::TeleportPhysics);

	const FRotator Look = (LookTarget - Player->GetEyeLocation()).Rotation();
	if (AController* Controller = Player->GetController())
	{
		Controller->SetControlRotation(Look);
	}
	Player->SetActorRotation(FRotator(0.0, Look.Yaw, 0.0));
}

void UShelfwrightSelfTestSubsystem::AimAtPoint(const FVector& Target, float StandDistance, const FVector& ApproachFrom)
{
	FVector Away = FVector(ApproachFrom.X - Target.X, ApproachFrom.Y - Target.Y, 0.0);
	if (!Away.Normalize())
	{
		Away = FVector(-1.0, 0.0, 0.0);
	}
	const FVector Stand = Target + Away * StandDistance;
	PlacePlayer(Stand, FindFloorZ(Target, static_cast<float>(Target.Z) - 14.f), Target);
}

FVector UShelfwrightSelfTestSubsystem::RowCentre() const
{
	const AShelfRow* RowActor = Row.Get();
	return RowActor ? RowActor->GetActorTransform().TransformPosition(FVector(0.0, RowActor->Capacity * AShelfRow::SlotPitch * 0.5, AShelfRow::BookCentreHeight)) : FVector::ZeroVector;
}

void UShelfwrightSelfTestSubsystem::AimAtSlot(int32 SlotIndex)
{
	const AShelfRow* RowActor = Row.Get();
	if (!RowActor)
	{
		return;
	}
	const FVector Slot = RowActor->GetSlotWorldLocation(SlotIndex);
	const FVector Stand = Slot + RowActor->GetActorForwardVector() * 100.0;
	PlacePlayer(Stand, RowFloorZ, Slot);
}

FString UShelfwrightSelfTestSubsystem::DescribeStack() const
{
	FString Text;
	if (const AShelfwrightCharacter* Player = GetPlayer())
	{
		const TArray<TObjectPtr<ABook>>& Stack = Player->HandStack->Stack;
		for (int32 i = Stack.Num() - 1; i >= 0; --i)
		{
			Text += (Text.IsEmpty() ? TEXT("") : TEXT(" ")) + (Stack[i] ? Stack[i]->BookId.ToString() : FString(TEXT("null")));
		}
	}
	return FString::Printf(TEXT("[top first: %s]"), *Text);
}

int32 UShelfwrightSelfTestSubsystem::ValidRowCount() const
{
	const ULibraryStateSubsystem* State = GetWorld()->GetSubsystem<ULibraryStateSubsystem>();
	return State ? State->GetValidRowCount() : -1;
}

bool UShelfwrightSelfTestSubsystem::EnsureBookOnTop(ABook& Book, FString& Err)
{
	AShelfwrightCharacter* Player = GetPlayer();
	if (!Player)
	{
		Err = TEXT("no player");
		return false;
	}
	if (Book.State == EBookState::Loose)
	{
		if (Player->HandStack->IsFull())
		{
			Err = FString::Printf(TEXT("hands full before picking up %s"), *Book.BookId.ToString());
			return false;
		}
		AimAtPoint(Book.GetActorLocation(), 100.f, StartLocation);
		if (!Player->PickUpAimed())
		{
			Err = FString::Printf(TEXT("PickUpAimed failed for %s"), *Book.BookId.ToString());
			return false;
		}
	}
	if (Book.State != EBookState::Held)
	{
		Err = FString::Printf(TEXT("%s is not held"), *Book.BookId.ToString());
		return false;
	}
	for (int32 Turns = Player->HandStack->Num(); Turns > 0 && Player->HandStack->Top() != &Book; --Turns)
	{
		Player->RotateStack();
	}
	if (Player->HandStack->Top() != &Book)
	{
		Err = FString::Printf(TEXT("%s is not on top after rotating"), *Book.BookId.ToString());
		return false;
	}
	return true;
}

bool UShelfwrightSelfTestSubsystem::TakeFromSlotToHand(int32 SlotIndex, FString& Err)
{
	AShelfwrightCharacter* Player = GetPlayer();
	AShelfRow* RowActor = Row.Get();
	if (!Player || !RowActor)
	{
		Err = TEXT("no player or row");
		return false;
	}
	const ABook* Expected = RowActor->GetBookInSlot(SlotIndex);
	AimAtSlot(SlotIndex);
	if (!Expected || !Player->PickUpAimed() || Player->HandStack->Top() != Expected)
	{
		Err = FString::Printf(TEXT("could not take the book from slot %d"), SlotIndex);
		return false;
	}
	return true;
}

bool UShelfwrightSelfTestSubsystem::PlaceTopInSlot(int32 SlotIndex, FString& Err)
{
	AShelfwrightCharacter* Player = GetPlayer();
	AShelfRow* RowActor = Row.Get();
	if (!Player || !RowActor)
	{
		Err = TEXT("no player or row");
		return false;
	}
	const ABook* Top = Player->HandStack->Top();
	AimAtSlot(SlotIndex);
	if (!Top || !Player->PlaceAimed() || RowActor->GetBookInSlot(SlotIndex) != Top)
	{
		Err = FString::Printf(TEXT("could not place the top book in slot %d"), SlotIndex);
		return false;
	}
	return true;
}

void UShelfwrightSelfTestSubsystem::RequestShot(const FString& FileName)
{
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SelfTest"), ScenarioMode.IsEmpty() ? TEXT("M2") : *ScenarioMode));
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString Path = FPaths::Combine(Dir, FileName);
	ShotFiles.AddUnique(Path);
	IFileManager::Get().Delete(*Path, false, true, true);
	// No filename suffix, so the file is named exactly as listed in the brief.
	FScreenshotRequest::RequestScreenshot(Path, false, false);
	SWLogCore(FString::Printf(TEXT("screenshot requested %s"), *Path));
}

void UShelfwrightSelfTestSubsystem::AddStep(const TCHAR* Name, float WaitAfter, TFunction<bool(FString&)> Run)
{
	FStep& Step = Steps.AddDefaulted_GetRef();
	Step.Name = Name;
	Step.WaitAfter = WaitAfter;
	Step.Run = MoveTemp(Run);
}

void UShelfwrightSelfTestSubsystem::AddShot(const TCHAR* FileName, TFunction<bool(FString&)> Setup)
{
	const FString File(FileName);
	AddStep(*FString::Printf(TEXT("%s (view)"), FileName), SettleSeconds, MoveTemp(Setup));
	AddStep(*FString::Printf(TEXT("%s (capture)"), FileName), ShotWaitSeconds, [this, File](FString&)
	{
		RequestShot(File);
		return true;
	});
}

// ---------------------------------------------------------------------------------------------------------------
// The scenario
// ---------------------------------------------------------------------------------------------------------------

void UShelfwrightSelfTestSubsystem::BuildSteps()
{
	if (ScenarioMode == TEXT("M3"))
	{
		BuildStepsM3();
		return;
	}
	if (ScenarioMode == TEXT("M4a"))
	{
		BuildStepsM4();
		return;
	}
	if (ScenarioMode == TEXT("M5"))
	{
		BuildStepsM5();
		return;
	}
	if (ScenarioMode == TEXT("M6"))
	{
		BuildStepsM6();
		return;
	}
	if (ScenarioMode == TEXT("M7"))
	{
		BuildStepsM7();
		return;
	}
	if (ScenarioMode == TEXT("M7b"))
	{
		BuildStepsM7b();
		return;
	}
	if (ScenarioMode == TEXT("M8"))
	{
		BuildStepsM8();
		return;
	}

	// 0. Find the actors, check the level.
	AddStep(TEXT("prepare"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		if (!Player)
		{
			Err = TEXT("no AShelfwrightCharacter as player pawn (is the game mode AShelfwrightGameMode?)");
			return false;
		}
		const FString MapName = GetWorld()->GetMapName();
		if (!MapName.EndsWith(TEXT("L_Slice")))
		{
			Err = FString::Printf(TEXT("wrong level %s, expected /Game/Shelfwright/Maps/L_Slice"), *MapName);
			return false;
		}
		for (TActorIterator<AShelfRow> It(GetWorld()); It; ++It)
		{
			if (!Row.IsValid() || It->RowId == FName(TEXT("Z1-1A-B01-R1")))
			{
				Row = *It;
			}
		}
		if (!Row.IsValid())
		{
			Err = TEXT("no AShelfRow in the level");
			return false;
		}
		int32 Loose = 0;
		for (TActorIterator<ABook> It(GetWorld()); It; ++It)
		{
			Loose += (It->State == EBookState::Loose) ? 1 : 0;
		}
		for (int32 Volume = 1; Volume <= SelfTestVolumeCount; ++Volume)
		{
			if (!FindBook(SeriesS001, Volume))
			{
				Err = FString::Printf(TEXT("book S001-V%02d is not in the level"), Volume);
				return false;
			}
		}
		StartLocation = Player->GetActorLocation();
		RowFloorZ = FindFloorZ(Row->GetActorLocation(), static_cast<float>(Row->GetActorLocation().Z) - 90.f);
		SWLogCore(FString::Printf(TEXT("row=%s capacity=%d valid_rows=%d loose_books=%d floor_z=%.1f"),
			*Row->RowId.ToString(), Row->Capacity, ValidRowCount(), Loose, RowFloorZ));
		if (Row->Capacity != SelfTestVolumeCount)
		{
			Err = FString::Printf(TEXT("row capacity %d, expected %d (RowId must be Z1-1A-B01-R1 and the catalog must load)"), Row->Capacity, SelfTestVolumeCount);
			return false;
		}
		return true;
	});

	// 1. Start view: the player where the game put it, looking at the loose books.
	AddShot(TEXT("01_start.png"), [this](FString&)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		FVector Sum = FVector::ZeroVector;
		int32 Count = 0;
		for (TActorIterator<ABook> It(GetWorld()); It; ++It)
		{
			if (It->State == EBookState::Loose)
			{
				Sum += It->GetActorLocation();
				++Count;
			}
		}
		if (Count > 0)
		{
			Player->SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
			const FRotator Look = ((Sum / Count) - Player->GetEyeLocation()).Rotation();
			Player->GetController()->SetControlRotation(Look);
			Player->SetActorRotation(FRotator(0.0, Look.Yaw, 0.0));
			if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
			{
				Movement->SetMovementMode(MOVE_Flying);
				Movement->StopMovementImmediately();
			}
		}
		return true;
	});

	// 2. Pick up volumes 1, 2, 3 of S001.
	AddStep(TEXT("pick up three books"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		for (int32 Volume = 1; Volume <= 3; ++Volume)
		{
			ABook* Book = FindBook(SeriesS001, Volume);
			if (!Book || Book->State != EBookState::Loose)
			{
				Err = FString::Printf(TEXT("S001-V%02d is not loose"), Volume);
				return false;
			}
			AimAtPoint(Book->GetActorLocation(), 100.f, StartLocation);
			if (!Player->PickUpAimed() || Player->HandStack->Top() != Book)
			{
				Err = FString::Printf(TEXT("PickUpAimed did not pick up S001-V%02d"), Volume);
				return false;
			}
		}
		SWLogCore(FString::Printf(TEXT("holding=%d capacity=%d stack=%s"), Player->HandStack->Num(), Player->HandStack->Capacity, *DescribeStack()));
		if (Player->HandStack->Num() != 3)
		{
			Err = TEXT("expected three held books");
			return false;
		}
		return true;
	});
	AddShot(TEXT("02_holding.png"), [this](FString&)
	{
		const FVector Centre = RowCentre();
		const FVector Stand = Centre + Row->GetActorForwardVector() * 150.0;
		PlacePlayer(Stand, RowFloorZ, Centre);
		return true;
	});

	// 3. Shelve all ten volumes in order.
	AddStep(TEXT("shelve S001 in order"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		for (int32 Volume = 1; Volume <= SelfTestVolumeCount; ++Volume)
		{
			ABook* Book = FindBook(SeriesS001, Volume);
			if (!EnsureBookOnTop(*Book, Err) || !PlaceTopInSlot(Volume - 1, Err))
			{
				return false;
			}
		}
		const int32 Valid = ValidRowCount();
		SWLogCore(FString::Printf(TEXT("ordered placement done: row_valid=%d valid_rows=%d filled=%d holding=%d"),
			Row->IsRowValid() ? 1 : 0, Valid, Row->GetFilledCount(), Player->HandStack->Num()));
		if (!Row->IsRowValid() || Valid < 1)
		{
			Err = TEXT("row is not valid after placing S001 in order");
			return false;
		}
		return true;
	});
	AddShot(TEXT("03_row_valid.png"), [this](FString&)
	{
		const FVector Centre = RowCentre();
		PlacePlayer(Centre + Row->GetActorForwardVector() * 120.0, RowFloorZ, Centre);
		return true;
	});

	// 4. Take all ten out, put them back in reverse order (slot 9 first).
	AddStep(TEXT("reverse order"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		Player->HandStack->Capacity = SelfTestVolumeCount;
		for (int32 Slot = 0; Slot < SelfTestVolumeCount; ++Slot)
		{
			if (!TakeFromSlotToHand(Slot, Err))
			{
				return false;
			}
		}
		SWLogCore(FString::Printf(TEXT("all taken: filled=%d holding=%d row_valid=%d valid_rows=%d stack=%s"),
			Row->GetFilledCount(), Player->HandStack->Num(), Row->IsRowValid() ? 1 : 0, ValidRowCount(), *DescribeStack()));
		if (Row->GetFilledCount() != 0 || Row->IsRowValid())
		{
			Err = TEXT("row should be empty and invalid after taking every book");
			return false;
		}
		for (int32 Slot = SelfTestVolumeCount - 1; Slot >= 0; --Slot)
		{
			const ABook* Top = Player->HandStack->Top();
			if (!Top || Top->BookId.Volume != Slot + 1)
			{
				Err = FString::Printf(TEXT("top book is not volume %d when filling slot %d"), Slot + 1, Slot);
				return false;
			}
			if (!PlaceTopInSlot(Slot, Err))
			{
				return false;
			}
		}
		Player->HandStack->Capacity = 3;
		const int32 Valid = ValidRowCount();
		SWLogCore(FString::Printf(TEXT("reverse placement done: row_valid=%d valid_rows=%d"), Row->IsRowValid() ? 1 : 0, Valid));
		if (!Row->IsRowValid() || Valid < 1)
		{
			Err = TEXT("row is not valid after the reverse fill");
			return false;
		}
		return true;
	});
	AddShot(TEXT("04_reverse_valid.png"), [this](FString&)
	{
		const FVector Centre = RowCentre();
		PlacePlayer(Centre + Row->GetActorForwardVector() * 120.0, RowFloorZ, Centre);
		return true;
	});

	// 5. Swap volumes 3 and 4: the row must become invalid.
	AddStep(TEXT("swap volumes 3 and 4"), 0.f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		if (!TakeFromSlotToHand(2, Err) || !TakeFromSlotToHand(3, Err))
		{
			return false;
		}
		// The top is volume 4 (taken last). It goes into slot index 2 (third slot) and volume 3 into slot index 3.
		if (!PlaceTopInSlot(2, Err) || !PlaceTopInSlot(3, Err))
		{
			return false;
		}
		const ABook* InSlot2 = Row->GetBookInSlot(2);
		const ABook* InSlot3 = Row->GetBookInSlot(3);
		const int32 Valid = ValidRowCount();
		SWLogCore(FString::Printf(TEXT("swapped: slot_index2=%s slot_index3=%s row_valid=%d valid_rows=%d holding=%d"),
			InSlot2 ? *InSlot2->BookId.ToString() : TEXT("none"), InSlot3 ? *InSlot3->BookId.ToString() : TEXT("none"),
			Row->IsRowValid() ? 1 : 0, Valid, Player->HandStack->Num()));
		if (Row->IsRowValid() || Valid != 0 || !InSlot2 || InSlot2->BookId.Volume != 4)
		{
			Err = TEXT("row should be invalid after swapping volumes 3 and 4");
			return false;
		}
		return true;
	});

	// 6. Throw one book.
	AddStep(TEXT("throw a book"), 2.0f, [this](FString& Err)
	{
		AShelfwrightCharacter* Player = GetPlayer();
		if (!TakeFromSlotToHand(0, Err))
		{
			return false;
		}
		const FVector Centre = RowCentre();
		const FVector Forward = Row->GetActorForwardVector();
		const FVector Stand = Centre + Forward * 150.0;
		// Face away from the shelf, a little above the horizon.
		PlacePlayer(Stand, RowFloorZ, FVector(Stand.X, Stand.Y, RowFloorZ + 160.0) + Forward * 400.0 + FVector(0.0, 0.0, 40.0));
		ABook* Thrown = Player->ThrowTop();
		if (!Thrown)
		{
			Err = TEXT("ThrowTop returned no book");
			return false;
		}
		ThrownBook = Thrown;
		ThrowStart = Thrown->GetActorLocation();
		SWLogCore(FString::Printf(TEXT("thrown %s from (%.1f, %.1f, %.1f) state=%d speed=%.1f"), *Thrown->BookId.ToString(),
			ThrowStart.X, ThrowStart.Y, ThrowStart.Z, static_cast<int32>(Thrown->State), Thrown->Mesh->GetPhysicsLinearVelocity().Size()));
		return Thrown->State == EBookState::Loose;
	});
	AddShot(TEXT("05_thrown.png"), [this](FString& Err)
	{
		const ABook* Thrown = ThrownBook.Get();
		if (!Thrown)
		{
			Err = TEXT("thrown book is gone");
			return false;
		}
		const FVector End = Thrown->GetActorLocation();
		const double Moved = FVector::Dist(End, ThrowStart);
		SWLogCore(FString::Printf(TEXT("after 2 s: %s at (%.1f, %.1f, %.1f) moved=%.1f cm velocity=%.1f cm/s"), *Thrown->BookId.ToString(),
			End.X, End.Y, End.Z, Moved, Thrown->Mesh->GetPhysicsLinearVelocity().Size()));
		if (Moved < 50.0)
		{
			Err = FString::Printf(TEXT("thrown book moved only %.1f cm"), Moved);
			return false;
		}
		// Look at where the book came to rest, from the throw position.
		AShelfwrightCharacter* Player = GetPlayer();
		const FRotator Look = (End - Player->GetEyeLocation()).Rotation();
		Player->GetController()->SetControlRotation(Look);
		Player->SetActorRotation(FRotator(0.0, Look.Yaw, 0.0));
		return true;
	});
}
