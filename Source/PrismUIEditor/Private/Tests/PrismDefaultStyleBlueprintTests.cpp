// The theme's default styles on widgets made from a Blueprint, whose own design they must leave alone.

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/FeedbackContext.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltip.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDefaultStyleBlueprintTestsPrivate
{
	/** A Widget Blueprint made as the Content Browser does, gone again after the test. */
	struct FBlueprint
	{
		FBlueprint(UClass* ParentClass, const TCHAR* Name, TFunctionRef<void(UWidgetTree&)> Change)
		{
			UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismDefaultStyle/%s%s"), Name, *FGuid::NewGuid().ToString()));
			UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
			Factory->ParentClass = ParentClass;
			Blueprint.Reset(CastChecked<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, Name, RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn)));
			Change(*Blueprint->WidgetTree);
			FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
		}

		~FBlueprint()
		{
			Blueprint->ClearFlags(RF_Public | RF_Standalone);
			Blueprint->GetPackage()->SetDirtyFlag(false);
		}

		template <typename WidgetType>
		WidgetType* Make() const
		{
			return CreateWidget<WidgetType>(GEditor->GetEditorWorldContext().World(), Blueprint->GeneratedClass.Get());
		}

		TStrongObjectPtr<UWidgetBlueprint> Blueprint;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultStyleBlueprintTest, "PrismUI.Editor.DefaultStyleBlueprints", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPrismDefaultStyleBlueprintTest::RunTest(const FString& Parameters)
{
	using namespace PrismDefaultStyleBlueprintTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(NewObject<UPrismTheme>(GetTransientPackage()));
	Theme->Parent = UPrismTheme::GetBuiltInTheme();
	const auto MakeStyle = []()
	{
		UPrismToggleStyle* Style = NewObject<UPrismToggleStyle>(GetTransientPackage());
		Style->ResetToKind(EPrismIndicatorKind::Switch);
		Style->LabelTypography = TEXT("Heading.Small");
		Style->LabelColor = FPrismColor(FLinearColor::Red);
		return Style;
	};
	const TStrongObjectPtr<UPrismToggleStyle> Default(MakeStyle());
	const TStrongObjectPtr<UPrismToggleStyle> Own(MakeStyle());
	const FName Name(TEXT("Switch.Default"));
	Theme->Styles.Add(Name, Default.Get());

	// What a switch of the Blueprint shows, before and after its theme loses the default.
	const auto Check = [&](const TCHAR* What, TFunctionRef<void(UPrismIndicator&)> Change, const UPrismToggleStyle* With, const UPrismToggleStyle* Without)
	{
		const FBlueprint Made(UPrismSwitch::StaticClass(), TEXT("WBP_Switch"), [&](UWidgetTree& Tree)
		{
			UPrismIndicator* Indicator = Cast<UPrismIndicator>(Tree.FindWidget(TEXT("Indicator")));
			if (TestNotNull(FString(What) + TEXT(": the Blueprint has an indicator"), Indicator))
			{
				Change(*Indicator);
			}
		});
		const TStrongObjectPtr<UPrismSwitch> Switch(Made.Make<UPrismSwitch>());
		if (!TestTrue(FString(What) + TEXT(": a switch of it"), Switch && Switch->GetIndicator() && Switch->GetLabel()))
		{
			return;
		}
		const TSharedRef<SWidget> Slate = Switch->TakeWidget();
		const FName Typography = Switch->GetLabel()->GetTypography();
		const FSlateColor Color = Switch->GetLabel()->GetColorAndOpacity();
		Switch->SetThemeOverride(Theme.Get());
		TestTrue(FString(What) + TEXT(": its indicator's style"), Switch->GetIndicator()->GetToggleStyle() == With);
		TestTrue(FString(What) + TEXT(": its label is left alone"), Switch->GetLabel()->GetTypography() == Typography && Switch->GetLabel()->GetColorAndOpacity() == Color);
		FPrismThemeRegistry::BroadcastThemeChanged();
		TestTrue(FString(What) + TEXT(": the same after a theme change"), Switch->GetIndicator()->GetToggleStyle() == With);
		Theme->Styles.Remove(Name);
		FPrismThemeRegistry::BroadcastThemeChanged();
		TestTrue(FString(What) + TEXT(": without the default"), Switch->GetIndicator()->GetToggleStyle() == Without);
		Theme->Styles.Add(Name, Default.Get());
		FPrismThemeRegistry::BroadcastThemeChanged();
		TestTrue(FString(What) + TEXT(": with it again"), Switch->GetIndicator()->GetToggleStyle() == With);

		// Given one while the screen runs.
		Switch->GetIndicator()->SetToggleStyle(Own.Get());
		FPrismThemeRegistry::BroadcastThemeChanged();
		TestTrue(FString(What) + TEXT(": one from the Blueprint's graph stays"), Switch->GetIndicator()->GetToggleStyle() == Own.Get());
	};
	Check(TEXT("A plain indicator"), [](UPrismIndicator&) {}, Default.Get(), nullptr);
	Check(TEXT("One with a style"), [&](UPrismIndicator& Indicator) { Indicator.SetToggleStyle(Own.Get()); }, Own.Get(), Own.Get());
	Check(TEXT("One with a look"), [](UPrismIndicator& Indicator)
	{
		FPrismInteractiveLook Look = PrismBuiltInStyles::GetIndicatorLook(EPrismIndicatorKind::Switch);
		Look.Normal.Shape.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
		Indicator.SetLook(Look);
	}, nullptr, nullptr);

	// A tooltip with a design of its own.
	const TStrongObjectPtr<UPrismTooltipStyle> TooltipStyle(NewObject<UPrismTooltipStyle>(GetTransientPackage()));
	Theme->Styles.Add(TEXT("Tooltip.Default"), TooltipStyle.Get());
	Theme->Styles.Add(TEXT("Test.Tooltip"), TooltipStyle.Get());
	const FBlueprint Made(UPrismTooltipWidget::StaticClass(), TEXT("WBP_Tooltip"), [](UWidgetTree&) {});
	const TStrongObjectPtr<UPrismTooltipWidget> Tooltip(Made.Make<UPrismTooltipWidget>());
	if (TestNotNull(TEXT("A tooltip of a Blueprint"), Tooltip.Get()))
	{
		const TStrongObjectPtr<UPrismShape> Around(NewObject<UPrismShape>(GetTransientPackage()));
		Around->SetThemeOverride(Theme.Get());
		Tooltip->SetThemeParent(Around.Get());
		Tooltip->SetStyle(nullptr, NAME_None);
		TestNull(TEXT("The theme's default is not for it"), Tooltip->GetActiveStyle());
		Tooltip->SetStyle(nullptr, TEXT("Test.Tooltip"));
		TestTrue(TEXT("A style it is given is"), Tooltip->GetActiveStyle() == TooltipStyle.Get());
	}
	return true;
}

#endif
