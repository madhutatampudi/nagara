// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Nagara : ModuleRules
{
	public Nagara(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"PhysicsCore",
			"NavigationSystem",
			"CommonUI",
			"CommonInput"
		});

		// Frame timing for the physics benchmark (GGameThreadTime / GPU cycles)
		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "RHI" });
		// Niagara: the owner's Fab effect packs (casts, slashes, loot drops), 2026-11-30
		PrivateDependencyModuleNames.Add("Niagara");
		// the owner's Modular Weapon Trails Lite plugin: sword blade trails (Fab plan row 2), 2026-11-30
		PrivateDependencyModuleNames.Add("ModularWeaponTrailsLite");

		// Loading screen (UI/NagaraLoadingScreen): the engine's movie player draws it on the loading thread
		PrivateDependencyModuleNames.AddRange(new string[] { "MoviePlayer", "Slate", "SlateCore" });

		// Hero humanize layer: two-bone leg IK (engine runtime module)
		PrivateDependencyModuleNames.Add("AnimationCore");

		// Map generation v2: runtime mesh tiles for the generated ground, and preview images of checked maps.
		// All three are engine runtime modules, not plugins.
		PrivateDependencyModuleNames.AddRange(new string[] { "GeometryCore", "GeometryFramework", "ImageWrapper" });


		PublicIncludePaths.AddRange(new string[] {
			"Nagara",
			"Nagara/Physics",
			"Nagara/Combat",
			"Nagara/Audio",
			"Nagara/World",
			"Nagara/Variant_Platforming",
			"Nagara/Variant_Platforming/Animation",
			"Nagara/Variant_Combat",
			"Nagara/Variant_Combat/AI",
			"Nagara/Variant_Combat/Animation",
			"Nagara/Variant_Combat/Gameplay",
			"Nagara/Variant_Combat/Interfaces",
			"Nagara/Variant_Combat/UI",
			"Nagara/Variant_SideScrolling",
			"Nagara/Variant_SideScrolling/AI",
			"Nagara/Variant_SideScrolling/Gameplay",
			"Nagara/Variant_SideScrolling/Interfaces",
			"Nagara/Variant_SideScrolling/UI",
			"Nagara/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
