using UnrealBuildTool;

public class PrismUI : ModuleRules
{
	public PrismUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Public: every module below appears in a public header (widget base classes, Slate widgets, settings).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"SlateCore",
			"Slate",
			"UMG",
			"CommonUI",
			"DeveloperSettings",
			// FKey is in public headers (Prism Key Hint).
			"InputCore",
			// The fade of scrolled content at its edges.
			"PrismUIShaders"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CommonInput",
			"EnhancedInput",
			// CommonUI's action binding types (FUIActionTag) are gameplay tags.
			"GameplayTags",
			"ApplicationCore",
			// The console command that lists the themes.
			"AssetRegistry",
			"Projects",
			"RenderCore"
		});

		// The interface of the renderer that draws text shadow masks off screen (FWidgetRenderer hands it out). Headers
		// only: its methods are virtual, so there is nothing to link, as in UMG.
		PrivateIncludePathModuleNames.Add("SlateRHIRenderer");
	}
}
