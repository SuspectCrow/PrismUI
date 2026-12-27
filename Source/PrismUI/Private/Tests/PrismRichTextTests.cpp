// Prism Rich Text: the untagged style from the theme, and what each tag resolves to.

#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/ITextDecorator.h"
#include "Framework/Text/SlateTextLayout.h"
#include "Materials/Material.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/PrismRichTextTags.h"
#include "Slate/SPrismIcon.h"
#include "Slate/SPrismRichTextLink.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismTextStyle.h"
#include "Styling/SlateStyle.h"
#include "Tests/PrismRichTextTestListener.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismRichText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismRichTextTestsPrivate
{
	/** A child of the built-in theme with a bigger Body.Medium and a coloured, upper-case Test.Shout. */
	UPrismTheme* MakeTestTheme()
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = UPrismTheme::GetBuiltInTheme();
		FPrismTypography Body;
		Body.Size = 30.f;
		Theme->Typography.Add(TEXT("Body.Medium"), Body);
		FPrismTypography Shout;
		Shout.Size = 20.f;
		Shout.bHasColor = true;
		Shout.Color = FPrismColor(FName(TEXT("Error")));
		Shout.Transform = ETextTransformPolicy::ToUpper;
		Theme->Typography.Add(TEXT("Test.Shout"), Shout);
		return Theme;
	}

	float ResolvedSize(const UPrismTheme& Theme, FName Token)
	{
		FPrismResolvedTypography Resolved;
		Theme.ResolveTypography(Token, Resolved);
		return Resolved.Font.Size;
	}

	FLinearColor SpecifiedColor(const FTextBlockStyle& Style)
	{
		return Style.ColorAndOpacity.IsColorSpecified() ? Style.ColorAndOpacity.GetSpecifiedColor() : FLinearColor(-1.f, -1.f, -1.f, -1.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRichTextTagsTest, "PrismUI.RichText.Tags", PrismTests::Flags)
bool FPrismRichTextTagsTest::RunTest(const FString& Parameters)
{
	using namespace PrismRichTextTestsPrivate;
	using namespace PrismRichTextTags;

	TStrongObjectPtr<UPrismTheme> Theme(MakeTestTheme());
	FTextBlockStyle Default = FTextBlockStyle::GetDefault();
	Default.SetColorAndOpacity(FLinearColor::Green);
	const FLinearColor Error = Theme->GetColor(TEXT("Error"));
	const TMap<FString, FString> NoAttributes;

	// A theme text style: its font, its colour when it has one, its transform.
	FResolvedTag Shout = Resolve(*Theme, nullptr, Default, TEXT("Test.Shout"), NoAttributes);
	TestEqual(TEXT("A text style tag takes the style's size"), Shout.Style.Font.Size, ResolvedSize(*Theme, TEXT("Test.Shout")));
	TestTrue(TEXT("...its colour"), PrismTests::NearlyEqual(SpecifiedColor(Shout.Style), Error));
	TestEqual(TEXT("...and its transform"), Shout.Transform, ETextTransformPolicy::ToUpper);
	TestEqual(TEXT("...with no problem"), Shout.Problems.Num(), 0);
	FResolvedTag Heading = Resolve(*Theme, nullptr, Default, TEXT("Heading.Small"), NoAttributes);
	TestEqual(TEXT("A parent theme's style works as a tag too"), Heading.Style.Font.Size, ResolvedSize(*Theme, TEXT("Heading.Small")));
	TestTrue(TEXT("...and a style without a colour keeps the default colour"), PrismTests::NearlyEqual(SpecifiedColor(Heading.Style), FLinearColor::Green));

	// The color attribute, on any tag.
	FResolvedTag Colored = Resolve(*Theme, nullptr, Default, TEXT("Heading.Small"), { { TEXT("color"), TEXT("Error") } });
	TestTrue(TEXT("color takes a theme colour token"), PrismTests::NearlyEqual(SpecifiedColor(Colored.Style), Error));
	FResolvedTag ColorOnly = Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), TEXT("Primary") } });
	TestTrue(TEXT("c changes only the colour"), PrismTests::NearlyEqual(SpecifiedColor(ColorOnly.Style), Theme->GetColor(TEXT("Primary"))));
	TestEqual(TEXT("...not the size"), ColorOnly.Style.Font.Size, Default.Font.Size);
	TestEqual(TEXT("...with no problem"), ColorOnly.Problems.Num(), 0);
	FResolvedTag Hex = Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), TEXT("#FF0000") } });
	TestTrue(TEXT("color takes a hex colour"), PrismTests::NearlyEqual(SpecifiedColor(Hex.Style), FLinearColor::Red) && Hex.Problems.IsEmpty());
	TestTrue(TEXT("...short (#RGB)"), PrismTests::NearlyEqual(SpecifiedColor(Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), TEXT("#000") } }).Style), FLinearColor::Black));
	const FLinearColor HexAlpha = SpecifiedColor(Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), TEXT("#00ff0080") } }).Style);
	TestTrue(TEXT("...with alpha, either case (#RRGGBBAA)"), FMath::IsNearlyEqual(HexAlpha.G, 1.f) && FMath::IsNearlyEqual(HexAlpha.A, 128.f / 255.f, 0.001f));
	TestTrue(TEXT("...as sRGB, as Figma shows it"), PrismTests::NearlyEqual(SpecifiedColor(Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), TEXT("#808080") } }).Style),
		UPrismThemeLibrary::ColorFromHex(TEXT("#808080"))));
	for (const TCHAR* Bad : { TEXT("#GG0000"), TEXT("#12345"), TEXT("#") })
	{
		FResolvedTag BadHex = Resolve(*Theme, nullptr, Default, TEXT("c"), { { TEXT("color"), Bad } });
		TestTrue(FString::Printf(TEXT("%s: one problem, the default colour kept"), Bad), BadHex.Problems.Num() == 1
			&& BadHex.Problems[0].Contains(TEXT("InvalidHexColor")) && PrismTests::NearlyEqual(SpecifiedColor(BadHex.Style), FLinearColor::Green));
	}

	// Bold and italic: the default style's typefaces.
	FResolvedTag Bold = Resolve(*Theme, nullptr, Default, TEXT("b"), NoAttributes);
	FResolvedTag Italic = Resolve(*Theme, nullptr, Default, TEXT("i"), NoAttributes);
	if (Default.Font.GetCompositeFont())
	{
		TestEqual(TEXT("b picks the Bold typeface"), Bold.Style.Font.TypefaceFontName, FName(TEXT("Bold")));
		TestEqual(TEXT("i picks the Italic typeface"), Italic.Style.Font.TypefaceFontName, FName(TEXT("Italic")));
		TestFalse(TEXT("A typeface the font lacks is told apart"), HasTypeface(Default.Font, TEXT("No Such Face")));
	}

	// Mistakes: the default style stays, and each one is a problem.
	FResolvedTag Unknown = Resolve(*Theme, nullptr, Default, TEXT("Heading.Huge"), { { TEXT("color"), TEXT("Eror") }, { TEXT("size"), TEXT("3") } });
	TestEqual(TEXT("An unknown tag keeps the default size"), Unknown.Style.Font.Size, Default.Font.Size);
	TestTrue(TEXT("...and colour"), PrismTests::NearlyEqual(SpecifiedColor(Unknown.Style), FLinearColor::Green));
	TestEqual(TEXT("Tag, colour and attribute: three problems"), Unknown.Problems.Num(), 3);

	// A Text Style Set row is a tag; a theme text style of the same name wins.
	FSlateStyleSet StyleSet(TEXT("PrismRichTextTest"));
	FTextBlockStyle Row = Default;
	Row.SetFontSize(55.f);
	StyleSet.Set(TEXT("Table.Row"), Row);
	StyleSet.Set(TEXT("Test.Shout"), Row);
	TestEqual(TEXT("A Text Style Set row is a tag"), Resolve(*Theme, &StyleSet, Default, TEXT("Table.Row"), NoAttributes).Style.Font.Size, 55.f);
	TestEqual(TEXT("A theme style beats a row of the same name"), Resolve(*Theme, &StyleSet, Default, TEXT("Test.Shout"), NoAttributes).Style.Font.Size,
		ResolvedSize(*Theme, TEXT("Test.Shout")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRichTextWidgetTest, "PrismUI.RichText.Widget", PrismTests::Flags)
bool FPrismRichTextWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismRichTextTestsPrivate;

	TStrongObjectPtr<UPrismRichText> Text(NewObject<UPrismRichText>(GetTransientPackage()));
	// The widget's own default style, which a typography replaces and None gives back.
	FTextBlockStyle Own = FTextBlockStyle::GetDefault();
	Own.SetFontSize(77.f);
	Text->SetDefaultTextStyle(Own);
	Text->TakeWidget();

	const UPrismTheme* BuiltIn = UPrismTheme::GetBuiltInTheme();
	TestTrue(TEXT("Body.Medium is active by default"), Text->IsTypographyActive());
	TestEqual(TEXT("Untagged text has Body.Medium's size"), Text->GetPrismDefaultStyle().Font.Size, ResolvedSize(*BuiltIn, TEXT("Body.Medium")));
	TestEqual(TEXT("...and the block uses it"), Text->GetCurrentDefaultTextStyle().Font.Size, ResolvedSize(*BuiltIn, TEXT("Body.Medium")));
	TestTrue(TEXT("...in Text.Primary"), PrismTests::NearlyEqual(SpecifiedColor(Text->GetPrismDefaultStyle()), BuiltIn->GetColor(TEXT("Text.Primary"))));

	Text->SetTextColor(FPrismColor(FName(TEXT("Error"))));
	TestTrue(TEXT("A colour of its own"), PrismTests::NearlyEqual(SpecifiedColor(Text->GetPrismDefaultStyle()), BuiltIn->GetColor(TEXT("Error"))));
	Text->SetColorMode(EPrismTextColorMode::Theme);

	TStrongObjectPtr<UPrismTheme> Theme(MakeTestTheme());
	Text->SetThemeOverride(Theme.Get());
	TestEqual(TEXT("Another theme: its Body.Medium"), Text->GetPrismDefaultStyle().Font.Size, ResolvedSize(*Theme, TEXT("Body.Medium")));
	Text->SetThemeOverride(nullptr);

	TStrongObjectPtr<UPrismTextStyle> Style(NewObject<UPrismTextStyle>(GetTransientPackage()));
	Style->Typography = TEXT("Heading.Large");
	Text->SetTextStyle(Style.Get());
	TestEqual(TEXT("A Text Style's token wins over the widget's"), Text->GetPrismDefaultStyle().Font.Size, ResolvedSize(*BuiltIn, TEXT("Heading.Large")));
	Text->SetTextStyle(nullptr);

	Text->SetTypography(NAME_None);
	TestFalse(TEXT("None: no text style"), Text->IsTypographyActive());
	TestEqual(TEXT("...and the widget's own default style is back"), Text->GetCurrentDefaultTextStyle().Font.Size, 77.f);
	Text->SetTypography(TEXT("Body.Medium"));
	TestEqual(TEXT("A token again replaces it again"), Text->GetCurrentDefaultTextStyle().Font.Size, ResolvedSize(*BuiltIn, TEXT("Body.Medium")));

	// The decorator: a style's transform reaches the text, and a mistake is reported once per widget.
	Text->SetThemeOverride(Theme.Get());
	const TSharedRef<ITextDecorator> Decorator = PrismRichTextTags::MakeStyleDecorator(*Text);
	const TSharedRef<SWidget> Owner = Text->TakeWidget();
	const TSharedRef<FSlateTextLayout> Layout = FSlateTextLayout::Create(&Owner.Get(), FTextBlockStyle::GetDefault());
	const auto CreateRun = [&Decorator, &Layout](const FString& Markup, const FString& Name, const FString& Content)
	{
		const int32 Begin = Markup.Find(Content);
		FTextRunParseResults Parsed(Name, FTextRange(0, Markup.Len()), FTextRange(Begin, Begin + Content.Len()));
		const TSharedRef<FString> Model = MakeShared<FString>();
		Decorator->Create(Layout, Parsed, Markup, Model, nullptr);
		return *Model;
	};
	TestEqual(TEXT("An upper-case style writes the run in upper case"), CreateRun(TEXT("<Test.Shout>hey</>"), TEXT("Test.Shout"), TEXT("hey")), FString(TEXT("HEY")));
	AddExpectedMessage(TEXT("Tag=No.Such Result=UnknownTag"), EAutomationExpectedMessageFlags::Contains, 1, false);
	TestEqual(TEXT("An unknown tag keeps its text"), CreateRun(TEXT("<No.Such>abc</>"), TEXT("No.Such"), TEXT("abc")), FString(TEXT("abc")));
	CreateRun(TEXT("<No.Such>abc</>"), TEXT("No.Such"), TEXT("abc"));
	return true;
}

namespace PrismRichTextTestsPrivate
{
	/** The first link widget under Widget, once its text has been laid out. */
	TSharedPtr<SPrismRichTextLink> FindLink(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == FName(TEXT("SPrismRichTextLink")))
		{
			return StaticCastSharedRef<SPrismRichTextLink>(Widget);
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (TSharedPtr<SPrismRichTextLink> Found = FindLink(Children->GetChildAt(Index)))
			{
				return Found;
			}
		}
		return nullptr;
	}

	FKeyEvent MakeKey(const FKey& Key)
	{
		return FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0);
	}

	FPointerEvent MakeClick(const FVector2D& Position)
	{
		return FPointerEvent(0, Position, Position, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRichTextLinksTest, "PrismUI.RichText.Links", PrismTests::Flags)
bool FPrismRichTextLinksTest::RunTest(const FString& Parameters)
{
	using namespace PrismRichTextTestsPrivate;

	// A link reached through the real layout: the text makes it when laid out.
	TStrongObjectPtr<UPrismRichText> Text(NewObject<UPrismRichText>(GetTransientPackage()));
	TStrongObjectPtr<UPrismRichTextTestListener> Listener(NewObject<UPrismRichTextTestListener>(GetTransientPackage()));
	Text->OnLinkClicked.AddDynamic(Listener.Get(), &UPrismRichTextTestListener::HandleLinkClicked);
	Text->SetText(FText::FromString(TEXT("Read the <a id=\"help\">Help</> page.")));
	const TSharedRef<SWidget> Root = Text->TakeWidget();
	Root->SlatePrepass(1.f);
	const TSharedPtr<SPrismRichTextLink> Link = FindLink(Root);
	if (!TestTrue(TEXT("<a> makes a link widget in the text"), Link.IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("It takes keyboard and gamepad focus"), Link->SupportsKeyboardFocus());

	// Keyboard Enter and the gamepad's accept (when it reaches the widget as a key) click it, on release.
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(100.f, 20.f), FSlateLayoutTransform());
	Link->OnKeyDown(Geometry, MakeKey(EKeys::Enter));
	TestTrue(TEXT("Pressed while the key is down"), EnumHasAnyFlags(Link->GetStates(), EPrismWidgetState::Pressed));
	Link->OnKeyUp(Geometry, MakeKey(EKeys::Enter));
	Link->OnKeyDown(Geometry, MakeKey(EKeys::Virtual_Gamepad_Accept.GetVirtualKey()));
	Link->OnKeyUp(Geometry, MakeKey(EKeys::Virtual_Gamepad_Accept.GetVirtualKey()));
	Link->OnKeyUp(Geometry, MakeKey(EKeys::Enter));

	// The mouse, and CommonUI's gamepad accept, which is a click at the focused widget's centre.
	Link->OnMouseButtonDown(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	Link->OnMouseButtonUp(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	Link->OnMouseButtonDown(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	Link->OnMouseButtonUp(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	// Pressed, then released elsewhere: not a click.
	Link->OnMouseButtonDown(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	Link->OnMouseButtonUp(Geometry, MakeClick(FVector2D(500.0, 500.0)));
	TestFalse(TEXT("Not pressed after release"), EnumHasAnyFlags(Link->GetStates(), EPrismWidgetState::Pressed));
	TestEqual(TEXT("Two keys and two clicks reach On Link Clicked; a lone key up and a drag away do not"), Listener->ClickedIds.Num(), 4);
	TestTrue(TEXT("...each with the link's id"), Listener->ClickedIds.ContainsByPredicate([](FName Id) { return Id != FName(TEXT("help")); }) == false);

	// The look follows the states.
	const UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();
	TestTrue(TEXT("At rest the text is Primary"), PrismTests::NearlyEqual(Link->GetShape()->GetTargetVisualState().ContentColor, Theme->GetColor(TEXT("Primary"))));
	Link->OnMouseEnter(Geometry, MakeClick(FVector2D(50.0, 10.0)));
	TestTrue(TEXT("Hovered: Primary.Hover"), PrismTests::NearlyEqual(Link->GetShape()->GetTargetVisualState().ContentColor, Theme->GetColor(TEXT("Primary.Hover"))));
	Link->OnMouseLeave(MakeClick(FVector2D(500.0, 500.0)));
	const int32 RestingStrokes = Link->GetShape()->GetTargetVisualState().Shape.Strokes.Num();
	Link->OnFocusReceived(Geometry, FFocusEvent(EFocusCause::Navigation, 0));
	TestTrue(TEXT("Focus from navigation shows the ring"), Link->GetShape()->GetTargetVisualState().Shape.Strokes.Num() > RestingStrokes);
	Link->OnFocusLost(FFocusEvent(EFocusCause::Navigation, 0));
	Link->OnFocusReceived(Geometry, FFocusEvent(EFocusCause::Mouse, 0));
	TestEqual(TEXT("Focus from the mouse does not"), Link->GetShape()->GetTargetVisualState().Shape.Strokes.Num(), RestingStrokes);

	// Mistakes in a link are reported, and it still works.
	TStrongObjectPtr<UPrismRichText> Broken(NewObject<UPrismRichText>(GetTransientPackage()));
	AddExpectedMessage(TEXT("Tag=a Result=MissingId"), EAutomationExpectedMessageFlags::Contains, 1, false);
	AddExpectedMessage(TEXT("Tag=a Attribute=href Result=UnknownAttribute"), EAutomationExpectedMessageFlags::Contains, 1, false);
	Broken->SetText(FText::FromString(TEXT("<a href=\"x\">No id</>")));
	const TSharedRef<SWidget> BrokenRoot = Broken->TakeWidget();
	BrokenRoot->SlatePrepass(1.f);
	TestTrue(TEXT("A link without an id is still a link"), FindLink(BrokenRoot).IsValid());
	return true;
}

namespace PrismRichTextTestsPrivate
{
	/** Every icon widget under Widget, in order, once its text has been laid out. */
	void FindIcons(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SPrismIcon>>& OutIcons)
	{
		if (Widget->GetType() == FName(TEXT("SPrismIcon")))
		{
			OutIcons.Add(StaticCastSharedRef<SPrismIcon>(Widget));
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			FindIcons(Children->GetChildAt(Index), OutIcons);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRichTextIconsTest, "PrismUI.RichText.Icons", PrismTests::Flags)
bool FPrismRichTextIconsTest::RunTest(const FString& Parameters)
{
	using namespace PrismRichTextTestsPrivate;
	using namespace PrismRichTextTags;

	// A 2:1 texture, a UI material, a surface material, an entry with no asset, one that is not an image and one not loaded.
	TStrongObjectPtr<UTexture2D> Texture(UTexture2D::CreateTransient(32, 16));
	TStrongObjectPtr<UMaterial> UIMaterial(NewObject<UMaterial>(GetTransientPackage()));
	UIMaterial->MaterialDomain = MD_UI;
	TStrongObjectPtr<UPrismTheme> Theme(MakeTestTheme());
	Theme->Icons.Add(TEXT("Coin"), TSoftObjectPtr<UObject>(Texture.Get()));
	Theme->Icons.Add(TEXT("Glow"), TSoftObjectPtr<UObject>(UIMaterial.Get()));
	Theme->Icons.Add(TEXT("Surface"), TSoftObjectPtr<UObject>(UMaterial::GetDefaultMaterial(MD_Surface)));
	Theme->Icons.Add(TEXT("Empty"), TSoftObjectPtr<UObject>());
	Theme->Icons.Add(TEXT("Theme"), TSoftObjectPtr<UObject>(Theme.Get()));
	Theme->Icons.Add(TEXT("Far"), TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/PrismNoSuchFolder/T_NotLoaded.T_NotLoaded"))));

	FSlateFontInfo Font = FTextBlockStyle::GetDefault().Font;
	Font.Size = UPrismTheme::PixelsToFontSize(20.f);
	const auto Icon = [&Theme, &Font](const TMap<FString, FString>& Attributes) { return ResolveIcon(*Theme, Font, Attributes); };

	FResolvedIcon Coin = Icon({ { TEXT("id"), TEXT("Coin") } });
	TestTrue(TEXT("An icon of the theme is drawn"), Coin.Resource == Texture.Get() && !Coin.bMissing);
	TestTrue(TEXT("...as tall as the text's size, as wide as the texture's aspect"), Coin.Size.Equals(FVector2f(40.f, 20.f), 0.01f));
	TestTrue(TEXT("...in its own colours"), Coin.Tint.Equals(FLinearColor::White));
	TestEqual(TEXT("...with no problem"), Coin.Problems.Num(), 0);
	TestTrue(TEXT("size takes pixels with a fraction"), Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("size"), TEXT("24.5") } }).Size.Equals(FVector2f(49.f, 24.5f), 0.01f));
	TestEqual(TEXT("...or a number token"), Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("size"), TEXT("Icon.Xl") } }).Size.Y, Theme->GetNumber(TEXT("Icon.Xl")));
	FResolvedIcon Tinted = Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("color"), TEXT("Error") } });
	TestTrue(TEXT("color tints it with a theme colour"), PrismTests::NearlyEqual(Tinted.Tint, Theme->GetColor(TEXT("Error"))));
	FResolvedIcon HexTinted = Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("color"), TEXT("#000") } });
	TestTrue(TEXT("...or a hex colour"), PrismTests::NearlyEqual(HexTinted.Tint, FLinearColor::Black) && HexTinted.Problems.IsEmpty());
	FResolvedIcon BadHex = Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("color"), TEXT("#00X") } });
	TestTrue(TEXT("A bad hex colour: one problem, the icon's own colours"), BadHex.Problems.Num() == 1 && BadHex.Tint.Equals(FLinearColor::White) && !BadHex.bMissing);
	FResolvedIcon Glow = Icon({ { TEXT("id"), TEXT("Glow") } });
	TestTrue(TEXT("A User Interface material is drawn, square"), Glow.Resource == UIMaterial.Get() && Glow.Size.Equals(FVector2f(20.f, 20.f), 0.01f));
	FResolvedIcon Far = Icon({ { TEXT("id"), TEXT("Far") } });
	TestTrue(TEXT("An icon not loaded yet keeps a square, empty space"), Far.Resource == nullptr && !Far.bMissing && Far.Size.Equals(FVector2f(20.f, 20.f), 0.01f));
	TestEqual(TEXT("...and is not a mistake"), Far.Problems.Num(), 0);

	// A material whose domain changes after the text was laid out (in the editor): the checkerboard, not nothing.
	{
		TStrongObjectPtr<UMaterial> Changing(NewObject<UMaterial>(GetTransientPackage()));
		Changing->MaterialDomain = MD_UI;
		const TSharedRef<SPrismIcon> Laid = SNew(SPrismIcon).Resource(Changing.Get()).Size(FVector2f(20.f, 20.f));
		TestFalse(TEXT("A User Interface material is drawn"), Laid->DrawsCheckerboard());
		Changing->MaterialDomain = MD_Surface;
		TestTrue(TEXT("...and the checkerboard once it is Surface"), Laid->DrawsCheckerboard());
		Changing->MaterialDomain = MD_UI;
		TestFalse(TEXT("...and the material again when it is back"), Laid->DrawsCheckerboard());
		const TSharedRef<SPrismIcon> TextureIcon = SNew(SPrismIcon).Resource(Texture.Get()).Size(FVector2f(20.f, 20.f));
		TestFalse(TEXT("A texture is never the checkerboard"), TextureIcon->DrawsCheckerboard());
	}

	// Mistakes: a 24x24 checkerboard where an icon cannot be drawn, and a problem for each.
	const FVector2f Missing(MissingIconSize, MissingIconSize);
	for (const TCHAR* Id : { TEXT("Nope"), TEXT("Empty"), TEXT("Theme"), TEXT("Surface") })
	{
		FResolvedIcon Bad = Icon({ { TEXT("id"), Id }, { TEXT("size"), TEXT("40") } });
		TestTrue(FString::Printf(TEXT("%s: a 24x24 checkerboard, whatever its size"), Id), Bad.bMissing && Bad.Resource == nullptr && Bad.Size.Equals(Missing));
		TestEqual(FString::Printf(TEXT("%s: one problem"), Id), Bad.Problems.Num(), 1);
	}
	TestTrue(TEXT("No id: a checkerboard"), Icon({}).bMissing);
	FResolvedIcon Sloppy = Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("size"), TEXT("Icon.Huge") }, { TEXT("color"), TEXT("Eror") }, { TEXT("alt"), TEXT("x") } });
	TestEqual(TEXT("Size token, colour and attribute: three problems"), Sloppy.Problems.Num(), 3);
	TestTrue(TEXT("...and the icon is still drawn at the default size"), !Sloppy.bMissing && Sloppy.Size.Equals(FVector2f(40.f, 20.f), 0.01f));
	TestEqual(TEXT("A size that is not positive is a problem"), Icon({ { TEXT("id"), TEXT("Coin") }, { TEXT("size"), TEXT("0") } }).Problems.Num(), 1);

	// Centred on the line: an icon as tall as the text sits like the text; a taller one reaches down half the difference.
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const int32 TextBaseline = FontMeasure->GetBaseline(Font);
	const float TextHeight = FontMeasure->GetMaxCharacterHeight(Font);
	TestEqual(TEXT("An icon as tall as the text has the text's baseline"), static_cast<int32>(GetIconBaseline(Font, TextHeight)), TextBaseline);
	TestEqual(TEXT("10 px taller: 5 px lower"), static_cast<int32>(GetIconBaseline(Font, TextHeight + 10.f)), TextBaseline - 5);

	// Through the real layout: the widgets the text makes. The theme is then made active, which would try to load Far.
	Theme->Icons.Remove(TEXT("Far"));
	TStrongObjectPtr<UPrismRichText> Text(NewObject<UPrismRichText>(GetTransientPackage()));
	Text->SetThemeOverride(Theme.Get());
	AddExpectedMessage(TEXT("Tag=icon Id=Nope Result=UnknownIcon"), EAutomationExpectedMessageFlags::Contains, 1, false);
	Text->SetText(FText::FromString(TEXT("Price: <icon id=\"Coin\"/> 250 <icon id=\"Nope\"/>")));
	const TSharedRef<SWidget> Root = Text->TakeWidget();
	Root->SlatePrepass(1.f);
	TArray<TSharedRef<SPrismIcon>> Icons;
	FindIcons(Root, Icons);
	if (!TestEqual(TEXT("Each <icon/> makes an icon widget in the text"), Icons.Num(), 2))
	{
		return false;
	}
	const float BodyPixels = Theme->Typography[TEXT("Body.Medium")].Size;
	TestTrue(TEXT("The theme's icon, at the untagged style's size"), Icons[0]->GetResource() == Texture.Get()
		&& Icons[0]->GetDesiredSize().Equals(FVector2D(BodyPixels * 2.f, BodyPixels), 0.01f));
	TestTrue(TEXT("An unknown one: the checkerboard, 24x24"), Icons[1]->IsMissing() && Icons[1]->GetDesiredSize().Equals(FVector2D(MissingIconSize, MissingIconSize)));
	return true;
}

#endif
