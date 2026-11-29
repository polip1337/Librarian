#include "Bench/ShelfwrightBench.h"
#include "Bench/BenchStats.h"
#include "Shelfwright.h"

#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreMiscDefines.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Stats/Stats.h"

namespace
{
	// Book is 28 x 20 x 4 cm (X, Y, Z), the cube mesh is 100 cm.
	const FVector BookScale(0.28, 0.20, 0.04);
	constexpr int32 BookCount = 3072;
	constexpr int32 BookcaseCols = 17;
	constexpr int32 BookcaseRows = 5;
	constexpr double ColSpacing = 350.0;
	constexpr double RowSpacing = 800.0;
	constexpr double RowY0 = 400.0;
	constexpr double ColX0 = 200.0;
	constexpr double AisleY = 800.0;       // walking aisle, between row y=400 and row y=1200
	constexpr int32 PoolSize = 320;
	constexpr int32 StackSize = 10;

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByConsole);
		}
		else
		{
			UE_LOG(LogShelfwright, Warning, TEXT("Bench: console variable %s not found"), Name);
		}
	}

	FString GetCVarText(const TCHAR* Name)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			return Var->GetString();
		}
		return TEXT("missing");
	}

	FString F(float V)
	{
		return FString::Printf(TEXT("%.3f"), V);
	}
}

bool UShelfwrightBenchSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return Super::ShouldCreateSubsystem(Outer) && World && World->IsGameWorld()
		&& FString(FCommandLine::Get()).Contains(TEXT("-SWBench="));
}

TStatId UShelfwrightBenchSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UShelfwrightBenchSubsystem, STATGROUP_Tickables);
}

void UShelfwrightBenchSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	FParse::Value(FCommandLine::Get(), TEXT("SWBench="), Mode);
	FParse::Value(FCommandLine::Get(), TEXT("SWVariant="), Variant);
	if (Variant.IsEmpty())
	{
		Variant = TEXT("B");
	}
	if (!FParse::Value(FCommandLine::Get(), TEXT("SWOut="), OutPath))
	{
		OutPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Bench"), FString::Printf(TEXT("%s_%s.csv"), *Mode, *Variant));
	}

	CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	LitMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	EmissiveMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Shelfwright/Bench/M_Bench_Emissive.M_Bench_Emissive"));
	if (!CubeMesh)
	{
		UE_LOG(LogShelfwright, Error, TEXT("Bench: engine basic shapes are missing from this build; aborting"));
		FPlatformMisc::RequestExit(false);
		return;
	}

	PreparePlayer();
	CsvLines.Add(FString::Printf(TEXT("# mode=%s variant=%s"), *Mode, *Variant));
	CsvLines.Add(FString::Printf(TEXT("# adapter=%s"), *GRHIAdapterName));
	CsvLines.Add(FString::Printf(TEXT("# build_config=%s"), LexToString(FApp::GetBuildConfiguration())));
	CsvLines.Add(FString::Printf(TEXT("# resolution=%dx%d"), GSystemResolution.ResX, GSystemResolution.ResY));
	CsvLines.Add(TEXT("scene,phase,frames,avg_ms,p50_ms,p99_ms,max_ms,gpu_avg_ms,gpu_max_ms,awake_avg,awake_max,extra"));

	if (Mode == TEXT("M0b"))
	{
		BuildM0b();
	}
	else if (Mode == TEXT("M0c"))
	{
		BuildM0c();
	}
	else
	{
		UE_LOG(LogShelfwright, Error, TEXT("Bench: unknown -SWBench=%s"), *Mode);
		FPlatformMisc::RequestExit(false);
		return;
	}

	LastRealTime = FPlatformTime::Seconds();
	bRunning = true;
}

void UShelfwrightBenchSubsystem::PreparePlayer()
{
	UWorld* World = GetWorld();
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		It->Destroy();
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Camera = World->SpawnActor<ACameraActor>(FVector(0, 0, 160), FRotator::ZeroRotator, Params);
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->SetViewTarget(Camera);
		PC->SetIgnoreMoveInput(true);
	}
}

void UShelfwrightBenchSubsystem::SetCamera(const FVector& Location, const FRotator& Rotation)
{
	CameraLocation = Location;
	if (Camera)
	{
		Camera->SetActorLocationAndRotation(Location, Rotation);
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->GetViewTarget() != Camera)
		{
			PC->SetViewTarget(Camera);
		}
	}
}

UInstancedStaticMeshComponent* UShelfwrightBenchSubsystem::MakeIsm(UStaticMesh* Mesh, UMaterialInterface* Material, bool bStatic, bool bCollide, bool bShadow, const TArray<FTransform>& Transforms)
{
	AActor* Holder = GetWorld()->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("Root"));
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();

	UInstancedStaticMeshComponent* Comp = NewObject<UInstancedStaticMeshComponent>(Holder);
	Comp->SetStaticMesh(Mesh);
	if (Material)
	{
		Comp->SetMaterial(0, Material);
	}
	Comp->SetMobility(bStatic ? EComponentMobility::Static : EComponentMobility::Movable);
	Comp->SetCastShadow(bShadow);
	Comp->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
	Comp->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	Comp->RegisterComponent();
	Holder->AddInstanceComponent(Comp);
	Comp->AddInstances(Transforms, false, true);
	return Comp;
}

void UShelfwrightBenchSubsystem::Row(const FString& Scene, const FString& Phase, const FString& Extra)
{
	const FBenchStats Frame = ShelfwrightBench::ComputeStats(FrameMs);
	const FBenchStats Gpu = ShelfwrightBench::ComputeStats(GpuMs);
	const FBenchStats Awake = ShelfwrightBench::ComputeStats(AwakeSamples);
	CsvLines.Add(FString::Printf(TEXT("%s,%s,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s"),
		*Scene, *Phase, Frame.Count, *F(Frame.Avg), *F(Frame.P50), *F(Frame.P99), *F(Frame.Max),
		*F(Gpu.Avg), *F(Gpu.Max), *F(Awake.Avg), *F(Awake.Max), *Extra));
}

void UShelfwrightBenchSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bRunning || !Phases.IsValidIndex(PhaseIndex))
	{
		return;
	}

	const double Now = FPlatformTime::Seconds();
	const float RealMs = static_cast<float>((Now - LastRealTime) * 1000.0);
	LastRealTime = Now;

	FBenchPhase& Phase = Phases[PhaseIndex];
	if (!bPhaseStarted)
	{
		bPhaseStarted = true;
		PhaseTime = 0.f;
		FrameMs.Reset();
		GpuMs.Reset();
		AwakeSamples.Reset();
		if (Phase.OnStart)
		{
			Phase.OnStart();
		}
		return; // first frame of a phase carries the start-up cost of OnStart; not sampled
	}

	PhaseTime += RealMs / 1000.f;
	if (Phase.OnTick)
	{
		Phase.OnTick(PhaseTime);
	}
	if (Mode == TEXT("M0b"))
	{
		SwapTick();
	}

	if (PhaseTime >= Phase.WarmupSec && Phase.MeasureSec > 0.f)
	{
		FrameMs.Add(RealMs);
		GpuMs.Add(static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
		AwakeSamples.Add(Mode == TEXT("M0b") ? static_cast<float>(CountAwake()) : 0.f);
	}

	if (PhaseTime >= Phase.WarmupSec + Phase.MeasureSec)
	{
		FinishPhase();
		++PhaseIndex;
		bPhaseStarted = false;
		if (!Phases.IsValidIndex(PhaseIndex))
		{
			FinishRun();
		}
	}
}

void UShelfwrightBenchSubsystem::FinishPhase()
{
	const FBenchPhase& Phase = Phases[PhaseIndex];
	if (Phase.MeasureSec <= 0.f)
	{
		return;
	}
	if (Mode == TEXT("M0b"))
	{
		Row(Variant, Phase.Name, FString::Printf(TEXT("swaps=%d;books_total=%d"), SwapsTotal, Books.Num()));
	}
	else
	{
		const FCell& C = Cells[FMath::Clamp(CurrentCell, 0, Cells.Num() - 1)];
		Row(Phase.Name, TEXT("walk"), FString::Printf(TEXT("gi=%d;lights=%d;vsm=%d;sp=%d;dgi=%s;fg=%s;vsm_cvar=%s;sp_cvar=%s"),
			C.Gi, C.Lights, C.Vsm, C.ScreenPct,
			*GetCVarText(TEXT("r.DynamicGlobalIlluminationMethod")), *GetCVarText(TEXT("r.Lumen.FinalGatherMethod")),
			*GetCVarText(TEXT("r.Shadow.Virtual.Enable")), *GetCVarText(TEXT("r.ScreenPercentage"))));
	}
}

void UShelfwrightBenchSubsystem::FinishRun()
{
	bRunning = false;
	if (Mode == TEXT("M0b"))
	{
		CsvLines.Add(FString::Printf(TEXT("# build_seconds=%.3f"), BuildSeconds));
	}
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutPath), true);
	FFileHelper::SaveStringArrayToFile(CsvLines, *OutPath);
	UE_LOG(LogShelfwright, Display, TEXT("SHELFWRIGHT_BENCH_DONE %s"), *OutPath);
	FPlatformMisc::RequestExit(false);
}

// ============================ M0b ============================

AStaticMeshActor* UShelfwrightBenchSubsystem::MakeBookActor(const FTransform& T, bool bSimulate)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), T, Params);
	UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(CubeMesh);
	if (LitMaterial)
	{
		Comp->SetMaterial(0, LitMaterial);
	}
	Comp->SetCastShadow(false);
	Comp->SetCollisionProfileName(TEXT("PhysicsActor"));
	Comp->SetMassOverrideInKg(NAME_None, 0.8f, true);
	Comp->SetSimulatePhysics(bSimulate);
	return Actor;
}

void UShelfwrightBenchSubsystem::BuildM0b()
{
	const double T0 = FPlatformTime::Seconds();
	MaxSwapsPerFrame = 2; // groups of about 10 bodies; 16 per frame made a 30 ms frame in the first M0b run
	ActivateRadius = 700.f;
	DeactivateRadius = 900.f;
	FParse::Value(FCommandLine::Get(), TEXT("SWActivate="), ActivateRadius);
	DeactivateRadius = ActivateRadius + 200.f;

	// Floor and bookcases (static, collide, cast shadows off to keep the test about physics).
	{
		TArray<FTransform> Floor;
		Floor.Add(FTransform(FRotator::ZeroRotator, FVector(3100, 2100, -25), FVector(62.0, 42.0, 0.5)));
		MakeIsm(CubeMesh, LitMaterial, true, true, false, Floor);
	}
	TArray<FVector> CaseLocations;
	TArray<FTransform> CaseTransforms;
	for (int32 Row = 0; Row < BookcaseRows; ++Row)
	{
		for (int32 Col = 0; Col < BookcaseCols; ++Col)
		{
			const FVector Loc(ColX0 + Col * ColSpacing, RowY0 + Row * RowSpacing, 110);
			CaseLocations.Add(Loc);
			CaseTransforms.Add(FTransform(FRotator::ZeroRotator, Loc, FVector(1.2, 0.4, 2.2)));
		}
	}
	MakeIsm(CubeMesh, LitMaterial, true, true, false, CaseTransforms);

	// Book rest poses: 3 stacks of 6 on top of every bookcase (1,530) plus lone books on the floor (1,542).
	FRandomStream Rand(1234);
	TArray<FTransform> RestPoses;
	TArray<int32> GroupOf;
	int32 GroupCounter = 0;
	for (const FVector& Case : CaseLocations)
	{
		for (int32 Stack = 0; Stack < 3; ++Stack)
		{
			const double X = Case.X + (Stack - 1) * 40.0;
			const FRotator Yaw(0, Rand.FRandRange(-3.f, 3.f), 0);
			for (int32 Layer = 0; Layer < 6; ++Layer)
			{
				RestPoses.Add(FTransform(Yaw, FVector(X, Case.Y, 220.0 + 2.5 + Layer * 4.1), BookScale));
				GroupOf.Add(GroupCounter);
			}
			++GroupCounter;
		}
	}
	TArray<FVector2D> Candidates;
	for (double X = 100; X < 6100; X += 60)
	{
		for (double Y = 100; Y < 4100; Y += 60)
		{
			bool bOk = FMath::Abs(Y - AisleY) > 250.0; // keep the walking aisle clear
			for (const FVector& Case : CaseLocations)
			{
				if (FMath::Abs(X - Case.X) < 100 && FMath::Abs(Y - Case.Y) < 90)
				{
					bOk = false;
					break;
				}
			}
			if (bOk)
			{
				Candidates.Add(FVector2D(X, Y));
			}
		}
	}
	for (int32 i = Candidates.Num() - 1; i > 0; --i)
	{
		Candidates.Swap(i, Rand.RandRange(0, i));
	}
	const int32 FloorBooks = BookCount - RestPoses.Num();
	for (int32 i = 0; i < FloorBooks; ++i)
	{
		RestPoses.Add(FTransform(FRotator(0, Rand.FRandRange(0.f, 360.f), 0), FVector(Candidates[i].X, Candidates[i].Y, 2.5), BookScale));
		GroupOf.Add(GroupCounter++);
	}
	check(RestPoses.Num() == BookCount);

	Books.SetNum(BookCount);
	Groups.SetNum(GroupCounter);
	for (int32 i = 0; i < BookCount; ++i)
	{
		Books[i].Rest = RestPoses[i];
		Books[i].Group = GroupOf[i];
		Groups[GroupOf[i]].Books.Add(i);
	}
	for (FGroup& G : Groups)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (const int32 B : G.Books)
		{
			Sum += FVector2D(Books[B].Rest.GetLocation().X, Books[B].Rest.GetLocation().Y);
		}
		G.Center = Sum / G.Books.Num();
	}

	const bool bNaive = Variant == TEXT("A");
	if (bNaive)
	{
		for (int32 i = 0; i < BookCount; ++i)
		{
			Books[i].Actor = MakeBookActor(Books[i].Rest, true);
		}
	}
	else
	{
		TArray<FTransform> Transforms;
		for (const FBook& B : Books)
		{
			Transforms.Add(B.Rest);
		}
		BookIsm = MakeIsm(CubeMesh, LitMaterial, false, false, false, Transforms);
		for (int32 i = 0; i < BookCount; ++i)
		{
			Books[i].InstanceIndex = i;
		}
		for (int32 i = 0; i < PoolSize; ++i)
		{
			AStaticMeshActor* Actor = MakeBookActor(FTransform(FRotator::ZeroRotator, FVector(0, 0, -50000), BookScale), false);
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			Pool.Add(Actor);
			FreePool.Add(i);
		}
	}
	// Reserve actors for the stack-pull test, identical in both variants.
	for (int32 i = 0; i < StackSize; ++i)
	{
		ExtraActors.Add(MakeBookActor(FTransform(FRotator::ZeroRotator, FVector(0, 0, -60000 - i * 10), BookScale), false));
		ExtraActors.Last()->SetActorEnableCollision(false);
		ExtraActors.Last()->SetActorHiddenInGame(true);
	}
	BuildSeconds = FPlatformTime::Seconds() - T0;

	// ---- phases ----
	const FRotator Look(-5, 0, 0);
	SetCamera(FVector(100, AisleY, 160), Look);

	FBenchPhase Settle; Settle.Name = TEXT("settle"); Settle.WarmupSec = 6.f; Settle.MeasureSec = 0.f;
	Settle.OnTick = [this, Look](float) { SetCamera(FVector(100, AisleY, 160), Look); };
	Phases.Add(Settle);

	FBenchPhase Walk; Walk.Name = TEXT("walk"); Walk.MeasureSec = 14.f;
	Walk.OnTick = [this, Look](float T) { SetCamera(FVector(100 + 400.f * T, AisleY, 160), Look); };
	Phases.Add(Walk);

	FBenchPhase Throw; Throw.Name = TEXT("throw20"); Throw.MeasureSec = 4.f;
	Throw.OnStart = [this]() { ThrowNearest(20); };
	Throw.OnTick = [this, Look](float) { SetCamera(FVector(3000, AisleY, 160), Look); };
	Phases.Add(Throw);

	FBenchPhase StackSettle; StackSettle.Name = TEXT("stack_build"); StackSettle.WarmupSec = 3.f; StackSettle.MeasureSec = 0.f;
	StackSettle.OnStart = [this]()
	{
		for (int32 i = 0; i < StackSize; ++i)
		{
			AStaticMeshActor* A = ExtraActors[i];
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			A->SetActorEnableCollision(true);
			A->SetActorHiddenInGame(false);
			A->SetActorTransform(FTransform(FRotator::ZeroRotator, FVector(3000, AisleY + 150, 2.5 + i * 4.1), BookScale), false, nullptr, ETeleportType::TeleportPhysics);
			C->SetSimulatePhysics(true);
		}
	};
	Phases.Add(StackSettle);

	FBenchPhase StackPull; StackPull.Name = TEXT("stack_pull_bottom"); StackPull.MeasureSec = 3.f;
	StackPull.OnStart = [this]()
	{
		AStaticMeshActor* Bottom = ExtraActors[0];
		Bottom->GetStaticMeshComponent()->SetSimulatePhysics(false);
		Bottom->SetActorEnableCollision(false);
		Bottom->SetActorHiddenInGame(true);
		Bottom->SetActorLocation(FVector(0, 0, -60000));
	};
	Phases.Add(StackPull);

	FBenchPhase Wake; Wake.Name = TEXT("wake_all_nudge"); Wake.MeasureSec = 5.f;
	Wake.OnStart = [this]() { WakeAll(); };
	Phases.Add(Wake);
}

int32 UShelfwrightBenchSubsystem::CountAwake() const
{
	int32 Awake = 0;
	if (Variant == TEXT("A"))
	{
		for (const FBook& B : Books)
		{
			if (B.Actor && B.Actor->GetStaticMeshComponent()->RigidBodyIsAwake())
			{
				++Awake;
			}
		}
	}
	else
	{
		for (const TObjectPtr<AStaticMeshActor>& A : Pool)
		{
			UStaticMeshComponent* C = A->GetStaticMeshComponent();
			if (C->IsSimulatingPhysics() && C->RigidBodyIsAwake())
			{
				++Awake;
			}
		}
	}
	for (const TObjectPtr<AStaticMeshActor>& A : ExtraActors)
	{
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		if (C->IsSimulatingPhysics() && C->RigidBodyIsAwake())
		{
			++Awake;
		}
	}
	return Awake;
}

void UShelfwrightBenchSubsystem::ActivateGroup(int32 GroupIndex)
{
	FGroup& G = Groups[GroupIndex];
	for (const int32 BookIndex : G.Books)
	{
		FBook& B = Books[BookIndex];
		const int32 PoolIndex = FreePool.Pop(EAllowShrinking::No);
		AStaticMeshActor* Actor = Pool[PoolIndex];
		B.Actor = Actor;
		Actor->SetActorEnableCollision(true);
		Actor->SetActorHiddenInGame(false);
		Actor->SetActorTransform(B.Rest, false, nullptr, ETeleportType::TeleportPhysics);
		Actor->GetStaticMeshComponent()->SetSimulatePhysics(true);
		BookIsm->UpdateInstanceTransform(B.InstanceIndex, FTransform(FRotator::ZeroRotator, FVector(0, 0, -70000), FVector(0.001)), true, false, true);
	}
	G.bActive = true;
	++SwapsTotal;
}

void UShelfwrightBenchSubsystem::DeactivateGroup(int32 GroupIndex)
{
	FGroup& G = Groups[GroupIndex];
	for (const int32 BookIndex : G.Books)
	{
		FBook& B = Books[BookIndex];
		AStaticMeshActor* Actor = B.Actor;
		B.Rest = Actor->GetActorTransform();
		Actor->GetStaticMeshComponent()->SetSimulatePhysics(false);
		Actor->SetActorEnableCollision(false);
		Actor->SetActorHiddenInGame(true);
		Actor->SetActorLocation(FVector(0, 0, -50000));
		FreePool.Add(Pool.IndexOfByKey(Actor));
		B.Actor = nullptr;
		BookIsm->UpdateInstanceTransform(B.InstanceIndex, B.Rest, true, false, true);
	}
	G.bActive = false;
	++SwapsTotal;
}

void UShelfwrightBenchSubsystem::SwapTick()
{
	if (Variant == TEXT("A") || !BookIsm)
	{
		return;
	}
	const FVector2D Cam(CameraLocation.X, CameraLocation.Y);
	int32 Swaps = 0;
	for (int32 g = 0; g < Groups.Num() && Swaps < MaxSwapsPerFrame; ++g)
	{
		FGroup& G = Groups[g];
		const float D = static_cast<float>(FVector2D::Distance(G.Center, Cam));
		if (!G.bActive && D < ActivateRadius && FreePool.Num() >= G.Books.Num())
		{
			ActivateGroup(g);
			++Swaps;
		}
		else if (G.bActive && D > DeactivateRadius)
		{
			DeactivateGroup(g);
			++Swaps;
		}
	}
	if (Swaps > 0)
	{
		BookIsm->MarkRenderStateDirty();
	}
	SwapsLastFrame = Swaps;
}

void UShelfwrightBenchSubsystem::ThrowNearest(int32 Count)
{
	TArray<AStaticMeshActor*> Candidates;
	if (Variant == TEXT("A"))
	{
		for (FBook& B : Books)
		{
			Candidates.Add(B.Actor);
		}
	}
	else
	{
		for (int32 i = 0; i < Pool.Num(); ++i)
		{
			if (Pool[i]->GetStaticMeshComponent()->IsSimulatingPhysics())
			{
				Candidates.Add(Pool[i]);
			}
		}
	}
	Algo::Sort(Candidates, [this](const AStaticMeshActor* L, const AStaticMeshActor* R)
	{
		return FVector::DistSquared(L->GetActorLocation(), CameraLocation) < FVector::DistSquared(R->GetActorLocation(), CameraLocation);
	});
	for (int32 i = 0; i < FMath::Min(Count, Candidates.Num()); ++i)
	{
		UStaticMeshComponent* C = Candidates[i]->GetStaticMeshComponent();
		C->WakeRigidBody();
		C->AddImpulse(FVector(0, 0, 350) + FVector(300, (i % 5 - 2) * 80, 0), NAME_None, true); // velocity change, cm/s
	}
}

void UShelfwrightBenchSubsystem::WakeAll()
{
	FRandomStream Rand(99);
	auto Nudge = [&Rand](AStaticMeshActor* A)
	{
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		if (C->IsSimulatingPhysics())
		{
			C->WakeRigidBody();
			C->AddImpulse(FVector(Rand.FRandRange(-20, 20), Rand.FRandRange(-20, 20), Rand.FRandRange(10, 40)), NAME_None, true);
		}
	};
	if (Variant == TEXT("A"))
	{
		for (FBook& B : Books)
		{
			Nudge(B.Actor);
		}
	}
	else
	{
		for (const TObjectPtr<AStaticMeshActor>& A : Pool)
		{
			Nudge(A);
		}
	}
}

// ============================ M0c ============================

void UShelfwrightBenchSubsystem::BuildM0c()
{
	// Room 24 m x 14 m x 6 m, origin at one corner, centred on (1200, 700).
	TArray<FTransform> Shell;
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(1200, 700, -25), FVector(24.6, 14.6, 0.5)));      // floor
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(1200, 700, 625), FVector(24.6, 14.6, 0.5)));      // ceiling
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(-25, 700, 300), FVector(0.5, 14.6, 6.5)));        // walls
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(2425, 700, 300), FVector(0.5, 14.6, 6.5)));
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(1200, -25, 300), FVector(24.6, 0.5, 6.5)));
	Shell.Add(FTransform(FRotator::ZeroRotator, FVector(1200, 1425, 300), FVector(24.6, 0.5, 6.5)));
	MakeIsm(CubeMesh, LitMaterial, true, false, true, Shell);

	TArray<FTransform> Shelves;
	TArray<FTransform> BookInstances;
	FRandomStream Rand(7);
	for (int32 Row = 0; Row < 5; ++Row)
	{
		const double Y = 200 + Row * 250;
		for (int32 Col = 0; Col < 8; ++Col)
		{
			const double X = 200 + Col * 280;
			Shelves.Add(FTransform(FRotator::ZeroRotator, FVector(X, Y, 110), FVector(2.0, 0.4, 2.2)));
			for (int32 b = 0; b < 15; ++b)
			{
				BookInstances.Add(FTransform(FRotator::ZeroRotator, FVector(X - 90 + b * 12.5, Y, 230 + Rand.FRandRange(0, 5)), FVector(0.04, 0.2, 0.25 + Rand.FRandRange(0, 0.05))));
			}
		}
	}
	MakeIsm(CubeMesh, LitMaterial, true, false, true, Shelves);
	MakeIsm(CubeMesh, LitMaterial, true, false, true, BookInstances);

	// 40 candles (emissive cylinders) and 4 chandeliers (emissive spheres). Real lights: chandeliers first, then
	// candles in a scrambled order so any prefix is spread over the room.
	TArray<FVector> LightSpots;
	for (int32 i = 0; i < 4; ++i)
	{
		LightSpots.Add(FVector(450 + i * 500, 700, 480));
	}
	TArray<FVector> CandleSpots;
	for (int32 i = 0; i < 40; ++i)
	{
		const int32 Col = i % 8;
		const int32 Row = i / 8;
		CandleSpots.Add(FVector(200 + Col * 280, 200 + Row * 250 + 30, 250));
	}
	TArray<FTransform> CandleXf;
	for (const FVector& C : CandleSpots)
	{
		CandleXf.Add(FTransform(FRotator::ZeroRotator, C, FVector(0.05, 0.05, 0.12)));
	}
	TArray<FTransform> ChandelierXf;
	for (const FVector& C : LightSpots)
	{
		ChandelierXf.Add(FTransform(FRotator::ZeroRotator, C, FVector(0.4)));
	}
	UMaterialInterface* Glow = EmissiveMaterial ? EmissiveMaterial.Get() : LitMaterial.Get();
	MakeIsm(CylinderMesh ? CylinderMesh.Get() : CubeMesh.Get(), Glow, true, false, false, CandleXf);
	MakeIsm(SphereMesh ? SphereMesh.Get() : CubeMesh.Get(), Glow, true, false, false, ChandelierXf);
	for (int32 i = 0; i < 40; ++i)
	{
		LightSpots.Add(CandleSpots[(i * 17) % 40] + FVector(0, 0, 20));
	}
	for (const FVector& Spot : LightSpots)
	{
		APointLight* L = GetWorld()->SpawnActor<APointLight>(Spot, FRotator::ZeroRotator);
		UPointLightComponent* P = L->PointLightComponent;
		P->SetMobility(EComponentMobility::Movable);
		P->SetIntensityUnits(ELightUnits::Candelas);
		P->SetIntensity(40.f);
		P->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
		P->SetAttenuationRadius(900.f);
		P->SetSourceRadius(2.f);
		P->SetCastShadows(true);
		P->SetVisibility(false);
		RealLights.Add(L);
	}

	// Matrix. Order: lights sweep per GI mode, then VSM off and 75% screen percentage at 8 lights.
	for (int32 Gi = 0; Gi <= 2; ++Gi)
	{
		for (const int32 Lights : { 0, 4, 8, 16, 32 })
		{
			Cells.Add({ Gi, Lights, 1, 100 });
		}
	}
	for (int32 Gi = 0; Gi <= 2; ++Gi)
	{
		Cells.Add({ Gi, 8, 0, 100 });
	}
	for (int32 Gi = 0; Gi <= 2; ++Gi)
	{
		Cells.Add({ Gi, 8, 1, 75 });
	}

	CsvLines.Add(FString::Printf(TEXT("# reflection_method_project=%s substrate=%s ray_tracing=%s"),
		*GetCVarText(TEXT("r.ReflectionMethod")), *GetCVarText(TEXT("r.Substrate")), *GetCVarText(TEXT("r.RayTracing"))));

	for (int32 c = 0; c < Cells.Num(); ++c)
	{
		const FCell Cell = Cells[c];
		FBenchPhase P;
		P.Name = FString::Printf(TEXT("gi%d_L%d_vsm%d_sp%d"), Cell.Gi, Cell.Lights, Cell.Vsm, Cell.ScreenPct);
		P.WarmupSec = 4.f;
		P.MeasureSec = 8.f;
		P.OnStart = [this, c]() { CurrentCell = c; ApplyCell(c); };
		P.OnTick = [this](float T)
		{
			const float Angle = T * 0.35f;
			const FVector Center(1200, 700, 0);
			const FVector Loc = Center + FVector(FMath::Cos(Angle) * 700.f, FMath::Sin(Angle) * 400.f, 160.f);
			const FRotator Rot = (Center + FVector(0, 0, 200) - Loc).Rotation();
			SetCamera(Loc, Rot);
		};
		Phases.Add(P);
	}
}

void UShelfwrightBenchSubsystem::ApplyCell(int32 CellIndex)
{
	const FCell& C = Cells[CellIndex];
	if (C.Gi == 0)
	{
		SetCVarInt(TEXT("r.DynamicGlobalIlluminationMethod"), 0);
	}
	else
	{
		SetCVarInt(TEXT("r.DynamicGlobalIlluminationMethod"), 1);
		SetCVarInt(TEXT("r.Lumen.FinalGatherMethod"), C.Gi == 1 ? 0 : 1);
	}
	SetCVarInt(TEXT("r.Shadow.Virtual.Enable"), C.Vsm);
	SetCVarInt(TEXT("r.ScreenPercentage"), C.ScreenPct);
	for (int32 i = 0; i < RealLights.Num(); ++i)
	{
		RealLights[i]->PointLightComponent->SetVisibility(i < C.Lights);
	}
}
