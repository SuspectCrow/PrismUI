// The styles a theme has for every widget of a kind: Switch.Default, Select.Default, Button.Primary.

#include "CommonInputSettings.h"
#include "ICommonInputModule.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"
#include "Tests/PrismStyleTestCommon.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestListEntry.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismCarousel.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismNumberBox.h"
#include "Widgets/PrismSection.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"
#include "Widgets/PrismTooltip.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDefaultStyleTestsPrivate
{
	using namespace PrismStyleTests;

	template <typename WidgetType>
	WidgetType* Make()
	{
		if constexpr (TIsDerivedFrom<WidgetType, UUserWidget>::Value)
		{
			UWorld* World = FindAnyWorld();
			return World ? CreateWidget<WidgetType>(World, WidgetType::StaticClass()) : nullptr;
		}
		else
		{
			return NewObject<WidgetType>(GetTransientPackage());
		}
	}

	UPrismToggleStyle* MakeToggle(EPrismIndicatorKind Kind)
	{
		UPrismToggleStyle* Style = NewObject<UPrismToggleStyle>(GetTransientPackage());
		Style->ResetToKind(Kind);
		Style->LabelTypography = TEXT("Heading.Small");
		return Style;
	}

	/** As a designer sets it in Details: there is no setter. */
	void SetLabelTypography(UPrismIndicatorButton& Control, FName Typography)
	{
		FindFProperty<FNameProperty>(UPrismIndicatorButton::StaticClass(), TEXT("LabelTypography"))->SetPropertyValue_InContainer(&Control, Typography);
		FPrismThemeRegistry::BroadcastThemeChanged();
	}

	/** So far, without the expected ones: a test passes with a warning, and only notes it. */
	int32 CountWarnings(const FAutomationTestBase& Test)
	{
		FAutomationTestExecutionInfo Info;
		Test.GetExecutionInfo(Info);
		return Info.GetWarningTotal();
	}

	const UPrismToggleStyle* Given(const UPrismIndicatorButton& Control) { return Control.GetIndicator()->GetToggleStyle(); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultToggleTest, "PrismUI.Theme.DefaultToggleStyles", PrismTests::Flags)
bool FPrismDefaultToggleTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultStyleTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(UPrismTheme::GetBuiltInTheme()));
	const TStrongObjectPtr<UPrismTheme> Child(MakeTheme(Theme.Get()));
	const TStrongObjectPtr<UPrismToggleStyle> Check(MakeToggle(EPrismIndicatorKind::Check));
	const TStrongObjectPtr<UPrismToggleStyle> Switch(MakeToggle(EPrismIndicatorKind::Switch));
	const TStrongObjectPtr<UPrismToggleStyle> Radio(MakeToggle(EPrismIndicatorKind::Radio));
	const TStrongObjectPtr<UPrismToggleStyle> Other(MakeToggle(EPrismIndicatorKind::Switch));
	FScopedDefaultTheme Scope(Theme.Get());

	const TStrongObjectPtr<UPrismCheckBox> CheckBox(Make<UPrismCheckBox>());
	const TStrongObjectPtr<UPrismSwitch> SwitchBox(Make<UPrismSwitch>());
	const TStrongObjectPtr<UPrismRadioButton> RadioButton(Make<UPrismRadioButton>());
	if (!TestTrue(TEXT("The controls are created"), CheckBox && SwitchBox && RadioButton))
	{
		return false;
	}
	// Held: a widget whose Slate side is gone no longer hears of theme changes.
	const TSharedRef<SWidget> Slates[] = { CheckBox->TakeWidget(), SwitchBox->TakeWidget(), RadioButton->TakeWidget() };
	const auto ExpectGiven = [&](const TCHAR* What, const UPrismToggleStyle* ForCheck, const UPrismToggleStyle* ForSwitch, const UPrismToggleStyle* ForRadio)
	{
		TestTrue(FString(What) + TEXT(": check box"), Given(*CheckBox) == ForCheck);
		TestTrue(FString(What) + TEXT(": switch"), Given(*SwitchBox) == ForSwitch);
		TestTrue(FString(What) + TEXT(": radio button"), Given(*RadioButton) == ForRadio);
	};

	ExpectGiven(TEXT("A theme without the names"), nullptr, nullptr, nullptr);
	const FName PlainTypography = SwitchBox->GetLabel()->GetTypography();

	// One at a time: a switch is a check box in code, and must not take its style.
	Theme->Styles.Add(TEXT("CheckBox.Default"), Check.Get());
	FPrismThemeRegistry::BroadcastThemeChanged();
	ExpectGiven(TEXT("Only the check box has one"), Check.Get(), nullptr, nullptr);
	Theme->Styles.Remove(TEXT("CheckBox.Default"));
	Theme->Styles.Add(TEXT("Switch.Default"), Switch.Get());
	FPrismThemeRegistry::BroadcastThemeChanged();
	ExpectGiven(TEXT("Only the switch has one"), nullptr, Switch.Get(), nullptr);
	Theme->Styles.Add(TEXT("CheckBox.Default"), Check.Get());
	Theme->Styles.Add(TEXT("RadioButton.Default"), Radio.Get());
	FPrismThemeRegistry::BroadcastThemeChanged();
	ExpectGiven(TEXT("Each has its own"), Check.Get(), Switch.Get(), Radio.Get());
	TestEqual(TEXT("The label has the style's text style"), SwitchBox->GetLabel()->GetTypography(), FName(TEXT("Heading.Small")));

	// Another theme on top of it.
	Child->Styles.Add(TEXT("Switch.Default"), Other.Get());
	Scope.Set(Child.Get());
	ExpectGiven(TEXT("The child's own before its parent's"), Check.Get(), Other.Get(), Radio.Get());
	Scope.Set(Theme.Get());
	ExpectGiven(TEXT("The parent again"), Check.Get(), Switch.Get(), Radio.Get());

	// The order: asset, name, default.
	Theme->Styles.Add(TEXT("Test.Named"), Other.Get());
	const TStrongObjectPtr<UPrismToggleStyle> Own(MakeToggle(EPrismIndicatorKind::Switch));
	SwitchBox->SetStyleName(TEXT("Test.Named"));
	TestTrue(TEXT("The name comes before the default"), Given(*SwitchBox) == Other.Get());
	SwitchBox->SetPrismStyle(Own.Get());
	TestTrue(TEXT("The asset before both"), Given(*SwitchBox) == Own.Get());
	SwitchBox->SetPrismStyle(nullptr);
	SwitchBox->SetStyleName(NAME_None);
	TestTrue(TEXT("Without them the default is back"), Given(*SwitchBox) == Switch.Get());

	// A text style chosen on the control.
	SetLabelTypography(*SwitchBox, TEXT("Label.Large"));
	TestEqual(TEXT("The default does not replace a changed text style"), SwitchBox->GetLabel()->GetTypography(), FName(TEXT("Label.Large")));
	TestTrue(TEXT("...and still gives the indicator its style"), Given(*SwitchBox) == Switch.Get());
	SwitchBox->SetStyleName(TEXT("Test.Named"));
	TestEqual(TEXT("A style that was asked for does"), SwitchBox->GetLabel()->GetTypography(), FName(TEXT("Heading.Small")));
	SwitchBox->SetStyleName(NAME_None);
	SetLabelTypography(*SwitchBox, PlainTypography);

	// Names that are not there, or there without an asset.
	Theme->Styles.Empty();
	Theme->Styles.Add(TEXT("Switch.Default"), nullptr);
	FPrismThemeRegistry::BroadcastThemeChanged();
	ExpectGiven(TEXT("Without the names again"), nullptr, nullptr, nullptr);
	TestEqual(TEXT("The label too is as before"), SwitchBox->GetLabel()->GetTypography(), PlainTypography);
	TestEqual(TEXT("None of this is worth a warning"), CountWarnings(*this), 0);

	// Styles that do not fit: one warning each, not one per theme change.
	AddExpectedMessage(TEXT("Style=.* Result=OtherKind"), EAutomationExpectedMessageFlags::Contains, 1);
	Theme->Styles.Add(TEXT("Switch.Default"), Check.Get());
	FPrismThemeRegistry::BroadcastThemeChanged();
	FPrismThemeRegistry::BroadcastThemeChanged();
	TestTrue(TEXT("A check box's style is used on a switch all the same"), Given(*SwitchBox) == Check.Get());
	AddExpectedMessage(TEXT("Name=Switch.Default Result=WrongKind"), EAutomationExpectedMessageFlags::Contains, 1, false);
	const TStrongObjectPtr<UPrismDialogStyle> Dialog(NewObject<UPrismDialogStyle>(GetTransientPackage()));
	Theme->Styles.Add(TEXT("Switch.Default"), Dialog.Get());
	FPrismThemeRegistry::BroadcastThemeChanged();
	FPrismThemeRegistry::BroadcastThemeChanged();
	TestNull(TEXT("A dialog's style is not"), Given(*SwitchBox));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultButtonTest, "PrismUI.Theme.DefaultButtonStyles", PrismTests::Flags)
bool FPrismDefaultButtonTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultStyleTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(UPrismTheme::GetBuiltInTheme()));
	const TStrongObjectPtr<UPrismTheme> Plain(MakeTheme(nullptr));
	FScopedDefaultTheme Scope(Theme.Get());

	// Each Variant's style with a radius of its own.
	const UEnum* Variants = StaticEnum<EPrismButtonVariant>();
	constexpr float FirstRadius = 101.f;
	for (int32 Index = 0; Index < Variants->NumEnums() - 1; ++Index)
	{
		const FPrismDefaultStyle& Default = PrismDefaultStyles::GetButton(static_cast<EPrismButtonVariant>(Variants->GetValueByIndex(Index)));
		TestEqual(TEXT("The name is the Variant's"), Default.Name, FName(TEXT("Button.") + Variants->GetNameStringByIndex(Index)));
		Theme->Styles.Add(Default.Name, MakeButtonStyle(FirstRadius + Index));
	}
	const TStrongObjectPtr<UPrismButton> Button(Make<UPrismButton>());
	if (!TestNotNull(TEXT("The button is created"), Button.Get()))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Button->TakeWidget();
	for (int32 Index = 0; Index < Variants->NumEnums() - 1; ++Index)
	{
		Button->SetVariant(static_cast<EPrismButtonVariant>(Variants->GetValueByIndex(Index)));
		TestEqual(TEXT("The button has the style of ") + Variants->GetNameStringByIndex(Index), GetRadius(*Button), FirstRadius + Index);
	}

	// A name that is not there goes on to the Variant's style, with the warning it always had.
	AddExpectedMessage(TEXT("Name=Test.Nope Result=UnknownStyle"), EAutomationExpectedMessageFlags::Contains, 1, false);
	Button->SetVariant(EPrismButtonVariant::Primary);
	TestEqual(TEXT("No warning so far"), CountWarnings(*this), 0);
	Button->SetVariantName(TEXT("Test.Nope"));
	TestEqual(TEXT("An unknown name leaves the Variant's style"), GetRadius(*Button), FirstRadius);
	Button->SetVariantName(NAME_None);

	// A theme without any style: the look in code.
	Scope.Set(Plain.Get());
	const FPrismInteractiveLook& InCode = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Primary);
	TestTrue(TEXT("Without the names: the built-in look"), FPrismInteractiveLook::StaticStruct()->CompareScriptStruct(&Button->GetBackground()->GetEffectiveLook(), &InCode, PPF_None));
	TestEqual(TEXT("...without a word"), CountWarnings(*this), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultLookTest, "PrismUI.Theme.DefaultWidgetStyles", PrismTests::Flags)
bool FPrismDefaultLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultStyleTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(UPrismTheme::GetBuiltInTheme()));
	const TStrongObjectPtr<UPrismTheme> Plain(MakeTheme(nullptr));
	FScopedDefaultTheme Scope(Plain.Get());
	// A dialog asks CommonUI for its Back action, which a test without a player has to load first.
	ICommonInputModule::GetSettings().LoadData();

	// A number of the look tells the designs apart: from the theme, and set on the widget by hand.
	constexpr float FromTheme = 611.f;
	constexpr float ByHand = 722.f;
	const auto CheckWidget = [&]<typename WidgetType, typename StyleType, typename LookType>(const TCHAR* Name, float LookType::* Number, WidgetType*, StyleType*)
	{
		StyleType* Style = NewObject<StyleType>(GetTransientPackage());
		Style->Look.*Number = FromTheme;
		Theme->Styles.Add(Name, Style);
		Scope.Set(Plain.Get());
		const TStrongObjectPtr<WidgetType> Widget(Make<WidgetType>());
		if (!TestNotNull(Name, Widget.Get()))
		{
			return;
		}
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const float BuiltIn = GetDefault<StyleType>()->Look.*Number;
		TestEqual(FString(Name) + TEXT(" missing: the built-in look"), Widget->GetEffectiveLook().*Number, BuiltIn);
		Scope.Set(Theme.Get());
		TestEqual(FString(Name) + TEXT(": the theme's"), Widget->GetEffectiveLook().*Number, FromTheme);
		LookType Look = GetDefault<StyleType>()->Look;
		Look.*Number = ByHand;
		Widget->SetLook(Look);
		TestEqual(FString(Name) + TEXT(": a look set by hand stays"), Widget->GetEffectiveLook().*Number, ByHand);
		Scope.Set(Plain.Get());
		Scope.Set(Theme.Get());
		TestEqual(FString(Name) + TEXT(": ...in another theme too"), Widget->GetEffectiveLook().*Number, ByHand);
		Widget->SetStyleName(Name);
		TestEqual(FString(Name) + TEXT(": asked for by name it replaces the look"), Widget->GetEffectiveLook().*Number, FromTheme);
		Widget->SetStyleName(NAME_None);
		Widget->SetLook(GetDefault<WidgetType>()->GetEffectiveLook());
		TestEqual(FString(Name) + TEXT(": with its first look the theme's is back"), Widget->GetEffectiveLook().*Number, FromTheme);
	};
	CheckWidget(TEXT("Select.Default"), &FPrismSelectLook::MarkSpacing, static_cast<UPrismSelect*>(nullptr), static_cast<UPrismSelectStyle*>(nullptr));
	CheckWidget(TEXT("Section.Default"), &FPrismSectionLook::ContentSpacing, static_cast<UPrismSection*>(nullptr), static_cast<UPrismSectionStyle*>(nullptr));
	CheckWidget(TEXT("Dialog.Default"), &FPrismDialogLook::PanelMaxWidth, static_cast<UPrismDialog*>(nullptr), static_cast<UPrismDialogStyle*>(nullptr));
	CheckWidget(TEXT("Carousel.Default"), &FPrismCarouselLook::ArrowSize, static_cast<UPrismCarousel*>(nullptr), static_cast<UPrismCarouselStyle*>(nullptr));
	CheckWidget(TEXT("NumberBox.Default"), &FPrismNumberBoxLook::MinWidth, static_cast<UPrismNumberBox*>(nullptr), static_cast<UPrismNumberBoxStyle*>(nullptr));

	// A tooltip asks each time it is shown.
	const TStrongObjectPtr<UPrismTooltipWidget> Tooltip(Make<UPrismTooltipWidget>());
	const TSharedRef<SWidget> TooltipSlate = Tooltip->TakeWidget();
	Tooltip->SetStyle(nullptr, NAME_None);
	TestNull(TEXT("Tooltip: the built-in one"), Tooltip->GetActiveStyle());
	UPrismTooltipStyle* TooltipStyle = NewObject<UPrismTooltipStyle>(GetTransientPackage());
	Theme->Styles.Add(TEXT("Tooltip.Default"), TooltipStyle);
	Tooltip->SetStyle(nullptr, NAME_None);
	TestTrue(TEXT("Tooltip: the theme's"), Tooltip->GetActiveStyle() == TooltipStyle);

	// Drag and drop, which a tile view has only when it is on.
	UPrismDragStyle* DragStyle = NewObject<UPrismDragStyle>(GetTransientPackage());
	DragStyle->Look.CarriedScale = FromTheme;
	Theme->Styles.Add(TEXT("Drag.Default"), DragStyle);
	// The engine's views take entries of Blueprints, or cooked ones.
	const TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);
	for (const bool bDrag : { false, true })
	{
		const TStrongObjectPtr<UPrismTileView> View(NewObject<UPrismTileView>(GetTransientPackage()));
		FindFProperty<FBoolProperty>(UListViewBase::StaticClass(), TEXT("bAllowDragDrop"))->SetPropertyValue_InContainer(View.Get(), bDrag);
		FindFProperty<FClassProperty>(UListViewBase::StaticClass(), TEXT("EntryWidgetClass"))->SetObjectPropertyValue_InContainer(View.Get(), UPrismTestListEntry::StaticClass());
		const TSharedRef<SWidget> Slate = View->TakeWidget();
		TestEqual(bDrag ? TEXT("Drag and drop on: the theme's") : TEXT("Off: not asked for"), View->GetEffectiveDragLook().CarriedScale,
			bDrag ? FromTheme : GetDefault<UPrismDragStyle>()->Look.CarriedScale);
	}
	TestEqual(TEXT("None of this is worth a warning"), CountWarnings(*this), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultAssetsTest, "PrismUI.Theme.DefaultStyleAssets", PrismTests::Flags)
bool FPrismDefaultAssetsTest::RunTest(const FString& Parameters)
{
	// Widgets without a style use the plugin's assets by themselves, which must not change them: each asset is what its class
	// has in code, but for a button's Set Size, which is off.
	int32 Assets = 0;
	for (const FPrismDefaultStyle& Default : PrismDefaultStyles::GetAll())
	{
		const TSoftObjectPtr<UPrismStyleAsset>* Entry = UPrismTheme::GetBuiltInTheme()->FindStyle(Default.Name);
		TestTrue(Default.Name.ToString() + TEXT(" is in the built-in theme, or not, as the list says"), (Entry != nullptr) == Default.bInBuiltInTheme);
		const UPrismStyleAsset* Asset = Entry ? Entry->LoadSynchronous() : nullptr;
		if (!Entry || !TestTrue(Default.Name.ToString() + TEXT(" has the class its widgets need"), Asset && Asset->IsA(Default.StyleClass)))
		{
			continue;
		}
		++Assets;
		for (const FProperty* Property : TFieldRange<FProperty>(Default.StyleClass))
		{
			const bool bButtonsOwn = Default.Variant.IsSet() && (Property->GetName() == TEXT("Look") || Property->GetName() == TEXT("bSetSize"));
			if (!bButtonsOwn && !Property->Identical_InContainer(Asset, Default.StyleClass->GetDefaultObject()))
			{
				AddError(FString::Printf(TEXT("%s: %s is not as in code"), *Default.Name.ToString(), *Property->GetName()));
			}
		}
	}
	TestEqual(TEXT("All of them were compared"), Assets, 13);
	return true;
}

#endif
