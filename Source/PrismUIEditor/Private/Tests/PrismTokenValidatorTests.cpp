// What the token validator reports in themes, styles and Widget Blueprints, and what it leaves alone.

#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Editor.h"
#include "EditorValidatorSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Font.h"
#include "Materials/Material.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/FeedbackContext.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Validation/PrismTokenCheck.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTokenValidatorTestsPrivate
{
	using PrismTokenCheck::FIssue;

	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	UPrismTheme* MakeTheme(UPrismTheme* Parent = UPrismTheme::GetBuiltInTheme())
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = Parent;
		return Theme;
	}

	TArray<FIssue> CheckTheme(const UPrismTheme& Theme)
	{
		TArray<FIssue> Issues;
		PrismTokenCheck::CheckTheme(Theme, Issues);
		return Issues;
	}

	TArray<FIssue> CheckTokens(const UObject& Object, const UPrismTheme& Theme)
	{
		TArray<FIssue> Issues;
		const UPrismTheme* Themes[] = { &Theme };
		PrismTokenCheck::CheckTokens(Object, Themes, FText::GetEmpty(), Issues);
		return Issues;
	}

	/** Exactly one issue, of this severity, whose message has every part. */
	void ExpectOne(FAutomationTestBase& Test, const FString& What, const TArray<FIssue>& Issues, bool bError, std::initializer_list<const TCHAR*> Parts)
	{
		bool bMatches = Issues.Num() == 1 && Issues[0].bError == bError;
		for (const TCHAR* Part : Parts)
		{
			bMatches = bMatches && Issues[0].Message.ToString().Contains(Part);
		}
		if (!bMatches)
		{
			FString Found;
			for (const FIssue& Issue : Issues)
			{
				Found += FString::Printf(TEXT("\n  %s: %s"), Issue.bError ? TEXT("error") : TEXT("warning"), *Issue.Message.ToString());
			}
			Test.AddError(FString::Printf(TEXT("%s: expected one %s, found %d%s"), *What, bError ? TEXT("error") : TEXT("warning"), Issues.Num(), *Found));
		}
	}

	void ExpectNone(FAutomationTestBase& Test, const FString& What, const TArray<FIssue>& Issues)
	{
		for (const FIssue& Issue : Issues)
		{
			Test.AddError(FString::Printf(TEXT("%s: nothing expected, found: %s"), *What, *Issue.Message.ToString()));
		}
	}

	FPrismFill MakeFill(FName Token)
	{
		return FPrismFill(FPrismColor(Token));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismValidatorDefaultStylesTest, "PrismUI.Validation.DefaultStyles", PrismTokenValidatorTestsPrivate::Flags)
bool FPrismValidatorDefaultStylesTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenValidatorTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme());
	const TStrongObjectPtr<UPrismToggleStyle> Toggle(NewObject<UPrismToggleStyle>(GetTransientPackage()));
	const TStrongObjectPtr<UPrismDialogStyle> Dialog(NewObject<UPrismDialogStyle>(GetTransientPackage()));
	Toggle->ResetToKind(EPrismIndicatorKind::Switch);
	const FName Switch(TEXT("Switch.Default"));
	Theme->Styles.Add(Switch, Toggle.Get());
	Theme->Styles.Add(TEXT("Dialog.Default"), Dialog.Get());
	// Any other name can hold any style.
	Theme->Styles.Add(TEXT("Switch.Small"), Dialog.Get());
	ExpectNone(*this, TEXT("Styles that fit"), CheckTheme(*Theme));
	Toggle->ResetToKind(EPrismIndicatorKind::Check);
	ExpectOne(*this, TEXT("A check box's style for every switch"), CheckTheme(*Theme), false, { TEXT("Switch.Default"), TEXT("Kind"), *Toggle->GetName() });
	Theme->Styles.Add(Switch, Dialog.Get());
	ExpectOne(*this, TEXT("A dialog's style for every switch"), CheckTheme(*Theme), false, { TEXT("Switch.Default"), TEXT("built-in look") });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismValidatorThemeTest, "PrismUI.Validation.Theme", PrismTokenValidatorTestsPrivate::Flags)
bool FPrismValidatorThemeTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenValidatorTestsPrivate;
	ExpectNone(*this, TEXT("The built-in theme"), CheckTheme(*UPrismTheme::GetBuiltInTheme()));
	ExpectNone(*this, TEXT("The built-in light theme"), CheckTheme(*UPrismTheme::GetBuiltInLightTheme()));

	// The assets that come with the plugin. When a name is missing, Tools/Python/prism_create_theme_assets.py adds it.
	for (const TCHAR* Name : { TEXT("UI_PrismThemeDark"), TEXT("UI_PrismThemeLight"), TEXT("UI_PrismThemeDarkColorBlind"), TEXT("UI_PrismThemeLightColorBlind") })
	{
		const UPrismTheme* Shipped = LoadObject<UPrismTheme>(nullptr, *FString::Printf(TEXT("/PrismUI/Themes/%s.%s"), Name, Name));
		if (TestNotNull(Name, Shipped))
		{
			ExpectNone(*this, Name, CheckTheme(*Shipped));
			for (const auto& [StyleName, Style] : Shipped->Styles)
			{
				const UPrismStyleAsset* Asset = Style.LoadSynchronous();
				ExpectNone(*this, StyleName.ToString(), Asset ? CheckTokens(*Asset, *Shipped) : TArray<FIssue>());
			}
		}
	}

	// Aliases.
	{
		UPrismTheme* Theme = MakeTheme();
		Theme->ColorAliases.Add(TEXT("Card"), TEXT("Primary"));
		Theme->NumberAliases.Add(TEXT("Radius.Card"), TEXT("Radius.Md"));
		ExpectNone(*this, TEXT("Aliases that reach a value"), CheckTheme(*Theme));
		Theme->ColorAliases.Add(TEXT("Glow"), TEXT("Blue.500"));
		ExpectOne(*this, TEXT("An alias to a name nobody has"), CheckTheme(*Theme), true, { TEXT("Color Aliases"), TEXT("Glow"), TEXT("Blue.500") });
	}
	{
		UPrismTheme* Theme = MakeTheme();
		Theme->NumberAliases.Add(TEXT("Loop.A"), TEXT("Loop.B"));
		Theme->NumberAliases.Add(TEXT("Loop.B"), TEXT("Loop.A"));
		const TArray<FIssue> Issues = CheckTheme(*Theme);
		TestTrue(TEXT("A loop: an error for both names"), Issues.Num() == 2 && Issues[0].bError && Issues[1].bError && Issues[0].Message.ToString().Contains(TEXT("loop")));
	}
	{
		UPrismTheme* Theme = MakeTheme();
		Theme->Colors.Add(TEXT("Card"), FLinearColor::Red);
		Theme->ColorAliases.Add(TEXT("Card"), TEXT("Primary"));
		ExpectOne(*this, TEXT("An alias under a value of its own theme"), CheckTheme(*Theme), false, { TEXT("Card"), TEXT("Colors") });
	}
	{
		// The parent's alias is fine there; the child turns the name it leads to into one that leads nowhere.
		UPrismTheme* Parent = MakeTheme();
		Parent->Colors.Add(TEXT("Blue.500"), FLinearColor::Blue);
		Parent->ColorAliases.Add(TEXT("Card"), TEXT("Blue.500"));
		UPrismTheme* Child = MakeTheme(Parent);
		ExpectNone(*this, TEXT("A child without aliases"), CheckTheme(*Child));
		Child->ColorAliases.Add(TEXT("Blue.500"), TEXT("Card"));
		TestEqual(TEXT("A child that closes a loop with its parent's alias: both names"), CheckTheme(*Child).Num(), 2);
	}

	// Parents.
	{
		UPrismTheme* First = MakeTheme();
		UPrismTheme* Second = MakeTheme(First);
		First->Parent = Second;
		First->Colors = UPrismTheme::GetBuiltInTheme()->Colors;
		First->Numbers = UPrismTheme::GetBuiltInTheme()->Numbers;
		First->Fonts = UPrismTheme::GetBuiltInTheme()->Fonts;
		First->Typography = UPrismTheme::GetBuiltInTheme()->Typography;
		First->Shadows = UPrismTheme::GetBuiltInTheme()->Shadows;
		First->Easings = UPrismTheme::GetBuiltInTheme()->Easings;
		ExpectOne(*this, TEXT("Parents in a loop"), CheckTheme(*First), true, { TEXT("Parent") });
		First->Parent = nullptr;
		ExpectNone(*this, TEXT("A theme with every name and no parent"), CheckTheme(*First));
		First->Shadows.Remove(TEXT("Shadow.Md"));
		ExpectOne(*this, TEXT("...without one of them"), CheckTheme(*First), false, { TEXT("Shadows"), TEXT("Shadow.Md") });
	}
	{
		const TArray<FIssue> Issues = CheckTheme(*MakeTheme(nullptr));
		TestEqual(TEXT("An empty theme without a parent: one warning for each list"), Issues.Num(), 6);
		TestTrue(TEXT("...that names some and counts the rest"), Issues.Num() > 1 && Issues[1].Message.ToString().Contains(TEXT("more")));
	}

	// Fonts and text styles.
	{
		UPrismTheme* Theme = MakeTheme();
		FPrismTypography Style;
		Style.Typeface = TEXT("Heavy");
		Theme->Typography.Add(TEXT("Title"), Style);
		ExpectOne(*this, TEXT("A typeface the font does not have"), CheckTheme(*Theme), false, { TEXT("Title"), TEXT("Heavy"), TEXT("Roboto") });
		Theme->Typography[TEXT("Title")].Typeface = TEXT("Bold");
		Theme->Typography[TEXT("Title")].FontFamily = TEXT("Handwriting");
		const TArray<FIssue> Issues = CheckTheme(*Theme);
		TestTrue(TEXT("A font family the theme does not have is an error"), Issues.ContainsByPredicate([](const FIssue& Issue) { return Issue.bError && Issue.Message.ToString().Contains(TEXT("Handwriting")); }));
	}
	{
		// The parent's bold styles in a font that has no bold.
		UPrismTheme* Theme = MakeTheme();
		Theme->Fonts.Add(TEXT("Display")).Font = UPrismTheme::GetBuiltInTheme()->Fonts[TEXT("Monospace")].Font;
		const UFont* Mono = Theme->Fonts[TEXT("Display")].Font.LoadSynchronous();
		TestTrue(TEXT("The test's font has no Bold"), Mono && !UPrismTheme::FontHasTypeface(Mono, TEXT("Bold")));
		TestTrue(TEXT("Another font for a family: the inherited styles it cannot draw are named"), CheckTheme(*Theme).ContainsByPredicate([](const FIssue& Issue)
		{
			return !Issue.bError && Issue.Message.ToString().Contains(TEXT("Heading.Large")) && Issue.Message.ToString().Contains(TEXT("Bold"));
		}));
	}
	{
		UPrismTheme* Theme = MakeTheme();
		Theme->Fonts.Add(TEXT("Empty"));
		ExpectOne(*this, TEXT("A font family without a font"), CheckTheme(*Theme), false, { TEXT("Fonts"), TEXT("Empty") });
	}

	// Icons, sounds, gradients and styles.
	{
		UPrismTheme* Theme = MakeTheme();
		Theme->Icons.Add(TEXT("Coin"), TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"))));
		Theme->Sounds.Add(TEXT("Sound.Hover"), nullptr);
		ExpectNone(*this, TEXT("A texture icon and a sound switched off"), CheckTheme(*Theme));
		Theme->Icons.Add(TEXT("Surface"), UMaterial::GetDefaultMaterial(MD_Surface));
		ExpectOne(*this, TEXT("An icon with a surface material"), CheckTheme(*Theme), true, { TEXT("Surface"), TEXT("User Interface") });
		Theme->Icons.Remove(TEXT("Surface"));
		TStrongObjectPtr<UDataTable> Table(NewObject<UDataTable>());
		Theme->Icons.Add(TEXT("Table"), Table.Get());
		ExpectOne(*this, TEXT("An icon that is no image"), CheckTheme(*Theme), true, { TEXT("Table"), TEXT("Data Table") });
		Theme->Icons.Remove(TEXT("Table"));
		Theme->Icons.Add(TEXT("Nothing"), nullptr);
		ExpectOne(*this, TEXT("An icon without an asset"), CheckTheme(*Theme), true, { TEXT("Nothing"), TEXT("no asset") });
		Theme->Icons.Remove(TEXT("Nothing"));
		Theme->Gradients.Add(TEXT("Gradient.Hero"), nullptr);
		ExpectOne(*this, TEXT("A gradient without an asset"), CheckTheme(*Theme), false, { TEXT("Gradients"), TEXT("Gradient.Hero") });
		Theme->Gradients.Empty();
		Theme->Styles.Add(TEXT("Button.Play"), nullptr);
		ExpectOne(*this, TEXT("A style without an asset"), CheckTheme(*Theme), false, { TEXT("Styles"), TEXT("Button.Play") });
	}
	{
		UPrismTheme* Theme = MakeTheme();
		AddExpectedMessage(TEXT("S_Gone"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
		Theme->Sounds.Add(TEXT("Sound.Mine"), TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/PrismUITests/S_Gone.S_Gone"))));
		ExpectOne(*this, TEXT("A sound that was deleted"), CheckTheme(*Theme), true, { TEXT("Sound.Mine"), TEXT("S_Gone") });
	}

	// Tokens a theme uses itself.
	{
		UPrismTheme* Theme = MakeTheme();
		FPrismShadow Shadow;
		Shadow.Color = FPrismColor(FName(TEXT("Glow")));
		Theme->Shadows.Add(TEXT("Shadow.Glow")).Layers.Add(Shadow);
		ExpectOne(*this, TEXT("A shadow in a colour the theme does not have"), CheckTheme(*Theme), false, { TEXT("Shadow.Glow"), TEXT("Glow"), TEXT("colour") });
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismValidatorStyleTest, "PrismUI.Validation.Style", PrismTokenValidatorTestsPrivate::Flags)
bool FPrismValidatorStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenValidatorTestsPrivate;
	TStrongObjectPtr<UPrismTheme> Theme(MakeTheme());
	Theme->Colors.Add(TEXT("Brand"), FLinearColor::Red);

	TStrongObjectPtr<UPrismButtonStyle> Style(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	ExpectNone(*this, TEXT("A new style"), CheckTokens(*Style, *Theme));
	Style->Look.Normal.Shape.Fills = { MakeFill(TEXT("Brand")), MakeFill(TEXT("Primary")) };
	ExpectNone(*this, TEXT("Tokens the theme and its parent have"), CheckTokens(*Style, *Theme));
	ExpectOne(*this, TEXT("A theme without the token"), CheckTokens(*Style, *UPrismTheme::GetBuiltInTheme()), false, { TEXT("Fills [0]"), TEXT("Brand"), TEXT("PrismBuiltInTheme") });

	// A style does not say which theme it is made for: a name only another theme of the project has is that theme's.
	const auto CheckStyle = [&Style](std::initializer_list<const UPrismTheme*> Themes, std::initializer_list<const UPrismTheme*> Others)
	{
		TArray<FIssue> Issues;
		PrismTokenCheck::CheckStyle(*Style, TArray<const UPrismTheme*>(Themes), [&Others]() { return TArray<const UPrismTheme*>(Others); }, Issues);
		return Issues;
	};
	const UPrismTheme* BuiltIn = UPrismTheme::GetBuiltInTheme();
	ExpectNone(*this, TEXT("Made for another theme of the project"), CheckStyle({ BuiltIn }, { BuiltIn, Theme.Get() }));
	ExpectOne(*this, TEXT("A name no theme has"), CheckStyle({ BuiltIn }, { BuiltIn }), false, { TEXT("Brand") });
	ExpectOne(*this, TEXT("A name one of the project's own themes lacks"), CheckStyle({ Theme.Get(), BuiltIn }, { BuiltIn, Theme.Get() }), false, { TEXT("Brand"), TEXT("PrismBuiltInTheme") });

	// What a setting switches off is not reported: the stops of a solid fill, a state's shadows that are not overridden.
	FPrismFill Stale = MakeFill(TEXT("Brand"));
	Stale.Stops.Emplace(0.f, FPrismColor(FName(TEXT("Old.Colour"))));
	Style->Look.Normal.Shape.Fills = { Stale };
	ExpectNone(*this, TEXT("Stops of a solid fill"), CheckTokens(*Style, *Theme));
	Style->Look.Normal.Shape.Fills[0].Type = EPrismFillType::LinearGradient;
	ExpectOne(*this, TEXT("...and of a gradient"), CheckTokens(*Style, *Theme), false, { TEXT("Stops [0]"), TEXT("Old.Colour") });
	Style->Look.Normal.Shape.Fills.Reset();

	Style->bSetSize = false;
	Style->LabelTypography = TEXT("Label.Huge");
	ExpectNone(*this, TEXT("A text style with Set Size off"), CheckTokens(*Style, *Theme));
	Style->bSetSize = true;
	ExpectOne(*this, TEXT("...and on"), CheckTokens(*Style, *Theme), false, { TEXT("text style"), TEXT("Label.Huge") });

	// A theme without a name the built-in one has: said once, for the theme.
	TStrongObjectPtr<UPrismTheme> Bare(MakeTheme(nullptr));
	Style->LabelTypography = TEXT("Label.Small");
	ExpectNone(*this, TEXT("A built-in name in a theme without a parent"), CheckTokens(*Style, *Bare));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismValidatorWidgetBlueprintTest, "PrismUI.Validation.WidgetBlueprint", PrismTokenValidatorTestsPrivate::Flags)
bool FPrismValidatorWidgetBlueprintTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenValidatorTestsPrivate;
	UEditorValidatorSubsystem* Validation = GEditor ? GEditor->GetEditorSubsystem<UEditorValidatorSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("The editor's data validation"), Validation))
	{
		return false;
	}

	TStrongObjectPtr<UPrismTheme> Default(MakeTheme());
	TStrongObjectPtr<UPrismTheme> Offered(MakeTheme());
	TStrongObjectPtr<UPrismTheme> Override(MakeTheme());
	TStrongObjectPtr<UPrismButtonStyle> ButtonStyle(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	TStrongObjectPtr<UPrismDialogStyle> DialogStyle(NewObject<UPrismDialogStyle>(GetTransientPackage()));
	Default->Colors.Add(TEXT("Brand"), FLinearColor::Red);
	Offered->Colors.Add(TEXT("Brand"), FLinearColor::Blue);
	Override->Colors.Add(TEXT("Override.Only"), FLinearColor::Green);
	for (UPrismTheme* Theme : { Default.Get(), Offered.Get(), Override.Get() })
	{
		Theme->Styles.Add(TEXT("Button.Play"), ButtonStyle.Get());
		Theme->Styles.Add(TEXT("Dialog.Quit"), DialogStyle.Get());
	}
	UPrismUISettings* Settings = GetMutableDefault<UPrismUISettings>();
	const TGuardValue<TSoftObjectPtr<UPrismTheme>> DefaultGuard(Settings->DefaultTheme, Default.Get());
	const TGuardValue<TArray<TSoftObjectPtr<UPrismTheme>>> OfferedGuard(Settings->AvailableThemes, { Default.Get(), Offered.Get() });

	UPackage* Package = CreatePackage(TEXT("/Temp/PrismTokenValidator/WBP_Tokens"));
	UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
	Factory->ParentClass = UUserWidget::StaticClass();
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, TEXT("WBP_Tokens"), RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
	if (!TestNotNull(TEXT("The factory makes the Blueprint"), Blueprint))
	{
		return false;
	}
	UVerticalBox* Rows = Blueprint->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
	UPrismShape* Card = Blueprint->WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Card"));
	UPrismButton* Play = Blueprint->WidgetTree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass(), TEXT("Btn_Play"));
	Blueprint->WidgetTree->RootWidget = Rows;
	Rows->AddChildToVerticalBox(Card);
	Rows->AddChildToVerticalBox(Play);
	const auto Check = [Blueprint]
	{
		TArray<FIssue> Issues;
		PrismTokenCheck::CheckWidgetBlueprint(*Blueprint, Issues);
		return Issues;
	};

	ExpectNone(*this, TEXT("New widgets"), Check());
	Card->SetAppearance(FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Brand")))));
	Play->SetVariantName(TEXT("Button.Play"));
	ExpectNone(*this, TEXT("Names every theme has"), Check());

	Offered->Colors.Remove(TEXT("Brand"));
	ExpectOne(*this, TEXT("A name one of the offered themes lacks"), Check(), false, { TEXT("Card"), TEXT("Brand"), *Offered->GetName() });
	const EDataValidationResult Passed = [&]
	{
		FDataValidationContext Context;
		const EDataValidationResult Result = Validation->IsObjectValidWithContext(Blueprint, Context);
		TArray<FText> Warnings;
		TArray<FText> Errors;
		Context.SplitIssues(Warnings, Errors);
		TestTrue(TEXT("The editor's validation says so too"), Warnings.ContainsByPredicate([](const FText& Text) { return Text.ToString().Contains(TEXT("Brand")); }));
		return Result;
	}();
	TestTrue(TEXT("...as a warning: the asset is valid"), Passed == EDataValidationResult::Valid);

	Card->SetThemeOverride(Override.Get());
	ExpectOne(*this, TEXT("Under a theme override only that theme counts"), Check(), false, { TEXT("Brand"), *Override->GetName() });
	Card->SetAppearance(FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Override.Only")))));
	ExpectNone(*this, TEXT("...and its own names are fine"), Check());

	AddExpectedMessage(TEXT("Name=Dialog.Quit Result=WrongKind"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	Play->SetVariantName(TEXT("Dialog.Quit"));
	ExpectOne(*this, TEXT("A button with the name of a dialog style"), Check(), false, { TEXT("Btn_Play"), TEXT("button style"), TEXT("Dialog.Quit") });
	Play->SetVariantName(NAME_None);

	// The themes themselves, through the editor's validation: an error fails the asset.
	Default->ColorAliases.Add(TEXT("Card"), TEXT("Nowhere"));
	FDataValidationContext Context;
	TestTrue(TEXT("A theme with a broken alias is not valid"), Validation->IsObjectValidWithContext(Default.Get(), Context) == EDataValidationResult::Invalid);

	Blueprint->ClearFlags(RF_Public | RF_Standalone);
	Package->SetDirtyFlag(false);
	Blueprint->MarkAsGarbage();
	Package->MarkAsGarbage();
	return true;
}

#endif
