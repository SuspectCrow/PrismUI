// The Details panel's hiding of engine properties that Prism widgets override.

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "CommonRichTextBlock.h"
#include "Components/ListView.h"
#include "Components/RichTextBlock.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/TextWidgetTypes.h"
#include "Components/TileView.h"
#include "Customizations/PrismEngineProperties.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "UObject/Package.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintEditorUtils.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismButtonBase.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismScrollBox.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDetailsTestsPrivate
{
	struct FEngineProperty
	{
		const UClass* Owner;
		const TCHAR* Name;
	};

	/** Every engine property a Prism customization hides, with the class that declares it. */
	TArray<FEngineProperty> HiddenProperties()
	{
		return {
			{ UTextBlock::StaticClass(), TEXT("Font") },
			{ UTextLayoutWidget::StaticClass(), TEXT("LineHeightPercentage") },
			{ UTextBlock::StaticClass(), TEXT("TextTransformPolicy") },
			{ UTextBlock::StaticClass(), TEXT("ColorAndOpacity") },
			{ UTextBlock::StaticClass(), TEXT("ShadowOffset") },
			{ UTextBlock::StaticClass(), TEXT("ShadowColorAndOpacity") },
			{ UCommonButtonBase::StaticClass(), TEXT("Style") },
			{ UCommonButtonBase::StaticClass(), TEXT("bApplyAlphaOnDisable") },
			{ UCommonButtonBase::StaticClass(), TEXT("bHideInputAction") },
			{ UCommonButtonBase::StaticClass(), TEXT("bDisplayInputActionWhenNotInteractable") },
			{ UCommonButtonBase::StaticClass(), TEXT("bHideInputActionWithKeyboard") },
			{ UUserWidget::StaticClass(), TEXT("ForegroundColor") },
			{ URichTextBlock::StaticClass(), TEXT("bOverrideDefaultStyle") },
			{ URichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverride") },
			{ UCommonRichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverrideClass") },
			{ URichTextBlock::StaticClass(), TEXT("TextTransformPolicy") },
			{ UScrollBox::StaticClass(), TEXT("WidgetBarStyle") },
			{ UScrollBox::StaticClass(), TEXT("ScrollBarVisibility") },
			{ UScrollBox::StaticClass(), TEXT("ScrollbarThickness") },
			{ UScrollBox::StaticClass(), TEXT("ScrollbarPadding") },
			{ UScrollBox::StaticClass(), TEXT("AlwaysShowScrollbar") },
			{ UScrollBox::StaticClass(), TEXT("AlwaysShowScrollbarTrack") },
			{ UScrollBox::StaticClass(), TEXT("AnalogMouseWheelKey") },
			{ UScrollBox::StaticClass(), TEXT("WidgetStyle") },
			{ UListView::StaticClass(), TEXT("ScrollBarStyle") },
			{ UListView::StaticClass(), TEXT("bEnableShadowBrush") },
			{ UListView::StaticClass(), TEXT("ShadowBrushStyle") },
			{ UListView::StaticClass(), TEXT("ScrollBarPadding") },
			{ UTileView::StaticClass(), TEXT("ScrollbarDisabledVisibility") },
			{ UCommonActivatableWidgetContainerBase::StaticClass(), TEXT("TransitionCurveType") },
			{ UCommonActivatableWidgetContainerBase::StaticClass(), TEXT("TransitionDuration") },
		};
	}

	/** The Details handle of the property Owner declares, searched through categories and their children. */
	TSharedPtr<IPropertyHandle> FindHandle(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, const UStruct* Owner, FName Name)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->GetProperty() && Handle->GetProperty()->GetFName() == Name && Handle->GetProperty()->GetOwnerStruct() == Owner)
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (const TSharedPtr<IPropertyHandle> Found = FindHandle(Children, Owner, Name))
			{
				return Found;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDetailsEnginePropertiesTest, "PrismUI.Details.EngineProperties",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDetailsEnginePropertiesTest::RunTest(const FString& Parameters)
{
	using namespace PrismDetailsTestsPrivate;
	using namespace PrismEngineProperties;

	// An engine update that renames one of these would leave its row on show (and fire an ensure).
	for (const FEngineProperty& Property : HiddenProperties())
	{
		const FProperty* Found = FindFProperty<FProperty>(Property.Owner, Property.Name);
		TestTrue(*FString::Printf(TEXT("%s declares %s"), *Property.Owner->GetName(), Property.Name), Found && Found->GetOwnerClass() == Property.Owner);
	}

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	TestTrue(TEXT("Prism Text has its Details customization"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismText::StaticClass()->GetFName()));
	TestTrue(TEXT("Prism buttons have theirs"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismButtonBase::StaticClass()->GetFName()));
	TestTrue(TEXT("Prism Rich Text has its own"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismRichText::StaticClass()->GetFName()));

	UPrismScreenStack* Stack = NewObject<UPrismScreenStack>(GetTransientPackage());
	const auto HasStackRow = [&PropertyEditor, Stack](const UStruct* Owner, const TCHAR* Name)
	{
		const TSharedRef<IPropertyRowGenerator> StackGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		StackGenerator->SetObjects({ Stack });
		return FindHandle(StackGenerator->GetRootTreeNodes(), Owner, Name).IsValid();
	};
	const UClass* Container = UCommonActivatableWidgetContainerBase::StaticClass();
	TestTrue(TEXT("Prism Screen Stack: the theme's transition instead of CommonUI's time and curve"), HasStackRow(UPrismScreenStack::StaticClass(), TEXT("Transition"))
		&& !HasStackRow(Container, TEXT("TransitionDuration")) && !HasStackRow(Container, TEXT("TransitionCurveType")));
	TestTrue(TEXT("...while the kind of transition stays"), HasStackRow(Container, TEXT("TransitionType")));

	// Prism Rich Text, through the customization: the generator leaves out rows that start collapsed.
	UPrismRichText* RichText = NewObject<UPrismRichText>(GetTransientPackage());
	const auto HasRichTextRow = [&PropertyEditor, RichText](const UStruct* Owner, const TCHAR* Name)
	{
		const TSharedRef<IPropertyRowGenerator> RichGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		RichGenerator->SetObjects({ RichText });
		return FindHandle(RichGenerator->GetRootTreeNodes(), Owner, Name).IsValid();
	};
	TestFalse(TEXT("Typography active: Default Text Style Override hidden"), HasRichTextRow(URichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverride")));
	TestFalse(TEXT("...and CommonUI's style class"), HasRichTextRow(UCommonRichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverrideClass")));
	TestTrue(TEXT("...while the Text Style Set stays"), HasRichTextRow(URichTextBlock::StaticClass(), TEXT("TextStyleSet")));
	RichText->SetTypography(NAME_None);
	TestTrue(TEXT("Typography None: Default Text Style Override shows"), HasRichTextRow(URichTextBlock::StaticClass(), TEXT("DefaultTextStyleOverride")));

	// Prism Scroll Box: the engine's bar settings are replaced; its other scroll settings stay.
	TestTrue(TEXT("Prism Scroll Box has its own"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismScrollBox::StaticClass()->GetFName()));
	UPrismScrollBox* ScrollBox = NewObject<UPrismScrollBox>(GetTransientPackage());
	const auto HasScrollRowOf = [&PropertyEditor, ScrollBox](const UStruct* Owner, const TCHAR* Name)
	{
		const TSharedRef<IPropertyRowGenerator> ScrollGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		ScrollGenerator->SetObjects({ ScrollBox });
		return FindHandle(ScrollGenerator->GetRootTreeNodes(), Owner, Name).IsValid();
	};
	const auto HasScrollRow = [&HasScrollRowOf](const TCHAR* Name)
	{
		return HasScrollRowOf(UScrollBox::StaticClass(), Name);
	};
	TestFalse(TEXT("Scroll Box: the engine's bar style is hidden"), HasScrollRow(TEXT("WidgetBarStyle")));
	TestFalse(TEXT("...and its scroll bar thickness"), HasScrollRow(TEXT("ScrollbarThickness")));
	TestFalse(TEXT("...and its analog wheel key"), HasScrollRow(TEXT("AnalogMouseWheelKey")));
	TestTrue(TEXT("...while Navigation Destination stays"), HasScrollRow(TEXT("NavigationDestination")));
	ScrollBox->SetAnalogMouseWheelKey(EKeys::Gamepad_RightY);
	TestTrue(TEXT("An analog wheel key set by hand shows, so it can be seen and reset"), HasScrollRow(TEXT("AnalogMouseWheelKey")));

	// The engine's Style gives way to the one padding that works: the selected orientation's.
	const UStruct* ScrollStyle = FScrollBoxStyle::StaticStruct();
	TestFalse(TEXT("Scroll Box: the engine's Style is hidden"), HasScrollRow(TEXT("WidgetStyle")));
	TestTrue(TEXT("...its vertical content padding stands in its place"), HasScrollRowOf(ScrollStyle, TEXT("VerticalScrolledContentPadding")));
	TestFalse(TEXT("...and the horizontal one, of no use here, does not"), HasScrollRowOf(ScrollStyle, TEXT("HorizontalScrolledContentPadding")));
	ScrollBox->SetOrientation(Orient_Horizontal);
	TestTrue(TEXT("Horizontal box: its horizontal padding shows"), HasScrollRowOf(ScrollStyle, TEXT("HorizontalScrolledContentPadding")));
	TestFalse(TEXT("...and the vertical one does not"), HasScrollRowOf(ScrollStyle, TEXT("VerticalScrolledContentPadding")));
	ScrollBox->SetOrientation(Orient_Vertical);
	FScrollBoxStyle Padded = ScrollBox->GetWidgetStyle();
	Padded.SetVerticalScrolledContentPadding(FMargin(8.f));
	ScrollBox->SetWidgetStyle(Padded);
	TestFalse(TEXT("A changed padding keeps the Style hidden"), HasScrollRow(TEXT("WidgetStyle")));
	FScrollBoxStyle Thick = ScrollBox->GetWidgetStyle();
	Thick.SetBarThickness(20.f);
	ScrollBox->SetWidgetStyle(Thick);
	TestTrue(TEXT("Anything else changed shows the whole Style, so it can be seen and reset"), HasScrollRow(TEXT("WidgetStyle")));

	// Prism List View and Tile View: the engine's bar settings are replaced; the list's other settings stay.
	TestTrue(TEXT("Prism List View has its own"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismListView::StaticClass()->GetFName()));
	TestTrue(TEXT("Prism Tile View has its own"), PropertyEditor.GetClassNameToDetailLayoutNameMap().Contains(UPrismTileView::StaticClass()->GetFName()));
	UPrismListView* List = NewObject<UPrismListView>(GetTransientPackage());
	UPrismTileView* Tiles = NewObject<UPrismTileView>(GetTransientPackage());
	const auto HasRowOn = [&PropertyEditor](UObject* Object, const UStruct* Owner, const TCHAR* Name)
	{
		const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		Generator->SetObjects({ Object });
		return FindHandle(Generator->GetRootTreeNodes(), Owner, Name).IsValid();
	};
	TestFalse(TEXT("List View: the engine's bar style is hidden"), HasRowOn(List, UListView::StaticClass(), TEXT("ScrollBarStyle")));
	TestFalse(TEXT("...and its shadow brush switch"), HasRowOn(List, UListView::StaticClass(), TEXT("bEnableShadowBrush")));
	TestFalse(TEXT("...and its shadow brush style"), HasRowOn(List, UListView::StaticClass(), TEXT("ShadowBrushStyle")));
	TestFalse(TEXT("...and its bar padding"), HasRowOn(List, UListView::StaticClass(), TEXT("ScrollBarPadding")));
	TestTrue(TEXT("...while Selection Mode stays"), HasRowOn(List, UListView::StaticClass(), TEXT("SelectionMode")));
	List->SetScrollBarPadding(FMargin(3.f));
	TestTrue(TEXT("A bar padding set by hand shows, so it can be seen and reset"), HasRowOn(List, UListView::StaticClass(), TEXT("ScrollBarPadding")));
	TestFalse(TEXT("Tile View: the engine's bar style is hidden"), HasRowOn(Tiles, UListView::StaticClass(), TEXT("ScrollBarStyle")));
	TestFalse(TEXT("...and the bar's visibility while it is not needed"), HasRowOn(Tiles, UTileView::StaticClass(), TEXT("ScrollbarDisabledVisibility")));
	TestTrue(TEXT("...while Entry Width stays"), HasRowOn(Tiles, UTileView::StaticClass(), TEXT("EntryWidth")));
	TestTrue(TEXT("The engine's own Tile View keeps every row"), HasRowOn(NewObject<UTileView>(GetTransientPackage()), UTileView::StaticClass(), TEXT("ScrollbarDisabledVisibility")));

	// The rule: visible while it does something on any selected object, or is bound; unknown objects keep it.
	UPrismText* First = NewObject<UPrismText>(GetTransientPackage());
	UPrismText* Second = NewObject<UPrismText>(GetTransientPackage());
	const TArray<TWeakObjectPtr<UObject>> Both = { First, Second };
	const auto NotBound = [](const UObject&) { return false; };
	TestTrue(TEXT("In effect on one of two: shown"), ShouldShow(Both, [Second](const UObject& Object) { return &Object == Second; }, NotBound));
	TestFalse(TEXT("In effect on none: hidden"), ShouldShow(Both, [](const UObject&) { return false; }, NotBound));
	TestTrue(TEXT("Bound: shown"), ShouldShow(Both, [](const UObject&) { return false; }, [First](const UObject& Object) { return &Object == First; }));
	const TArray<TWeakObjectPtr<UObject>> Gone = { TWeakObjectPtr<UObject>() };
	TestTrue(TEXT("An object that is gone: shown"), ShouldShow(Gone, [](const UObject&) { return false; }, NotBound));
	TestTrue(TEXT("No objects: shown"), ShouldShow({}, [](const UObject&) { return false; }, NotBound));

	// The engine's shadow counts only once it holds a value of its own.
	const FProperty* ShadowColor = FindFProperty<FProperty>(UTextBlock::StaticClass(), TEXT("ShadowColorAndOpacity"));
	if (TestNotNull(TEXT("Shadow Color exists"), ShadowColor))
	{
		TestFalse(TEXT("A new text's shadow colour is Prism's"), IsChangedFromPrismDefault(*First, *ShadowColor));
		First->SetShadowColorAndOpacity(FLinearColor::Black);
		TestTrue(TEXT("An opaque shadow colour is a change"), IsChangedFromPrismDefault(*First, *ShadowColor));
		const TSharedRef<IPropertyRowGenerator> TextGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		TextGenerator->SetObjects({ First });
		const TSharedPtr<IPropertyHandle> ShadowHandle = FindHandle(TextGenerator->GetRootTreeNodes(), UTextBlock::StaticClass(), TEXT("ShadowColorAndOpacity"));
		if (TestTrue(TEXT("Details has the shadow colour row"), ShadowHandle.IsValid()))
		{
			ResetToPrismDefault(ShadowHandle);
			TestFalse(TEXT("Reset to Default gives a struct value back too"), IsChangedFromPrismDefault(*First, *ShadowColor));
		}
	}

	// CommonUI's Style and Apply Alpha On Disable show once they hold another value than Prism's, and their Reset to
	// Default puts Prism's back (the engine's would be no style at all).
	UPrismButton* Button = NewObject<UPrismButton>(GetTransientPackage());
	const FProperty* Style = FindFProperty<FProperty>(UCommonButtonBase::StaticClass(), TEXT("Style"));
	const FBoolProperty* ApplyAlpha = FindFProperty<FBoolProperty>(UCommonButtonBase::StaticClass(), TEXT("bApplyAlphaOnDisable"));
	if (!TestTrue(TEXT("CommonUI's Style and Apply Alpha On Disable exist"), Style && ApplyAlpha))
	{
		return false;
	}
	TestFalse(TEXT("A new button's Style is Prism's"), IsChangedFromPrismDefault(*Button, *Style));
	TestFalse(TEXT("...and so is its Apply Alpha On Disable"), IsChangedFromPrismDefault(*Button, *ApplyAlpha));
	Button->SetStyle(UCommonButtonStyle::StaticClass());
	ApplyAlpha->SetPropertyValue_InContainer(Button, true);
	TestTrue(TEXT("CommonUI's own style class is a change"), IsChangedFromPrismDefault(*Button, *Style));
	TestTrue(TEXT("Apply Alpha On Disable on is a change"), IsChangedFromPrismDefault(*Button, *ApplyAlpha));

	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Button });
	const TSharedPtr<IPropertyHandle> StyleHandle = FindHandle(Generator->GetRootTreeNodes(), UCommonButtonBase::StaticClass(), TEXT("Style"));
	const TSharedPtr<IPropertyHandle> AlphaHandle = FindHandle(Generator->GetRootTreeNodes(), UCommonButtonBase::StaticClass(), TEXT("bApplyAlphaOnDisable"));
	if (TestTrue(TEXT("Details has both rows"), StyleHandle.IsValid() && AlphaHandle.IsValid()))
	{
		ResetToPrismDefault(StyleHandle);
		ResetToPrismDefault(AlphaHandle);
		TestFalse(TEXT("Reset to Default puts Prism's style class back"), IsChangedFromPrismDefault(*Button, *Style));
		TestTrue(TEXT("...the Prism one"), Button->GetStyleCDO() && Button->GetStyleCDO()->IsA<UPrismCommonButtonStyle>());
		TestFalse(TEXT("...and Apply Alpha On Disable off"), ApplyAlpha->GetPropertyValue_InContainer(Button));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDetailsBindingTest, "PrismUI.Details.Binding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDetailsBindingTest::RunTest(const FString& Parameters)
{
	using namespace PrismDetailsTestsPrivate;
	using namespace PrismEngineProperties;

	// A Widget Blueprint with one Prism Text, as the designer holds it: the template in the Blueprint's tree and the
	// preview made from its class, which is what the Details panel shows.
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismDetailsBindingTest"));
	UWidgetBlueprint* Blueprint = CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), Package,
		TEXT("WBP_PrismDetailsBindingTest"), BPTYPE_Normal, UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
	UPrismText* Template = Blueprint->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("BoundText"));
	Blueprint->WidgetTree->RootWidget = Template;
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	UUserWidget* Preview = FWidgetBlueprintEditorUtils::CreateUserWidgetFromBlueprint(GetTransientPackage(), Blueprint,
		FWidgetBlueprintEditorUtils::FCreateWidgetFromBlueprintParams{ EWidgetDesignFlags::Designing });
	UPrismText* PreviewText = Preview && Preview->WidgetTree ? Cast<UPrismText>(Preview->WidgetTree->FindWidget(TEXT("BoundText"))) : nullptr;
	if (!TestNotNull(TEXT("The preview has the Prism Text"), PreviewText))
	{
		return false;
	}

	// The handle comes from a plain Text Block: the row generator leaves out rows that start collapsed, which a Prism
	// Text's Color and Opacity is, and IsBound reads only the property from it.
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ NewObject<UTextBlock>(GetTransientPackage()) });
	const TSharedPtr<IPropertyHandle> ColorHandle = FindHandle(Generator->GetRootTreeNodes(), UTextBlock::StaticClass(), TEXT("ColorAndOpacity"));
	if (!TestTrue(TEXT("Details has Color and Opacity"), ColorHandle.IsValid()))
	{
		return false;
	}
	const auto IsColorBound = [&ColorHandle](const UObject* Object) { return IsBound(*Object, ColorHandle.ToSharedRef()); };
	TestFalse(TEXT("No binding: the template is not bound"), IsColorBound(Template));
	TestFalse(TEXT("No binding: the preview is not bound"), IsColorBound(PreviewText));

	// What the Bind menu's Create Binding stores.
	FDelegateEditorBinding Binding;
	Binding.ObjectName = PreviewText->GetName();
	Binding.PropertyName = TEXT("ColorAndOpacity");
	Binding.FunctionName = TEXT("GetColorAndOpacity_0");
	Binding.Kind = EBindingKind::Function;
	Blueprint->Bindings.Add(Binding);
	TestTrue(TEXT("Bound: the template is bound"), IsColorBound(Template));
	TestTrue(TEXT("Bound: the preview is bound"), IsColorBound(PreviewText));

	// Through the customization: the row starts visible only when it is bound (the generator leaves out collapsed rows).
	const auto HasColorRow = [&PropertyEditor](UObject* Object)
	{
		const TSharedRef<IPropertyRowGenerator> TextGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		TextGenerator->SetObjects({ Object });
		return FindHandle(TextGenerator->GetRootTreeNodes(), UTextBlock::StaticClass(), TEXT("ColorAndOpacity")).IsValid();
	};
	TestTrue(TEXT("Bound: the preview's Details show Color and Opacity"), HasColorRow(PreviewText));
	Blueprint->Bindings.Reset();
	TestFalse(TEXT("Binding removed: the preview's Details hide it again"), HasColorRow(PreviewText));

	FWidgetBlueprintEditorUtils::DestroyUserWidget(Preview);
	return true;
}

#endif
