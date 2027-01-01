// The names the Token Editor's form offers, and a token made over the one of a parent theme.

#include "Core/PrismTheme.h"
#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"
#include "Themes/PrismThemeTokens.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/PrismTokenSuggestions.h"
#include "Themes/SPrismCreateToken.h"
#include "Themes/SPrismNamePicker.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTokenSuggestionTestsPrivate
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Colors = 0;
	constexpr int32 Numbers = 1;

	const FPrismTokenTable& Table(int32 Index) { return PrismThemeTokens::GetTables()[Index]; }
	int32 GetStyles()
	{
		return PrismThemeTokens::GetTables().IndexOfByPredicate([](const FPrismTokenTable& Each) { return Each.AssetClass == UPrismStyleAsset::StaticClass(); });
	}

	/** A theme, one on top of it, and one in another column that has nothing to do with them. */
	struct FThemes
	{
		TStrongObjectPtr<UPrismTheme> Main{ Make(TEXT("Main")) };
		TStrongObjectPtr<UPrismTheme> Child{ Make(TEXT("Child")) };
		TStrongObjectPtr<UPrismTheme> Column{ Make(TEXT("Column")) };
		TStrongObjectPtr<UPrismToggleStyle> Toggle{ NewObject<UPrismToggleStyle>(CreatePackage(TEXT("/Temp/PrismSuggestions/Toggle")), TEXT("Toggle"), RF_Public) };
		TStrongObjectPtr<UPrismButtonStyle> Button{ NewObject<UPrismButtonStyle>(CreatePackage(TEXT("/Temp/PrismSuggestions/Button")), TEXT("Button"), RF_Public) };

		FThemes()
		{
			Child->Parent = Main.Get();
			Main->Colors.Add(TEXT("Test.Base"), FLinearColor::Blue);
			Main->ColorAliases.Add(TEXT("Test.Alias"), TEXT("Test.Base"));
			Child->Colors.Add(TEXT("Test.Own"), FLinearColor::Green);
			Column->Colors.Add(TEXT("Test.Column"), FLinearColor::Red);
			Main->Numbers.Add(TEXT("Test.Number"), 12.f);
			Main->Styles.Add(TEXT("Switch.Default"), Toggle.Get());
		}

		~FThemes()
		{
			for (const UObject* Object : TArray<UObject*>{ Main.Get(), Child.Get(), Column.Get(), Toggle.Get(), Button.Get() })
			{
				Object->GetPackage()->SetDirtyFlag(false);
			}
		}

		static UPrismTheme* Make(const TCHAR* Name)
		{
			UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismSuggestions/%s%s"), Name, *FGuid::NewGuid().ToString()));
			UPrismTheme* Theme = NewObject<UPrismTheme>(Package, Name, RF_Public | RF_Transactional);
			Theme->DisplayName = FText::FromString(Name);
			return Theme;
		}

		/** The form as the Token Editor opens it. */
		TSharedRef<SPrismCreateToken> MakeForm(int32 InTable, FPrismNewToken& Made) const
		{
			return SNew(SPrismCreateToken)
				.Table(InTable)
				.Targets({ Main.Get(), Child.Get() })
				.Target(Child.Get())
				.Themes({ Child.Get(), Main.Get(), Column.Get() })
				.OnCreate_Lambda([&Made](const FPrismNewToken& New) { Made = New; });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSuggestedNamesTest, "PrismUI.TokenEditor.SuggestedNames", PrismTokenSuggestionTestsPrivate::Flags)
bool FPrismSuggestedNamesTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenSuggestionTestsPrivate;
	const FThemes Themes;
	const int32 Styles = GetStyles();
	FPrismNewToken Made;
	const TSharedRef<SPrismCreateToken> Form = Themes.MakeForm(Colors, Made);

	// Names are compared as names: a list of them has no doubles.
	const auto Has = [&Form](const TCHAR* Name) { return Form->GetSuggestions().Contains(FName(Name)); };
	TestTrue(TEXT("Colours of the parent, its aliases, another column and the built-in theme"), Has(TEXT("Test.Base")) && Has(TEXT("Test.Alias")) && Has(TEXT("Test.Column")) && Has(TEXT("Primary")));
	TestFalse(TEXT("Not the theme's own"), Has(TEXT("Test.Own")));
	TestFalse(TEXT("Not a number or a style"), Has(TEXT("Test.Number")) || Has(TEXT("Switch.Default")));
	Form->SetKind(Colors, /*bInAlias*/ true);
	TestTrue(TEXT("The same names for an alias"), Has(TEXT("Test.Base")) && !Has(TEXT("Test.Own")));
	Form->SetKind(Numbers, /*bInAlias*/ true);
	TestTrue(TEXT("Numbers for a number's alias"), Has(TEXT("Test.Number")) && !Has(TEXT("Test.Base")));
	Form->SetKind(Styles, /*bInAlias*/ false);
	for (const FPrismDefaultStyle& Default : PrismDefaultStyles::GetAll())
	{
		TestTrue(Default.Name.ToString() + TEXT(" is offered"), Has(*Default.Name.ToString()));
	}
	TestFalse(TEXT("No colour among the styles"), Has(TEXT("Test.Base")));

	// Another theme to add to.
	Form->SetTarget(Themes.Main.Get());
	TestFalse(TEXT("The main theme has its own"), Has(TEXT("Switch.Default")));
	Form->SetKind(Colors, false);
	TestFalse(TEXT("...colours too"), Has(TEXT("Test.Base")));

	// What the lines say.
	const auto GetStatus = [&Themes](int32 Of, const TCHAR* Name) { return PrismTokenSuggestions::GetStatus(Table(Of), *Themes.Child, FName(Name)).ToString(); };
	TestEqual(TEXT("A parent's"), GetStatus(Colors, TEXT("Test.Alias")), FString(TEXT("Inherited from Main")));
	TestEqual(TEXT("Another column's"), GetStatus(Colors, TEXT("Test.Column")), FString(TEXT("Not set")));
	TestEqual(TEXT("A style of the parent"), GetStatus(Styles, TEXT("Switch.Default")), FString(TEXT("Inherited from Main")));
	TestEqual(TEXT("A widget's default"), GetStatus(Styles, TEXT("CheckBox.Default")), FString(TEXT("Not set: built-in look")));

	// The list itself: groups, values, search and keys.
	FName Chosen;
	const TSharedRef<SPrismNamePicker> Picker = SNew(SPrismNamePicker, Table(Colors), *Themes.Child)
		.Tokens(TArray<FName>{ TEXT("Alone"), TEXT("Test.Alias"), TEXT("Test.Base"), TEXT("Test.Column") })
		.GetNote_Lambda([&Themes](FName Token) { return PrismTokenSuggestions::GetStatus(Table(Colors), *Themes.Child, Token); })
		.OnChosen_Lambda([&Chosen](FName Name) { Chosen = Name; });
	const auto Describe = [&Picker]()
	{
		return FString::JoinBy(Picker->GetItems(), TEXT(" "), [](const FPrismPickerItemPtr& Item) { return Item->IsHeading() ? TEXT("[") + Item->Heading.ToString() + TEXT("]") : Item->Token.ToString(); });
	};
	TestEqual(TEXT("In groups"), Describe(), FString(TEXT("[General] Alone [Test] Test.Alias Test.Base Test.Column")));
	const FPrismPickerItem& Alias = *Picker->GetItems()[3];
	TestTrue(TEXT("A line has the value and where it is from"), Alias.Preview.Color == FLinearColor::Blue && Alias.Note.ToString() == TEXT("Inherited from Main"));
	Picker->Refresh(TEXT("test"));
	TestEqual(TEXT("A search leaves what matches"), Describe(), FString(TEXT("[Test] Test.Alias Test.Base Test.Column")));
	Picker->ChooseCurrent();
	TestEqual(TEXT("Enter takes the first"), Chosen, FName(TEXT("Test.Alias")));
	Picker->MoveChoice(1);
	Picker->ChooseCurrent();
	TestEqual(TEXT("...or the one the arrow keys are on"), Chosen, FName(TEXT("Test.Base")));
	Picker->MoveChoice(-1);
	Picker->MoveChoice(-1);
	Picker->ChooseCurrent();
	TestEqual(TEXT("...which stop at the first"), Chosen, FName(TEXT("Test.Alias")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismOverrideTokenTest, "PrismUI.TokenEditor.OverrideInherited", PrismTokenSuggestionTestsPrivate::Flags)
bool FPrismOverrideTokenTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenSuggestionTestsPrivate;
	const FThemes Themes;
	const TSharedRef<FPrismTokenEditorModel> Model = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
	FPrismNewToken Made;
	const TSharedRef<SPrismCreateToken> Form = Themes.MakeForm(Colors, Made);

	Form->SetName(TEXT("Test.Own"));
	TestFalse(TEXT("A name the theme has is taken"), Form->GetProblem().IsEmpty());
	Form->SetName(TEXT("Test.Column"));
	TestTrue(TEXT("One of another column is free, and new here"), Form->GetProblem().IsEmpty() && Form->GetNote().IsEmpty());
	Form->SetName(TEXT("Test.Alias"));
	TestTrue(TEXT("One of the parent is free"), Form->GetProblem().IsEmpty());
	TestTrue(TEXT("...and the form says what it makes"), Form->GetNote().ToString().Contains(TEXT("Main")) && Form->GetNote().ToString().Contains(TEXT("own value")));

	Form->Create();
	Model->CreateToken(Made);
	const FLinearColor* Written = Themes.Child->Colors.Find(TEXT("Test.Alias"));
	TestTrue(TEXT("The theme has its own value, which starts as the inherited one"), Written && *Written == FLinearColor::Blue);
	TestTrue(TEXT("The parent keeps its alias"), Themes.Main->ColorAliases.Contains(TEXT("Test.Alias")) && !Themes.Main->Colors.Contains(TEXT("Test.Alias")));
	TestFalse(TEXT("It is offered no more"), Form->GetSuggestions().Contains(FName(TEXT("Test.Alias"))));
	GEditor->UndoTransaction();
	TestFalse(TEXT("One undo takes it back"), Themes.Child->Colors.Contains(TEXT("Test.Alias")));
	TestTrue(TEXT("...and nothing before it"), Themes.Child->Colors.Contains(TEXT("Test.Own")));

	Form->SetKind(Numbers, false);
	Form->SetName(TEXT("Test.Number"));
	Form->Create();
	Model->CreateToken(Made);
	TestEqual(TEXT("A number does not start at zero"), Themes.Child->Numbers.FindRef(TEXT("Test.Number")), 12.f);
	GEditor->UndoTransaction();

	// An alias over the parent's value must not lead back to itself.
	const int32 Before = Themes.Child->Colors.Num();
	FPrismNewToken Loop;
	Loop.Table = Colors;
	Loop.Theme = Themes.Child.Get();
	Loop.Name = TEXT("Test.Base");
	Loop.AliasOf = TEXT("Test.Alias");
	TestTrue(TEXT("The parent's alias leads to the name"), PrismThemeTokens::LeadsTo(Table(Colors), *Themes.Child, Loop.AliasOf, Loop.Name));
	Model->CreateToken(Loop);
	TestTrue(TEXT("Such an alias writes nothing"), Themes.Child->Colors.Num() == Before && Themes.Child->ColorAliases.IsEmpty());

	// Styles: the asset of the parent first, and only assets the widget can use.
	const int32 Styles = GetStyles();
	Form->SetKind(Styles, false);
	Form->SetName(TEXT("Test.Any"));
	TestTrue(TEXT("Another name takes any style"), Form->GetAssetClass() == UPrismStyleAsset::StaticClass());
	Form->SetName(TEXT("Button.Ghost"));
	TestTrue(TEXT("A button's takes button styles"), Form->GetAssetClass() == UPrismButtonStyle::StaticClass());
	Form->SetName(TEXT("Switch.Default"));
	TestTrue(TEXT("A switch's takes toggle styles"), Form->GetAssetClass() == UPrismToggleStyle::StaticClass());
	Form->Create();
	Model->CreateToken(Made);
	const TSoftObjectPtr<UPrismStyleAsset>* Style = Themes.Child->Styles.Find(TEXT("Switch.Default"));
	TestTrue(TEXT("It starts with the parent's asset"), Style && Style->Get() == Themes.Toggle.Get());
	GEditor->UndoTransaction();

	// The + of a token field: a name any of its themes has would take the field's value along.
	const TSharedRef<SPrismCreateToken> Fixed = SNew(SPrismCreateToken)
		.Table(Colors)
		.bFixedTable(true)
		.Targets({ Themes.Main.Get(), Themes.Child.Get() })
		.Target(Themes.Child.Get());
	Fixed->SetName(TEXT("Test.Base"));
	TestFalse(TEXT("A parent's name is taken there"), Fixed->GetProblem().IsEmpty());
	TestTrue(TEXT("...without a note or a list"), Fixed->GetNote().IsEmpty() && Fixed->GetSuggestions().IsEmpty());
	Fixed->SetTarget(Themes.Main.Get());
	Fixed->SetName(TEXT("Test.Own"));
	TestFalse(TEXT("The child's is too when it goes to the parent"), Fixed->GetProblem().IsEmpty());
	Fixed->SetName(TEXT("Test.New"));
	TestTrue(TEXT("A new one is free"), Fixed->GetProblem().IsEmpty());
	return true;
}

#endif
