// UNVERIFIED-COMPILE: authored on Linux without an engine. Compare with the engine's
// Templates/TP_*/Source/*.Target.cs on the Windows machine (see docs/HUMAN_TODO.md).
using UnrealBuildTool;
using System;
using System.Collections.Generic;

public class LibrarianTarget : TargetRules
{
	public LibrarianTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Shelfwright");

		if (Environment.GetEnvironmentVariable("SHELFWRIGHT_WITH_STEAM") == "1")
		{
			EnablePlugins.Add("OnlineSubsystemSteam");
		}
	}
}
