#include "Blueprint/UserWidget.h"
#include "CommonInputSettings.h"
#include "Components/PanelWidget.h"
#include "Core/PrismTextScale.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "ICommonInputModule.h"
#include "Layout/ArrangedChildren.h"
#include "Slate/SPrismTextInput.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSlider.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTextInput.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextScaleTestsPrivate
{
	/** The size is the whole editor's: it goes back whatever a test does. */
	struct FRestoreScale
	{
		const float Before = PrismTextScale::Get();
		~FRestoreScale() { PrismTextScale::Set(Before); }
	};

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

	float GetLinePixels(const FPrismResolvedTypography& Typography)
	{
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		return Typography.LineHeightPercentage * static_cast<float>(Measure->GetMaxCharacterHeight(Typography.Font, 1.f));
	}

	FVector2D GetSize(UWidget& Widget)
	{
		const TSharedRef<SWidget> Slate = Widget.TakeWidget();
		// The engine's editable text lays itself out in a new font when it ticks, a frame later.
		const UPrismTextInput* Input = Cast<UPrismTextInput>(&Widget);
		if (const TSharedPtr<SWidget> Editable = Input ? Input->GetSlateTextInput()->GetEditableWidget() : nullptr)
		{
			Editable->Tick(FGeometry::MakeRoot(FVector2f(400.f, 40.f), FSlateLayoutTransform()), 0.0, 0.016f);
		}
		Slate->SlatePrepass(1.f);
		return FVector2D(Slate->GetDesiredSize());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextScaleTest, "PrismUI.TextScale.Typography", PrismTests::Flags)
bool FPrismTextScaleTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextScaleTestsPrivate;
	const FRestoreScale Restore;
	PrismTextScale::Set(1.f);
	const UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();

	TArray<FName> Tokens;
	Theme->GetTypographyTokens(Tokens);
	TestTrue(TEXT("The built-in theme has text styles"), Tokens.Num() > 0);
	TMap<FName, FPrismResolvedTypography> Normal;
	for (const FName Token : Tokens)
	{
		Theme->ResolveTypography(Token, Normal.Add(Token));
	}

	// As a settings screen does it, by the variable's name alone.
	IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("Prism.TextScale"));
	if (!TestNotNull(TEXT("The console variable exists"), Variable))
	{
		return false;
	}
	Variable->Set(TEXT("1.5"), ECVF_SetByGameSetting);
	TestEqual(TEXT("Blueprint sees it"), UPrismThemeLibrary::GetTextScale(), 1.5f);
	for (const FName Token : Tokens)
	{
		FPrismResolvedTypography Large;
		Theme->ResolveTypography(Token, Large);
		const FPrismResolvedTypography& Small = Normal[Token];
		TestEqual(*FString::Printf(TEXT("%s: the font"), *Token.ToString()), static_cast<float>(Large.Font.Size), static_cast<float>(Small.Font.Size) * 1.5f, 0.01f);
		TestEqual(*FString::Printf(TEXT("%s: the line height with it"), *Token.ToString()), GetLinePixels(Large), GetLinePixels(Small) * 1.5f, 1.6f);
		TestEqual(*FString::Printf(TEXT("%s: letter spacing is a share of the font"), *Token.ToString()), Large.Font.LetterSpacing, Small.Font.LetterSpacing);
	}

	UPrismThemeLibrary::SetTextScale(9.f);
	TestEqual(TEXT("Not larger than the widgets can take"), PrismTextScale::Get(), PrismTextScale::Max);
	UPrismThemeLibrary::SetTextScale(0.f);
	TestEqual(TEXT("...nor nothing at all"), PrismTextScale::Get(), PrismTextScale::Min);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextScaleWidgetsTest, "PrismUI.TextScale.Widgets", PrismTests::Flags)
bool FPrismTextScaleWidgetsTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextScaleTestsPrivate;
	const FRestoreScale Restore;
	PrismTextScale::Set(1.f);
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(TEXT("Settings")));
	UPrismRichText* RichText = NewObject<UPrismRichText>(GetTransientPackage());
	RichText->SetText(FText::FromString(TEXT("Press <Heading.Small>Start</>")));
	UPrismTextInput* Input = NewObject<UPrismTextInput>(GetTransientPackage());
	Input->SetText(FText::FromString(TEXT("A player with a long name")));
	UPrismSlider* Slider = NewObject<UPrismSlider>(GetTransientPackage());
	UPrismButton* Button = CreateWidget<UPrismButton>(World, UPrismButton::StaticClass());
	Button->SetLabelText(FText::FromString(TEXT("Continue")));
	UPrismStepper* Stepper = CreateWidget<UPrismStepper>(World, UPrismStepper::StaticClass());
	Stepper->AddOption(FText::FromString(TEXT("Low")));
	Stepper->AddOption(FText::FromString(TEXT("Very High Quality")));
	Stepper->SetSelectedIndex(0);
	UPrismSelect* Select = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());

	const TArray<UWidget*> Growing = { Text, RichText, Button, Stepper, Input };
	TArray<TSharedRef<SWidget>> Slates;
	for (UWidget* Widget : TArray<UWidget*>({ Text, RichText, Button, Stepper, Input, Slider, Select }))
	{
		Slates.Add(Widget->TakeWidget());
	}
	TArray<FVector2D> Before;
	for (UWidget* Widget : Growing)
	{
		Before.Add(GetSize(*Widget));
	}
	const float RowBefore = Select->GetEntryHeight();

	PrismTextScale::Set(1.5f);
	for (int32 Index = 0; Index < Growing.Num(); ++Index)
	{
		const FVector2D Size = GetSize(*Growing[Index]);
		TestTrue(*FString::Printf(TEXT("%s on screen grows from %s to %s"), *Growing[Index]->GetClass()->GetName(), *Before[Index].ToString(), *Size.ToString()),
			Size.X > Before[Index].X * 1.15 && Size.Y >= Before[Index].Y);
	}
	// The stepper keeps room for its longest option, whichever is shown: measured in the new font.
	const double WithShort = GetSize(*Stepper).X;
	Stepper->SetSelectedIndex(1);
	TestEqual(TEXT("The stepper's width is right at once, for its longest option too"), GetSize(*Stepper).X, WithShort, 0.5);
	Stepper->SetSelectedIndex(0);
	TestEqual(TEXT("A select's rows grow with their text"), Select->GetEntryHeight(), RowBefore * 1.5f, 0.01f);

	PrismTextScale::Set(0.8f);
	TestTrue(TEXT("Smaller: the text shrinks"), GetSize(*Text).X < Before[0].X);
	TestEqual(TEXT("...but the rows to click do not"), Select->GetEntryHeight(), RowBefore);

	PrismTextScale::Set(1.f);
	for (int32 Index = 0; Index < Growing.Num(); ++Index)
	{
		TestTrue(*FString::Printf(TEXT("%s is as before again"), *Growing[Index]->GetClass()->GetName()), GetSize(*Growing[Index]).Equals(Before[Index], 0.5));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextScaleDialogTest, "PrismUI.TextScale.Dialog", PrismTests::Flags)
bool FPrismTextScaleDialogTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextScaleTestsPrivate;
	const FRestoreScale Restore;
	PrismTextScale::Set(1.f);
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	// CommonUI reads them for the dialog's Back action.
	ICommonInputModule::GetSettings().LoadData();
	UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
	TArray<FPrismDialogButton> Buttons;
	for (const TCHAR* Label : { TEXT("Apply"), TEXT("Discard changes"), TEXT("Stay on this page") })
	{
		FPrismDialogButton& Button = Buttons.AddDefaulted_GetRef();
		Button.Id = Label;
		Button.Label = FText::FromString(Label);
	}
	Dialog->SetContent(FText::FromString(TEXT("Apply the changes before you leave?")), FText::FromString(TEXT("They are lost otherwise.")), Buttons);
	const TSharedRef<SWidget> Slate = Dialog->TakeWidget();

	// The panel is at most 480 wide with 24 of padding on each side.
	constexpr double Room = 432.;
	Slate->SlatePrepass(1.f);
	const FVector2D Title = Dialog->GetTitleText()->GetDesiredSize();
	const FVector2D Row = Dialog->GetButtonPanel()->GetDesiredSize();
	const double ButtonHeight = Dialog->GetButton(TEXT("Apply"))->GetDesiredSize().Y;
	TestEqual(TEXT("At the normal size the buttons are on one line"), Row.Y, ButtonHeight, 0.5);

	PrismTextScale::Set(1.5f);
	Slate->SlatePrepass(1.f);
	const FVector2D LargeTitle = Dialog->GetTitleText()->GetDesiredSize();
	const FVector2D LargeRow = Dialog->GetButtonPanel()->GetDesiredSize();
	TestTrue(*FString::Printf(TEXT("A large title takes a second line in the panel: %s, then %s"), *Title.ToString(), *LargeTitle.ToString()), LargeTitle.X <= Room && LargeTitle.Y > Title.Y * 2.5);
	TestTrue(*FString::Printf(TEXT("...and so do the buttons: %s, then %s"), *Row.ToString(), *LargeRow.ToString()), LargeRow.X <= Room && LargeRow.Y > ButtonHeight * 1.9);

	// In a language written from the right the row starts at the right, and stays in the panel.
	{
		const TGuardValue<EFlowDirection> RightToLeft(GSlateFlowDirection, EFlowDirection::RightToLeft);
		Dialog->SynchronizeProperties();
		Slate->SlatePrepass(1.f);
		const TSharedRef<SWidget> RowSlate = Dialog->GetButtonPanel()->TakeWidget();
		const FGeometry Geometry = FGeometry::MakeRoot(RowSlate->GetDesiredSize(), FSlateLayoutTransform());
		FArrangedChildren Arranged(EVisibility::Visible);
		RowSlate->ArrangeChildren(Geometry, Arranged);
		TestEqual(TEXT("From the right: every button is placed"), Arranged.Num(), 3);
		for (int32 Index = 0; Index < Arranged.Num(); ++Index)
		{
			const double Left = Arranged[Index].Geometry.GetAbsolutePosition().X;
			const double Right = Left + Arranged[Index].Geometry.GetLocalSize().X;
			TestTrue(*FString::Printf(TEXT("...button %d is in the panel: %.0f to %.0f"), Index, Left, Right), Left >= -0.5 && Right <= Room + 0.5);
		}
	}
	Dialog->SynchronizeProperties();

	PrismTextScale::Set(1.f);
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("Back to one line each"), Dialog->GetTitleText()->GetDesiredSize().Equals(Title, 0.5) && Dialog->GetButtonPanel()->GetDesiredSize().Equals(Row, 0.5));
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	return true;
}

#endif
