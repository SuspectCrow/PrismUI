// The lists a token or a gradient is picked from, clicked with the mouse: a list that takes no click looks the same to every other test.

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/SPrismGradientLibrary.h"
#include "Gradient/SPrismGradientPanel.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "InputCoreTypes.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "PrismPreviewTheme.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismStyleAsset.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Themes/PrismThemeStatusBar.h"
#include "Themes/PrismThemeTokens.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/SPrismCreateToken.h"
#include "Themes/SPrismTokenCell.h"
#include "Themes/SPrismTokenEditor.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismListClickTestsPrivate
{
	/** A new window or menu does not always have its layout, or take the pointer, in its first frame. */
	constexpr int32 MaxFramesToWait = 30;

	TSharedPtr<SWidget> Find(const TSharedRef<SWidget>& Root, TFunctionRef<bool(const SWidget&)> IsIt)
	{
		if (IsIt(*Root))
		{
			return Root;
		}
		FChildren* Children = Root->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SWidget> Found = Find(Children->GetChildAt(Index), IsIt))
			{
				return Found;
			}
		}
		return nullptr;
	}

	/** In one window, or in every one: menus are windows of their own. The editor's have texts too, "Edit" for one. */
	TSharedPtr<SWidget> FindText(const FString& Text, const TSharedPtr<SWindow>& Only)
	{
		TArray<TSharedRef<SWindow>> Windows;
		if (Only.IsValid())
		{
			Windows.Add(Only.ToSharedRef());
		}
		else
		{
			FSlateApplication::Get().GetAllVisibleWindowsOrdered(Windows);
		}
		for (int32 Index = Windows.Num() - 1; Index >= 0; --Index)
		{
			const auto IsIt = [&Text](const SWidget& Widget) { return Widget.GetType() == TEXT("STextBlock") && static_cast<const STextBlock&>(Widget).GetText().ToString() == Text; };
			if (const TSharedPtr<SWidget> Found = Find(Windows[Index], IsIt))
			{
				return Found;
			}
		}
		return nullptr;
	}

	TSharedPtr<SWidget> WaitForText(const FString& Text, const TSharedPtr<SWindow>& Only = nullptr)
	{
		TSharedPtr<SWidget> Found;
		for (int32 Frame = 0; Frame < MaxFramesToWait && (!Found.IsValid() || Found->GetCachedGeometry().GetLocalSize().IsNearlyZero()); ++Frame)
		{
			FSlateApplication::Get().Tick();
			Found = FindText(Text, Only);
		}
		return Found;
	}

	/** The button a text is in: the text itself is not under the pointer there. */
	TSharedPtr<SWidget> FindAround(const TSharedRef<SWidget>& Root, const FName Type, const TSharedPtr<SWidget>& Text)
	{
		return Find(Root, [Type, &Text](const SWidget& Widget)
		{
			return Widget.GetType() == Type && Find(const_cast<SWidget&>(Widget).AsShared(), [&Text](const SWidget& Inner) { return &Inner == Text.Get(); }).IsValid();
		});
	}

	/** Moves the pointer over a widget and clicks. False when the pointer does not get there. */
	bool Click(const TSharedRef<SWidget>& Widget)
	{
		FSlateApplication& App = FSlateApplication::Get();
		const auto MouseEvent = [&Widget](bool bDown, const FKey& Button)
		{
			const FVector2f Position(Widget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
			return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, Position, Position, bDown ? TSet<FKey>({ EKeys::LeftMouseButton }) : TSet<FKey>(), Button, 0.f, FModifierKeysState());
		};
		const auto PointAt = [&App, &MouseEvent]()
		{
			const FPointerEvent Move = MouseEvent(false, EKeys::Invalid);
			App.SetCursorPos(FVector2D(Move.GetScreenSpacePosition()));
			App.ProcessMouseMoveEvent(Move);
		};
		PointAt();
		for (int32 Frame = 0; Frame < MaxFramesToWait && !Widget->IsHovered(); ++Frame)
		{
			App.Tick();
			PointAt();
		}
		if (!Widget->IsHovered())
		{
			return false;
		}
		App.ProcessMouseButtonDownEvent(nullptr, MouseEvent(true, EKeys::LeftMouseButton));
		App.Tick();
		App.ProcessMouseButtonUpEvent(MouseEvent(false, EKeys::LeftMouseButton));
		App.Tick();
		return true;
	}

	/** A window for the time of a test, and the cursor back where it was. */
	struct FShown
	{
		FVector2D Cursor = FSlateApplication::Get().GetCursorPos();
		TSharedRef<SWindow> Window;

		explicit FShown(const TSharedRef<SWidget>& Content)
			: Window(SNew(SWindow).AutoCenter(EAutoCenter::None).ScreenPosition(FVector2D(100.0, 100.0)).ClientSize(FVector2D(400.0, 400.0)).FocusWhenFirstShown(false)
				[
					SNew(SVerticalBox) + SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Top)[Content]
				])
		{
			FSlateApplication::Get().AddWindow(Window);
			FSlateApplication::Get().Tick();
		}

		~FShown()
		{
			FSlateApplication& App = FSlateApplication::Get();
			App.DismissAllMenus();
			App.DestroyWindowImmediately(Window);
			App.SetCursorPos(Cursor);
			App.Tick();
		}
	};

	TSharedPtr<IPropertyHandle> FindFill(const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FStructProperty* Struct = Handle.IsValid() && Handle->IsValidHandle() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
			if (Struct && Struct->Struct == FPrismFill::StaticStruct())
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			if (const TSharedPtr<IPropertyHandle> Found = FindFill(Children))
			{
				return Found;
			}
		}
		return nullptr;
	}

	/** Of the first fill in the Details tree, as the fill window edits it. */
	TSharedPtr<FPrismGradientEditSession> MakeSession(const IPropertyRowGenerator& Generator)
	{
		const TSharedPtr<IPropertyHandle> Fill = FindFill(Generator.GetRootTreeNodes());
		if (!Fill.IsValid())
		{
			return nullptr;
		}
		const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
			Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)), Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)),
			Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken)));
		Session->Attach();
		return Session;
	}

	UPrismTheme* MakeTheme(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismListClick/%s%s"), Name, *FGuid::NewGuid().ToString()));
		return NewObject<UPrismTheme>(Package, Name, RF_Public | RF_Transactional);
	}
}

/** In the windows themselves: the engine finds a status bar's menu by a name that is nowhere declared. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStatusBarTest, "PrismUI.TokenEditor.StatusBar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismStatusBarTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(TEXT("StatusBarTheme")));
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismListClick/WBP_StatusBar"));
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), Package, TEXT("WBP_StatusBar"), BPTYPE_Normal,
		UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass());
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	const auto IsShownIn = [Editors](UObject* Asset, const FText& Text)
	{
		Editors->OpenEditorForAsset(Asset);
		IAssetEditorInstance* Editor = Editors->FindEditorForAsset(Asset, /*bFocusIfOpen*/ true);
		const TSharedPtr<SDockTab> Tab = Editor && Editor->GetAssociatedTabManager().IsValid() ? Editor->GetAssociatedTabManager()->GetOwnerTab() : nullptr;
		for (int32 Frame = 0; Tab.IsValid() && Frame < MaxFramesToWait; ++Frame)
		{
			FSlateApplication::Get().Tick();
			const auto IsIt = [&Text](const SWidget& Widget) { return Widget.GetType() == TEXT("STextBlock") && static_cast<const STextBlock&>(Widget).GetText().EqualTo(Text); };
			const TSharedPtr<SWidget> Found = Find(Tab->GetContent(), IsIt);
			// A collapsed button keeps its text but is never laid out.
			if (Found.IsValid() && !Found->GetCachedGeometry().GetLocalSize().IsNearlyZero())
			{
				return true;
			}
		}
		return false;
	};
	const FText Usual = PrismThemeStatusBar::GetLabel();
	// Asset windows of earlier tests can be tabs in front of it.
	FGlobalTabmanager::Get()->TryInvokeTab(FTabId(TEXT("LevelEditor")));
	TestTrue(TEXT("The level editor has the button"), WaitForText(Usual.ToString()).IsValid());
	TestTrue(TEXT("The Token Editor's window has it"), IsShownIn(Theme.Get(), Usual));
	TestFalse(TEXT("A Blueprint's window does not"), IsShownIn(Blueprint, Usual));

	PrismPreviewTheme::SetForAll(Theme.Get());
	const FText Warning = PrismThemeStatusBar::GetLabel();
	TestTrue(TEXT("The Token Editor's window warns of the preview"), IsShownIn(Theme.Get(), Warning));
	TestTrue(TEXT("A Blueprint's window warns of it"), IsShownIn(Blueprint, Warning));
	PrismPreviewTheme::SetForAll(nullptr);
	Editors->CloseAllEditorsForAsset(Blueprint);
	Editors->CloseAllEditorsForAsset(Theme.Get());
	GConfig->RemoveKey(TEXT("PrismUI.TokenEditorColumns"), *Theme->GetPathName(), GEditorPerProjectIni);
	Theme->GetPackage()->SetDirtyFlag(false);
	Package->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAliasClickTest, "PrismUI.TokenEditor.AliasClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismAliasClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Parent(MakeTheme(TEXT("Parent")));
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(TEXT("Child")));
	Theme->Parent = Parent.Get();
	Parent->Colors.Add(TEXT("Accent"), FLinearColor::Red);
	Parent->Colors.Add(TEXT("Primary.Hover"), FLinearColor::Blue);
	const TSharedRef<FPrismTokenEditorModel> Model = MakeShared<FPrismTokenEditorModel>(*Theme);
	{
		const TSharedRef<SPrismTokenCell> Cell = SNew(SPrismTokenCell, Model, *Theme, FName(TEXT("Primary.Hover")));
		const FShown Shown(Cell);
		// The diamond shows under the mouse only.
		const TSharedPtr<SWidget> Label = WaitForText(TEXT("From Parent"), Shown.Window);
		if (!TestTrue(TEXT("The cell says From Parent"), Label.IsValid()))
		{
			return false;
		}
		const FVector2f Over(Cell->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		FSlateApplication::Get().SetCursorPos(FVector2D(Over));
		FSlateApplication::Get().ProcessMouseMoveEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex, Over, Over, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState()));
		FSlateApplication::Get().Tick();
		const TSharedPtr<SWidget> Diamond = Find(Cell, [](const SWidget& Widget) { return Widget.GetType() == TEXT("SComboButton"); });
		if (!TestTrue(TEXT("The cell has a diamond"), Diamond.IsValid()) || !TestTrue(TEXT("The pointer gets to it"), Click(Diamond.ToSharedRef())))
		{
			return false;
		}
		TestTrue(TEXT("A click opens the list"), StaticCastSharedPtr<SComboButton>(Diamond)->IsOpen());
		const TSharedPtr<SWidget> Accent = WaitForText(TEXT("Accent"));
		if (TestTrue(TEXT("The list has the other token"), Accent.IsValid()) && TestTrue(TEXT("The pointer gets to it"), Click(Accent.ToSharedRef())))
		{
			TestEqual(TEXT("A click makes the token follow it"), Theme->ColorAliases.FindRef(TEXT("Primary.Hover")), FName(TEXT("Accent")));
			TestFalse(TEXT("And closes the list"), StaticCastSharedPtr<SComboButton>(Diamond)->IsOpen());
		}
	}
	GConfig->RemoveKey(TEXT("PrismUI.TokenEditorColumns"), *Theme->GetPathName(), GEditorPerProjectIni);
	Theme->GetPackage()->SetDirtyFlag(false);
	Parent->GetPackage()->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCreateTokenClickTest, "PrismUI.TokenEditor.CreateClicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismCreateTokenClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(TEXT("CreateClicks")));
	Theme->Colors.Add(TEXT("Accent"), FLinearColor::Red);
	const auto ClickText = [this](const FString& Text, const TSharedPtr<SWindow>& Only)
	{
		const TSharedPtr<SWidget> Found = WaitForText(Text, Only);
		return TestTrue(Text + TEXT(" is there"), Found.IsValid()) && TestTrue(TEXT("The pointer gets to ") + Text, Click(Found.ToSharedRef()));
	};
	{
		const TSharedRef<FPrismTokenEditorModel> Model = MakeShared<FPrismTokenEditorModel>(*Theme);
		const FShown Shown(SNew(SBox).HeightOverride(390.f)[SNew(SPrismTokenEditor, Model)]);
		if (!ClickText(TEXT("Create Token"), Shown.Window) || !ClickText(TEXT("Color"), Shown.Window) || !ClickText(TEXT("Color Alias"), nullptr))
		{
			return false;
		}
		TestTrue(TEXT("The form is still there, with the kind"), WaitForText(TEXT("Color Alias"), Shown.Window).IsValid());
		ClickText(TEXT("KIND"), Shown.Window);
		TestTrue(TEXT("A click elsewhere leaves it"), FindText(TEXT("Color Alias"), Shown.Window).IsValid());
		const TSharedPtr<SWidget> Cancel = FindAround(Shown.Window, TEXT("SButton"), WaitForText(TEXT("Cancel"), Shown.Window));
		TestTrue(TEXT("The pointer gets to Cancel"), Cancel.IsValid() && Click(Cancel.ToSharedRef()));
		TestFalse(TEXT("Cancel closes it"), FindText(TEXT("Cancel"), Shown.Window).IsValid());
		TestEqual(TEXT("Without a token"), Theme->Colors.Num() + Theme->ColorAliases.Num(), 1);
	}
	{
		// The token picker's form is in a menu, which the form's own menus must not take along.
		const TSharedRef<SBox> Parent = SNew(SBox).WidthOverride(50.f).HeightOverride(50.f);
		const FShown Shown(Parent);
		bool bCanceled = false;
		const TSharedRef<SPrismCreateToken> Form = SNew(SPrismCreateToken)
			.Targets({ Theme.Get() })
			.Target(Theme.Get())
			.OnCancel_Lambda([&bCanceled]() { bCanceled = true; });
		const TSharedPtr<IMenu> Menu = FSlateApplication::Get().PushMenu(Parent, FWidgetPath(), Form, FVector2f(150.f, 150.f), FPopupTransitionEffect::None);
		bool bClosed = false;
		if (!TestTrue(TEXT("The form opens in a menu"), Menu.IsValid()))
		{
			return false;
		}
		Menu->GetOnMenuDismissed().AddLambda([&bClosed](TSharedRef<IMenu>) { bClosed = true; });
		if (ClickText(TEXT("Color"), nullptr) && ClickText(TEXT("Color Alias"), nullptr))
		{
			TestFalse(TEXT("A kind closes only its own list"), bClosed);
		}
		Form->OnKeyDown(Form->GetCachedGeometry(), FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
		TestTrue(TEXT("Escape cancels"), bCanceled);
		FSlateApplication::Get().DismissAllMenus();
	}
	GConfig->RemoveKey(TEXT("PrismUI.TokenEditorColumns"), *Theme->GetPathName(), GEditorPerProjectIni);
	Theme->GetPackage()->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSuggestionClickTest, "PrismUI.TokenEditor.SuggestionClicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismSuggestionClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Parent(MakeTheme(TEXT("SuggestionParent")));
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(TEXT("SuggestionClicks")));
	Parent->Colors.Add(TEXT("Zed.First"), FLinearColor::Red);
	Parent->Colors.Add(TEXT("Zed.Second"), FLinearColor::Green);
	Theme->Parent = Parent.Get();
	bool bCanceled = false;
	FPrismNewToken Made;
	const TSharedRef<SPrismCreateToken> Form = SNew(SPrismCreateToken)
		.Targets({ Theme.Get() })
		.Target(Theme.Get())
		.OnCreate_Lambda([&Made](const FPrismNewToken& New) { Made = New; })
		.OnCancel_Lambda([&bCanceled]() { bCanceled = true; });
	const FShown Shown(Form);
	FSlateApplication& App = FSlateApplication::Get();
	const auto Press = [&App](const FKey& Key)
	{
		App.ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
		App.ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
		App.Tick();
	};
	const auto IsListOpen = []() { return FindText(TEXT("Zed.First"), nullptr).IsValid(); };
	const auto WaitForList = []() { return WaitForText(TEXT("Zed.First")).IsValid(); };

	// With the keys: Down opens the list with what is typed, and its search has the focus.
	Form->SetName(TEXT("Zed"));
	App.SetKeyboardFocus(Form->GetNameBox());
	Press(EKeys::Down);
	if (!TestTrue(TEXT("Down in the name opens the list"), WaitForList()))
	{
		return false;
	}
	TestFalse(TEXT("...with what matches the name"), FindText(TEXT("Primary"), nullptr).IsValid());
	TestTrue(TEXT("...and where each is from"), FindText(TEXT("Inherited from SuggestionParent"), nullptr).IsValid());
	Press(EKeys::Escape);
	TestTrue(TEXT("Escape closes the list and not the form"), !IsListOpen() && !bCanceled);
	TestTrue(TEXT("...and the name has the focus"), Form->GetNameBox()->HasFocusedDescendants() || Form->GetNameBox()->HasKeyboardFocus());
	Press(EKeys::Down);
	WaitForList();
	Press(EKeys::Down);
	Press(EKeys::Enter);
	TestFalse(TEXT("Enter closes it"), IsListOpen());
	Press(EKeys::Enter);
	TestEqual(TEXT("...with the second name, which another Enter makes"), Made.Name, FName(TEXT("Zed.Second")));

	// With the mouse.
	const TSharedPtr<SComboButton> Button = Form->GetSuggestionButton();
	if (TestTrue(TEXT("The list's button is there"), Button.IsValid()) && TestTrue(TEXT("The pointer gets to it"), Click(Button.ToSharedRef())))
	{
		TestTrue(TEXT("It opens the list"), Button->IsOpen());
		Press(EKeys::Escape);
		TestFalse(TEXT("Escape closes this one too"), Button->IsOpen());
	}
	Form->SetName(TEXT("Zed"));
	Press(EKeys::Down);
	const TSharedPtr<SWidget> Row = WaitForText(TEXT("Zed.First"));
	if (TestTrue(TEXT("The name is listed"), Row.IsValid()) && TestTrue(TEXT("The pointer gets to it"), Click(Row.ToSharedRef())))
	{
		Form->Create();
		TestEqual(TEXT("A click takes it"), Made.Name, FName(TEXT("Zed.First")));
	}
	Parent->GetPackage()->SetDirtyFlag(false);
	Theme->GetPackage()->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientLibraryClickTest, "PrismUI.Gradient.LibraryClick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismGradientLibraryClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	const FString Name = TEXT("UI_AAA_ListClickPreset");
	const TStrongObjectPtr<UPrismGradientPreset> Preset(NewObject<UPrismGradientPreset>(CreatePackage(*(TEXT("/Temp/PrismListClick/") + Name)), *Name, RF_Public | RF_Transactional));
	const TStrongObjectPtr<UPrismShapeStyle> Style(NewObject<UPrismShapeStyle>(CreatePackage(TEXT("/Temp/PrismListClick/Style")), NAME_None, RF_Transactional));
	FPrismFill Fill;
	Fill.Type = EPrismFillType::LinearGradient;
	Style->Appearance.Fills = { Fill };
	const TSharedRef<IPropertyRowGenerator> Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style.Get() });
	const TSharedPtr<FPrismGradientEditSession> Session = MakeSession(*Generator);
	if (!TestTrue(TEXT("Details has the fill"), Session.IsValid()))
	{
		return false;
	}
	{
		const FShown Shown(SNew(SPrismGradientLibrary, Session->GetView()));
		const TSharedPtr<SWidget> Row = WaitForText(Name, Shown.Window);
		if (TestTrue(TEXT("The list has the preset"), Row.IsValid()) && TestTrue(TEXT("The pointer gets to it"), Click(Row.ToSharedRef())))
		{
			TestTrue(TEXT("A click draws it"), Style->Appearance.Fills[0].Preset == Preset.Get());
		}
	}
	Style->GetPackage()->SetDirtyFlag(false);
	Preset->GetPackage()->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFillWindowClickTest, "PrismUI.FillWindow.Clicks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismFillWindowClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismListClickTestsPrivate;
	constexpr int32 MaterialsPage = 1;
	constexpr float Height = 380.f;
	const TStrongObjectPtr<UPrismShapeStyle> Style(NewObject<UPrismShapeStyle>(CreatePackage(TEXT("/Temp/PrismListClick/FillStyle")), NAME_None, RF_Transactional));
	FPrismFill Fill;
	Fill.Type = EPrismFillType::Image;
	Fill.Image.SetResourceObject(LoadObject<UObject>(nullptr, TEXT("/PrismUI/Materials/MI_PrismNoise_Perlin.MI_PrismNoise_Perlin")));
	Style->Appearance.Fills = { Fill };
	const TSharedRef<IPropertyRowGenerator> Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style.Get() });
	const TSharedPtr<FPrismGradientEditSession> Session = MakeSession(*Generator);
	if (!TestTrue(TEXT("Details has the fill"), Session.IsValid()))
	{
		return false;
	}
	{
		Session->GetView()->Page = MaterialsPage;
		const FShown Shown(SNew(SBox).HeightOverride(Height)[SNew(SPrismGradientPanel, Session.ToSharedRef())]);
		const TSharedPtr<SWidget> Edit = FindAround(Shown.Window, TEXT("SButton"), WaitForText(TEXT("Edit"), Shown.Window));
		if (TestTrue(TEXT("The gallery has Edit below a material"), Edit.IsValid()) && TestTrue(TEXT("The pointer gets to Edit"), Click(Edit.ToSharedRef())))
		{
			TestEqual(TEXT("A click goes to the material's settings"), Session->GetView()->Page, 0);
		}

		// Without an image yet, a click on the preview asks for one.
		Session->GetView()->AskedTab = EPrismFillTab::Image;
		const TSharedPtr<SWidget> Preview = FindAround(Shown.Window, TEXT("SComboButton"), WaitForText(TEXT("Click to pick a texture"), Shown.Window));
		if (TestTrue(TEXT("The preview is a button"), Preview.IsValid()) && TestTrue(TEXT("The pointer gets to the preview"), Click(Preview.ToSharedRef())))
		{
			TestTrue(TEXT("A click opens the textures"), StaticCastSharedPtr<SComboButton>(Preview)->IsOpen());
		}
	}
	Style->GetPackage()->SetDirtyFlag(false);
	return true;
}

#endif
