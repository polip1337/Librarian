#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Zones/ZoneGraphData.h"
#include "ZoneGraphSubsystem.generated.h"

struct FZoneGateTracker;

/**
 * Zones, gates, connectors and the generated placement. Opening a zone is permanent (assumption 15):
 * once IsZoneOpen is true it stays true even if the valid-row count drops. Z1 starts open.
 */
UCLASS()
class SHELFWRIGHT_API UZoneGraphSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsZoneOpen(FName Zone) const;
	FString GetProgressText(FName Zone) const;
	FString GetZoneName(FName Zone) const;
	bool GetZoneAnchor(FName Zone, FVector& OutAnchor) const;

	void NotifyValidRows(int32 Count);
	void NotifyBookcaseComplete(FName Bookcase, bool bComplete);

	/** A keystone or a Classic key granted this ability. Opens any gate that was waiting on it. */
	void ApplyRewardAbility(FName Ability);

	/**
	 * Does not grant anything. Play grants come from keystones and Classic keys.
	 * The developer console command Shelfwright.GrantAbility is the only leftover test grant.
	 */
	void GrantAbility(FName Ability);

	/** Test only. Sets the valid-row counter and evaluates gates. Does not close a zone that is already open. */
	void SetValidRowCountForTest(int32 Count);
	/** Test only. The open set becomes Z1. The counter is left as it is, and gates are not re-evaluated. */
	void ResetOpenZonesForTest();

	void CaptureZones(TArray<FName>& OutOpenZones) const;
	void ApplyZones(const TArray<FName>& OpenZones);

	bool WritePlacedExport(const FString& Path) const;
	const FZoneGraphData& GetGraph() const { return Graph; }

private:
	FZoneGraphData Graph;
	FZoneGateTracker* Gates = nullptr;
};
