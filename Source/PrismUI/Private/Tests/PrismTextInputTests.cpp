#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismTextInput.h"
#include "Tests/PrismTestCommon.h"
#include "Engine/Texture2D.h"
#include "UObject/Package.h"
#include "Widgets/PrismTextInput.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextInputTestsPrivate
{
	/** The first widget of a type inside another one. */
	TSharedPtr<SWidget> FindInside(SWidget& Widget, FName Type)
	{
		FChildren* Children = Widget.GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
			if (Child->GetType() == Type)
			{
				return Child;
			}
			if (const TSharedPtr<SWidget> Found = FindInside(*Child, Type))
			{
				return Found;
			}
		}
		return nullptr;
	}

	bool HasFill(const FPrismShapeDesc& Desc, const FLinearColor& Color)
	{
		return Desc.Fills.Num() >= 1 && PrismTests::NearlyEqual(Desc.Fills[0].Color, Color);
	}

	bool HasStroke(const FPrismShapeDesc& Desc, int32 Index, const FLinearColor& Color)
	{
		return Desc.Strokes.IsValidIndex(Index) && PrismTests::NearlyEqual(Desc.Strokes[Index].Paint.Color, Color);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextInputSlateTest, "PrismUI.TextInput.Slate", PrismTests::Flags)
bool FPrismTextInputSlateTest::RunTest(const FString& Parameters)
{
	int32 ChangeCount = 0;
	const TSharedRef<SPrismTextInput> Input = SNew(SPrismTextInput)
		.OnTextChanged_Lambda([&ChangeCount](const FText&) { ++ChangeCount; });

	TestFalse(TEXT("Single line by default"), Input->IsMultiLine());
	TestTrue(TEXT("It can take keyboard focus"), Input->SupportsKeyboardFocus());
	TestFalse(TEXT("No hint text, no hint"), Input->IsHintVisible());

	Input->SetHintText(FText::FromString(TEXT("Search")));
	TestTrue(TEXT("The hint shows while the input is empty"), Input->IsHintVisible());

	Input->SetText(FText::FromString(TEXT("Hello")));
	TestEqual(TEXT("The text is set"), Input->GetText().ToString(), FString(TEXT("Hello")));
	TestFalse(TEXT("Text hides the hint"), Input->IsHintVisible());
	TestEqual(TEXT("Setting text from code is not reported as an edit"), ChangeCount, 0);

	// The clear button needs to be asked for, text to clear and an input that may be changed.
	TestFalse(TEXT("No clear button unless asked for"), Input->IsClearButtonVisible());
	Input->SetShowClearButton(true);
	TestTrue(TEXT("Clear button with text"), Input->IsClearButtonVisible());
	Input->SetIsReadOnly(true);
	TestFalse(TEXT("No clear button on a read-only input"), Input->IsClearButtonVisible());
	Input->SetIsReadOnly(false);
	Input->SetText(FText::GetEmpty());
	TestFalse(TEXT("No clear button without text"), Input->IsClearButtonVisible());
	TestTrue(TEXT("The hint is back"), Input->IsHintVisible());

	// The limit applies to text that is set and to text already there.
	Input->SetMaxLength(4);
	Input->SetText(FText::FromString(TEXT("Hello world")));
	TestEqual(TEXT("Text is cut to the limit"), Input->GetText().ToString(), FString(TEXT("Hell")));
	Input->SetMaxLength(2);
	TestEqual(TEXT("A lower limit cuts the text already there"), Input->GetText().ToString(), FString(TEXT("He")));
	Input->SetMaxLength(0);
	Input->SetText(FText::FromString(TEXT("Hello world")));
	TestEqual(TEXT("0 is no limit"), Input->GetText().ToString(), FString(TEXT("Hello world")));

	TestFalse(TEXT("No error message at first"), Input->IsErrorMessageVisible());
	Input->SetErrorMessage(FText::FromString(TEXT("Required")));
	TestTrue(TEXT("An error message shows"), Input->IsErrorMessageVisible());
	Input->SetErrorMessage(FText::GetEmpty());
	TestFalse(TEXT("An empty message hides it"), Input->IsErrorMessageVisible());

	const TSharedRef<SPrismTextInput> Area = SNew(SPrismTextInput).MultiLine(true);
	TestTrue(TEXT("Multi-line is built on request"), Area->IsMultiLine());
	Area->SetText(FText::FromString(TEXT("One\nTwo")));
	TestEqual(TEXT("Multi-line keeps its lines"), Area->GetText().ToString(), FString(TEXT("One\nTwo")));
	Area->SetMaxLength(3);
	TestEqual(TEXT("The limit applies to multi-line too"), Area->GetText().ToString(), FString(TEXT("One")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextInputWidgetTest, "PrismUI.Widgets.TextInput", PrismTests::Flags)
bool FPrismTextInputWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextInputTestsPrivate;

	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismTextInput* Widget = NewObject<UPrismTextInput>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismTextInput> Input = Widget->GetSlateTextInput();
		if (!TestTrue(TEXT("The widget has a Slate text input"), Input.IsValid()))
		{
			return false;
		}
		const TSharedPtr<SPrismShape> Frame = Input->GetFrame();
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);
		TestEqual(TEXT("The input registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);

		TestTrue(TEXT("At rest: surface fill"), HasFill(Frame->GetShape(), Theme->GetColor(TEXT("Surface"))));
		TestTrue(TEXT("At rest: border"), Frame->GetShape().Strokes.Num() == 1 && HasStroke(Frame->GetShape(), 0, Theme->GetColor(TEXT("Border.Strong"))));

		// One line of Body.Medium plus padding is shorter than a medium control: the minimum height decides.
		Slate->SlatePrepass(1.f);
		TestEqual(TEXT("Height is Control.Height.Md"), static_cast<float>(Slate->GetDesiredSize().Y), 40.f, 0.01f);

		Widget->SetText(FText::FromString(TEXT("Hello")));
		TestEqual(TEXT("Text reaches Slate"), Input->GetText().ToString(), FString(TEXT("Hello")));
		Widget->SetMaxLength(3);
		TestEqual(TEXT("The widget reports the text cut to the limit"), Widget->GetText().ToString(), FString(TEXT("Hel")));

		Widget->SetError(true, FText::FromString(TEXT("Too short")));
		TestTrue(TEXT("Error is a state"), EnumHasAnyFlags(Widget->GetStateFlags(), EPrismWidgetState::Error));
		TestTrue(TEXT("Error animates the frame"), Frame->IsTransitioning());
		Frame->AdvanceTransition(10.f);
		TestTrue(TEXT("Error: the border turns to the error colour"), HasStroke(Frame->GetShape(), 0, Theme->GetColor(TEXT("Error"))));
		TestTrue(TEXT("Error: the message shows"), Input->IsErrorMessageVisible());
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("The message adds height under the frame"), Slate->GetDesiredSize().Y > 40.0);

		Widget->SetError(false, FText::GetEmpty());
		Frame->AdvanceTransition(10.f);
		TestTrue(TEXT("Error cleared: the border is back"), HasStroke(Frame->GetShape(), 0, Theme->GetColor(TEXT("Border.Strong"))));
		TestFalse(TEXT("Error cleared: the message is gone"), Input->IsErrorMessageVisible());

		Widget->SetIsEnabled(false);
		TestTrue(TEXT("Disabled is a state"), EnumHasAnyFlags(Widget->GetStateFlags(), EPrismWidgetState::Disabled));
		Frame->AdvanceTransition(10.f);
		FLinearColor DisabledFill = Theme->GetColor(TEXT("Secondary"));
		DisabledFill.A *= 0.5f;
		TestTrue(TEXT("Disabled: faded fill"), HasFill(Frame->GetShape(), DisabledFill));
		Widget->SetIsEnabled(true);
		Frame->AdvanceTransition(10.f);

		// A style asset replaces the widget's own look.
		UPrismTextInputStyle* Style = NewObject<UPrismTextInputStyle>(GetTransientPackage());
		Style->Look.MinHeight = FPrismScalar(64.f);
		Style->Look.Frame.Normal.Shape.Fills.Reset();
		Style->Look.Frame.Normal.Shape.Fills.Emplace(FPrismColor(FName(TEXT("Primary"))));
		Widget->SetStyle(Style);
		TestTrue(TEXT("Style asset: frame"), HasFill(Frame->GetShape(), Theme->GetColor(TEXT("Primary"))));
		Slate->SlatePrepass(1.f);
		TestEqual(TEXT("Style asset: height"), static_cast<float>(Slate->GetDesiredSize().Y), 64.f, 0.01f);
		Widget->SetStyle(nullptr);

		UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
		Widget->SetThemeOverride(Light);
		TestTrue(TEXT("The frame follows a theme override"), HasFill(Frame->GetShape(), Light->GetColor(TEXT("Surface"))));
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the input"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextInputIconSizeTest, "PrismUI.TextInput.LeadingIconSize", PrismTests::Flags)
bool FPrismTextInputIconSizeTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextInputTestsPrivate;

	FPrismTextInputVisuals Visuals;
	Visuals.IconSize = 20.f;
	Visuals.IconSpacing = 8.f;
	FSlateBrush Icon;
	Icon.SetResourceObject(NewObject<UTexture2D>(GetTransientPackage()));
	const TSharedRef<SPrismTextInput> Input = SNew(SPrismTextInput);
	Input->SetVisuals(Visuals);
	Input->SetLeadingIcon(Icon);
	const TSharedPtr<SWidget> Image = FindInside(*Input, TEXT("SImage"));
	if (!TestTrue(TEXT("The input has an icon"), Image && Image->GetParentWidget()))
	{
		return false;
	}
	SWidget& Box = *Image->GetParentWidget();
	Input->SlatePrepass(1.f);
	FArrangedChildren Arranged(EVisibility::All);
	Box.ArrangeChildren(FGeometry::MakeRoot(FVector2f(Box.GetDesiredSize()), FSlateLayoutTransform()), Arranged, /*bUpdateAttributes*/ false);
	if (TestEqual(TEXT("The box holds the icon"), Arranged.Num(), 1))
	{
		const FVector2f Size = FVector2f(Arranged[0].Geometry.GetLocalSize());
		TestEqual(TEXT("The icon is as wide as its size says: the space beside it is not taken from it"), Size.X, 20.f, 0.01f);
		TestEqual(TEXT("...and as tall"), Size.Y, 20.f, 0.01f);
	}
	return true;
}

#endif
