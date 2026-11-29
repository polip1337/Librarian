#pragma once

#include "CoreMinimal.h"

/** One placed zone from layout_graph.json "placement". Coordinates are centimetres. */
struct FPlacedZone
{
	FName Id;
	FString Name;
	TArray<int32> Levels;
	FVector Anchor = FVector::ZeroVector;
	FVector AabbMin = FVector::ZeroVector;
	FVector AabbMax = FVector::ZeroVector;
	TArray<float> FloorZ;
};

struct FPlacedBookcase
{
	FName Id;
	FName Zone;
	FVector Position = FVector::ZeroVector;
};

struct FPlacedRow
{
	FName Id;
	FName Zone;
	FName Bookcase;
	FVector Position = FVector::ZeroVector;
};

struct FPlacedConnector
{
	FName Id;
	FName From;
	FName To;
	FString Kind;
	FVector Position = FVector::ZeroVector;
	bool bOneWay = false;
	bool bBooksOnly = false;
	bool bInternal = false;
	bool bShortcut = false;
	bool bFastTravel = false;
	bool bCarryLimited = false;
	/** Empty when connectors.json says null. */
	FString Requires;
	/** "null" or a JSON object. */
	FString OpensWhenJson;
};

struct FPlacedPlaque
{
	FName Zone;
	FVector Position = FVector::ZeroVector;
};

struct FPlacedGate
{
	FName Zone;
	/** Empty when the condition is null (the foyer). */
	FString ConditionJson;
};

/**
 * The placement block plus the gate and keystone lists the runtime needs.
 * LoadAndWriteExport does not need a world: the editor commandlet calls it.
 */
struct SHELFWRIGHT_API FZoneGraphData
{
	TArray<FPlacedZone> Zones;
	TArray<FPlacedBookcase> Bookcases;
	TArray<FPlacedRow> Rows;
	TArray<FPlacedConnector> Connectors;
	TArray<FPlacedPlaque> Plaques;
	TArray<FPlacedGate> Gates;
	TArray<FName> KeystoneBookcases;

	bool Load(const FString& DataDir);
	bool WriteExport(const FString& Path) const;
	static bool LoadAndWriteExport(const FString& DataDir, const FString& OutPath);
	static FString GetDefaultDataDirectory();

	const FPlacedZone* FindZone(FName Id) const;
	int32 CountConnectorKinds() const;
	void GetConnectorKinds(TArray<FString>& OutKinds) const;
};
