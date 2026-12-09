// Copyright 2026 Xae Game Systems. All Rights Reserved.
using UnrealBuildTool;

public class ModularWeaponTrailsLite : ModuleRules
{
    public ModularWeaponTrailsLite(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DeveloperSettings" });
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI" });
    }
}
