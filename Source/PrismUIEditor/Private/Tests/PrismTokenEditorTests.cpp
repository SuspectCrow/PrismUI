// The Token Editor: what it reads from the themes, what an edit writes, and the rows it shows.

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Customizations/PrismDetailsMark.h"
#include "Editor.h"
#include "Engine/DataAsset.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "PrismPreviewTheme.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismSelectStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismThemeStatusBar.h"
#include "Themes/PrismThemeTokens.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/SPrismAliasPicker.h"
#include "Themes/SPrismCreateToken.h"
#include "Themes/SPrismTokenCell.h"
#include "Themes/SPrismTokenEditor.h"
#include "Themes/SPrismTokenValuePane.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/SPrismTokenPicker.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTokenEditorTestsPrivate
{
	constexpr int32 Colors = 0;
	constexpr int32 Numbers = 1;
	constexpr int32 Typography = 2;

	const FPrismTokenTable& Table(int32 Index) { return PrismThemeTokens::GetTables()[Index]; }

	/** A main theme and one on top of it, each in a package of its own as an asset is. */
	struct FThemes
	{
		TStrongObjectPtr<UPrismTheme> Main{ Make(TEXT("Main")) };
		TStrongObjectPtr<UPrismTheme> Child{ Make(TEXT("Child")) };

		FThemes()
		{
			Child->Parent = Main.Get();
			Main->Colors.Add(TEXT("Primary"), FLinearColor::Blue);
			Main->Colors.Add(TEXT("Primary.Hover"), FLinearColor::Green);
			Main->Colors.Add(TEXT("Success"), FLinearColor::Red);
			Main->ColorAliases.Add(TEXT("Button.Background"), TEXT("Primary"));
			Child->Colors.Add(TEXT("Primary"), FLinearColor::White);
			Main->Numbers.Add(TEXT("Radius.Lg"), 12.f);
			Main->Numbers.Add(TEXT("Radius.Sm"), 4.f);
			Main->Numbers.Add(TEXT("Radius.Xl"), 100.f);
			Main->Typography.Add(TEXT("Body")).Size = 14.f;
		}

		~FThemes()
		{
			for (const UPrismTheme* Theme : { Main.Get(), Child.Get() })
			{
				GConfig->RemoveKey(TEXT("PrismUI.TokenEditorColumns"), *Theme->GetPathName(), GEditorPerProjectIni);
				Theme->GetPackage()->SetDirtyFlag(false);
			}
		}

		static UPrismTheme* Make(const TCHAR* Name)
		{
			UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismTokenEditor/%s%s"), Name, *FGuid::NewGuid().ToString()));
			return NewObject<UPrismTheme>(Package, Name, RF_Public | RF_Transactional);
		}
	};

	/** Group names in front of their tokens: "Primary: Primary Primary.Hover". */
	FString Describe(const FPrismTokenEditorModel& Model)
	{
		FString Text;
		for (const FPrismTokenRowPtr& Row : Model.GetRows())
		{
			Text += Row->IsHeading() ? FString::Printf(TEXT("[%s %d]"), *FPrismTokenEditorModel::GetGroupTitle(Row->Group).ToString(), Row->Count) : TEXT(" ") + Row->Token.ToString();
		}
		return Text;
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
			Node->GetChildren(Children, /*bInIgnoreVisibility*/ true);
			if (const TSharedPtr<IPropertyHandle> Found = FindHandle(Children, Name))
			{
				return Found;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeTokenEditTest, "PrismUI.TokenEditor.Edits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismThemeTokenEditTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	UPrismTheme& Main = *Themes.Main;
	UPrismTheme& Child = *Themes.Child;
	const FPrismTokenTable& Color = Table(Colors);

	TestTrue(TEXT("The child's own"), PrismThemeTokens::GetSource(Color, Child, TEXT("Primary")) == EPrismTokenSource::Own);
	TestTrue(TEXT("From the parent"), PrismThemeTokens::GetSource(Color, Child, TEXT("Primary.Hover")) == EPrismTokenSource::Parent);
	TestTrue(TEXT("An alias of the parent"), PrismThemeTokens::GetSource(Color, Child, TEXT("Button.Background")) == EPrismTokenSource::Parent);
	TestTrue(TEXT("In neither"), PrismThemeTokens::GetSource(Color, Child, TEXT("Nothing")) == EPrismTokenSource::Missing);

	// An edit in the child writes there and nowhere else, and one undo takes it back.
	FPrismThemeTokenEdit(Color, Child, TEXT("Primary.Hover")).Set(&FLinearColor::Black);
	TestTrue(TEXT("Written in the child"), Child.Colors.FindRef(TEXT("Primary.Hover")) == FLinearColor::Black);
	TestTrue(TEXT("Not in the parent"), Main.Colors.FindRef(TEXT("Primary.Hover")) == FLinearColor::Green);
	GEditor->UndoTransaction();
	TestFalse(TEXT("Undone"), Child.Colors.Contains(TEXT("Primary.Hover")));

	// A drag is one undo step, however many values it goes through.
	{
		FPrismThemeTokenEdit Drag(Color, Main, TEXT("Success"));
		Drag.Begin();
		for (const FLinearColor& Step : { FLinearColor::Black, FLinearColor::White, FLinearColor::Gray })
		{
			Drag.Set(&Step);
		}
		Drag.End();
	}
	TestTrue(TEXT("The last value of the drag"), Main.Colors.FindRef(TEXT("Success")) == FLinearColor::Gray);
	GEditor->UndoTransaction();
	TestTrue(TEXT("The whole drag undone"), Main.Colors.FindRef(TEXT("Success")) == FLinearColor::Red);

	// The value takes the alias's place, and the other way round.
	FPrismThemeTokenEdit(Color, Main, TEXT("Button.Background")).Set(&FLinearColor::Black);
	TestTrue(TEXT("A value, no alias"), Main.Colors.Contains(TEXT("Button.Background")) && !Main.ColorAliases.Contains(TEXT("Button.Background")));
	TestTrue(TEXT("An alias again"), PrismThemeTokens::SetAlias(Color, Main, TEXT("Button.Background"), TEXT("Primary")));
	TestFalse(TEXT("No value beside it"), Main.Colors.Contains(TEXT("Button.Background")));
	TestFalse(TEXT("An alias of itself"), PrismThemeTokens::SetAlias(Color, Main, TEXT("Primary"), TEXT("Primary")));
	TestFalse(TEXT("A loop through another"), PrismThemeTokens::SetAlias(Color, Main, TEXT("Primary"), TEXT("Button.Background")));
	TestTrue(TEXT("The loop wrote nothing"), Main.Colors.Contains(TEXT("Primary")));

	PrismThemeTokens::Remove(Color, Child, TEXT("Primary"));
	TestTrue(TEXT("Given back to the parent"), Child.GetColor(TEXT("Primary")) == FLinearColor::Blue);

	const TArray<const UPrismTheme*> Both = { &Main, &Child };
	TestTrue(TEXT("A free name"), PrismThemeTokens::FindNameProblem(Color, Both, TEXT(" Accent.Soft ")).IsEmpty());
	for (const TCHAR* Bad : { TEXT(""), TEXT("None"), TEXT("Primary"), TEXT("success"), TEXT("Two Words"), TEXT("Primary."), TEXT(".Hover") })
	{
		TestFalse(FString::Printf(TEXT("'%s' is refused"), Bad), PrismThemeTokens::FindNameProblem(Color, Both, Bad).IsEmpty());
	}
	TestTrue(TEXT("Another kind can have the name"), PrismThemeTokens::FindNameProblem(Table(Numbers), Both, TEXT("Primary")).IsEmpty());

	// Every kind of the theme has a table that reads what the theme gives.
	TestEqual(TEXT("Ten kinds"), PrismThemeTokens::GetTables().Num(), 10);
	const UPrismTheme* BuiltIn = UPrismTheme::GetBuiltInTheme();
	for (const FPrismTokenTable& Each : PrismThemeTokens::GetTables())
	{
		for (const FName Token : PrismThemeTokens::GetTokens(Each, { BuiltIn }))
		{
			TestTrue(FString::Printf(TEXT("%s %s is known to its kind"), *Each.Title.ToString(), *Token.ToString()), Each.Kind->Has(*BuiltIn, Token));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeTokenTextTest, "PrismUI.TokenEditor.CopyText",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismThemeTokenTextTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	UPrismTheme& Main = *Themes.Main;
	UPrismTheme& Child = *Themes.Child;
	const TStrongObjectPtr<UPrismGradientPreset> Gradient(NewObject<UPrismGradientPreset>(Main.GetPackage(), TEXT("Gradient"), RF_Public));
	const TStrongObjectPtr<UPrismSelectStyle> Style(NewObject<UPrismSelectStyle>(Main.GetPackage(), TEXT("Style"), RF_Public));
	const TStrongObjectPtr<UTexture2D> Texture(UTexture2D::CreateTransient(1, 1));
	Main.Gradients.Add(TEXT("Hero"), Gradient.Get());
	Main.Styles.Add(TEXT("Select.Test"), Style.Get());
	Main.Icons.Add(TEXT("Gear"), Texture.Get());
	// Zeros where the struct starts with something else.
	FPrismShadow& Shadow = Main.Shadows.Add(TEXT("Low")).Layers.AddDefaulted_GetRef();
	Shadow.Color.Opacity = 0.f;
	Main.Typography.FindChecked(TEXT("Body")).Typeface = NAME_None;
	Main.Fonts.Add(TEXT("Primary")).DefaultTypeface = TEXT("Bold");
	Main.Easings.Add(TEXT("Easing.Test"));

	// Every kind: a copied value arrives under another name as it was, in the theme it is pasted in.
	int32 Pasted = 0;
	for (const FPrismTokenTable& Kind : PrismThemeTokens::GetTables())
	{
		for (const FName Token : PrismThemeTokens::GetTokens(Kind, { &Main }))
		{
			const void* From = PrismThemeTokens::FindValue(Kind, Main, Token);
			if (!From)
			{
				continue;
			}
			const FString What = FString::Printf(TEXT("%s %s"), *Kind.Title.ToString(), *Token.ToString());
			const FString Text = PrismThemeTokens::ExportToken(Kind, Main, Token);
			if (TestTrue(What + TEXT(" is pasted: ") + Text, PrismThemeTokens::ImportToken(Kind, Child, TEXT("Pasted"), Text)))
			{
				TestTrue(What + TEXT(" is the same"), Kind.Values->ValueProp->Identical(PrismThemeTokens::FindValue(Kind, Child, TEXT("Pasted")), From));
				++Pasted;
			}
			// Into every other kind: refused, and nothing there. Only a gradient preset is a style asset too.
			for (const FPrismTokenTable& Other : PrismThemeTokens::GetTables())
			{
				if (&Other != &Kind && !(Kind.AssetClass && Other.AssetClass && !Other.IsIcon() && Kind.AssetClass->IsChildOf(Other.AssetClass)))
				{
					TestFalse(What + TEXT(" does not fit ") + Other.Title.ToString(), PrismThemeTokens::ImportToken(Other, Child, TEXT("Refused"), Text));
					TestTrue(What + TEXT(" left nothing in ") + Other.Title.ToString(), PrismThemeTokens::GetSource(Other, Child, TEXT("Refused")) == EPrismTokenSource::Missing);
				}
			}
		}
	}
	TestEqual(TEXT("Tokens pasted"), Pasted, 13);
	TestTrue(TEXT("The parent has none of it"), PrismThemeTokens::GetSource(Table(Colors), Main, TEXT("Pasted")) == EPrismTokenSource::Missing);

	// An alias stays one, and cannot lead back to itself.
	const FPrismTokenTable& Color = Table(Colors);
	const FString Alias = PrismThemeTokens::ExportToken(Color, Child, TEXT("Button.Background"));
	TestEqual(TEXT("An alias gives the name it follows"), Alias, FString(TEXT("Primary")));
	TestTrue(TEXT("It is pasted"), PrismThemeTokens::ImportToken(Color, Child, TEXT("Success"), Alias));
	TestEqual(TEXT("As an alias"), Child.ColorAliases.FindRef(TEXT("Success")), FName(TEXT("Primary")));
	TestFalse(TEXT("Not on the token it follows"), PrismThemeTokens::ImportToken(Color, Child, TEXT("Primary"), Alias));
	TestTrue(TEXT("Whose value stays"), Child.Colors.FindRef(TEXT("Primary")) == FLinearColor::White);

	const FPrismTokenTable& Number = Table(Numbers);
	for (const TCHAR* Bad : { TEXT(""), TEXT("  "), TEXT("Hello"), TEXT("12 px"), TEXT("()"), TEXT("(R=1") })
	{
		TestFalse(FString::Printf(TEXT("No number: '%s'"), Bad), PrismThemeTokens::ImportToken(Number, Child, TEXT("Radius.Lg"), Bad));
		TestFalse(FString::Printf(TEXT("No colour: '%s'"), Bad), PrismThemeTokens::ImportToken(Color, Child, TEXT("Primary"), Bad));
	}
	TestTrue(TEXT("A typed number"), PrismThemeTokens::ImportToken(Number, Child, TEXT("Radius.Lg"), TEXT(" 20 ")) && Child.Numbers.FindRef(TEXT("Radius.Lg")) == 20.f);
	TestTrue(TEXT("Missing copies nothing"), PrismThemeTokens::ExportToken(Number, Child, TEXT("Nothing")).IsEmpty());

	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo takes a paste back"), PrismThemeTokens::GetSource(Number, Child, TEXT("Radius.Lg")) == EPrismTokenSource::Parent);
	return true;
}

// With the mouse, over the boxes and buttons in the cells: they must not take the click.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenCellMouseTest, "PrismUI.TokenEditor.CopyWithMouse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismTokenCellMouseTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	UPrismTheme& Main = *Themes.Main;
	UPrismTheme& Child = *Themes.Child;
	const TSharedRef<FPrismTokenEditorModel> ColorModel = MakeShared<FPrismTokenEditorModel>(Child);
	const TSharedRef<FPrismTokenEditorModel> NumberModel = MakeShared<FPrismTokenEditorModel>(Child);
	NumberModel->SetTable(Numbers);
	const TSharedRef<SPrismTokenCell> Parent = SNew(SPrismTokenCell, ColorModel, Main, FName(TEXT("Success")));
	const TSharedRef<SPrismTokenCell> Own = SNew(SPrismTokenCell, ColorModel, Child, FName(TEXT("Primary")));
	const TSharedRef<SPrismTokenCell> Inherited = SNew(SPrismTokenCell, ColorModel, Child, FName(TEXT("Primary.Hover")));
	const TSharedRef<SPrismTokenCell> Number = SNew(SPrismTokenCell, NumberModel, Child, FName(TEXT("Radius.Lg")));
	const TSharedRef<SVerticalBox> Cells = SNew(SVerticalBox);
	for (const TSharedRef<SPrismTokenCell>& Cell : { Parent, Own, Inherited, Number })
	{
		Cells->AddSlot().AutoHeight()[Cell];
	}

	FSlateApplication& App = FSlateApplication::Get();
	FString ClipboardBefore;
	FPlatformApplicationMisc::ClipboardPaste(ClipboardBefore);
	const FVector2D CursorBefore = App.GetCursorPos();
	const TSharedRef<SWindow> Window = SNew(SWindow).AutoCenter(EAutoCenter::None).ScreenPosition(FVector2D(100.0, 100.0)).ClientSize(FVector2D(300.0, 200.0)).FocusWhenFirstShown(false)[Cells];
	App.AddWindow(Window);
	App.Tick();

	const auto Click = [&App](const TSharedRef<SPrismTokenCell>& Cell, const FKey& Button)
	{
		const FVector2f Position(Cell->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.4f, 0.5f)));
		const FModifierKeysState Shift(true, false, false, false, false, false, false, false, false);
		const auto Event = [&](const TSet<FKey>& Down, const FKey& Key) { return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, Position, Position, Down, Key, 0.f, Shift); };
		App.SetCursorPos(FVector2D(Position));
		App.ProcessMouseMoveEvent(Event({}, EKeys::Invalid));
		constexpr int32 MaxFramesToWait = 30;
		for (int32 Frame = 0; Frame < MaxFramesToWait && !Cell->IsHovered(); ++Frame)
		{
			App.Tick();
		}
		App.ProcessMouseButtonDownEvent(nullptr, Event({ Button }, Button));
		App.Tick();
		App.ProcessMouseButtonUpEvent(Event({}, Button));
		App.Tick();
	};

	Click(Parent, EKeys::RightMouseButton);
	FString Copied;
	FPlatformApplicationMisc::ClipboardPaste(Copied);
	TestEqual(TEXT("A parent's value is copied"), Copied, PrismThemeTokens::ExportToken(Table(Colors), Main, TEXT("Success")));
	Click(Own, EKeys::LeftMouseButton);
	TestTrue(TEXT("Pasted over a value"), Child.Colors.FindRef(TEXT("Primary")) == FLinearColor::Red);
	Click(Inherited, EKeys::LeftMouseButton);
	TestTrue(TEXT("Pasted where the parent's counted"), Child.Colors.FindRef(TEXT("Primary.Hover")) == FLinearColor::Red);
	TestTrue(TEXT("The cell shows it as its own"), Inherited->GetSource() == EPrismTokenSource::Own);

	FPlatformApplicationMisc::ClipboardCopy(TEXT("(R=0,G=0,B=1,A=1)"));
	Click(Parent, EKeys::LeftMouseButton);
	TestTrue(TEXT("Nothing is pasted in a parent"), Main.Colors.FindRef(TEXT("Success")) == FLinearColor::Red);
	Click(Number, EKeys::LeftMouseButton);
	TestFalse(TEXT("A colour is no number"), Child.Numbers.Contains(TEXT("Radius.Lg")));
	FPlatformApplicationMisc::ClipboardCopy(TEXT("7"));
	Click(Number, EKeys::LeftMouseButton);
	TestEqual(TEXT("A number is"), Child.Numbers.FindRef(TEXT("Radius.Lg")), 7.f);
	FPlatformApplicationMisc::ClipboardCopy(TEXT("9"));
	Click(Number, EKeys::LeftMouseButton);
	TestEqual(TEXT("Over the number box too"), Child.Numbers.FindRef(TEXT("Radius.Lg")), 9.f);
	TestFalse(TEXT("The mouse is free again"), App.HasAnyMouseCaptor());

	FPlatformApplicationMisc::ClipboardCopy(*ClipboardBefore);
	App.RequestDestroyWindow(Window);
	App.SetCursorPos(CursorBefore);
	App.Tick();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenEditorRowsTest, "PrismUI.TokenEditor.Rows",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismTokenEditorRowsTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	const TSharedRef<FPrismTokenEditorModel> Model = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
	TestTrue(TEXT("The opened theme first, its parent beside it"), Model->GetColumns() == TArray<UPrismTheme*>({ Themes.Child.Get(), Themes.Main.Get() }));
	TestEqual(TEXT("Groups, the ungrouped last"), Describe(*Model), FString(TEXT("[Primary 2] Primary Primary.Hover[Other 2] Button.Background Success")));

	Model->ToggleGroup(TEXT("Primary"));
	TestEqual(TEXT("A closed group"), Describe(*Model), FString(TEXT("[Primary 2][Other 2] Button.Background Success")));
	Model->SetSearch(TEXT("prim HOVER"));
	TestEqual(TEXT("A search looks into it"), Describe(*Model), FString(TEXT("[Primary 1] Primary.Hover")));
	TestEqual(TEXT("And counts what it finds"), Model->CountTokens(Colors), 1);
	Model->SetSearch(FString());
	Model->ToggleGroup(TEXT("Primary"));
	Model->SetGroup(TEXT("Primary"));
	TestEqual(TEXT("One group"), Describe(*Model), FString(TEXT("[Primary 2] Primary Primary.Hover")));

	Model->SetTable(Numbers);
	TestEqual(TEXT("Numbers by value"), Describe(*Model), FString(TEXT("[Radius 3] Radius.Sm Radius.Lg Radius.Xl")));

	// A new token shows its row, whatever was filtered.
	FPrismNewToken New;
	New.Table = Colors;
	New.Theme = Themes.Main.Get();
	New.Name = TEXT("Primary.Soft");
	New.AliasOf = TEXT("Primary");
	Model->CreateToken(New);
	TestEqual(TEXT("In its place"), Describe(*Model), FString(TEXT("[Primary 3] Primary Primary.Hover Primary.Soft[Other 2] Button.Background Success")));
	TestEqual(TEXT("Follows the child's own"), Themes.Child->GetColor(TEXT("Primary.Soft")), FLinearColor::White);
	GEditor->UndoTransaction();
	TestEqual(TEXT("Undo takes the row away"), Describe(*Model), FString(TEXT("[Primary 2] Primary Primary.Hover[Other 2] Button.Background Success")));

	TestTrue(TEXT("The parent is only read"), Model->GetRole(*Themes.Main) == EPrismColumnRole::Parent && !Model->CanEdit(*Themes.Main));
	TestTrue(TEXT("The opened one is written"), Model->GetRole(*Themes.Child) == EPrismColumnRole::Current && Model->GetEditableColumns() == TArray<UPrismTheme*>({ Themes.Child.Get() }));
	TestFalse(TEXT("A token of the parent has no bin"), Model->CanDelete(TEXT("Success")));
	TestTrue(TEXT("The theme's own has"), Model->CanDelete(TEXT("Primary")));
	Model->DeleteToken(TEXT("Primary"));
	TestTrue(TEXT("Deleted from the theme, not from its parent"), Themes.Main->Colors.Contains(TEXT("Primary")) && !Themes.Child->Colors.Contains(TEXT("Primary")));
	GEditor->UndoTransaction();
	TestTrue(TEXT("Undo brings it back"), Themes.Child->Colors.Contains(TEXT("Primary")));
	{
		// The same two themes from the other side: the roles go by the theme that is open.
		const TSharedRef<FPrismTokenEditorModel> FromMain = MakeShared<FPrismTokenEditorModel>(*Themes.Main);
		FromMain->ShowColumn(*Themes.Child, true);
		TestTrue(TEXT("The parent opened itself can be edited"), FromMain->GetRole(*Themes.Main) == EPrismColumnRole::Current && FromMain->CanEdit(*Themes.Main));
		TestTrue(TEXT("The other is its child"), FromMain->GetRole(*Themes.Child) == EPrismColumnRole::Child);
	}

	FPrismThemeTokenEdit(Table(Colors), *Themes.Main, TEXT("Primary")).Set(&FLinearColor::Black);
	TArray<UObject*> Saved;
	Model->GetSaveable(Saved);
	TestTrue(TEXT("Save covers the parent that was changed"), Saved.Contains(Themes.Main.Get()) && Saved.Contains(Themes.Child.Get()));

	Model->ShowColumn(*Themes.Main, false);
	TestEqual(TEXT("A hidden column"), Model->GetColumns().Num(), 1);
	Model->ShowColumn(*Themes.Child, false);
	TestEqual(TEXT("The window's own stays"), Model->GetColumns().Num(), 1);
	const TSharedRef<FPrismTokenEditorModel> Again = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
	TestEqual(TEXT("The choice is remembered"), Again->GetColumns().Num(), 1);

	// Another parent, as the Details write it.
	{
		const TStrongObjectPtr<UPrismTheme> Other(FThemes::Make(TEXT("Other")));
		Other->Colors.Add(TEXT("Paper"), FLinearColor::White);
		Themes.Child->Parent = Other.Get();
		Themes.Child->PostEditChange();
		TestTrue(TEXT("The columns follow it"), Again->GetColumns() == TArray<UPrismTheme*>({ Themes.Child.Get(), Other.Get() }));
		TestTrue(TEXT("Its tokens too"), Describe(*Again).Contains(TEXT("Paper")));
		Themes.Child->Parent = Themes.Main.Get();
		Themes.Child->PostEditChange();
		Other->GetPackage()->SetDirtyFlag(false);
	}

	// The preview ends with the window, but not one that another window has put in its place, and the status bar says it.
	const FString NoPreview = PrismThemeStatusBar::GetLabel().ToString();
	{
		const TSharedRef<FPrismTokenEditorModel> Other = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
		{
			const TSharedRef<FPrismTokenEditorModel> First = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
			First->SetPreview(Themes.Main.Get());
			Other->SetPreview(Themes.Child.Get());
			TestTrue(TEXT("Both windows know the one there is"), First->GetPreview() == Themes.Child.Get());
			TestTrue(TEXT("The status bar names it"), PrismThemeStatusBar::GetLabel().ToString().Contains(PrismThemeFamily::GetTitle(*Themes.Child).ToString()));
		}
		TestTrue(TEXT("The other window's preview stays"), PrismPreviewTheme::GetForAll() == Themes.Child.Get());
		PrismPreviewTheme::SetForAll(nullptr);
		TestNull(TEXT("Ended from the status bar, the window knows"), Other->GetPreview());
		TestEqual(TEXT("And the bar has its usual name"), PrismThemeStatusBar::GetLabel().ToString(), NoPreview);
	}
	{
		const TSharedRef<FPrismTokenEditorModel> Short = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
		Short->SetPreview(Themes.Main.Get());
		TestTrue(TEXT("Every screen has it"), PrismPreviewTheme::GetForAll() == Themes.Main.Get());
	}
	TestNull(TEXT("And no longer"), PrismPreviewTheme::GetForAll());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTokenEditorWindowTest, "PrismUI.TokenEditor.Window",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismTokenEditorWindowTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	const TSharedRef<FPrismTokenEditorModel> Model = MakeShared<FPrismTokenEditorModel>(*Themes.Child);
	const TSharedRef<SPrismTokenEditor> Window = SNew(SPrismTokenEditor, Model);
	const TSharedRef<SPrismTokenValuePane> Pane = SNew(SPrismTokenValuePane, Model);
	TestNull(TEXT("No pane for a colour"), Pane->GetValue());

	// A value of the parent is taken over as it is, and the parent keeps it.
	Model->SetTable(Numbers);
	const TSharedRef<SPrismTokenCell> Cell = SNew(SPrismTokenCell, Model, *Themes.Child, FName(TEXT("Radius.Lg")));
	TestTrue(TEXT("From the parent"), Cell->GetSource() == EPrismTokenSource::Parent);
	Cell->Override();
	TestTrue(TEXT("The theme's own now"), Cell->GetSource() == EPrismTokenSource::Own);
	TestEqual(TEXT("With the same value"), Themes.Child->Numbers.FindRef(TEXT("Radius.Lg")), 12.f);
	TestEqual(TEXT("The parent keeps its own"), Themes.Main->Numbers.FindRef(TEXT("Radius.Lg")), 12.f);
	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo gives it back"), Cell->GetSource() == EPrismTokenSource::Parent);

	// A text style is edited in a copy that writes to the theme it is shown for.
	Model->SetTable(Typography);
	Model->SelectCell(Themes.Child.Get(), TEXT("Body"));
	UPrismTokenValue* Value = Pane->GetValue();
	if (!TestNotNull(TEXT("The pane has a value"), Value))
	{
		return false;
	}
	TestEqual(TEXT("The parent's"), Value->Typography.Size, 14.f);
	Value->Typography.Size = 18.f;
	FPropertyChangedEvent Event(FindFProperty<FProperty>(UPrismTokenValue::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismTokenValue, Typography)));
	Value->PostEditChangeProperty(Event);
	TestEqual(TEXT("Written in the child"), Themes.Child->Typography.FindRef(TEXT("Body")).Size, 18.f);
	TestEqual(TEXT("Not in the parent"), Themes.Main->Typography.FindRef(TEXT("Body")).Size, 14.f);
	const float Elsewhere = 20.f;
	FPrismTypography Other = Themes.Child->Typography.FindRef(TEXT("Body"));
	Other.Size = Elsewhere;
	PrismThemeTokens::SetValue(Table(Typography), *Themes.Child, TEXT("Body"), &Other);
	TestEqual(TEXT("The pane follows a change from elsewhere"), Value->Typography.Size, Elsewhere);
	TestTrue(TEXT("Its token fields show this theme"), Value->GetOuter() == Themes.Child.Get());

	// What leads to the token is not offered for its alias.
	const TSharedRef<SPrismAliasPicker> Picker = SNew(SPrismAliasPicker, Table(Colors), *Themes.Main, FName(TEXT("Primary")));
	TArray<FName> Offered;
	for (const FPrismPickerItemPtr& Item : Picker->GetItems())
	{
		Offered.Add(Item->Token);
	}
	TestTrue(TEXT("Another token"), Offered.Contains(TEXT("Success")));
	TestFalse(TEXT("Not itself or its follower"), Offered.Contains(TEXT("Primary")) || Offered.Contains(TEXT("Button.Background")));

	FPrismNewToken Made;
	const TSharedRef<SPrismCreateToken> Form = SNew(SPrismCreateToken)
		.Table(Colors)
		.Targets({ Themes.Main.Get(), Themes.Child.Get() })
		.Target(Themes.Main.Get())
		.OnCreate_Lambda([&Made](const FPrismNewToken& New) { Made = New; });
	Form->SetName(TEXT("Success"));
	TestFalse(TEXT("A taken name"), Form->GetProblem().IsEmpty());
	Form->Create();
	TestNull(TEXT("Makes nothing"), Made.Theme);
	Form->SetName(TEXT("Success.Soft"));
	Form->Create();
	TestTrue(TEXT("A free one does"), Made.Theme == Themes.Main.Get() && Made.Name == TEXT("Success.Soft"));

	// The real windows, as a double click opens them.
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	const TStrongObjectPtr<UPrismSelectStyle> Style(NewObject<UPrismSelectStyle>(CreatePackage(TEXT("/Temp/PrismTokenEditor/Style")), TEXT("Style"), RF_Public | RF_Transactional));
	for (UObject* Asset : TArray<UObject*>{ Themes.Child.Get(), Style.Get() })
	{
		TestTrue(TEXT("It opens"), Editors->OpenEditorForAsset(Asset));
		const IAssetEditorInstance* Editor = Editors->FindEditorForAsset(Asset, false);
		TestTrue(TEXT("In Prism's window"), Editor && Editor->GetEditorName() == (Asset == Style.Get() ? FName(TEXT("PrismAssetEditor")) : FName(TEXT("PrismThemeEditor"))));
		Editors->CloseAllEditorsForAsset(Asset);
	}

	// A token that holds an asset leads to it, from the parent's column and from one that has it from the parent.
	const int32 Styles = PrismThemeTokens::GetTables().IndexOfByPredicate([](const FPrismTokenTable& Each) { return Each.AssetClass == UPrismStyleAsset::StaticClass(); });
	Themes.Main->Styles.Add(TEXT("Select.Test"), Style.Get());
	Model->SetTable(Styles);
	for (UPrismTheme* Theme : { Themes.Main.Get(), Themes.Child.Get() })
	{
		const TSharedRef<SPrismTokenCell> StyleCell = SNew(SPrismTokenCell, Model, *Theme, FName(TEXT("Select.Test")));
		TestEqual(TEXT("The cell knows the asset"), StyleCell->GetAsset(), FSoftObjectPath(Style.Get()));
		StyleCell->OpenAsset();
		TestNotNull(TEXT("And opens it"), Editors->FindEditorForAsset(Style.Get(), false));
		Editors->CloseAllEditorsForAsset(Style.Get());
	}
	TestTrue(TEXT("Nothing was written for that"), Themes.Child->Styles.IsEmpty());
	Model->SetTable(Colors);
	const TSharedRef<SPrismTokenCell> ColorCell = SNew(SPrismTokenCell, Model, *Themes.Main, FName(TEXT("Primary")));
	TestTrue(TEXT("A colour has none"), ColorCell->GetAsset().IsNull());
	Style->GetPackage()->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAssetSectionsTest, "PrismUI.Details.Sections",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismAssetSectionsTest::RunTest(const FString& Parameters)
{
	const FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const auto GetTitles = [&PropertyEditor](const UClass& Class)
	{
		// Of the categories it has: the engine also knows sections that are not drawn here.
		TArray<TSharedPtr<FPropertySection>> Sections;
		for (const FPrismDetailsCategory& Category : PrismDetailsMark::GetCategories(Class))
		{
			for (const TSharedPtr<FPropertySection>& Section : PropertyEditor.FindSectionsForCategory(&Class, Category.Name))
			{
				Sections.AddUnique(Section);
			}
		}
		Sections.StableSort([](const TSharedPtr<FPropertySection>& A, const TSharedPtr<FPropertySection>& B) { return A->GetOrder() < B->GetOrder(); });
		return FString::JoinBy(Sections, TEXT(", "), [](const TSharedPtr<FPropertySection>& Section) { return Section->GetDisplayName().ToString(); });
	};
	TestEqual(TEXT("The buttons of a Select style"), GetTitles(*UPrismSelectStyle::StaticClass()), FString(TEXT("Header, Dropdown, Rows, Option Tooltips, Sounds")));

	// A theme's Details have what the Token Editor does not: a setting that is in neither could not be changed at all.
	TArray<FString> Left;
	for (const FProperty* Property : TFieldRange<FProperty>(UPrismTheme::StaticClass(), EFieldIteratorFlags::ExcludeSuper))
	{
		if (Property->HasAnyPropertyFlags(CPF_Edit) && !PrismThemeTokens::IsTokenMap(*Property))
		{
			Left.Add(Property->GetName());
		}
	}
	TestEqual(TEXT("The rows of a theme"), FString::Join(Left, TEXT(", ")), FString(TEXT("DisplayName, Parent, KeyGlyphs")));

	// A category without a section is not shown while any button but All is on, so none may be left out.
	for (const UClass* Class : TObjectRange<UClass>())
	{
		if (!Class->IsChildOf<UDataAsset>() || Class->GetOutermost() != UPrismTheme::StaticClass()->GetOutermost())
		{
			continue;
		}
		const TArray<FPrismDetailsCategory> Categories = PrismDetailsMark::GetCategories(*Class);
		for (const FPrismDetailsCategory& Category : Categories.Num() < 2 ? TArray<FPrismDetailsCategory>() : Categories)
		{
			TestTrue(FString::Printf(TEXT("%s: %s has a button"), *Class->GetName(), *Category.Name.ToString()),
				PropertyEditor.FindSectionsForCategory(Class, Category.Name).Num() > 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCreateFromFieldTest, "PrismUI.Details.CreateToken",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismCreateFromFieldTest::RunTest(const FString& Parameters)
{
	using namespace PrismTokenEditorTestsPrivate;
	FThemes Themes;
	const TStrongObjectPtr<UPrismTheme> InCode(UPrismTheme::GetBuiltInTheme());
	TestNull(TEXT("The theme in code takes no token"), PrismThemeFamily::FindTarget(*InCode));
	TestTrue(TEXT("The highest theme of the game does"), PrismThemeFamily::FindTarget(*Themes.Child) == Themes.Main.Get());

	// A size typed by hand becomes a token: the icon looks the same and follows the theme from now on.
	const TStrongObjectPtr<UPrismShape> Around(NewObject<UPrismShape>(GetTransientPackage()));
	Around->SetThemeOverride(Themes.Child.Get());
	UPrismIcon* Icon = NewObject<UPrismIcon>(GetTransientPackage(), NAME_None, RF_Transactional);
	Around->AddChild(Icon);
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Icon });
	const TSharedPtr<IPropertyHandle> Size = FindHandle(Generator->GetRootTreeNodes(), TEXT("Size"));
	const TSharedPtr<IPropertyHandle> Token = Size.IsValid() ? Size->GetChildHandle(TEXT("Token")) : nullptr;
	const TSharedPtr<IPropertyHandle> Number = Size.IsValid() ? Size->GetChildHandle(TEXT("Value")) : nullptr;
	const FPrismTokenKind* Kind = Token.IsValid() ? PrismTokens::FindKind(*Token->GetProperty()) : nullptr;
	if (!TestTrue(TEXT("A token field with a number"), Kind && Number.IsValid() && Number->SetValue(17.f) == FPropertyAccess::Success))
	{
		return false;
	}
	const TSharedRef<FPrismTokenField> Field = MakeShared<FPrismTokenField>(*Kind, Token.ToSharedRef(), Number);
	Field->SetToken(NAME_None);
	const TSharedRef<SPrismTokenPicker> Picker = SNew(SPrismTokenPicker).Field(Field);
	Picker->ShowCreate(true);
	FPrismNewToken New;
	New.Table = Numbers;
	New.Theme = Themes.Main.Get();
	New.Name = TEXT("Spacing.Card");
	Picker->Create(New);
	TestEqual(TEXT("The token has the field's number"), Themes.Child->GetNumber(TEXT("Spacing.Card")), 17.f);
	TestTrue(TEXT("The field has the token"), Field->GetToken() == FName(TEXT("Spacing.Card")));
	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo takes both back"), !Themes.Main->Numbers.Contains(TEXT("Spacing.Card")) && !Field->HasToken());
	return true;
}

#endif
