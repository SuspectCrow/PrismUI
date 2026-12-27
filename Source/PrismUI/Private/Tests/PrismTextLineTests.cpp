// Where a line of Prism text sits in its line height: in the middle, as in Figma and CSS.

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextLineTestsPrivate
{
	/** The Slate text block of a Prism Text without shadows or alignment. */
	STextBlock& BlockOf(UPrismText& Text)
	{
		return static_cast<STextBlock&>(Text.TakeWidget().Get());
	}

	/** Draws a one-letter text on its own and returns how far its letter's middle is below its box's middle, in pixels. */
	bool MeasureOffset(FAutomationTestBase& Test, const TSharedRef<SWidget>& Widget, float Scale, float& OutOffset)
	{
		FIntPoint Size;
		TArray<FLinearColor> Pixels;
		if (!Test.TestTrue(TEXT("The text draws"), PrismTextDrawTests::Draw(Widget, Scale, Size, Pixels)))
		{
			return false;
		}
		int32 First = INDEX_NONE;
		int32 Last = INDEX_NONE;
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			if (PrismTextDrawTests::Width(PrismTextDrawTests::Row(Pixels, Size, Y)) > 0)
			{
				First = First == INDEX_NONE ? Y : First;
				Last = Y;
			}
		}
		OutOffset = 0.5f * (First + Last + 1) - 0.5f * Widget->GetDesiredSize().Y * Scale;
		return Test.TestTrue(TEXT("...and has a letter"), First != INDEX_NONE);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextLineMiddleTest, "PrismUI.Text.LineMiddle", PrismTests::Flags)
bool FPrismTextLineMiddleTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextLineTestsPrivate;

	const TStrongObjectPtr<UPrismText> Text(NewObject<UPrismText>(GetTransientPackage()));
	Text->SetText(INVTEXT("Hello"));
	Text->SetTypography(TEXT("Label.Medium"));
	STextBlock& Block = BlockOf(*Text);
	Block.SlatePrepass(1.f);

	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Text.Get());
	const float LineHeight = Theme->FindTypography(TEXT("Label.Medium"))->LineHeight;
	// And the room of the engine's own shadow, 1 px down by default and transparent.
	const float Height = static_cast<float>(Block.GetDesiredSize().Y);
	TestTrue(FString::Printf(TEXT("One line is as tall as its text style's line height (%.2f of %.0f)"), Height, LineHeight), Height > LineHeight - 0.6f && Height < LineHeight + 1.6f);
	const float Down = Block.GetMargin().Top;
	TestTrue(FString::Printf(TEXT("Half of the room the line height adds is above the line (%.2f)"), Down), Down > 0.5f && Down < 0.5f * LineHeight);
	TestEqual(TEXT("...and the other half stays below"), Block.GetMargin().Bottom, -Down);

	Text->SetMargin(FMargin(1.f, 2.f, 3.f, 4.f));
	TestTrue(TEXT("A margin of the widget's own is added to it"), Block.GetMargin() == FMargin(1.f, 2.f + Down, 3.f, 4.f - Down));
	Text->SynchronizeProperties();
	TestTrue(TEXT("...also after the properties are applied again"), Block.GetMargin() == FMargin(1.f, 2.f + Down, 3.f, 4.f - Down));

	Text->SetTypography(TEXT("Heading.Large"));
	TestTrue(TEXT("Another text style: its own line height"), Block.GetMargin().Top != 2.f + Down);
	Text->SetApplyLineHeightToBottomLine(false);
	TestTrue(TEXT("Without room below the last line nothing is moved"), Block.GetMargin() == FMargin(1.f, 2.f, 3.f, 4.f));
	Text->SetApplyLineHeightToBottomLine(true);
	Text->SetTypography(NAME_None);
	TestTrue(TEXT("Without a text style the margin is the widget's"), Block.GetMargin() == FMargin(1.f, 2.f, 3.f, 4.f));
	Text->ReleaseSlateResources(true);

	// The shadows are copies of the text: they move with it.
	const TStrongObjectPtr<UPrismText> Shadowed(NewObject<UPrismText>(GetTransientPackage()));
	FPrismTextEffects Effects;
	Effects.Shadows.AddDefaulted();
	Shadowed->SetEffects(Effects);
	Shadowed->SetTypography(TEXT("Label.Medium"));
	const TSharedRef<SWidget> Slate = Shadowed->TakeWidget();
	if (TestTrue(TEXT("A text with shadows"), Shadowed->GetShadowWidget().IsValid() && Shadowed->GetInnerShadowWidget().IsValid()))
	{
		TestTrue(TEXT("The shadows sit on the letters"), Shadowed->GetShadowWidget()->GetMargin() == FMargin(0.f, Down, 0.f, -Down)
			&& Shadowed->GetInnerShadowWidget()->GetMargin() == FMargin(0.f, Down, 0.f, -Down));
		Shadowed->SetTypography(NAME_None);
		TestTrue(TEXT("...after a change too"), Shadowed->GetShadowWidget()->GetMargin() == FMargin());
	}
	Shadowed->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextLineMiddleDrawTest, "PrismUI.Text.LineMiddleDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTextLineMiddleDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextLineTestsPrivate;

	for (const TCHAR* Token : { TEXT("Label.Small"), TEXT("Label.Medium"), TEXT("Body.Medium"), TEXT("Heading.Large") })
	{
		const TStrongObjectPtr<UPrismText> Text(NewObject<UPrismText>(GetTransientPackage()));
		Text->SetText(INVTEXT("H"));
		Text->SetTypography(Token);
		const TStrongObjectPtr<UPrismRichText> Rich(NewObject<UPrismRichText>(GetTransientPackage()));
		Rich->SetText(INVTEXT("H"));
		Rich->SetTypography(Token);
		// A capital's middle is not exactly the middle of a font's line, more so in a large font.
		const float FontSlack = 0.03f * FPrismThemeRegistry::ResolveTheme(Text.Get())->FindTypography(Token)->Size;
		for (const float Scale : { 1.f, 1.5f, 2.f })
		{
			float Offset = 0.f;
			float RichOffset = 0.f;
			if (MeasureOffset(*this, Text->TakeWidget(), Scale, Offset) && MeasureOffset(*this, Rich->TakeWidget(), Scale, RichOffset))
			{
				const float Allowed = 1.f + FontSlack * Scale;
				TestTrue(FString::Printf(TEXT("%s at %.1f: the letter is in the middle of its line (off by %.1f px, allowed %.1f)"), Token, Scale, Offset, Allowed), FMath::Abs(Offset) <= Allowed);
				TestTrue(FString::Printf(TEXT("%s at %.1f: in rich text too (off by %.1f px)"), Token, Scale, RichOffset), FMath::Abs(RichOffset) <= Allowed);
				// Letters sit on whole pixels and the two boxes differ by the engine's shadow, so up to a pixel is rounding.
				TestEqual(FString::Printf(TEXT("%s at %.1f: side by side the two line up"), Token, Scale), Offset, RichOffset, 1.f);
			}
		}
		Text->ReleaseSlateResources(true);
		Rich->ReleaseSlateResources(true);
	}
	return true;
}

#endif
