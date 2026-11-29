// UNVERIFIED-COMPILE: authored without an engine installed.
using UnrealBuildTool;

public class ShelfwrightEditor : ModuleRules
{
	public ShelfwrightEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Shelfwright"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"Niagara",
			"NiagaraEditor"
		});
	}
}
