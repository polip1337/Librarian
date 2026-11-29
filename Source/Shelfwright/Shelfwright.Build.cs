// UNVERIFIED-COMPILE: authored without an engine installed.
using UnrealBuildTool;
using System;

public class Shelfwright : ModuleRules
{
	public Shelfwright(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"MetasoundEngine",
			"Niagara"
		});

		// Used by the M0b / M0c measurement harness (Private/Bench): GPU frame time and adapter name.
		PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "RenderCore" });

		// M2: book catalog reads Data/*.json (Json module); packaged builds stage the data files next to the exe tree.
		PrivateDependencyModuleNames.Add("Json");
		RuntimeDependencies.Add("$(ProjectDir)/Data/*.json", StagedFileType.NonUFS);

		bool bWithSteam = Environment.GetEnvironmentVariable("SHELFWRIGHT_WITH_STEAM") == "1";
		PublicDefinitions.Add("SHELFWRIGHT_WITH_STEAM=" + (bWithSteam ? "1" : "0"));
		if (bWithSteam)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "OnlineSubsystemUtils" });
		}
	}
}
