#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ShelfwrightBench.generated.h"

class AActor;
class ACameraActor;
class APointLight;
class AStaticMeshActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/** One measured step: a warm-up (not recorded) followed by a measurement window. */
struct FBenchPhase
{
	FString Name;
	float WarmupSec = 0.f;
	float MeasureSec = 5.f;
	TFunction<void()> OnStart;
	TFunction<void(float PhaseTime)> OnTick;
};

/**
 * Measurement harness for the M0b (book store) and M0c (lighting) spikes.
 * Inactive unless the command line has -SWBench=M0b or -SWBench=M0c. Builds its scene in code from engine
 * basic shapes (no imported assets), drives a scripted camera, and writes a CSV under Saved/Bench.
 *   M0b: -SWBench=M0b -SWVariant=A|B     A = 3,072 simulating actors, B = pooled representation swap
 *   M0c: -SWBench=M0c                     walks the lighting matrix in one process
 * Optional: -SWOut=<file.csv>
 */
UCLASS()
class UShelfwrightBenchSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	// ---- common ----
	void PreparePlayer();
	UInstancedStaticMeshComponent* MakeIsm(UStaticMesh* Mesh, UMaterialInterface* Material, bool bStatic, bool bCollide, bool bShadow, const TArray<FTransform>& Transforms);
	void SetCamera(const FVector& Location, const FRotator& Rotation);
	void AdvancePhase();
	void FinishPhase();
	void FinishRun();
	void Row(const FString& Scene, const FString& Phase, const FString& Extra);

	// ---- M0b ----
	void BuildM0b();
	AStaticMeshActor* MakeBookActor(const FTransform& T, bool bSimulate);
	void ActivateGroup(int32 GroupIndex);
	void DeactivateGroup(int32 GroupIndex);
	void SwapTick();
	int32 CountAwake() const;
	void ThrowNearest(int32 Count);
	void WakeAll();

	// ---- M0c ----
	void BuildM0c();
	void ApplyCell(int32 CellIndex);

	// ---- state ----
	bool bRunning = false;
	FString Mode;
	FString Variant;
	FString OutPath;
	TArray<FString> CsvLines;

	TArray<FBenchPhase> Phases;
	int32 PhaseIndex = 0;
	bool bPhaseStarted = false;
	float PhaseTime = 0.f;
	double LastRealTime = 0.0;
	TArray<float> FrameMs;
	TArray<float> GpuMs;
	TArray<float> AwakeSamples;

	UPROPERTY()
	TObjectPtr<ACameraActor> Camera;
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> LitMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> EmissiveMaterial;

	// M0b data
	struct FBook
	{
		FTransform Rest;
		int32 InstanceIndex = INDEX_NONE;
		int32 Group = 0;
		TObjectPtr<AStaticMeshActor> Actor;
	};
	struct FGroup
	{
		TArray<int32> Books;
		FVector2D Center = FVector2D::ZeroVector;
		bool bActive = false;
	};
	TArray<FBook> Books;
	TArray<FGroup> Groups;
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Pool;
	TArray<int32> FreePool;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> BookIsm;
	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> ExtraActors; // stack-pull test
	FVector CameraLocation = FVector::ZeroVector;
	int32 SwapsLastFrame = 0;
	int32 SwapsTotal = 0;
	float ActivateRadius = 700.f;
	float DeactivateRadius = 900.f;
	int32 MaxSwapsPerFrame = 16;
	double BuildSeconds = 0.0;

	// M0c data
	struct FCell
	{
		int32 Gi = 1;       // 0 none, 1 Lumen Lite, 2 Lumen
		int32 Lights = 8;
		int32 Vsm = 1;
		int32 ScreenPct = 100;
	};
	TArray<FCell> Cells;
	UPROPERTY()
	TArray<TObjectPtr<APointLight>> RealLights;
	int32 CurrentCell = 0;
};
