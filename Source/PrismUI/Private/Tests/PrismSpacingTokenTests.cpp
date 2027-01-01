// Tokens for single corners and for each side of the plain paddings, and saved assets from before they were there.

#include "Components/HorizontalBox.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSpacingTokenTestsPrivate
{
	const FName Small(TEXT("Test.Small"));
	const FName Large(TEXT("Test.Large"));

	UPrismTheme* MakeTheme(float Scale)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Numbers.Add(Small, 4.f * Scale);
		Theme->Numbers.Add(Large, 16.f * Scale);
		return Theme;
	}

	FVector2D GetSize(UWidget& Widget)
	{
		const TSharedRef<SWidget> Slate = Widget.TakeWidget();
		Slate->SlatePrepass(1.f);
		return FVector2D(Slate->GetDesiredSize());
	}

	template <typename ValueType>
	ValueType& Get(UObject& Object, const TCHAR* Property)
	{
		return *FindFProperty<FProperty>(Object.GetClass(), Property)->ContainerPtrToValuePtr<ValueType>(&Object);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCornerTokensTest, "PrismUI.Theme.CornerTokens", PrismTests::Flags)
bool FPrismCornerTokensTest::RunTest(const FString& Parameters)
{
	using namespace PrismSpacingTokenTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	FPrismCornerRadius Radius;
	Radius.Radii = FVector4(1.0, 2.0, 3.0, 5.0);
	TestTrue(TEXT("Without tokens the values count"), Radius.Resolve(Theme.Get()) == FVector4f(1.f, 2.f, 3.f, 5.f));
	Radius.CornerTokens.TopRight = Small;
	Radius.CornerTokens.BottomLeft = Large;
	TestTrue(TEXT("A corner's token replaces its value only"), Radius.Resolve(Theme.Get()) == FVector4f(1.f, 4.f, 3.f, 16.f));
	TestTrue(TEXT("Without a theme the values count"), Radius.Resolve(nullptr) == FVector4f(1.f, 2.f, 3.f, 5.f));
	Radius.Token = Large;
	TestTrue(TEXT("It comes before the token for all four"), Radius.Resolve(Theme.Get()) == FVector4f(16.f, 4.f, 16.f, 16.f));
	Radius.CornerTokens.TopRight = TEXT("No.Such.Token");
	TestTrue(TEXT("A missing one leaves the corner to that"), Radius.Resolve(Theme.Get()) == FVector4f(16.f, 16.f, 16.f, 16.f));

	FPrismCornerTokens Tokens;
	Tokens.TopLeft = Small;
	Tokens.BottomLeft = Large;
	const FPrismCornerTokens Turned = Tokens.GetTurned();
	TestTrue(TEXT("A quarter turn clockwise takes the top left to the top right and the bottom left to the top left"),
		Turned.TopRight == Small && Turned.TopLeft == Large && Turned.BottomRight.IsNone() && Turned.BottomLeft.IsNone());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismContentPaddingTokensTest, "PrismUI.Theme.ContentPaddingTokens", PrismTests::Flags)
bool FPrismContentPaddingTokensTest::RunTest(const FString& Parameters)
{
	using namespace PrismSpacingTokenTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	const TStrongObjectPtr<UPrismTheme> Double(MakeTheme(2.f));
	FPrismSideTokens Tokens;
	Tokens.Left = Large;
	Tokens.Bottom = Small;

	const TStrongObjectPtr<UPrismShape> Shape(NewObject<UPrismShape>(GetTransientPackage()));
	Shape->SetThemeOverride(Theme.Get());
	USizeBox* Inside = NewObject<USizeBox>(Shape.Get());
	Inside->SetWidthOverride(100.f);
	Inside->SetHeightOverride(50.f);
	Shape->SetContent(Inside);
	Shape->SetContentPadding(FMargin(1.f));
	TestTrue(TEXT("Numbers alone"), GetSize(*Shape).Equals(FVector2D(102.0, 52.0)));
	Shape->SetContentPaddingTokens(Tokens);
	TestTrue(TEXT("The left and the bottom follow their tokens, the others keep their number"), GetSize(*Shape).Equals(FVector2D(117.0, 55.0)));
	Shape->SetThemeOverride(Double.Get());
	TestTrue(TEXT("Another theme moves them at once"), GetSize(*Shape).Equals(FVector2D(133.0, 59.0)));
	Shape->SetContentPadding(FMargin(3.f));
	TestTrue(TEXT("A padding set by hand counts on every side"), GetSize(*Shape).Equals(FVector2D(106.0, 56.0)));

	// The reveal has no theme of its own: it follows the one around it.
	const TStrongObjectPtr<UPrismShape> Around(NewObject<UPrismShape>(GetTransientPackage()));
	Around->SetThemeOverride(Theme.Get());
	UPrismReveal* Reveal = NewObject<UPrismReveal>(Around.Get());
	USizeBox* Content = NewObject<USizeBox>(Reveal);
	Content->SetHeightOverride(50.f);
	Reveal->SetContent(Content);
	Around->SetContent(Reveal);
	Reveal->SetContentPadding(FMargin(0.f, 6.f, 0.f, 0.f), Tokens);
	TestEqual(TEXT("A reveal's padding takes tokens"), GetSize(*Around).Y, 60.0);
	Around->SetThemeOverride(Double.Get());
	TestEqual(TEXT("...and follows the theme around it"), GetSize(*Around).Y, 64.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStylePaddingTokensTest, "PrismUI.Theme.StylePaddingTokens", PrismTests::Flags)
bool FPrismStylePaddingTokensTest::RunTest(const FString& Parameters)
{
	using namespace PrismSpacingTokenTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	const TStrongObjectPtr<UPrismTheme> Double(MakeTheme(2.f));
	const TStrongObjectPtr<UPrismButtonStyle> Style(NewObject<UPrismButtonStyle>(GetTransientPackage()));
	Style->bSetSize = true;
	Style->Padding = FMargin(10.f, 0.f);
	Style->PaddingTokens.Left = Large;

	const TStrongObjectPtr<UPrismShape> Around(NewObject<UPrismShape>(GetTransientPackage()));
	Around->SetThemeOverride(Theme.Get());
	UPrismButton* Button = NewObject<UPrismButton>(Around.Get());
	Around->SetContent(Button);
	Button->SetPrismStyle(Style.Get());
	const TSharedRef<SWidget> Keep = Around->TakeWidget();
	const UPrismText* Label = Button->GetLabel();
	const UOverlaySlot* Row = Label && Label->GetParent() ? Cast<UOverlaySlot>(Label->GetParent()->Slot) : nullptr;
	if (!TestNotNull(TEXT("The button's row"), Row))
	{
		return false;
	}
	TestTrue(TEXT("A style's padding takes a token for one side"), Row->GetPadding() == FMargin(16.f, 0.f, 10.f, 0.f));
	Around->SetThemeOverride(Double.Get());
	TestTrue(TEXT("...and follows the theme"), Row->GetPadding() == FMargin(32.f, 0.f, 10.f, 0.f));

	// Every padding of Prism's that a person can edit has tokens beside it, under the name the Details panel looks for.
	int32 Checked = 0;
	for (const UStruct* Type : TObjectRange<UStruct>())
	{
		if (Type->GetOutermost() != UPrismTheme::StaticClass()->GetOutermost())
		{
			continue;
		}
		for (TFieldIterator<FStructProperty> It(Type, EFieldIterationFlags::None); It; ++It)
		{
			// A slice is measured in the texture's own pixels, and these two have their tokens under another name.
			static const TSet<FName> Others = { GET_MEMBER_NAME_CHECKED(FPrismFill, Slice), GET_MEMBER_NAME_CHECKED(FPrismStroke, SideWidths), GET_MEMBER_NAME_CHECKED(FPrismPadding, Values) };
			if (It->Struct != TBaseStructure<FMargin>::Get() || !It->HasAnyPropertyFlags(CPF_Edit) || Others.Contains(It->GetFName()))
			{
				continue;
			}
			const FStructProperty* Tokens = FindFProperty<FStructProperty>(Type, FName(It->GetName() + TEXT("Tokens")));
			TestTrue(*FString::Printf(TEXT("%s.%s has tokens"), *Type->GetName(), *It->GetName()), Tokens && Tokens->Struct == FPrismSideTokens::StaticStruct());
			++Checked;
		}
	}
	TestEqual(TEXT("All of them were seen"), Checked, 24);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpacingFromBeforeTokensTest, "PrismUI.Theme.SpacingFromBeforeTokens", PrismTests::Flags)
bool FPrismSpacingFromBeforeTokensTest::RunTest(const FString& Parameters)
{
	using namespace PrismSpacingTokenTestsPrivate;
	const auto Save = [](UObject& Object)
	{
		TArray<uint8> Bytes;
		FMemoryWriter Writer(Bytes, /*bIsPersistent*/ true);
		// Names as text, so that they can be looked for.
		FObjectAndNameAsStringProxyArchive Archive(Writer, /*bInLoadIfFindFails*/ false);
		Object.SerializeScriptProperties(Archive);
		return Bytes;
	};
	const auto Has = [](const TArray<uint8>& Bytes, const char* Name)
	{
		const TConstArrayView<uint8> Wanted(reinterpret_cast<const uint8*>(Name), FCStringAnsi::Strlen(Name));
		for (int32 Start = 0; Start + Wanted.Num() <= Bytes.Num(); ++Start)
		{
			if (FMemory::Memcmp(Bytes.GetData() + Start, Wanted.GetData(), Wanted.Num()) == 0)
			{
				return true;
			}
		}
		return false;
	};

	const FMargin Padding(5.f, 6.f, 7.f, 8.f);
	const FVector4 Radii(1.0, 2.0, 3.0, 4.0);
	const TStrongObjectPtr<UPrismShape> Old(NewObject<UPrismShape>(GetTransientPackage()));
	FPrismShapeAppearance Look;
	Look.CornerRadius.Radii = Radii;
	Old->SetAppearance(Look);
	Old->SetContentPadding(Padding);
	const TArray<uint8> Bytes = Save(*Old);
	TestTrue(TEXT("The numbers are saved"), Has(Bytes, "ContentPadding") && Has(Bytes, "Radii"));
	TestFalse(TEXT("Tokens nobody set are not: the asset is what it was before there were any"), Has(Bytes, "ContentPaddingTokens") || Has(Bytes, "CornerTokens"));

	const TStrongObjectPtr<UPrismShape> Loaded(NewObject<UPrismShape>(GetTransientPackage()));
	const auto Load = [&Loaded](const TArray<uint8>& From)
	{
		FMemoryReader Reader(From, /*bIsPersistent*/ true);
		FObjectAndNameAsStringProxyArchive Archive(Reader, /*bInLoadIfFindFails*/ false);
		Loaded->SerializeScriptProperties(Archive);
	};
	Load(Bytes);
	const FPrismCornerRadius& Corners = Get<FPrismShapeAppearance>(*Loaded, TEXT("Appearance")).CornerRadius;
	TestTrue(TEXT("Loaded: the same padding, no token"), Get<FMargin>(*Loaded, TEXT("ContentPadding")) == Padding && Get<FPrismSideTokens>(*Loaded, TEXT("ContentPaddingTokens")) == FPrismSideTokens());
	TestTrue(TEXT("...the same corners, no token"), Corners.Radii == Radii && Corners.CornerTokens.IsEmpty() && Corners.Resolve(UPrismTheme::GetBuiltInTheme()) == FVector4f(Radii));

	// And with them, both come back.
	FPrismSideTokens Tokens;
	Tokens.Top = Small;
	Look.CornerRadius.CornerTokens.BottomRight = Large;
	Old->SetAppearance(Look);
	Old->SetContentPaddingTokens(Tokens);
	Load(Save(*Old));
	TestTrue(TEXT("Saved tokens are loaded beside the numbers"), Get<FMargin>(*Loaded, TEXT("ContentPadding")) == Padding
		&& Get<FPrismSideTokens>(*Loaded, TEXT("ContentPaddingTokens")).Top == Small && Corners.CornerTokens.BottomRight == Large && Corners.Radii == Radii);
	return true;
}

#endif
