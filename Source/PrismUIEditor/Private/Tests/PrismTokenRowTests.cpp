// The token rows of the Details panel: which properties get one, what they show and what they write.

#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Editor/TransBuffer.h"
#include "Framework/Application/SlateApplication.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Tokens/PrismDragEdit.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"
#include "Tokens/PrismTokenParts.h"
#include "Tokens/SPrismTokenPicker.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/SWindow.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTokenRowTestsPrivate
{
	const FName ColorToken(TEXT("Test.Colour"));
	const FName AliasToken(TEXT("Test.Alias"));
	const FName SizeToken(TEXT("Test.Size"));
	const FLinearColor ThemeColor(0.25f, 0.5f, 0.75f, 1.f);
	constexpr float ThemeSize = 42.f;

	UPrismTheme* MakeTheme()
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Colors.Add(ColorToken, ThemeColor);
		Theme->ColorAliases.Add(AliasToken, ColorToken);
		Theme->Numbers.Add(SizeToken, ThemeSize);
		return Theme;
	}

	/** An icon takes its theme from the widget around it. */
	UPrismIcon* MakeIcon(UPrismTheme* Theme)
	{
		UPrismShape* Around = NewObject<UPrismShape>(GetTransientPackage());
		Around->SetThemeOverride(Theme);
		UPrismIcon* Icon = NewObject<UPrismIcon>(GetTransientPackage(), NAME_None, RF_Transactional);
		Around->AddChild(Icon);
		return Icon;
	}

	TSharedPtr<IPropertyHandle> FindHandle(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, FName Name)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->GetProperty() && Handle->GetProperty()->GetFName() == Name)
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (const TSharedPtr<IPropertyHandle> Found = FindHandle(Children, Name))
			{
				return Found;
			}
		}
		return nullptr;
	}

	template <typename ValueType>
	ValueType Read(const UObject& Object, const TCHAR* Property)
	{
		const FProperty* Found = FindFProperty<FProperty>(Object.GetClass(), Property);
		return Found ? *Found->ContainerPtrToValuePtr<ValueType>(&Object) : ValueType();
	}

	TSharedPtr<FPrismTokenField> MakeField(const TSharedPtr<IPropertyHandle>& Struct)
	{
		const TSharedPtr<IPropertyHandle> Token = Struct.IsValid() ? Struct->GetChildHandle(TEXT("Token")) : nullptr;
		const FPrismTokenKind* Kind = Token.IsValid() ? PrismTokens::FindKind(*Token->GetProperty()) : nullptr;
		return Kind ? MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Struct->GetChildHandle(TEXT("Value"))) : TSharedPtr<FPrismTokenField>();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenKindTest, "PrismUI.TokenRow.Kinds",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTokenKindTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenRowTestsPrivate;

	// A token list added to the library without a kind would keep the engine's dropdown.
	for (TFieldIterator<UFunction> It(UPrismThemeLibrary::StaticClass()); It; ++It)
	{
		const FString Name = It->GetName();
		if (Name.EndsWith(TEXT("Options")))
		{
			FNameProperty Property(UPrismIcon::StaticClass(), TEXT("Test"));
			Property.SetMetaData(TEXT("GetOptions"), *(TEXT("PrismUI.PrismThemeLibrary.") + Name));
			TestNotNull(*FString::Printf(TEXT("%s has a kind"), *Name), PrismTokens::FindKind(Property));
		}
	}
	const FProperty* IconName = FindFProperty<FProperty>(UPrismIcon::StaticClass(), TEXT("Icon"));
	const FProperty* PlainName = FindFProperty<FProperty>(FPrismTypography::StaticStruct(), TEXT("Typeface"));
	if (!TestTrue(TEXT("The properties exist"), IconName && PlainName))
	{
		return false;
	}
	TestNotNull(TEXT("An icon name is a token"), PrismTokens::FindKind(*IconName));
	TestNull(TEXT("A plain name is not"), PrismTokens::FindKind(*PlainName));

	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme());
	const FPrismTokenKind* Color = PrismTokens::FindKind(*FindFProperty<FProperty>(FPrismColor::StaticStruct(), TEXT("Token")));
	const FPrismTokenKind* Number = PrismTokens::FindKind(*FindFProperty<FProperty>(FPrismScalar::StaticStruct(), TEXT("Token")));
	if (!TestTrue(TEXT("Colours and numbers have kinds"), Color && Number))
	{
		return false;
	}
	const FPrismTokenPreview Plain = PrismTokens::Describe(*Color, *Theme, ColorToken);
	TestTrue(TEXT("A colour is found with its value"), Plain.bFound && Plain.Color.IsSet() && Plain.Color->Equals(ThemeColor));
	TestTrue(TEXT("...and is no alias"), Plain.AliasOf.IsNone());
	const FPrismTokenPreview Alias = PrismTokens::Describe(*Color, *Theme, AliasToken);
	TestTrue(TEXT("An alias has the value and says where it is from"), Alias.bFound && Alias.Color.IsSet() && Alias.Color->Equals(ThemeColor) && Alias.AliasOf == ColorToken);
	TestEqual(TEXT("A number reads as a person writes it"), PrismTokens::Describe(*Number, *Theme, SizeToken).Text.ToString(), FString(TEXT("42")));
	TestFalse(TEXT("A token the theme lacks is not found"), PrismTokens::Describe(*Color, *Theme, TEXT("Test.Gone")).bFound);
	TestFalse(TEXT("No token is not found"), PrismTokens::Describe(*Color, *Theme, NAME_None).bFound);

	// Every kind can describe every token it lists, in the project's theme: no list leads to a crash or an empty text.
	for (TFieldIterator<UFunction> It(UPrismThemeLibrary::StaticClass()); It; ++It)
	{
		FNameProperty Property(UPrismIcon::StaticClass(), TEXT("Test"));
		Property.SetMetaData(TEXT("GetOptions"), *(TEXT("PrismUI.PrismThemeLibrary.") + It->GetName()));
		const FPrismTokenKind* Kind = PrismTokens::FindKind(Property);
		for (const FName Token : Kind ? Kind->GetTokens() : TArray<FName>())
		{
			const FPrismTokenPreview Preview = PrismTokens::Describe(*Kind, PrismTokens::FindThemeFor(nullptr), Token);
			if (Preview.bFound && Preview.Text.IsEmpty())
			{
				AddError(FString::Printf(TEXT("%s %s has no text"), Kind->Options, *Token.ToString()));
			}
		}
	}

	TestEqual(TEXT("An opaque colour's hex has six digits"), PrismTokens::ToHex(FLinearColor::Red), FString(TEXT("FF0000")));
	TestEqual(TEXT("A see-through one has eight"), PrismTokens::ToHex(FLinearColor(1.f, 0.f, 0.f, 0.f)), FString(TEXT("FF000000")));
	TestTrue(TEXT("Hex with and without a #"), PrismTokens::FromHex(TEXT("#ff0000")).IsSet() && PrismTokens::FromHex(TEXT(" FF0000 ")).IsSet());
	TestFalse(TEXT("Not hex"), PrismTokens::FromHex(TEXT("GG0000")).IsSet());
	TestFalse(TEXT("Hex of the wrong length"), PrismTokens::FromHex(TEXT("FF00")).IsSet());
	TestFalse(TEXT("Nothing typed"), PrismTokens::FromHex(FString()).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenFieldTest, "PrismUI.TokenRow.Edit",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTokenFieldTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenRowTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme());
	const TStrongObjectPtr<UPrismTheme> Other(MakeTheme());
	Other->Colors[ColorToken] = FLinearColor::Green;
	const TStrongObjectPtr<UPrismIcon> First(MakeIcon(Theme.Get()));
	const TStrongObjectPtr<UPrismIcon> Second(MakeIcon(Other.Get()));

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ First.Get(), Second.Get() });
	const TSharedPtr<IPropertyHandle> ColorHandle = FindHandle(Generator->GetRootTreeNodes(), TEXT("Color"));
	const TSharedPtr<IPropertyHandle> SizeHandle = FindHandle(Generator->GetRootTreeNodes(), TEXT("Size"));
	const TSharedPtr<FPrismTokenField> Color = MakeField(ColorHandle);
	const TSharedPtr<FPrismTokenField> Size = MakeField(SizeHandle);
	if (!TestTrue(TEXT("The icon has a colour and a size row"), Color.IsValid() && Size.IsValid()))
	{
		return false;
	}
	TestNull(TEXT("A colour's members have no rows of their own"), FindHandle(Generator->GetRootTreeNodes(), TEXT("Opacity")).Get());

	// Choosing a token writes it to every selected object.
	Color->SetToken(ColorToken);
	TestTrue(TEXT("Both icons take the token"), Read<FPrismColor>(*First, TEXT("Color")).Token == ColorToken && Read<FPrismColor>(*Second, TEXT("Color")).Token == ColorToken);
	TestTrue(TEXT("The row shows the value of the first icon's own theme"), Color->GetPreview().Color.IsSet() && Color->GetPreview().Color->Equals(ThemeColor));

	// Detaching keeps what each one shows, by its own theme.
	Color->Detach();
	const FPrismColor FirstColor = Read<FPrismColor>(*First, TEXT("Color"));
	const FPrismColor SecondColor = Read<FPrismColor>(*Second, TEXT("Color"));
	TestTrue(TEXT("Detached: no token"), FirstColor.Token.IsNone() && SecondColor.Token.IsNone() && !Color->HasToken());
	TestTrue(TEXT("...the first keeps its theme's colour"), FirstColor.Value.Equals(ThemeColor, UE_KINDA_SMALL_NUMBER));
	TestTrue(TEXT("...the second its own"), SecondColor.Value.Equals(FLinearColor::Green, UE_KINDA_SMALL_NUMBER));

	Size->SetToken(SizeToken);
	Size->Detach();
	TestEqual(TEXT("A number keeps its value too"), Read<FPrismScalar>(*First, TEXT("Size")).Value, ThemeSize);

	// A token the theme lacks has no value to keep: the row's own stays.
	Size->SetToken(TEXT("Test.Gone"));
	TestFalse(TEXT("A lost token shows as missing"), Size->GetPreview().bFound);
	Size->Detach();
	TestEqual(TEXT("...and detaching it leaves the fallback"), Read<FPrismScalar>(*First, TEXT("Size")).Value, ThemeSize);

	if (GEditor)
	{
		// One undo step for a token, one for a detach of two properties, one for a whole drag.
		Color->SetToken(ColorToken);
		Color->Detach();
		GEditor->UndoTransaction();
		TestEqual(TEXT("Undo brings the token back"), Read<FPrismColor>(*First, TEXT("Color")).Token, ColorToken);
		GEditor->UndoTransaction();
		TestTrue(TEXT("Undo again takes it away"), Read<FPrismColor>(*First, TEXT("Color")).Token.IsNone());

		FPrismDragEdit Drag(ColorHandle->GetChildHandle(TEXT("Opacity")).ToSharedRef());
		Drag.Begin();
		Drag.Set(LexToString(0.8f));
		Drag.Set(LexToString(0.5f));
		Drag.End();
		TestEqual(TEXT("A drag ends at its last value"), Read<FPrismColor>(*First, TEXT("Color")).Opacity, 0.5f);
		GEditor->UndoTransaction();
		TestEqual(TEXT("One undo takes the whole drag back"), Read<FPrismColor>(*First, TEXT("Color")).Opacity, 1.f);
	}

	// Trying tokens shows them and leaves nothing behind: no undo step, no change to save.
	if (GEditor)
	{
		Size->SetToken(SizeToken);
		const auto GetSize = [&First]() { return Read<FPrismScalar>(*First, TEXT("Size")).Token; };
		UPackage* Package = First->GetPackage();
		const bool bWasDirty = Package->IsDirty();
		Package->SetDirtyFlag(false);
		const int32 Steps = GEditor->Trans->GetQueueLength();
		Size->Try(TEXT("Test.Gone"));
		Size->Try(TEXT("Test.Other"));
		TestEqual(TEXT("A tried token is on the object"), GetSize(), FName(TEXT("Test.Other")));
		TestEqual(TEXT("...and in the row"), Size->GetToken().Get(NAME_None), FName(TEXT("Test.Other")));
		Size->EndTry();
		TestEqual(TEXT("The end of the try brings the first one back"), GetSize(), SizeToken);
		TestEqual(TEXT("...without an undo step"), GEditor->Trans->GetQueueLength(), Steps);
		TestFalse(TEXT("...or a change to save"), Package->IsDirty());
		Package->SetDirtyFlag(bWasDirty);

		Size->Try(TEXT("Test.Gone"));
		Size->SetToken(TEXT("Test.Other"));
		TestEqual(TEXT("Choosing after a try writes the token"), GetSize(), FName(TEXT("Test.Other")));
		GEditor->UndoTransaction();
		TestEqual(TEXT("...and one undo goes back to before the try"), GetSize(), SizeToken);

		Size->Try(TEXT("Test.Gone"));
		Size->Detach();
		TestTrue(TEXT("Detaching after a try keeps the first token's number"), GetSize().IsNone() && Read<FPrismScalar>(*First, TEXT("Size")).Value == ThemeSize);

		// Two objects with different tokens each get their own back.
		const TSharedRef<IPropertyRowGenerator> One = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		One->SetObjects({ First.Get() });
		if (const TSharedPtr<FPrismTokenField> Only = MakeField(FindHandle(One->GetRootTreeNodes(), TEXT("Size"))))
		{
			Only->SetToken(SizeToken);
		}
		Size->Try(TEXT("Test.Other"));
		Size->EndTry();
		TestTrue(TEXT("Different tokens come back as they were"), GetSize() == SizeToken && Read<FPrismScalar>(*Second, TEXT("Size")).Token.IsNone());

		// The picker: an arrow key tries the next token, and typing takes the try back.
		const TSharedRef<SPrismTokenPicker> Picker = SNew(SPrismTokenPicker).Field(Size);
		Picker->MoveChoice(1);
		const FName Tried = GetSize();
		Picker->MoveChoice(1);
		TestTrue(TEXT("The arrow keys try one token after the other"), !Tried.IsNone() && Tried != SizeToken && GetSize() != Tried && GetSize() == Read<FPrismScalar>(*Second, TEXT("Size")).Token);
		StaticCastSharedRef<SSearchBox>(Picker->GetSearchBox())->SetText(FText::FromString(TEXT("spacing")));
		TestEqual(TEXT("A search ends the try"), GetSize(), SizeToken);
	}

	// Different tokens on two objects are neither one token nor none.
	const TSharedRef<IPropertyRowGenerator> Alone = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Alone->SetObjects({ First.Get() });
	const TSharedPtr<FPrismTokenField> OnlyFirst = MakeField(FindHandle(Alone->GetRootTreeNodes(), TEXT("Color")));
	if (TestTrue(TEXT("One icon has the row"), OnlyFirst.IsValid()))
	{
		OnlyFirst->SetToken(AliasToken);
		TestTrue(TEXT("Different tokens: the row has one, but not which"), !Color->GetToken().IsSet() && Color->HasToken());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenPickerTest, "PrismUI.TokenRow.Picker",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTokenPickerTest::RunTest(const FString& Parameters)
{
	const FPrismTokenKind* Number = PrismTokens::FindKind(*FindFProperty<FProperty>(FPrismScalar::StaticStruct(), TEXT("Token")));
	const UPrismTheme& Theme = *UPrismTheme::GetBuiltInTheme();
	const TArray<FPrismPickerItemPtr> All = PrismTokenPicker::MakeItems(*Number, Theme, FString());

	TSet<FName> Listed;
	FString Heading;
	bool bAfterHeading = false;
	for (const FPrismPickerItemPtr& Item : All)
	{
		if (Item->IsHeading())
		{
			TestFalse(TEXT("A heading has tokens under it"), bAfterHeading);
			Heading = Item->Heading.ToString();
			bAfterHeading = true;
			continue;
		}
		bAfterHeading = false;
		Listed.Add(Item->Token);
		if (Heading != TEXT("General"))
		{
			TestTrue(*FString::Printf(TEXT("%s is under %s"), *Item->Token.ToString(), *Heading), Item->Token.ToString().StartsWith(Heading));
		}
	}
	TArray<FName> Expected = Number->GetTokens();
	Expected.Remove(NAME_None);
	TestEqual(TEXT("Every token is listed once"), Listed.Num(), Expected.Num());

	const TArray<FPrismPickerItemPtr> Found = PrismTokenPicker::MakeItems(*Number, Theme, TEXT("height CONTROL"));
	int32 Tokens = 0;
	for (const FPrismPickerItemPtr& Item : Found)
	{
		if (!Item->IsHeading())
		{
			++Tokens;
			TestTrue(TEXT("A search finds names with every word, in any order and case"), Item->Token.ToString().Contains(TEXT("Height")) && Item->Token.ToString().Contains(TEXT("Control")));
		}
	}
	TestTrue(TEXT("...and finds some"), Tokens > 0);
	TestEqual(TEXT("No match, no headings"), PrismTokenPicker::MakeItems(*Number, Theme, TEXT("zzzz")).Num(), 0);
	return true;
}

/** The menu hangs on the diamond that opened it: a diamond that goes takes the open list with it. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenTryOpenTest, "PrismUI.TokenRow.TryWhileOpen",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTokenTryOpenTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenRowTestsPrivate;
	const TStrongObjectPtr<UPrismIcon> Icon(NewObject<UPrismIcon>(GetTransientPackage(), NAME_None, RF_Transactional));
	const TSharedRef<IPropertyRowGenerator> Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Icon.Get() });
	const TSharedPtr<FPrismTokenField> Field = MakeField(FindHandle(Generator->GetRootTreeNodes(), TEXT("Size")));
	if (!TestTrue(TEXT("The icon has a size to bind"), Field.IsValid()))
	{
		return false;
	}
	Field->SetToken(NAME_None);

	const TSharedRef<SWidget> Bind = PrismTokenParts::MakeBindButton(Field.ToSharedRef());
	const TSharedRef<SWindow> Window = SNew(SWindow).ClientSize(FVector2D(300.0, 100.0)).ActivationPolicy(EWindowActivationPolicy::Never)[Bind];
	FSlateApplication::Get().AddWindow(Window);
	// Visibility is worked out in the layout pass, which a window nobody sees does not get by itself.
	const auto Update = [&Window]()
	{
		FSlateApplication::Get().Tick();
		Window->SlatePrepass(1.f);
	};
	Update();
	const TSharedRef<SComboButton> Button = StaticCastSharedRef<SComboButton>(Bind);
	Button->SetIsOpen(true, /*bIsFocused*/ false);
	if (TestTrue(TEXT("The diamond opens the list"), Button->IsOpen()))
	{
		Field->Try(TEXT("Test.Other"));
		Update();
		TestTrue(TEXT("A tried token leaves the diamond and its list where they are"), Button->IsOpen() && Bind->GetVisibility() == EVisibility::Visible);
		Button->SetIsOpen(false);
		Update();
		TestFalse(TEXT("Closing the list takes the tried token back"), Field->HasToken());
	}
	Field->SetToken(TEXT("Test.Other"));
	Update();
	TestTrue(TEXT("With a token of its own the row has no diamond"), Bind->GetVisibility() == EVisibility::Collapsed);
	FSlateApplication::Get().DestroyWindowImmediately(Window);
	return true;
}

#endif
