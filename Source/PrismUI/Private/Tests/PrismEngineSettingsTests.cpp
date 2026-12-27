// Which of the engine's own settings a Prism widget really uses: the editor hides the others in the Details panel.

#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismTextStyle.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismEngineSettingsTestsPrivate
{
	/** A colour nothing in Prism produces: if it survives SynchronizeProperties, Prism left the colour alone. */
	const FLinearColor Sentinel(0.123f, 0.456f, 0.789f, 1.f);

	UWorld* FindAnyWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextEngineSettingsTest, "PrismUI.Text.EngineSettings", PrismTests::Flags)
bool FPrismTextEngineSettingsTest::RunTest(const FString& Parameters)
{
	using namespace PrismEngineSettingsTestsPrivate;

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->TakeWidget();
	TestTrue(TEXT("The default text style (Body.Medium) is active"), Text->IsTypographyActive());
	TestTrue(TEXT("...so the theme gives the colour"), Text->IsColorSetByPrism());
	Text->SetTypography(NAME_None);
	TestFalse(TEXT("None: no text style"), Text->IsTypographyActive());
	TestFalse(TEXT("...and Theme leaves the colour to the engine"), Text->IsColorSetByPrism());
	Text->SetTypography(TEXT("No.Such.Style"));
	TestFalse(TEXT("A token the theme does not have: no text style"), Text->IsTypographyActive());

	TStrongObjectPtr<UPrismTextStyle> Style(NewObject<UPrismTextStyle>(GetTransientPackage()));
	Style->Typography = TEXT("Heading.Large");
	Text->SetStyle(Style.Get());
	TestTrue(TEXT("A Text Style with a token: its text style is active, whatever the widget's own token"), Text->IsTypographyActive());
	Style->Typography = NAME_None;
	TestFalse(TEXT("A Text Style without one: none"), Text->IsTypographyActive());
	Text->SetStyle(nullptr);

	// Cross-check against what ApplyTypography really does: a colour put on the widget survives exactly when Prism
	// does not set the colour.
	const EPrismTextColorMode Modes[] = { EPrismTextColorMode::Theme, EPrismTextColorMode::Custom, EPrismTextColorMode::Inherit, EPrismTextColorMode::Gradient };
	const FName Typographies[] = { TEXT("Body.Medium"), NAME_None };
	for (const bool bEmptyGradient : { false, true })
	{
		FPrismGradient Gradient;
		if (bEmptyGradient)
		{
			Gradient.Stops.Reset();
		}
		Text->SetTextGradient(Gradient);
		for (const FName Typography : Typographies)
		{
			for (const EPrismTextColorMode Mode : Modes)
			{
				Text->SetTypography(Typography);
				Text->SetColorMode(Mode);
				Text->SetColorAndOpacity(FSlateColor(Sentinel));
				Text->SynchronizeProperties();
				const bool bKept = Text->GetColorAndOpacity().IsColorSpecified() && Text->GetColorAndOpacity().GetSpecifiedColor().Equals(Sentinel);
				const FString Case = FString::Printf(TEXT("%s, typography %s%s"), *UEnum::GetValueAsString(Mode), *Typography.ToString(),
					bEmptyGradient ? TEXT(", gradient without stops") : TEXT(""));
				TestEqual(*FString::Printf(TEXT("%s: IsColorSetByPrism matches what happens to the colour"), *Case), Text->IsColorSetByPrism(), !bKept);
			}
		}
	}
	Text->SetTypography(NAME_None);
	Text->SetTextGradient(FPrismGradient());
	Text->SetColorMode(EPrismTextColorMode::Gradient);
	TestTrue(TEXT("A gradient with stops sets the colour even without a text style"), Text->IsColorSetByPrism());
	Text->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonEngineSettingsTest, "PrismUI.Widgets.ButtonEngineSettings", PrismTests::Flags)
bool FPrismButtonEngineSettingsTest::RunTest(const FString& Parameters)
{
	using namespace PrismEngineSettingsTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the controls in"), World))
	{
		return false;
	}

	UPrismButton* Button = CreateWidget<UPrismButton>(World, UPrismButton::StaticClass());
	if (!TestNotNull(TEXT("The button is created"), Button))
	{
		return false;
	}
	TestFalse(TEXT("The built-in Primary look gives the label its colour: Foreground Color reaches nothing"), Button->UsesForegroundColor());
	TStrongObjectPtr<UPrismButtonStyle> Style(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	Style->Look.Normal.bSetContentColor = false;
	Button->SetPrismStyle(Style.Get());
	TestTrue(TEXT("A style whose Normal look gives no content colour: Foreground Color reaches the label"), Button->UsesForegroundColor());
	TestFalse(TEXT("A button without a Blueprint has no input action icon"), Button->HasInputActionWidget());
	TestFalse(TEXT("...nor does its class default object"), GetDefault<UPrismButton>()->HasInputActionWidget());

	for (UClass* Class : { UPrismCheckBox::StaticClass(), UPrismSwitch::StaticClass(), UPrismRadioButton::StaticClass() })
	{
		UPrismButtonBase* Control = CreateWidget<UPrismButtonBase>(World, Class);
		if (TestNotNull(*FString::Printf(TEXT("%s is created"), *Class->GetName()), Control))
		{
			TestFalse(*FString::Printf(TEXT("%s: Foreground Color reaches nothing"), *Class->GetName()), Control->UsesForegroundColor());
			TestFalse(*FString::Printf(TEXT("%s: no input action icon"), *Class->GetName()), Control->HasInputActionWidget());
		}
	}
	return true;
}

#endif
