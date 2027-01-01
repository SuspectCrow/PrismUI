// Styles a theme names: Prism Button's Variant Name, and the Style Name of Prism Select, Section and Dialog.

#include "CommonInputSettings.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "ICommonInputModule.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismSection.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismNamedStyleTestsPrivate
{
	UWorld* FindAnyWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	struct FScopedDefaultTheme
	{
		explicit FScopedDefaultTheme(UPrismTheme* Theme)
			: Before(GetDefault<UPrismUISettings>()->DefaultTheme)
		{
			Set(Theme);
		}
		~FScopedDefaultTheme()
		{
			GetMutableDefault<UPrismUISettings>()->DefaultTheme = Before;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		void Set(UPrismTheme* Theme)
		{
			GetMutableDefault<UPrismUISettings>()->DefaultTheme = Theme;
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
		TSoftObjectPtr<UPrismTheme> Before;
	};

	UPrismTheme* MakeTheme(UPrismTheme* Parent)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Parent = Parent;
		return Theme;
	}

	/** A button style told apart by its corner radius. */
	UPrismButtonStyle* MakeButtonStyle(float Radius)
	{
		UPrismButtonStyle* Style = NewObject<UPrismButtonStyle>(GetTransientPackage());
		Style->Look.Normal.Shape.CornerRadius = FPrismCornerRadius(Radius);
		Style->MinHeight = FPrismScalar(70.f);
		Style->LabelTypography = TEXT("Heading.Small");
		return Style;
	}

	float GetRadius(const UPrismButton& Button)
	{
		return Button.GetBackground()->GetEffectiveLook().Normal.Shape.CornerRadius.Resolve(FPrismThemeRegistry::ResolveTheme(&Button)).X;
	}

	float GetMinHeight(const UPrismButton& Button)
	{
		return Button.GetBackground()->GetSizeConstraints().MinHeight;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNamedStyleButtonTest, "PrismUI.Theme.NamedStyleButton", PrismTests::Flags)
bool FPrismNamedStyleButtonTest::RunTest(const FString& Parameters)
{
	using namespace PrismNamedStyleTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}

	TStrongObjectPtr<UPrismTheme> Round(MakeTheme(UPrismTheme::GetBuiltInTheme()));
	TStrongObjectPtr<UPrismTheme> Square(MakeTheme(Round.Get()));
	TStrongObjectPtr<UPrismButtonStyle> RoundStyle(MakeButtonStyle(20.f));
	TStrongObjectPtr<UPrismButtonStyle> SquareStyle(MakeButtonStyle(1.f));
	TStrongObjectPtr<UPrismButtonStyle> OwnStyle(MakeButtonStyle(5.f));
	TStrongObjectPtr<UPrismDialogStyle> OtherKind(NewObject<UPrismDialogStyle>(GetTransientPackage()));
	RoundStyle->bSetSize = false;
	const FName Name(TEXT("Test.Play"));
	const FName Shared(TEXT("Test.Shared"));
	Round->Styles.Add(Name, RoundStyle.Get());
	Round->Styles.Add(Shared, RoundStyle.Get());
	Round->Styles.Add(TEXT("Test.Dialog"), OtherKind.Get());
	Round->Styles.Add(TEXT("Test.Empty"), nullptr);
	Square->Styles.Add(Name, SquareStyle.Get());
	FScopedDefaultTheme Scope(Round.Get());

	// The pickers: each kind of widget is offered only the styles it can use.
	const TArray<FName> ButtonOptions = UPrismThemeLibrary::GetButtonStyleOptions();
	TestTrue(TEXT("The button's picker starts with None and has the button styles only"), ButtonOptions.Num() > 0 && ButtonOptions[0].IsNone()
		&& ButtonOptions.Contains(Name) && !ButtonOptions.Contains(FName(TEXT("Test.Dialog"))) && !ButtonOptions.Contains(FName(TEXT("Test.Empty"))));
	TestTrue(TEXT("...and the dialog's has the dialog style"), UPrismThemeLibrary::GetDialogStyleOptions().Contains(FName(TEXT("Test.Dialog"))));

	TStrongObjectPtr<UPrismButton> Button(CreateWidget<UPrismButton>(World, UPrismButton::StaticClass()));
	// Held: a widget whose Slate side is gone no longer hears of theme changes.
	const TSharedRef<SWidget> ButtonSlate = Button->TakeWidget();
	Button->SetVariant(EPrismButtonVariant::Outline);
	const float VariantRadius = GetRadius(*Button);
	TestEqual(TEXT("Without a name: the Variant"), Button->GetBackground()->GetEffectiveLook().Normal.Shape.Strokes.Num(), 1);

	Button->SetVariantName(Name);
	TestEqual(TEXT("With a name: the theme's style"), GetRadius(*Button), 20.f);
	TestEqual(TEXT("A style with Set Size off leaves the height to the button"), GetMinHeight(*Button), 40.f);
	Button->SetControlSize(EPrismControlSize::Large);
	TestEqual(TEXT("...in every Size"), GetMinHeight(*Button), 48.f);
	TestEqual(TEXT("...with that Size's label"), Button->GetLabel()->GetTypography(), PrismBuiltInStyles::GetControlMetrics(EPrismControlSize::Large).Typography);
#if WITH_EDITOR
	const FProperty* SizeProperty = FindFProperty<FProperty>(UPrismButton::StaticClass(), TEXT("ControlSize"));
	TestTrue(TEXT("...and Details lets the Size be chosen"), SizeProperty && Button->CanEditChange(SizeProperty));
#endif

	// Another theme, the same name.
	Scope.Set(Square.Get());
	TestEqual(TEXT("Another theme gives the name another shape"), GetRadius(*Button), 1.f);
	TestEqual(TEXT("...and its size, with Set Size on"), GetMinHeight(*Button), 70.f);
	TestEqual(TEXT("......and label"), Button->GetLabel()->GetTypography(), FName(TEXT("Heading.Small")));
#if WITH_EDITOR
	TestFalse(TEXT("...so Details greys the Size out"), Button->CanEditChange(SizeProperty));
#endif
	Button->SetVariantName(Shared);
	TestEqual(TEXT("A name only the parent theme has comes from there"), GetRadius(*Button), 20.f);
	Button->SetVariantName(Name);

	// The order: own asset, name, Variant.
	Button->SetPrismStyle(OwnStyle.Get());
	TestEqual(TEXT("The button's own style wins over the name"), GetRadius(*Button), 5.f);
	Button->SetPrismStyle(nullptr);
	TestEqual(TEXT("...and the name is back without it"), GetRadius(*Button), 1.f);
	Button->SetVariantName(NAME_None);
	TestEqual(TEXT("...and the Variant without the name"), GetRadius(*Button), VariantRadius);

	// Mistakes: the Variant, and one warning for each, not one per theme change.
	const TTuple<FName, const TCHAR*> Mistakes[] =
	{
		{ FName(TEXT("Test.Nope")), TEXT("Result=UnknownStyle") },
		{ FName(TEXT("Test.Empty")), TEXT("Result=EmptyStyle") },
		{ FName(TEXT("Test.Dialog")), TEXT("Result=WrongKind") }
	};
	for (const auto& [Wrong, Result] : Mistakes)
	{
		AddExpectedMessage(FString::Printf(TEXT("Name=%s %s"), *Wrong.ToString(), Result), EAutomationExpectedMessageFlags::Contains, 1, false);
		Button->SetVariantName(Name);
		Button->SetVariantName(Wrong);
		FPrismThemeRegistry::BroadcastThemeChanged();
		TestEqual(FString::Printf(TEXT("%s: the Variant's look"), *Wrong.ToString()), GetRadius(*Button), VariantRadius);
	}

	// The style in use stays in memory while the button shows it.
	Button->SetVariantName(Name);
	const TWeakObjectPtr<UPrismButtonStyle> WeakStyle(SquareStyle.Get());
	SquareStyle.Reset();
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestTrue(TEXT("The button keeps the style it shows"), WeakStyle.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDefaultStylesTest, "PrismUI.Theme.DefaultStyles", PrismTests::Flags)
bool FPrismDefaultStylesTest::RunTest(const FString& Parameters)
{
	// The style assets that come with the plugin, as both default themes list them.
	const UPrismTheme* BuiltIn = UPrismTheme::GetBuiltInTheme();
	const UPrismTheme* Dark = LoadObject<UPrismTheme>(nullptr, TEXT("/PrismUI/Themes/UI_PrismThemeDark.UI_PrismThemeDark"));
	if (!TestNotNull(TEXT("The dark theme asset exists"), Dark))
	{
		return false;
	}
	TArray<FName> Names;
	BuiltIn->GetStyleTokens(Names);
	TestEqual(TEXT("The built-in theme names thirteen styles"), Names.Num(), 13);
	for (const FName Name : Names)
	{
		const UPrismStyleAsset* Asset = BuiltIn->FindStyle(Name)->LoadSynchronous();
		TestNotNull(FString::Printf(TEXT("%s has its asset"), *Name.ToString()), Asset);
		const TSoftObjectPtr<UPrismStyleAsset>* InDark = Dark->FindStyle(Name);
		TestTrue(FString::Printf(TEXT("%s is the same one in the dark theme asset"), *Name.ToString()), InDark && InDark->LoadSynchronous() == Asset);
	}

	// A button that goes from a Variant to the name of the same look does not change.
	const UEnum* Variants = StaticEnum<EPrismButtonVariant>();
	for (int32 Index = 0; Index < Variants->NumEnums() - 1; ++Index)
	{
		const FString Name = TEXT("Button.") + Variants->GetNameStringByIndex(Index);
		const TSoftObjectPtr<UPrismStyleAsset>* Entry = BuiltIn->FindStyle(FName(Name));
		const UPrismButtonStyle* Style = Entry ? Cast<UPrismButtonStyle>(Entry->LoadSynchronous()) : nullptr;
		if (TestNotNull(FString::Printf(TEXT("%s is a button style"), *Name), Style))
		{
			const FPrismInteractiveLook& Look = PrismBuiltInStyles::GetButtonLook(static_cast<EPrismButtonVariant>(Variants->GetValueByIndex(Index)));
			TestTrue(FString::Printf(TEXT("%s looks as the Variant does"), *Name), FPrismInteractiveLook::StaticStruct()->CompareScriptStruct(&Style->Look, &Look, PPF_None));
			TestFalse(FString::Printf(TEXT("%s leaves the size to the button"), *Name), Style->bSetSize);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNamedStyleWidgetsTest, "PrismUI.Theme.NamedStyleWidgets", PrismTests::Flags)
bool FPrismNamedStyleWidgetsTest::RunTest(const FString& Parameters)
{
	using namespace PrismNamedStyleTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}

	TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(UPrismTheme::GetBuiltInTheme()));
	TStrongObjectPtr<UPrismSelectStyle> SelectStyle(NewObject<UPrismSelectStyle>(GetTransientPackage()));
	TStrongObjectPtr<UPrismSelectStyle> OwnSelectStyle(NewObject<UPrismSelectStyle>(GetTransientPackage()));
	TStrongObjectPtr<UPrismSectionStyle> SectionStyle(NewObject<UPrismSectionStyle>(GetTransientPackage()));
	TStrongObjectPtr<UPrismDialogStyle> DialogStyle(NewObject<UPrismDialogStyle>(GetTransientPackage()));
	TStrongObjectPtr<UPrismButtonStyle> ButtonStyle(MakeButtonStyle(3.f));
	SelectStyle->Look.HeaderTypography = TEXT("Label.Small");
	OwnSelectStyle->Look.HeaderTypography = TEXT("Label.Large");
	SectionStyle->Look.TitleTypography = TEXT("Heading.Large");
	DialogStyle->Look.PanelMaxWidth = 333.f;
	Theme->Styles.Add(TEXT("Test.Select"), SelectStyle.Get());
	Theme->Styles.Add(TEXT("Test.Section"), SectionStyle.Get());
	Theme->Styles.Add(TEXT("Test.Dialog"), DialogStyle.Get());
	Theme->Styles.Add(TEXT("Test.Button"), ButtonStyle.Get());
	const FScopedDefaultTheme Scope(Theme.Get());

	TestTrue(TEXT("The select's picker has its style only"), UPrismThemeLibrary::GetSelectStyleOptions().Contains(FName(TEXT("Test.Select")))
		&& !UPrismThemeLibrary::GetSelectStyleOptions().Contains(FName(TEXT("Test.Section"))));
	TestTrue(TEXT("...and the section's its own"), UPrismThemeLibrary::GetSectionStyleOptions().Contains(FName(TEXT("Test.Section"))));

	TStrongObjectPtr<UPrismSelect> Select(CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass()));
	const TSharedRef<SWidget> SelectSlate = Select->TakeWidget();
	const FName OwnLook = Select->GetEffectiveLook().HeaderTypography;
	Select->SetStyleName(TEXT("Test.Select"));
	TestEqual(TEXT("Select: the theme's style"), Select->GetEffectiveLook().HeaderTypography, FName(TEXT("Label.Small")));
	Select->SetStyle(OwnSelectStyle.Get());
	TestEqual(TEXT("...after its own"), Select->GetEffectiveLook().HeaderTypography, FName(TEXT("Label.Large")));
	Select->SetStyle(nullptr);
	Select->SetStyleName(NAME_None);
	TestEqual(TEXT("...before its Look"), Select->GetEffectiveLook().HeaderTypography, OwnLook);

	TStrongObjectPtr<UPrismSection> Section(CreateWidget<UPrismSection>(World, UPrismSection::StaticClass()));
	const TSharedRef<SWidget> SectionSlate = Section->TakeWidget();
	Section->SetStyleName(TEXT("Test.Section"));
	TestEqual(TEXT("Section: the theme's style"), Section->GetEffectiveLook().TitleTypography, FName(TEXT("Heading.Large")));

	// A dialog asks CommonUI for its Back action, which a test without a player has to load first.
	ICommonInputModule::GetSettings().LoadData();
	TStrongObjectPtr<UPrismDialog> Dialog(CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass()));
	FPrismDialogButton Plain;
	Plain.Id = TEXT("Plain");
	FPrismDialogButton Named;
	Named.Id = TEXT("Named");
	Named.VariantName = TEXT("Test.Button");
	Dialog->SetContent(FText::GetEmpty(), FText::GetEmpty(), { Plain, Named });
	Dialog->SetStyleName(TEXT("Test.Dialog"));
	const TSharedRef<SWidget> DialogSlate = Dialog->TakeWidget();
	TestEqual(TEXT("Dialog: the theme's style"), Dialog->GetEffectiveLook().PanelMaxWidth, 333.f);
	if (TestTrue(TEXT("...with its buttons"), Dialog->GetButton(TEXT("Plain")) && Dialog->GetButton(TEXT("Named"))))
	{
		TestEqual(TEXT("...of which one has a style of the theme"), GetRadius(*Dialog->GetButton(TEXT("Named"))), 3.f);
		TestNotEqual(TEXT("...and the other its Variant"), GetRadius(*Dialog->GetButton(TEXT("Plain"))), 3.f);
	}
	return true;
}

#endif
