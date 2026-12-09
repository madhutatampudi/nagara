// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class NagaraTarget : TargetRules
{
	public NagaraTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		// UE 5.9: V8's only change is IncludeTestsFolder = false for non-editor targets. V7 kept Tests/ in the
		// game build, which the shared UnrealGame environment forbids. Automation tests run in the editor
		// target (always includes Tests/); the scripted checks live outside Tests/.
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Nagara");
	}
}
