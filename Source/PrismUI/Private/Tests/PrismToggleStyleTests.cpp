// Prism Toggle Style on check boxes, switches and radio buttons, and where a button's content stands.

#include "Components/OverlaySlot.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismToggleMark.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismToggleStyle.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismToggleStyleTestsPrivate
{
	template <typename WidgetType>
	WidgetType* Make()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				return CreateWidget<WidgetType>(Context.World(), WidgetType::StaticClass());
			}
		}
		return nullptr;
	}

	/** A theme with a red style named Toggle and an icon named Coin. */
	UPrismTheme* MakeTheme(UPrismToggleStyle* Style, UTexture2D* Icon)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = UPrismTheme::GetBuiltInTheme();
		Theme->Styles.Add(TEXT("Toggle"), TSoftObjectPtr<UPrismStyleAsset>(Style));
		Theme->Icons.Add(TEXT("Coin"), TSoftObjectPtr<UObject>(Icon));
		return Theme;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismToggleStyleTest, "PrismUI.Styles.Toggle", PrismTests::Flags)
bool FPrismToggleStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismToggleStyleTestsPrivate;

	const TStrongObjectPtr<UPrismToggleStyle> Style(NewObject<UPrismToggleStyle>(GetTransientPackage()));
	TestTrue(TEXT("A new style is a working check box"), Style->Size.Equals(PrismBuiltInStyles::GetIndicatorSize(EPrismIndicatorKind::Check)) && Style->Look.Normal.Shape.Fills.Num() > 0);
	Style->ResetToKind(EPrismIndicatorKind::Switch);
	TestTrue(TEXT("For a switch it has the switch's size"), Style->Size.Equals(PrismBuiltInStyles::GetIndicatorSize(EPrismIndicatorKind::Switch)));
	Style->Look.Normal.Shape.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
	Style->Size = FVector2D(60.0, 30.0);
	Style->ThumbInset = 5.f;
	Style->ThumbIconOn = TEXT("Coin");
	Style->LabelTypography = TEXT("Heading.Small");
	Style->LabelColor = FPrismColor(FLinearColor::Green);
	Style->LabelDisabledColor = FPrismColor(FLinearColor::Blue);
	const TStrongObjectPtr<UTexture2D> Icon(UTexture2D::CreateTransient(32, 16));
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(Style.Get(), Icon.Get()));

	const TStrongObjectPtr<UPrismSwitch> Switch(Make<UPrismSwitch>());
	if (!TestNotNull(TEXT("The switch is created"), Switch.Get()))
	{
		return false;
	}
	Switch->SetLabelText(FText::FromString(TEXT("Music")));
	const TSharedRef<SWidget> Slate = Switch->TakeWidget();
	Switch->SetThemeOverride(Theme.Get());
	UPrismIndicator* Indicator = Switch->GetIndicator();
	const auto IndicatorSize = [Indicator]() { Indicator->GetSlateShape()->SlatePrepass(1.f); return Indicator->GetSlateShape()->GetDesiredSize(); };
	const auto TrackColor = [Indicator]() { return Indicator->GetSlateShape()->GetShape().Fills[0].Color; };
	const auto LabelColor = [&Switch]() { return Switch->GetLabel()->GetColorAndOpacity().GetSpecifiedColor(); };
	const FLinearColor BuiltInTrack = TrackColor();
	const FLinearColor BuiltInLabel = LabelColor();
	const FName BuiltInTypography = Switch->GetLabel()->GetTypography();

	Switch->SetPrismStyle(Style.Get());
	TestTrue(TEXT("The track takes the style's look"), PrismTests::NearlyEqual(TrackColor(), FLinearColor::Red));
	TestTrue(TEXT("...and size"), IndicatorSize().Equals(FVector2D(60.0, 30.0), 0.01));
	TestEqual(TEXT("...the label its text style"), Switch->GetLabel()->GetTypography(), FName(TEXT("Heading.Small")));
	TestTrue(TEXT("...and its colour"), PrismTests::NearlyEqual(LabelColor(), FLinearColor::Green));
	const FPrismMarkLook& Mark = Indicator->GetSlateMark()->GetLook();
	TestTrue(TEXT("The thumb has the theme's icon, in its proportions, on its side only"), Mark.ThumbOn.Resource == Icon.Get() && FMath::IsNearlyEqual(Mark.ThumbOn.Aspect, 2.f) && !Mark.ThumbOff.IsSet());
	TestEqual(TEXT("...and the style's distance from the edge"), Mark.ThumbInset, 5.f);
	TestFalse(TEXT("Its colour is the look's content colour"), Mark.ThumbColor.IsSet());
	Style->bSetThumbColor = true;
	Style->ThumbColor = FPrismColor(FLinearColor::Yellow);
	Style->ThumbColor.Opacity = 0.5f;
	Indicator->HandleThemeChanged();
	TestTrue(TEXT("...or one of its own, with its opacity"), Mark.ThumbColor.IsSet() && PrismTests::NearlyEqual(*Mark.ThumbColor, FLinearColor::Yellow.CopyWithNewOpacity(0.5f)));
	Style->bSetThumbColor = false;
	Switch->SetIsEnabled(false);
	TestTrue(TEXT("Disabled: the style's other label colour"), PrismTests::NearlyEqual(LabelColor(), FLinearColor::Blue));
	Switch->SetIsEnabled(true);

	Switch->SetPrismStyle(nullptr);
	TestTrue(TEXT("Without the style the built-in design is back"), PrismTests::NearlyEqual(TrackColor(), BuiltInTrack) && PrismTests::NearlyEqual(LabelColor(), BuiltInLabel)
		&& Switch->GetLabel()->GetTypography() == BuiltInTypography && IndicatorSize().Equals(PrismBuiltInStyles::GetIndicatorSize(EPrismIndicatorKind::Switch), 0.01)
		&& !Indicator->GetSlateMark()->GetLook().ThumbOn.IsSet());

	// The same style by the name the theme has for it.
	Switch->SetStyleName(TEXT("Toggle"));
	TestTrue(TEXT("A Style Name finds the theme's style"), PrismTests::NearlyEqual(TrackColor(), FLinearColor::Red));
	Switch->SetStyleName(NAME_None);
	TestTrue(TEXT("...and None lets it go"), PrismTests::NearlyEqual(TrackColor(), BuiltInTrack));

	// An icon the theme does not have: one warning, and the thumb without it.
	Style->ThumbIconOn = TEXT("Nope");
	AddExpectedMessage(TEXT("[Indicator]"), EAutomationExpectedMessageFlags::Contains, 1, false);
	Switch->SetPrismStyle(Style.Get());
	Indicator->HandleThemeChanged();
	TestFalse(TEXT("An unknown icon draws nothing"), Indicator->GetSlateMark()->GetLook().ThumbOn.IsSet());
	Switch->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismToggleIconDrawTest, "PrismUI.Selection.IconDraw", PrismTextDrawTests::DrawFlags)
bool FPrismToggleIconDrawTest::RunTest(const FString& Parameters)
{
	UTexture2D* White = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	if (!TestNotNull(TEXT("A white texture"), White))
	{
		return false;
	}
	// A 40 x 20 switch: a thumb of 16 at x 2 (off) or 22 (on). The icon on it is half as high.
	const TSharedRef<SPrismToggleMark> Mark = SNew(SPrismToggleMark).Kind(EPrismIndicatorKind::Switch);
	FPrismMarkLook Look;
	Look.ThumbOn.Set(White, 1.f);
	Look.ThumbIconColor = FLinearColor::Red;
	Look.ThumbIconSize = 0.5f;
	Mark->SetLook(Look);
	const TSharedRef<SWidget> Root = SNew(SBox).WidthOverride(40.f).HeightOverride(20.f)[Mark];

	FIntPoint Size;
	TArray<FLinearColor> Pixels;
	Mark->SetAmount(1.f);
	if (!TestTrue(TEXT("The switch draws"), PrismTextDrawTests::Draw(Root, 1.f, Size, Pixels)))
	{
		return false;
	}
	const auto At = [&Pixels, &Size](int32 X, int32 Y) { return Pixels[Y * Size.X + X]; };
	TestTrue(TEXT("On: the icon is in the thumb's middle: ") + At(30, 10).ToString(), At(30, 10).R > 0.9f && At(30, 10).G < 0.1f);
	TestTrue(TEXT("...with the thumb around it: ") + At(24, 10).ToString(), At(24, 10).A > 0.9f && FMath::IsNearlyEqual(At(24, 10).R, At(24, 10).G, 0.01f));
	Mark->SetAmount(0.f);
	if (TestTrue(TEXT("The switch draws off"), PrismTextDrawTests::Draw(Root, 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("Off: the thumb has no icon: ") + At(10, 10).ToString(), At(10, 10).A > 0.9f && FMath::IsNearlyEqual(At(10, 10).R, At(10, 10).G, 0.01f));
	}

	// A thumb with a colour of its own, and an icon larger than it: 24 around the middle at (30, 10).
	Look.ThumbColor = FLinearColor::Green;
	Mark->SetLook(Look);
	Mark->SetAmount(1.f);
	if (TestTrue(TEXT("The switch draws in the thumb's colour"), PrismTextDrawTests::Draw(Root, 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("The thumb has its colour: ") + At(24, 10).ToString(), At(24, 10).G > 0.9f && At(24, 10).R < 0.1f);
		TestTrue(TEXT("...and the icon keeps its own: ") + At(30, 10).ToString(), At(30, 10).R > 0.9f && At(30, 10).G < 0.1f);
	}
	Look.ThumbColor = FLinearColor::Transparent;
	Look.ThumbIconSize = 1.5f;
	Mark->SetLook(Look);
	if (TestTrue(TEXT("The switch draws a large icon"), PrismTextDrawTests::Draw(Root, 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("The icon reaches beyond the thumb: ") + At(20, 10).ToString(), At(20, 10).R > 0.9f && At(20, 10).A > 0.9f && At(30, 1).R > 0.9f);
		TestTrue(TEXT("...and no further: ") + At(14, 10).ToString(), At(14, 10).A < 0.01f);
	}

	// A check box with an icon in place of its mark.
	const TSharedRef<SPrismToggleMark> Check = SNew(SPrismToggleMark).Kind(EPrismIndicatorKind::Check);
	FPrismMarkLook CheckLook;
	CheckLook.Mark.Set(White, 1.f);
	CheckLook.MarkSize = 0.5f;
	Check->SetLook(CheckLook);
	Check->SetAmount(1.f);
	if (TestTrue(TEXT("The check box draws"), PrismTextDrawTests::Draw(SNew(SBox).WidthOverride(20.f).HeightOverride(20.f)[Check], 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("The icon fills half the box and no more"), At(6, 6).A > 0.9f && At(13, 13).A > 0.9f && At(3, 3).A < 0.01f && At(16, 10).A < 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismContentAlignmentTest, "PrismUI.Widgets.ButtonAlignment", PrismTests::Flags)
bool FPrismContentAlignmentTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UPrismButton> Button(PrismToggleStyleTestsPrivate::Make<UPrismButton>());
	if (!TestNotNull(TEXT("The button is created"), Button.Get()))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Button->TakeWidget();
	const UWidget* Row = Button->GetLabel()->GetParent();
	const auto Alignment = [Row]() { return CastChecked<UOverlaySlot>(Row->Slot)->GetHorizontalAlignment(); };
	TestEqual(TEXT("Centred by default"), Alignment(), HAlign_Center);
	Button->SetContentAlignment(EPrismContentAlignment::Left);
	TestEqual(TEXT("Left"), Alignment(), HAlign_Left);

	const TStrongObjectPtr<UPrismButtonStyle> Style(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	Style->ContentAlignment = EPrismContentAlignment::Right;
	Button->SetPrismStyle(Style.Get());
	TestEqual(TEXT("A style that does not set it leaves the button's"), Alignment(), HAlign_Left);
	Style->bSetContentAlignment = true;
	Button->HandleThemeChanged();
	TestEqual(TEXT("One that does decides"), Alignment(), HAlign_Right);
	Button->ReleaseSlateResources(true);
	return true;
}

#endif
