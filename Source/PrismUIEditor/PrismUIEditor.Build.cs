using UnrealBuildTool;

public class PrismUIEditor : ModuleRules
{
	public PrismUIEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PrismUI"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"UnrealEd",
			"Json",
			"AssetDefinition",
			"AssetTools",
			"AssetRegistry",
			"ClassViewer",
			"ContentBrowser",
			"DataValidation",
			"EngineAssetDefinitions",
			"RenderCore",
			"ToolMenus",
			"UMG",
			"PropertyEditor",
			"Projects",
			"AppFramework",
			"InputCore",
			"ApplicationCore",
			"UMGEditor",
			"CommonUI",
			// The test of the menu gives a player the key that opens one.
			"EnhancedInput"
		});
	}
}
