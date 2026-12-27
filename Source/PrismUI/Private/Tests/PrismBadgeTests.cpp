// Prism Badge: the count, the dot, hiding at 0, its size and its place on another widget.

#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/ArrangedChildren.h"
#include "Slate/SPrismShape.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismBadge.h"
#include "Widgets/PrismShape.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismBadgeTestsPrivate
{
	/** The size the badge asks for now. */
	FVector2f SizeOf(const UPrismBadge& Badge)
	{
		const TSharedPtr<SWidget> Slate = Badge.GetCachedWidget();
		Slate->MarkPrepassAsDirty();
		Slate->SlatePrepass(1.f);
		return FVector2f(Slate->GetDesiredSize());
	}

	bool IsHidden(const UPrismBadge& Badge)
	{
		return Badge.GetCachedWidget()->GetVisibility() == EVisibility::Collapsed;
	}

	FString TextOf(const UPrismBadge& Badge)
	{
		return Badge.GetSlateText()->GetText().ToString();
	}

	FLinearColor FillOf(const UPrismBadge& Badge)
	{
		const FPrismShapeDesc& Shape = Badge.GetSlateShape()->GetShape();
		return Shape.Fills.Num() == 1 ? Shape.Fills[0].Color : FLinearColor::Transparent;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBadgeTest, "PrismUI.Widgets.Badge", PrismTests::Flags)
bool FPrismBadgeTest::RunTest(const FString& Parameters)
{
	using namespace PrismBadgeTestsPrivate;

	const TStrongObjectPtr<UPrismBadge> Badge(NewObject<UPrismBadge>(GetTransientPackage()));
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();
	const TSharedRef<SWidget> Slate = Badge->TakeWidget();
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Badge.Get());
	TestEqual(TEXT("One widget follows the theme"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);
	TestTrue(TEXT("A new badge has nothing to tell and is hidden"), Badge->GetCount() == 0 && IsHidden(*Badge));

	Badge->SetCount(3);
	TestTrue(TEXT("With a count it shows, and lets clicks through"), Slate->GetVisibility() == EVisibility::HitTestInvisible);
	TestEqual(TEXT("It shows the count"), TextOf(*Badge), FString(TEXT("3")));
	TestEqual(TEXT("One digit makes a circle"), SizeOf(*Badge), FVector2f(18.f, 18.f));
	FLinearColor Error;
	TestTrue(TEXT("...in the theme's Error colour"), Theme->FindColor(TEXT("Error"), Error) && PrismTests::NearlyEqual(FillOf(*Badge), Error));
	FPrismResolvedTypography Label;
	TestTrue(TEXT("...and its Label.Small text"), Theme->ResolveTypography(TEXT("Label.Small"), Label) && Badge->GetSlateText()->GetFont() == Label.Font);

	const float LetterHeight = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->GetMaxCharacterHeight(Label.Font);
	TestEqual(TEXT("...whose line height does not lift the number off the middle"), static_cast<float>(Badge->GetSlateText()->GetDesiredSize().Y), LetterHeight, 0.6f);

	Badge->SetCount(99);
	const FVector2f TwoDigits = SizeOf(*Badge);
	TestEqual(TEXT("The largest number is written out"), TextOf(*Badge), FString(TEXT("99")));
	TestTrue(TEXT("...and widens the badge, not its height"), TwoDigits.X > 18.f && TwoDigits.Y == 18.f);
	Badge->SetCount(100);
	TestEqual(TEXT("Above it: 99+"), TextOf(*Badge), FString(TEXT("99+")));
	const float OverMax = SizeOf(*Badge).X;
	Badge->SetCount(2000000);
	TestTrue(TEXT("...as wide for any number"), TextOf(*Badge) == TEXT("99+") && SizeOf(*Badge).X == OverMax);
	Badge->SetMaxCount(9);
	TestEqual(TEXT("Another largest number"), TextOf(*Badge), FString(TEXT("9+")));
	Badge->SetMaxCount(0);
	TestEqual(TEXT("...is at least 1"), TextOf(*Badge), FString(TEXT("1+")));

	Badge->SetShowAsDot(true);
	TestEqual(TEXT("A dot has its own size, whatever the count"), SizeOf(*Badge), FVector2f(8.f, 8.f));
	Badge->SetCount(0);
	TestTrue(TEXT("At 0 the dot is hidden too"), IsHidden(*Badge));
	Badge->SetCount(-4);
	TestTrue(TEXT("A count below 0 is 0"), Badge->GetCount() == 0 && IsHidden(*Badge));
	Badge->SetShowAsDot(false);
	Badge->SynchronizeProperties();
	TestTrue(TEXT("Still hidden as a number"), IsHidden(*Badge));
	Badge->SetCount(1);
	TestTrue(TEXT("The number is back"), !IsHidden(*Badge) && SizeOf(*Badge) == FVector2f(18.f, 18.f));

	// The game's own Visibility and the count: both must want it shown.
	Badge->SetVisibility(ESlateVisibility::Collapsed);
	Badge->SetCount(2);
	TestTrue(TEXT("Collapsed by the game, a count does not bring it back"), IsHidden(*Badge));
	Badge->SetCount(0);
	Badge->SetVisibility(ESlateVisibility::Visible);
	TestTrue(TEXT("Shown by the game, it stays hidden at 0"), IsHidden(*Badge));
	Badge->SetCount(2);
	TestTrue(TEXT("...and then shows as the game asked"), Slate->GetVisibility() == EVisibility::Visible);

	// A style asset, then the widget's own Look again.
	const TStrongObjectPtr<UPrismBadgeStyle> Style(NewObject<UPrismBadgeStyle>(GetTransientPackage()));
	Style->Look.Background = FPrismShapeAppearance::MakeSolid(FPrismColor(FLinearColor::Green));
	Style->Look.MinSize = FPrismScalar(30.f);
	Badge->SetStyle(Style.Get());
	Badge->SynchronizeProperties();
	TestTrue(TEXT("A style gives its colour and size"), PrismTests::NearlyEqual(FillOf(*Badge), FLinearColor::Green) && SizeOf(*Badge) == FVector2f(30.f, 30.f));
	Badge->SetStyle(nullptr);
	TestTrue(TEXT("Without it the badge's own look is back"), PrismTests::NearlyEqual(FillOf(*Badge), Error));

	// A theme of its own.
	const TStrongObjectPtr<UPrismTheme> Other(NewObject<UPrismTheme>(GetTransientPackage()));
	Other->Colors.Add(TEXT("Error"), FLinearColor::Blue);
	Badge->SetThemeOverride(Other.Get());
	TestTrue(TEXT("It takes the colours of its own theme"), PrismTests::NearlyEqual(FillOf(*Badge), FLinearColor::Blue));

	Badge->ReleaseSlateResources(true);
	TestEqual(TEXT("Released, it stops following the theme"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBadgeOverlayTest, "PrismUI.Widgets.BadgeOnCorner", PrismTests::Flags)
bool FPrismBadgeOverlayTest::RunTest(const FString& Parameters)
{
	using namespace PrismBadgeTestsPrivate;

	// As a designer places it: an Overlay with the thing below and the badge in its corner, half outside.
	const TStrongObjectPtr<UOverlay> Overlay(NewObject<UOverlay>(GetTransientPackage()));
	UPrismShape* Below = NewObject<UPrismShape>(Overlay.Get());
	FPrismSizeConstraints Fixed;
	Fixed.bOverrideWidth = Fixed.bOverrideHeight = true;
	Fixed.Width = 100.f;
	Fixed.Height = 40.f;
	Below->SetSizeConstraints(Fixed);
	Overlay->AddChildToOverlay(Below);
	UPrismBadge* Badge = NewObject<UPrismBadge>(Overlay.Get());
	Badge->SetCount(5);
	UOverlaySlot* BadgeSlot = Overlay->AddChildToOverlay(Badge);
	BadgeSlot->SetHorizontalAlignment(HAlign_Right);
	BadgeSlot->SetVerticalAlignment(VAlign_Top);
	BadgeSlot->SetPadding(FMargin(0.f, -9.f, -9.f, 0.f));

	const TSharedRef<SWidget> Slate = Overlay->TakeWidget();
	Slate->SlatePrepass(1.f);
	TestEqual(TEXT("The badge adds nothing to the size"), FVector2f(Slate->GetDesiredSize()), FVector2f(100.f, 40.f));

	const auto Arrange = [&Slate, Badge](FVector2f& OutPosition, FVector2f& OutSize)
	{
		Slate->MarkPrepassAsDirty();
		Slate->SlatePrepass(1.f);
		FArrangedChildren Children(EVisibility::Visible);
		Slate->ArrangeChildren(FGeometry::MakeRoot(FVector2f(100.f, 40.f), FSlateLayoutTransform()), Children);
		const FArrangedWidget& Holder = Children[1];
		FArrangedChildren Inside(EVisibility::Visible);
		Holder.Widget->ArrangeChildren(Holder.Geometry, Inside);
		if (Inside.Num() == 1)
		{
			OutPosition = FVector2f(Inside[0].Geometry.GetAbsolutePosition());
			OutSize = FVector2f(Inside[0].Geometry.GetLocalSize());
		}
	};
	FVector2f Position = FVector2f::ZeroVector;
	FVector2f Size = FVector2f::ZeroVector;
	Arrange(Position, Size);
	TestEqual(TEXT("Its middle is on the corner"), Position + Size * 0.5f, FVector2f(100.f, 0.f));

	BadgeSlot->SetPadding(FMargin(0.f));
	BadgeSlot->SetHorizontalAlignment(HAlign_Fill);
	BadgeSlot->SetVerticalAlignment(VAlign_Fill);
	Arrange(Position, Size);
	TestEqual(TEXT("A Fill slot does not stretch it"), Size, FVector2f(18.f, 18.f));

	Overlay->ReleaseSlateResources(true);

	// Beside a label: at 0 the gap to the badge goes too, so a centred label stays centred.
	const TStrongObjectPtr<UHorizontalBox> Row(NewObject<UHorizontalBox>(GetTransientPackage()));
	UPrismBadge* Beside = NewObject<UPrismBadge>(Row.Get());
	Beside->SetCount(5);
	Row->AddChildToHorizontalBox(Beside)->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	const TSharedRef<SWidget> RowSlate = Row->TakeWidget();
	RowSlate->SlatePrepass(1.f);
	TestEqual(TEXT("In a row it takes its size and its padding"), static_cast<float>(RowSlate->GetDesiredSize().X), 26.f);
	Beside->SetCount(0);
	RowSlate->MarkPrepassAsDirty();
	RowSlate->SlatePrepass(1.f);
	TestEqual(TEXT("...and at 0 neither"), static_cast<float>(RowSlate->GetDesiredSize().X), 0.f);

	Row->ReleaseSlateResources(true);
	return true;
}

#endif
