#include "ExportPlacedLayoutCommandlet.h"

#include "Misc/Paths.h"
#include "ShelfwrightEditor.h"
#include "Zones/ZoneGraphData.h"

UExportPlacedLayoutCommandlet::UExportPlacedLayoutCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	HelpDescription = TEXT("Write Saved/Layout/placed_graph.json from Data/layout_graph.json. No map is loaded.");
}

int32 UExportPlacedLayoutCommandlet::Main(const FString& Params)
{
	const FString OutPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Layout"), TEXT("placed_graph.json")));
	UE_LOG(LogShelfwrightEditor, Display, TEXT("ExportPlacedLayout args=%s"), *Params);
	const bool bOk = FZoneGraphData::LoadAndWriteExport(FZoneGraphData::GetDefaultDataDirectory(), OutPath);
	UE_LOG(LogShelfwrightEditor, Display, TEXT("ExportPlacedLayout %s -> %s"), bOk ? TEXT("OK") : TEXT("FAILED"), *OutPath);
	return bOk ? 0 : 1;
}
