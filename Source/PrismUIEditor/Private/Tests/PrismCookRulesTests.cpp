#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PrismCookRules.h"
#include "Styles/PrismKeyGlyphs.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCookRulesTest, "PrismUI.Cook.SettingsThemes",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismCookRulesTest::RunTest(const FString& Parameters)
{
	const FSoftObjectPath Dark(TEXT("/PrismUI/Themes/UI_PrismThemeDark.UI_PrismThemeDark"));
	const FSoftObjectPath Light(TEXT("/PrismUI/Themes/UI_PrismThemeLight.UI_PrismThemeLight"));

	const TStrongObjectPtr<UPrismUISettings> Settings(NewObject<UPrismUISettings>(GetTransientPackage()));
	// A new settings object starts with the project's values.
	Settings->DefaultTheme.Reset();
	Settings->AvailableThemes.Reset();
	Settings->KeyGlyphs.Reset();
	TArray<FName> Packages;
	PrismCookRules::GatherSettingsPackages(*Settings, Packages);
	TestEqual(TEXT("Nothing in the settings: nothing to add"), Packages.Num(), 0);

	Settings->DefaultTheme = TSoftObjectPtr<UPrismTheme>(Dark);
	Settings->AvailableThemes = { TSoftObjectPtr<UPrismTheme>(Dark), TSoftObjectPtr<UPrismTheme>(), TSoftObjectPtr<UPrismTheme>(Light) };
	PrismCookRules::GatherSettingsPackages(*Settings, Packages);
	TestEqual(TEXT("Each theme package once, empty entries left out"), Packages.Num(), 2);
	TestTrue(TEXT("The default theme is cooked"), Packages.Contains(FName(TEXT("/PrismUI/Themes/UI_PrismThemeDark"))));
	TestTrue(TEXT("An available theme is cooked"), Packages.Contains(FName(TEXT("/PrismUI/Themes/UI_PrismThemeLight"))));

	// A theme deleted after it was chosen is left out, with a warning that names the setting.
	const FSoftObjectPath Deleted(TEXT("/Game/PrismCookRulesTest/UI_DeletedTheme.UI_DeletedTheme"));
	Settings->DefaultTheme = TSoftObjectPtr<UPrismTheme>(Deleted);
	AddExpectedMessagePlain(TEXT("Setting=DefaultTheme Package=/Game/PrismCookRulesTest/UI_DeletedTheme Result=Missing"), ELogVerbosity::Warning);
	PrismCookRules::GatherSettingsPackages(*Settings, Packages);
	TestFalse(TEXT("A missing theme is not cooked"), Packages.Contains(FName(TEXT("/Game/PrismCookRulesTest/UI_DeletedTheme"))));
	TestEqual(TEXT("...and the others still are"), Packages.Num(), 2);

	// The key glyphs asset, which brings its icons with it, follows the same rule. Any package that exists will do here.
	Settings->KeyGlyphs = TSoftObjectPtr<UPrismKeyGlyphs>(FSoftObjectPath(TEXT("/PrismUI/Textures/T_PrismNoise.T_PrismNoise")));
	Settings->DefaultTheme = TSoftObjectPtr<UPrismTheme>(Dark);
	PrismCookRules::GatherSettingsPackages(*Settings, Packages);
	TestTrue(TEXT("The key glyphs are cooked"), Packages.Num() == 3 && Packages.Contains(FName(TEXT("/PrismUI/Textures/T_PrismNoise"))));

	// The built-in theme's sounds, styles and fonts, only while no theme of the project's takes its place.
	PrismCookRules::GatherBuiltInThemePackages(*Settings, Packages);
	TestEqual(TEXT("A project with its own theme does not carry the built-in one's assets"), Packages.Num(), 0);
	Settings->DefaultTheme.Reset();
	PrismCookRules::GatherBuiltInThemePackages(*Settings, Packages);
	for (const TCHAR* Name : { TEXT("Hover"), TEXT("Click"), TEXT("Back"), TEXT("Toggle"), TEXT("Tick"), TEXT("Error"), TEXT("Open"), TEXT("Close"), TEXT("Notify") })
	{
		const FName Package(FString::Printf(TEXT("/PrismUI/Sounds/S_Prism%s"), Name));
		TestTrue(FString::Printf(TEXT("%s is cooked with the built-in theme"), *Package.ToString()), Packages.Contains(Package));
	}

	TestTrue(TEXT("Its styles are cooked too"), Packages.Contains(FName(TEXT("/PrismUI/Styles/UI_PrismButtonPrimary"))) && Packages.Contains(FName(TEXT("/PrismUI/Styles/UI_PrismDialogDefault"))));

	// What the code loads by path is cooked too, and it exists.
	PrismCookRules::GatherCodePackages(Packages);
	TestTrue(TEXT("The text shadow material is cooked"), Packages.Contains(FName(TEXT("/PrismUI/Materials/M_PrismTextShadow"))));
	TestTrue(TEXT("The inner text shadow material is cooked"), Packages.Contains(FName(TEXT("/PrismUI/Materials/M_PrismTextInnerShadow"))));
	TestTrue(TEXT("The text gradient material is cooked"), Packages.Contains(FName(TEXT("/PrismUI/Materials/M_PrismTextGradientRamp"))));
	for (const FName Package : Packages)
	{
		TestTrue(FString::Printf(TEXT("%s exists"), *Package.ToString()), FPackageName::DoesPackageExist(Package.ToString()));
	}
	return true;
}

#endif
