#pragma once

#include "Commandlets/Commandlet.h"
#include "ExportPlacedLayoutCommandlet.generated.h"

/** -run=ExportPlacedLayout. Writes Saved/Layout/placed_graph.json from Data/ without loading a map. */
UCLASS()
class UExportPlacedLayoutCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UExportPlacedLayoutCommandlet();
	virtual int32 Main(const FString& Params) override;
};
