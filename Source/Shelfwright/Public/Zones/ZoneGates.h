#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

/** Progress a gate is judged against. Plain data: automation tests build it without a world. */
struct FZoneProgress
{
	int32 ValidRows = 0;
	TArray<FName> CompleteBookcases;
	TArray<FName> OwnedAbilities;
	int32 CompleteKeystoneBookcases = 0;
};

/**
 * True when Cond is null (the gate is open) or the snapshot meets it.
 * Types: RowsCompletedTotal, And, BookcaseComplete, AbilityOwned, KeystoneBookcasesCompleted.
 * An unknown type is logged and fails closed.
 */
SHELFWRIGHT_API bool EvaluateGateCondition(const TSharedPtr<FJsonObject>& Cond, const FZoneProgress& Progress);

/**
 * "Open", or "Locked: <valid>/<threshold> rows" plus the failing extra clauses
 * ("need high jump", "need sprint", "need case <id>", "need <n> keystone cases").
 * bForceOpen is the permanence rule: an opened zone stays "Open" after the counter drops.
 */
SHELFWRIGHT_API FString FormatZoneProgressText(const TSharedPtr<FJsonObject>& Cond, const FZoneProgress& Progress, bool bForceOpen);

/**
 * Ten gates, an open set that only grows, and the readout. Not a UObject: the zone subsystem owns one,
 * and Shelfwright.Zones.OpenStaysOpen drives one directly.
 */
struct SHELFWRIGHT_API FZoneGateTracker
{
	void SetCondition(FName Zone, const TSharedPtr<FJsonObject>& Condition);
	/** Empty or "null" is an open condition. Anything that does not parse stays closed. */
	void SetConditionJson(FName Zone, const FString& JsonText);
	void SetKeystoneBookcases(const TArray<FName>& Bookcases);
	void Evaluate();

	void NotifyValidRows(int32 Count);
	void NotifyBookcaseComplete(FName Bookcase, bool bComplete);
	void GrantAbility(FName Ability);
	void SetValidRowCountForTest(int32 Count);

	bool IsZoneOpen(FName Zone) const;
	FString GetProgressText(FName Zone) const;
	void CaptureZones(TArray<FName>& OutOpenZones) const;
	/** Replaces the open set. Does not re-evaluate, so a saved zone stays open while the counter is ignored. */
	void ApplyZones(const TArray<FName>& OpenZones);
	/** Test only: the open set becomes Z1 and the current counter is left alone. */
	void ResetOpenZonesForTest();

	const FZoneProgress& GetProgress() const { return Progress; }

private:
	FZoneProgress Progress;
	TMap<FName, TSharedPtr<FJsonObject>> Conditions;
	TSet<FName> OpenZones;
	TSet<FName> Complete;
	TSet<FName> Keystones;
};
