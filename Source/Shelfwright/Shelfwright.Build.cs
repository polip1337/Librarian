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
			"EnhancedInput"
		});

		// Used by the M0b / M0c measurement harness (Private/Bench): GPU frame time and adapter name.
		PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "RenderCore" });

		bool bWithSteam = Environment.GetEnvironmentVariable("SHELFWRIGHT_WITH_STEAM") == "1";
		PublicDefinitions.Add("SHELFWRIGHT_WITH_STEAM=" + (bWithSteam ? "1" : "0"));
		if (bWithSteam)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "OnlineSubsystemUtils" });
		}
	}
}
