using UnrealBuildTool;

public class PrismUIShowcase : ModuleRules
{
	public PrismUIShowcase(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG",
			"CommonUI",
			"PrismUI"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CommonInput",
			"EnhancedInput",
			// CommonUI's action binding types (FUIActionTag) are gameplay tags.
			"GameplayTags",
			"InputCore",
			"Slate",
			"SlateCore"
		});
	}
}
