#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismShape.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltip.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeTokensTest, "PrismUI.Theme.Tokens", PrismTests::Flags)
bool FPrismThemeTokensTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Dark = UPrismTheme::GetBuiltInTheme();
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	if (!TestNotNull(TEXT("Built-in dark theme"), Dark) || !TestNotNull(TEXT("Built-in light theme"), Light))
	{
		return false;
	}
	TestTrue(TEXT("The built-in theme is created once"), Dark == UPrismTheme::GetBuiltInTheme());

	FLinearColor Primary;
	TestTrue(TEXT("Primary is defined"), Dark->FindColor(TEXT("Primary"), Primary));
	TestEqual(TEXT("Radius.Md"), Dark->GetNumber(TEXT("Radius.Md")), 8.f);
	TestEqual(TEXT("Unknown number falls back"), Dark->GetNumber(TEXT("No.Such.Token"), 3.f), 3.f);
	TestTrue(TEXT("Shadow.Md has two layers"), Dark->FindShadow(TEXT("Shadow.Md")) && Dark->FindShadow(TEXT("Shadow.Md"))->Layers.Num() == 2);
	TestNotNull(TEXT("Easing.Standard is defined"), Dark->FindEasing(TEXT("Easing.Standard")));
	TestNotNull(TEXT("Primary font is defined"), Dark->FindFont(TEXT("Primary")));

	// The light theme only overrides colours; everything else comes from its parent.
	TestEqual(TEXT("Light inherits numbers"), Light->GetNumber(TEXT("Spacing.4")), 16.f);
	TestNotNull(TEXT("Light inherits typography"), Light->FindTypography(TEXT("Body.Medium")));
	TestFalse(TEXT("Light overrides colours"), PrismTests::NearlyEqual(Light->GetColor(TEXT("Surface")), Dark->GetColor(TEXT("Surface"))));

	TArray<FName> Tokens;
	Light->GetNumberTokens(Tokens);
	TestTrue(TEXT("Token lists include the parent's tokens"), Tokens.Contains(FName(TEXT("Radius.Md"))));

	// Token-or-value types.
	const FLinearColor HalfPrimary = FPrismColor(FName(TEXT("Primary")), 0.5f).Resolve(Dark);
	TestTrue(TEXT("Colour token with opacity"), PrismTests::SameRGB(HalfPrimary, Primary) && FMath::IsNearlyEqual(HalfPrimary.A, 0.5f));
	FPrismColor Unknown(FName(TEXT("No.Such.Token")));
	Unknown.Value = FLinearColor::Green;
	TestTrue(TEXT("Unknown colour token falls back to the value"), PrismTests::NearlyEqual(Unknown.Resolve(Dark), FLinearColor::Green));
	TestTrue(TEXT("Without a theme the value is used"), PrismTests::NearlyEqual(FPrismColor(FName(TEXT("Primary"))).Resolve(nullptr), FLinearColor::White));
	TestEqual(TEXT("Number token"), FPrismScalar(FName(TEXT("Border.Thick")), 1.f).Resolve(Dark), 2.f);
	TestEqual(TEXT("Number token fallback"), FPrismScalar(FName(TEXT("No.Such.Token")), 7.f).Resolve(Dark), 7.f);
	TestEqual(TEXT("Radius token rounds all corners"), FPrismCornerRadius(FName(TEXT("Radius.Md"))).Resolve(Dark), FVector4f(8.f, 8.f, 8.f, 8.f));

	// A child theme overrides single values; a parent loop must not hang.
	UPrismTheme* Child = NewObject<UPrismTheme>(GetTransientPackage());
	Child->Parent = Dark;
	Child->Colors.Add(TEXT("Primary"), FLinearColor::Green);
	TestTrue(TEXT("Child overrides a colour"), PrismTests::NearlyEqual(Child->GetColor(TEXT("Primary")), FLinearColor::Green));
	TestEqual(TEXT("Child inherits the rest"), Child->GetNumber(TEXT("Radius.Lg")), 12.f);

	UPrismTheme* LoopA = NewObject<UPrismTheme>(GetTransientPackage());
	UPrismTheme* LoopB = NewObject<UPrismTheme>(GetTransientPackage());
	LoopA->Parent = LoopB;
	LoopB->Parent = LoopA;
	FLinearColor Ignored;
	TestFalse(TEXT("A parent loop ends"), LoopA->FindColor(TEXT("Primary"), Ignored));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeAliasesTest, "PrismUI.Theme.Aliases", PrismTests::Flags)
bool FPrismThemeAliasesTest::RunTest(const FString& Parameters)
{
	const FName Blue(TEXT("Blue.500"));
	const FName Brand(TEXT("Brand"));
	const FName Button(TEXT("Button.Background"));
	const FName Primary(TEXT("Primary"));
	const auto Same = [this](const TCHAR* What, const UPrismTheme* Theme, FName Token, const FLinearColor& Expected)
	{
		TestTrue(What, PrismTests::NearlyEqual(Theme->GetColor(Token, FLinearColor::Transparent), Expected));
	};

	UPrismTheme* Base = NewObject<UPrismTheme>(GetTransientPackage());
	Base->Parent = UPrismTheme::GetBuiltInTheme();
	Base->Colors.Add(Blue, FLinearColor::Blue);
	Base->ColorAliases.Add(Brand, Blue);
	Base->ColorAliases.Add(Button, Brand);
	Base->ColorAliases.Add(Primary, Brand);
	Same(TEXT("An alias has the value of the token it leads to"), Base, Brand, FLinearColor::Blue);
	Same(TEXT("...through another alias too"), Base, Button, FLinearColor::Blue);
	Same(TEXT("...and wins over a value in the parent theme"), Base, Primary, FLinearColor::Blue);
	TestTrue(TEXT("A colour property uses it, with its opacity"), PrismTests::NearlyEqual(FPrismColor(Button, 0.5f).Resolve(Base), FLinearColor(0.f, 0.f, 1.f, 0.5f)));

	// A child that changes only the raw value.
	UPrismTheme* Red = NewObject<UPrismTheme>(GetTransientPackage());
	Red->Parent = Base;
	Red->Colors.Add(Blue, FLinearColor::Red);
	Same(TEXT("A child that changes the raw value changes what leads to it"), Red, Button, FLinearColor::Red);
	Same(TEXT("...also a name its grandparent has a value for"), Red, Primary, FLinearColor::Red);
	Red->Colors.Add(Brand, FLinearColor::Green);
	Same(TEXT("A child's value replaces its parent's alias"), Red, Button, FLinearColor::Green);
	Same(TEXT("...for that name only"), Red, Blue, FLinearColor::Red);

	// Both in one theme.
	Base->Colors.Add(Button, FLinearColor::White);
	Same(TEXT("In one theme the value wins over the alias"), Base, Button, FLinearColor::White);
	Base->Colors.Remove(Button);

	// Mistakes.
	const FName Loop(TEXT("Loop.A"));
	Base->ColorAliases.Add(Loop, TEXT("Loop.B"));
	Base->ColorAliases.Add(TEXT("Loop.B"), Loop);
	Base->ColorAliases.Add(TEXT("Nowhere"), TEXT("No.Such.Token"));
	Base->ColorAliases.Add(TEXT("Empty"), NAME_None);
	for (const FName Wrong : { Loop, FName(TEXT("Nowhere")), FName(TEXT("Empty")) })
	{
		FLinearColor Untouched = FLinearColor::Yellow;
		TestFalse(FString::Printf(TEXT("%s is not found"), *Wrong.ToString()), Base->FindColor(Wrong, Untouched));
		TestEqual(FString::Printf(TEXT("%s leaves the value as it was"), *Wrong.ToString()), Untouched, FLinearColor::Yellow);
	}

	// Numbers work alike and do not mix with colours.
	const FName ButtonRadius(TEXT("Radius.Button"));
	Base->NumberAliases.Add(ButtonRadius, TEXT("Radius.Md"));
	TestEqual(TEXT("A number alias"), Base->GetNumber(ButtonRadius, -1.f), 8.f);
	Red->Numbers.Add(TEXT("Radius.Md"), 3.f);
	TestEqual(TEXT("...follows the child too"), Red->GetNumber(ButtonRadius, -1.f), 3.f);
	TestEqual(TEXT("...as a corner radius"), FPrismCornerRadius(ButtonRadius).Resolve(Red), FVector4f(3.f, 3.f, 3.f, 3.f));
	TestEqual(TEXT("A colour alias is no number"), Base->GetNumber(Brand, -1.f), -1.f);

	// The dropdowns.
	TArray<FName> Colors;
	Red->GetColorTokens(Colors);
	TestTrue(TEXT("Colour tokens include aliases, the parent's too, once each"), Colors.Contains(Button) && Colors.FilterByPredicate([Brand](FName Name) { return Name == Brand; }).Num() == 1);
	TArray<FName> Numbers;
	Red->GetNumberTokens(Numbers);
	TestTrue(TEXT("...and number tokens theirs"), Numbers.Contains(ButtonRadius) && !Numbers.Contains(Button));
#if WITH_EDITOR
	const FMapProperty* Aliases = FindFProperty<FMapProperty>(UPrismTheme::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismTheme, ColorAliases));
	const UFunction* Options = Aliases ? UPrismTheme::StaticClass()->FindFunctionByName(FName(Aliases->GetMetaData(TEXT("GetValueOptions")))) : nullptr;
	struct { TArray<FName> ReturnValue; } Offered;
	if (TestNotNull(TEXT("The alias list's dropdown has its function"), Options))
	{
		Red->ProcessEvent(const_cast<UFunction*>(Options), &Offered);
		TestTrue(TEXT("...which offers the raw colours"), Offered.ReturnValue.Contains(Blue));
	}
#endif
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeSideTokensTest, "PrismUI.Theme.SideTokens", PrismTests::Flags)
bool FPrismThemeSideTokensTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
	Theme->Numbers.Add(TEXT("Thin"), 3.f);
	Theme->Numbers.Add(TEXT("Thick"), 9.f);
	Theme->Numbers.Add(TEXT("Negative"), -5.f);
	Theme->NumberAliases.Add(TEXT("Underline"), TEXT("Thick"));

	FPrismPadding Padding;
	Padding.Values = FMargin(1.f, 2.f, 4.f, 8.f);
	TestTrue(TEXT("Without side tokens the values count"), Padding.Resolve(Theme) == FMargin(1.f, 2.f, 4.f, 8.f));
	Padding.SideTokens.Top = TEXT("Thin");
	Padding.SideTokens.Bottom = TEXT("Underline");
	TestTrue(TEXT("A side's token replaces its value only, an alias too"), Padding.Resolve(Theme) == FMargin(1.f, 3.f, 4.f, 9.f));
	TestTrue(TEXT("Without a theme the values count"), Padding.Resolve(nullptr) == FMargin(1.f, 2.f, 4.f, 8.f));
	Padding.Token = TEXT("Thick");
	TestTrue(TEXT("A side's token comes before the token for all four"), Padding.Resolve(Theme) == FMargin(9.f, 3.f, 9.f, 9.f));
	Padding.SideTokens.Top = TEXT("No.Such.Token");
	Padding.SideTokens.Left = TEXT("Negative");
	TestTrue(TEXT("A missing token leaves the side to that one, a negative one stays: it reaches out"), Padding.Resolve(Theme) == FMargin(Theme->GetNumber(TEXT("Negative")), 9.f, 9.f, 9.f));

	FPrismStroke Stroke(FPrismColor(FLinearColor::White), 2.f);
	Stroke.SideWidths = FMargin(0.f, 0.f, 0.f, 1.f);
	Stroke.SideWidthTokens.Bottom = TEXT("Underline");
	FPrismStrokeLayer Layer;
	Stroke.Resolve(Theme, Layer);
	TestTrue(TEXT("With one width for all sides, side tokens do nothing"), Layer.Widths == FMargin(2.f));
	Stroke.bPerSideWidth = true;
	Stroke.Resolve(Theme, Layer);
	TestTrue(TEXT("A stroke's side takes its token, the others their number"), Layer.Widths == FMargin(0.f, 0.f, 0.f, 9.f));
	Theme->Numbers.Add(TEXT("Thick"), 6.f);
	Stroke.Resolve(Theme, Layer);
	TestEqual(TEXT("...and follows the theme"), Layer.Widths.Bottom, 6.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeTypographyTest, "PrismUI.Theme.Typography", PrismTests::Flags)
bool FPrismThemeTypographyTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();

	// Slate font sizes are points at 96 DPI: 16 px in Figma is a font size of 12.
	TestEqual(TEXT("16 px is size 12"), UPrismTheme::PixelsToFontSize(16.f), 12.f, 0.001f);

	FPrismResolvedTypography Body;
	TestTrue(TEXT("Body.Medium resolves"), Theme->ResolveTypography(TEXT("Body.Medium"), Body));
	TestEqual(TEXT("Body.Medium is 16 px"), Body.Font.Size, 12.f, 0.001f);
	TestTrue(TEXT("Line height resolves to a multiplier"), Body.LineHeightPercentage > 0.5f && Body.LineHeightPercentage < 3.f);

	FPrismResolvedTypography Label;
	TestTrue(TEXT("Label.Small resolves"), Theme->ResolveTypography(TEXT("Label.Small"), Label));
	TestEqual(TEXT("2% letter spacing is 20 thousandths"), Label.Font.LetterSpacing, 20);

	FPrismResolvedTypography Missing;
	TestFalse(TEXT("An unknown style does not resolve"), Theme->ResolveTypography(TEXT("No.Such.Style"), Missing));

	// Easing curves start at 0 and end at 1, whatever happens in between.
	for (const EPrismEasing Type : { EPrismEasing::Linear, EPrismEasing::EaseIn, EPrismEasing::EaseOut, EPrismEasing::EaseInOut,
		EPrismEasing::EaseOutCubic, EPrismEasing::EaseInOutCubic, EPrismEasing::EaseOutBack, EPrismEasing::CubicBezier })
	{
		const FPrismEasingCurve Curve(Type);
		TestEqual(FString::Printf(TEXT("Easing %d starts at 0"), static_cast<int32>(Type)), Curve.Evaluate(0.f), 0.f, 0.001f);
		TestEqual(FString::Printf(TEXT("Easing %d ends at 1"), static_cast<int32>(Type)), Curve.Evaluate(1.f), 1.f, 0.001f);
	}
	FPrismEasingCurve LinearBezier(EPrismEasing::CubicBezier);
	LinearBezier.Bezier = FVector4(0.25, 0.25, 0.75, 0.75);
	TestEqual(TEXT("A straight bezier is linear"), LinearBezier.Evaluate(0.3f), 0.3f, 0.005f);
	TestTrue(TEXT("Ease-out is ahead of linear"), FPrismEasingCurve(EPrismEasing::EaseOutCubic).Evaluate(0.5f) > 0.5f);

	// Figma hex values are sRGB.
	TestTrue(TEXT("Hex red"), PrismTests::NearlyEqual(UPrismThemeLibrary::ColorFromHex(TEXT("#FF0000")), FLinearColor::Red));
	TestEqual(TEXT("Hex mid grey is 0.216 in linear light"), UPrismThemeLibrary::ColorFromHex(TEXT("#808080")).R, 0.2159f, 0.002f);
	TestEqual(TEXT("Hex round trip"), UPrismThemeLibrary::ColorToHex(UPrismThemeLibrary::ColorFromHex(TEXT("#3366CC"))), FString(TEXT("#3366CCFF")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAppearanceResolveTest, "PrismUI.Theme.AppearanceResolve", PrismTests::Flags)
bool FPrismAppearanceResolveTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();

	FPrismShapeAppearance Appearance = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface"))), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
	FPrismFill Hidden{ FPrismColor(FLinearColor::Red) };
	Hidden.bVisible = false;
	Appearance.Fills.Add(Hidden);
	Appearance.Strokes.Emplace(FPrismColor(FName(TEXT("Border"))), 1.f, EPrismStrokeAlignment::Inside);
	Appearance.ShadowPreset = TEXT("Shadow.Md");
	Appearance.Shadows.Emplace(EPrismShadowType::Inner, FVector2D(0.0, 1.0), 2.f, 0.f, FPrismColor(FLinearColor(1.f, 1.f, 1.f, 0.1f)));

	FPrismShapeDesc Desc;
	Appearance.Resolve(Theme, Desc);
	TestEqual(TEXT("Hidden fills are dropped"), Desc.Fills.Num(), 1);
	TestTrue(TEXT("Fill colour comes from the theme"), Desc.Fills.Num() == 1 && PrismTests::NearlyEqual(Desc.Fills[0].Color, Theme->GetColor(TEXT("Surface"))));
	TestEqual(TEXT("Radius comes from the theme"), Desc.CornerRadii, FVector4f(8.f, 8.f, 8.f, 8.f));
	TestEqual(TEXT("One stroke"), Desc.Strokes.Num(), 1);
	// The explicit shadow is listed first (on top), then the preset's two layers.
	TestEqual(TEXT("Explicit shadow plus the preset's layers"), Desc.Shadows.Num(), 3);
	TestTrue(TEXT("The explicit shadow is on top"), Desc.Shadows.Num() == 3 && Desc.Shadows[0].bInner && !Desc.Shadows[1].bInner);

	// The same appearance against another theme gives other colours without touching the appearance.
	FPrismShapeDesc LightDesc;
	Appearance.Resolve(UPrismTheme::GetBuiltInLightTheme(), LightDesc);
	TestTrue(TEXT("Another theme gives another description"), Desc != LightDesc);

	// Size limits.
	FPrismSizeConstraints Size;
	TestFalse(TEXT("No limits by default"), Size.HasAny());
	Size.bOverrideWidth = true;
	Size.Width = 200.f;
	TestEqual(TEXT("Width override"), Size.Apply(FVector2D(50.0, 30.0)), FVector2D(200.0, 30.0));
	Size.bOverrideAspectRatio = true;
	Size.AspectRatio = 2.f;
	TestEqual(TEXT("Aspect ratio follows the fixed width"), Size.Apply(FVector2D(50.0, 30.0)), FVector2D(200.0, 100.0));
	Size.bOverrideMaxHeight = true;
	Size.MaxHeight = 80.f;
	TestEqual(TEXT("Max height clamps last"), Size.Apply(FVector2D(50.0, 30.0)), FVector2D(200.0, 80.0));

	FPrismSizeConstraints MinOnly;
	MinOnly.bOverrideMinWidth = true;
	MinOnly.MinWidth = 120.f;
	TestEqual(TEXT("Min width grows small content"), MinOnly.Apply(FVector2D(50.0, 30.0)), FVector2D(120.0, 30.0));
	TestEqual(TEXT("Min width leaves large content alone"), MinOnly.Apply(FVector2D(300.0, 30.0)), FVector2D(300.0, 30.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShapeWidgetTest, "PrismUI.Widgets.Shape.Lifecycle", PrismTests::Flags)
bool FPrismShapeWidgetTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismShape* Outer = NewObject<UPrismShape>(GetTransientPackage());
	UPrismShape* Inner = NewObject<UPrismShape>(GetTransientPackage());
	Outer->SetContent(Inner);

	{
		const TSharedRef<SWidget> OuterSlate = Outer->TakeWidget();
		TestEqual(TEXT("Both widgets register while they have Slate widgets"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 2);
		if (!TestEqual(TEXT("The Slate widget is an SPrismShape"), OuterSlate->GetType(), FName(TEXT("SPrismShape"))))
		{
			return false;
		}
		const TSharedRef<SPrismShape> OuterShape = StaticCastSharedRef<SPrismShape>(OuterSlate);

		const UPrismTheme* DefaultTheme = FPrismThemeRegistry::ResolveTheme(Outer);
		TestNotNull(TEXT("A theme is always resolved"), DefaultTheme);
		TestTrue(TEXT("A new shape draws the theme's surface colour"), OuterShape->GetShape().Fills.Num() == 1
			&& PrismTests::NearlyEqual(OuterShape->GetShape().Fills[0].Color, DefaultTheme->GetColor(TEXT("Surface"))));

		// A theme override applies to the widget and to everything inside it, and shows up at once.
		Outer->SetThemeOverride(Light);
		TestTrue(TEXT("The override is the widget's theme"), FPrismThemeRegistry::ResolveTheme(Outer) == Light);
		TestTrue(TEXT("A child follows its ancestor's override"), FPrismThemeRegistry::ResolveTheme(Inner) == Light);
		TestTrue(TEXT("The Slate widget shows the new theme"), OuterShape->GetShape().Fills.Num() == 1
			&& PrismTests::NearlyEqual(OuterShape->GetShape().Fills[0].Color, Light->GetColor(TEXT("Surface"))));

		// Setting what is already there must not rebuild geometry.
		OuterShape->GetPainter().GetMesh(FVector2f(100.f, 40.f), 1.f);
		const int32 BuildsBefore = OuterShape->GetPainter().GetBuildCount();
		Outer->SetFillColor(FPrismColor(FName(TEXT("Surface"))));
		FPrismThemeRegistry::BroadcastThemeChanged();
		OuterShape->GetPainter().GetMesh(FVector2f(100.f, 40.f), 1.f);
		TestEqual(TEXT("An unchanged look does not rebuild the mesh"), OuterShape->GetPainter().GetBuildCount(), BuildsBefore);

		Outer->SetFillColor(FPrismColor(FLinearColor::Red));
		TestTrue(TEXT("SetFillColor reaches Slate"), PrismTests::NearlyEqual(OuterShape->GetShape().Fills[0].Color, FLinearColor::Red));

		FPrismSizeConstraints Size;
		Size.bOverrideWidth = true;
		Size.Width = 240.f;
		Size.bOverrideHeight = true;
		Size.Height = 64.f;
		Outer->SetSizeConstraints(Size);
		OuterSlate->SlatePrepass(1.f);
		TestEqual(TEXT("Size limits set the desired size"), FVector2D(OuterSlate->GetDesiredSize()), FVector2D(240.0, 64.0));
	}

	Outer->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters both widgets"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeDesignerOverrideTest, "PrismUI.Theme.DesignerOverride", PrismTests::Flags)
bool FPrismThemeDesignerOverrideTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	FObjectProperty* OverrideProperty = FindFProperty<FObjectProperty>(UPrismShapeBase::StaticClass(), TEXT("ThemeOverride"));
	if (!TestNotNull(TEXT("Prism shapes have a ThemeOverride property"), OverrideProperty))
	{
		return false;
	}

	UPrismShape* Outer = NewObject<UPrismShape>(GetTransientPackage());
	UPrismShape* Inner = NewObject<UPrismShape>(GetTransientPackage());
	Outer->SetContent(Inner);
	{
		const TSharedRef<SWidget> OuterSlate = Outer->TakeWidget();
		const TSharedPtr<SPrismShape> InnerShape = Inner->GetSlateShape();
		if (!TestTrue(TEXT("The inner widget has a Slate shape"), InnerShape.IsValid()))
		{
			return false;
		}
		const UPrismTheme* DefaultTheme = FPrismThemeRegistry::ResolveTheme(Inner);
		const auto InnerFillIs = [&InnerShape](const FLinearColor& Color)
		{
			return InnerShape->GetShape().Fills.Num() == 1 && PrismTests::NearlyEqual(InnerShape->GetShape().Fills[0].Color, Color);
		};

		// The designer's Details panel writes the property and calls SynchronizeProperties; SetThemeOverride is not called.
		OverrideProperty->SetObjectPropertyValue_InContainer(Outer, Light);
		Outer->SynchronizeProperties();
		TestTrue(TEXT("A widget inside follows an override set on its ancestor in the designer"), InnerFillIs(Light->GetColor(TEXT("Surface"))));

		OverrideProperty->SetObjectPropertyValue_InContainer(Outer, nullptr);
		Outer->SynchronizeProperties();
		TestTrue(TEXT("Clearing the override in the designer reaches the widget inside"), InnerFillIs(DefaultTheme->GetColor(TEXT("Surface"))));
	}
	Outer->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeScopedOverrideTest, "PrismUI.Theme.ScopedOverride", PrismTests::Flags)
bool FPrismThemeScopedOverrideTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	// A theme whose colour is changed behind its widgets' back: a widget told about a theme change shows the new colour,
	// one left alone keeps the old one.
	UPrismTheme* Watched = NewObject<UPrismTheme>(GetTransientPackage());
	Watched->Parent = UPrismTheme::GetBuiltInTheme();
	Watched->Colors.Add(TEXT("Surface"), FLinearColor::Green);

	UPrismShape* Outer = NewObject<UPrismShape>(GetTransientPackage());
	UPrismShape* Inner = NewObject<UPrismShape>(GetTransientPackage());
	Outer->SetContent(Inner);
	UPrismShape* Elsewhere = NewObject<UPrismShape>(GetTransientPackage());
	Elsewhere->SetThemeOverride(Watched);
	{
		Outer->TakeWidget();
		Elsewhere->TakeWidget();
		const TSharedPtr<SPrismShape> InnerShape = Inner->GetSlateShape();
		const TSharedPtr<SPrismShape> ElsewhereShape = Elsewhere->GetSlateShape();
		if (!TestTrue(TEXT("Both widgets have Slate shapes"), InnerShape.IsValid() && ElsewhereShape.IsValid()))
		{
			return false;
		}
		const auto FillIs = [](const TSharedPtr<SPrismShape>& Shape, const FLinearColor& Color)
		{
			return Shape->GetShape().Fills.Num() == 1 && PrismTests::NearlyEqual(Shape->GetShape().Fills[0].Color, Color);
		};
		TestTrue(TEXT("The other widget starts with its own theme"), FillIs(ElsewhereShape, FLinearColor::Green));

		Watched->Colors.Add(TEXT("Surface"), FLinearColor::Blue);
		Outer->SetThemeOverride(Light);
		TestTrue(TEXT("A widget inside follows the override"), FillIs(InnerShape, Light->GetColor(TEXT("Surface"))));
		TestTrue(TEXT("A widget outside is not told about it"), FillIs(ElsewhereShape, FLinearColor::Green));

		FPrismThemeRegistry::BroadcastThemeChanged();
		TestTrue(TEXT("A theme switch still reaches every widget"), FillIs(ElsewhereShape, FLinearColor::Blue));
	}
	Outer->ReleaseSlateResources(true);
	Elsewhere->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeParentTest, "PrismUI.Theme.PopupThemeParent", PrismTests::Flags)
bool FPrismThemeParentTest::RunTest(const FString& Parameters)
{
	// A tooltip sits on the viewport, outside the tree of the area that shows it, and still takes that area's theme.
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	UPrismShape* Screen = NewObject<UPrismShape>(GetTransientPackage());
	UPrismTooltipArea* Area = NewObject<UPrismTooltipArea>(GetTransientPackage());
	Screen->SetContent(Area);
	UPrismTooltipWidget* Tooltip = NewObject<UPrismTooltipWidget>(GetTransientPackage());
	Tooltip->Initialize();
	const UPrismText* Title = Tooltip->GetTitleText();
	if (!TestNotNull(TEXT("The tooltip has its title text"), Title))
	{
		return false;
	}
	TestTrue(TEXT("Without a theme parent the tooltip follows the default theme"), FPrismThemeRegistry::ResolveTheme(Title) != Light);
	Tooltip->SetThemeParent(Area);
	Screen->SetThemeOverride(Light);
	TestTrue(TEXT("With one it takes the override around its area"), FPrismThemeRegistry::ResolveTheme(Title) == Light);
	return true;
}

#endif
