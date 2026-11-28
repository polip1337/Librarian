// UNVERIFIED-COMPILE: see Librarian.Target.cs.
using UnrealBuildTool;
using System.Collections.Generic;

public class LibrarianEditorTarget : TargetRules
{
	public LibrarianEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "Shelfwright", "ShelfwrightEditor" });
	}
}
