// The rows of paddings, corner radii and sizes in the Details panel: what they show and what they write.

#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Layout/PrismSides.h"
#include "Layout/PrismSizeLimits.h"
#include "Layout/SPrismDragHandle.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styles/PrismSelectStyle.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismSlider.h"
#include "Widgets/SNullWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismLayoutRowTestsPrivate
{
	using namespace PrismSideMask;

	const FName Small(TEXT("Test.Small"));
	const FName Large(TEXT("Test.Large"));
	const FName Gone(TEXT("Test.Gone"));
	constexpr float SmallSize = 4.f;
	constexpr float LargeSize = 16.f;

	UPrismTheme* MakeTheme(float Scale)
	{
		UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
		Theme->Numbers.Add(Small, SmallSize * Scale);
		Theme->Numbers.Add(Large, LargeSize * Scale);
		return Theme;
	}

	/** A slider takes its theme from the shape around it; its Value Edit Padding is a Prism padding. */
	UPrismSlider* MakeSlider(UPrismTheme* Theme)
	{
		UPrismShape* Around = NewObject<UPrismShape>(GetTransientPackage());
		Around->SetThemeOverride(Theme);
		UPrismSlider* Slider = NewObject<UPrismSlider>(GetTransientPackage(), NAME_None, RF_Transactional);
		Around->AddChild(Slider);
		return Slider;
	}

	/** Rows made by the panel's own code, for the given objects. */
	TSharedRef<IPropertyRowGenerator> Generate(const TArray<UObject*>& Objects)
	{
		FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
		const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		Generator->SetObjects(Objects);
		return Generator;
	}

	/** Not a fill's padding, which has the same name. */
	TSharedPtr<IDetailTreeNode> FindSlotPadding(const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FProperty* Property = Handle.IsValid() ? Handle->GetProperty() : nullptr;
			if (Property && Property->GetFName() == TEXT("Padding") && Property->GetOwnerStruct()->IsChildOf(UPanelSlot::StaticClass()))
			{
				return Node;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (const TSharedPtr<IDetailTreeNode> Found = FindSlotPadding(Children))
			{
				return Found;
			}
		}
		return nullptr;
	}

	TSharedPtr<IDetailTreeNode> FindNode(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, FName Name)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->GetProperty() && Handle->GetProperty()->GetFName() == Name)
			{
				return Node;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (const TSharedPtr<IDetailTreeNode> Found = FindNode(Children, Name))
			{
				return Found;
			}
		}
		return nullptr;
	}

	TSharedPtr<IPropertyHandle> FindHandle(const TSharedRef<IPropertyRowGenerator>& Generator, FName Name)
	{
		const TSharedPtr<IDetailTreeNode> Node = FindNode(Generator->GetRootTreeNodes(), Name);
		return Node.IsValid() ? Node->CreatePropertyHandle() : nullptr;
	}

	template <typename ValueType>
	ValueType& Get(UObject& Object, const TCHAR* Property)
	{
		return *FindFProperty<FProperty>(Object.GetClass(), Property)->ContainerPtrToValuePtr<ValueType>(&Object);
	}

	FPrismPadding& GetPadding(UPrismSlider& Slider)
	{
		return Get<FPrismSliderLook>(Slider, TEXT("Look")).ValueEditPadding;
	}

	bool HasNoSideTokens(const FPrismPadding& Padding)
	{
		const FPrismSideTokens& Tokens = Padding.SideTokens;
		return Tokens.Left.IsNone() && Tokens.Top.IsNone() && Tokens.Right.IsNone() && Tokens.Bottom.IsNone();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPaddingRowTest, "PrismUI.LayoutRow.Padding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismPaddingRowTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayoutRowTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	const TStrongObjectPtr<UPrismTheme> Double(MakeTheme(2.f));
	const TStrongObjectPtr<UPrismSlider> First(MakeSlider(Theme.Get()));
	const TStrongObjectPtr<UPrismSlider> Second(MakeSlider(Double.Get()));
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ First.Get(), Second.Get() });
	const TSharedPtr<IPropertyHandle> Handle = FindHandle(Generator, TEXT("ValueEditPadding"));
	const TSharedPtr<FPrismSides> Sides = Handle.IsValid() ? FPrismSides::Make(Handle.ToSharedRef()) : nullptr;
	if (!TestTrue(TEXT("The slider has a padding row"), Sides.IsValid()))
	{
		return false;
	}
	FPrismPadding& One = GetPadding(*First);
	FPrismPadding& Two = GetPadding(*Second);
	TestFalse(TEXT("A padding is not corners"), Sides->AreCorners());
	TestTrue(TEXT("Its sides take tokens on their own"), Sides->CanHaveToken(Horizontal) && Sides->CanHaveToken(Of(1)) && Sides->CanHaveToken(All));

	// A token tried on all four puts the ones of single sides away, and brings them back.
	Sides->SetToken(Of(0), Small);
	const TSharedRef<FPrismTokenField> Whole = Sides->MakeTokenField(All);
	Whole->Try(Large);
	TestTrue(TEXT("Tried on all four"), One.Token == Large && HasNoSideTokens(One) && Two.Token == Large);
	Whole->EndTry();
	TestTrue(TEXT("...and back to the one side's"), One.Token.IsNone() && One.SideTokens.Left == Small && Two.SideTokens.Left == Small);
	Sides->SetToken(Of(0), FName());

	// Left and right alone, then the rest: the same token everywhere is written once.
	Sides->SetToken(Horizontal, Large);
	TestTrue(TEXT("Left and right take the token"), One.SideTokens.Left == Large && One.SideTokens.Right == Large && Two.SideTokens.Left == Large);
	TestTrue(TEXT("...top and bottom do not"), One.SideTokens.Top.IsNone() && One.Token.IsNone() && Sides->GetToken(Vertical) == TOptional<FName>(FName()));
	TestFalse(TEXT("All four have no one token"), Sides->GetToken(All).IsSet());
	Sides->SetToken(Vertical, Large);
	TestTrue(TEXT("The same on every side is the token for all"), One.Token == Large && HasNoSideTokens(One));
	TestTrue(TEXT("...and every side follows it"), Sides->GetToken(Horizontal) == TOptional<FName>(Large) && Sides->GetToken(Of(3)) == TOptional<FName>(Large));

	// One side its own, over the shared one.
	Sides->SetToken(Of(1), Small);
	TestTrue(TEXT("Top has its own token"), One.SideTokens.Top == Small && One.Token == Large);

	// Detaching left and right keeps what each object showed, and leaves the others with their tokens.
	const FMargin Before = One.Resolve(Theme.Get());
	Sides->Detach(Horizontal);
	TestEqual(TEXT("Detached sides keep their number"), One.Values.Left, LargeSize);
	TestEqual(TEXT("...by each object's own theme"), Two.Values.Right, LargeSize * 2.f);
	TestTrue(TEXT("...the shared token moves to the side that followed it"), One.Token.IsNone() && One.SideTokens.Bottom == Large && One.SideTokens.Top == Small && One.SideTokens.Left.IsNone());
	TestTrue(TEXT("Nothing moves on screen"), One.Resolve(Theme.Get()) == Before);

	if (GEditor)
	{
		GEditor->UndoTransaction();
		TestTrue(TEXT("One undo brings all of it back"), One.Token == Large && One.SideTokens.Top == Small && One.SideTokens.Bottom.IsNone() && Two.Token == Large);
	}

	// A side whose own token is lost was drawn with the shared one: detaching the others must not change it.
	One = FPrismPadding(Large);
	One.SideTokens.Top = Gone;
	const FMargin WithLost = One.Resolve(Theme.Get());
	const TSharedRef<IPropertyRowGenerator> Alone = Generate({ First.Get() });
	const TSharedPtr<FPrismSides> OnlyFirst = FPrismSides::Make(FindHandle(Alone, TEXT("ValueEditPadding")).ToSharedRef());
	OnlyFirst->Detach(Horizontal);
	TestTrue(TEXT("A lost token's side stays where it was"), One.Resolve(Theme.Get()) == WithLost && One.SideTokens.Top == Gone);

	// Numbers.
	One = FPrismPadding();
	One.Values = FMargin(3.f, 5.f, 3.f, 7.f);
	TestEqual(TEXT("Left and right are one number"), OnlyFirst->GetNumber(Horizontal).Get(-1.f), 3.f);
	TestFalse(TEXT("Top and bottom are not"), OnlyFirst->GetNumber(Vertical).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCornerRowTest, "PrismUI.LayoutRow.Corners",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismCornerRowTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayoutRowTestsPrivate;
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	const TStrongObjectPtr<UPrismShape> Shape(NewObject<UPrismShape>(GetTransientPackage(), NAME_None, RF_Transactional));
	Shape->SetThemeOverride(Theme.Get());
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ Shape.Get() });
	// Not by its name alone: every fill has corners of its own. The appearance itself has no row, only its members.
	const TSharedPtr<IPropertyHandle> CornerShape = FindHandle(Generator, TEXT("CornerShape"));
	const TSharedPtr<IPropertyHandle> Appearance = CornerShape.IsValid() ? CornerShape->GetParentHandle() : nullptr;
	const TSharedPtr<IPropertyHandle> Handle = Appearance.IsValid() ? Appearance->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismShapeAppearance, CornerRadius)) : nullptr;
	const TSharedPtr<FPrismSides> Corners = Handle.IsValid() ? FPrismSides::Make(Handle.ToSharedRef()) : nullptr;
	if (!TestTrue(TEXT("A shape has a corner radius row"), Corners.IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("It knows they are corners"), Corners->AreCorners());
	TestTrue(TEXT("All four take a token, and each one its own"), Corners->CanHaveToken(All) && Corners->CanHaveToken(Of(0)));

	const auto Read = [&Shape]() { return Get<FPrismShapeAppearance>(*Shape, TEXT("Appearance")).CornerRadius; };
	Corners->SetToken(All, Large);
	TestEqual(TEXT("The token is written"), Read().Token, Large);
	TestEqual(TEXT("A corner alone shows what the token gives"), Corners->GetShownNumber(Of(0)).Get(-1.f), LargeSize);
	Corners->ReleaseForNumber(Of(0));
	TestTrue(TEXT("A number typed into one corner frees that one"), Read().Token.IsNone() && Read().CornerTokens.TopLeft.IsNone() && Read().Radii.X == LargeSize);
	TestTrue(TEXT("...the others keep the token"), Read().CornerTokens.TopRight == Large && Read().CornerTokens.BottomRight == Large && Read().CornerTokens.BottomLeft == Large);
	Corners->SetToken(Of(2), Small);
	TestTrue(TEXT("The third corner's token is the bottom right's"), Read().CornerTokens.BottomRight == Small && Read().Resolve(Theme.Get()) == FVector4f(LargeSize, LargeSize, SmallSize, LargeSize));
	Corners->SetToken(All, Large);
	Corners->Detach(All);
	TestTrue(TEXT("No corner's own token is left"), Read().CornerTokens.IsEmpty());
	TestTrue(TEXT("Detached: every corner has the token's number"), Read().Token.IsNone() && Read().Radii.Equals(FVector4(LargeSize, LargeSize, LargeSize, LargeSize)));
	TestEqual(TEXT("...and the row reads it from the double"), Corners->GetNumber(All).Get(-1.f), LargeSize);

	// The third number is the bottom right: clockwise from the top left.
	Corners->GetValueHandles(Of(2))[0]->SetValue(1.0);
	TestEqual(TEXT("The third corner is the bottom right"), Read().Resolve(Theme.Get()).Z, 1.f);
	TestFalse(TEXT("Different corners are not one number"), Corners->GetNumber(All).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMarginRowTest, "PrismUI.LayoutRow.Margins",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismMarginRowTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayoutRowTestsPrivate;
	const auto CountRows = [](UObject* Object, FName Property)
	{
		const TSharedRef<IPropertyRowGenerator> Generator = Generate({ Object });
		const TSharedPtr<IDetailTreeNode> Node = FindNode(Generator->GetRootTreeNodes(), Property);
		TArray<TSharedRef<IDetailTreeNode>> Children;
		if (Node.IsValid())
		{
			Node->GetChildren(Children, /*bInIgnoreVisibility*/ true);
		}
		return Children.Num();
	};
	// Prism's row has one row below it, with all four; the engine's has one for each side.
	TestEqual(TEXT("A Prism shape's padding has Prism's row"), CountRows(NewObject<UPrismShape>(GetTransientPackage()), TEXT("ContentPadding")), 1);
	TestEqual(TEXT("An engine slot's padding keeps the engine's"), CountRows(NewObject<UOverlaySlot>(GetTransientPackage()), TEXT("Padding")), 4);

	// A slot's padding is the margin of the widget in it: Prism's row for a Prism widget, as the designer shows it.
	const TStrongObjectPtr<UOverlay> Overlay(NewObject<UOverlay>(GetTransientPackage()));
	UOverlaySlot* PrismSlot = Overlay->AddChildToOverlay(NewObject<UPrismShape>(Overlay.Get()));
	UOverlaySlot* EngineSlot = Overlay->AddChildToOverlay(NewObject<UImage>(Overlay.Get()));
	const auto CountSlotRows = [](const TArray<UObject*>& Objects)
	{
		const TSharedRef<IPropertyRowGenerator> Generator = Generate(Objects);
		const TSharedPtr<IDetailTreeNode> Node = FindSlotPadding(Generator->GetRootTreeNodes());
		TArray<TSharedRef<IDetailTreeNode>> Children;
		if (Node.IsValid())
		{
			Node->GetChildren(Children, /*bInIgnoreVisibility*/ true);
		}
		return Children.Num();
	};
	TestEqual(TEXT("The slot of a Prism widget has Prism's row"), CountSlotRows({ PrismSlot->Content }), 1);
	TestEqual(TEXT("The slot of an engine widget keeps the engine's"), CountSlotRows({ EngineSlot->Content }), 4);
	TestEqual(TEXT("...and so do both together"), CountSlotRows({ PrismSlot, EngineSlot }), 4);

	const TSharedRef<IPropertyRowGenerator> SlotRows = Generate({ PrismSlot });
	const TSharedPtr<FPrismSides> SlotSides = FPrismSides::Make(FindHandle(SlotRows, TEXT("Padding")).ToSharedRef());
	TestTrue(TEXT("The engine's padding takes no token"), SlotSides.IsValid() && !SlotSides->CanHaveToken(All) && !SlotSides->CanHaveToken(Horizontal));

	// A margin of Prism's shows the tokens that stand beside it.
	const TStrongObjectPtr<UPrismTheme> Theme(MakeTheme(1.f));
	const TStrongObjectPtr<UPrismShape> Shape(NewObject<UPrismShape>(GetTransientPackage(), NAME_None, RF_Transactional));
	Shape->SetThemeOverride(Theme.Get());
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ Shape.Get() });
	const TSharedPtr<FPrismSides> Sides = FPrismSides::Make(FindHandle(Generator, TEXT("ContentPadding")).ToSharedRef());
	if (!TestTrue(TEXT("A shape's padding takes a token for any side"), Sides.IsValid() && Sides->CanHaveToken(All) && Sides->CanHaveToken(Of(3))))
	{
		return false;
	}
	const FMargin& Padding = Get<FMargin>(*Shape, TEXT("ContentPadding"));
	const FPrismSideTokens& Tokens = Get<FPrismSideTokens>(*Shape, TEXT("ContentPaddingTokens"));
	TestTrue(TEXT("The tokens have no row of their own"), !FindHandle(Generator, TEXT("ContentPaddingTokens")).IsValid());
	Sides->SetToken(Horizontal, Large);
	TestTrue(TEXT("Left and right take it"), Tokens.Left == Large && Tokens.Right == Large && Tokens.Top.IsNone() && Padding == FMargin(0.f));
	Sides->SetToken(All, Small);
	TestTrue(TEXT("All four is each one"), Tokens.Left == Small && Tokens.Top == Small && Tokens.Right == Small && Tokens.Bottom == Small && Sides->GetToken(All) == TOptional<FName>(Small));
	Sides->Detach(Vertical);
	TestTrue(TEXT("Detached, two keep the token's number"), Tokens.Top.IsNone() && Tokens.Bottom.IsNone() && Tokens.Left == Small && Padding == FMargin(0.f, SmallSize, 0.f, SmallSize));
	if (GEditor)
	{
		GEditor->UndoTransaction();
		TestTrue(TEXT("One undo brings both back"), Tokens.Top == Small && Padding == FMargin(0.f));
	}

	// In a style asset the margin is a member of a struct.
	const TStrongObjectPtr<UPrismSelectStyle> Style(NewObject<UPrismSelectStyle>(GetTransientPackage()));
	const TSharedRef<IPropertyRowGenerator> StyleRows = Generate({ Style.Get() });
	const TSharedPtr<IPropertyHandle> Entry = FindHandle(StyleRows, TEXT("EntryPadding"));
	const TSharedPtr<FPrismSides> EntrySides = Entry.IsValid() ? FPrismSides::Make(Entry.ToSharedRef()) : nullptr;
	TestTrue(TEXT("A style's padding takes one too"), EntrySides.IsValid() && EntrySides->CanHaveToken(Of(1)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSizeRowTest, "PrismUI.LayoutRow.Size",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismSizeRowTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayoutRowTestsPrivate;
	using ELimit = EPrismSizeLimit;
	const TStrongObjectPtr<UPrismShape> First(NewObject<UPrismShape>(GetTransientPackage(), NAME_None, RF_Transactional));
	const TStrongObjectPtr<UPrismShape> Second(NewObject<UPrismShape>(GetTransientPackage(), NAME_None, RF_Transactional));
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ First.Get(), Second.Get() });
	const TSharedPtr<IDetailTreeNode> Node = FindNode(Generator->GetRootTreeNodes(), TEXT("Size"));
	const TSharedPtr<FPrismSizeLimits> Limits = Node.IsValid() ? FPrismSizeLimits::Make(Node->CreatePropertyHandle().ToSharedRef()) : nullptr;
	if (!TestTrue(TEXT("A shape has a size row"), Limits.IsValid()))
	{
		return false;
	}
	const FPrismSizeConstraints& One = First->GetSizeConstraints();
	const FPrismSizeConstraints& Two = Second->GetSizeConstraints();
	TestTrue(TEXT("Nothing is set at first"), !Limits->IsOnAnywhere(ELimit::Width) && !Limits->GetNumber(ELimit::Width).IsSet());

	// Typing a number is all it takes to fix a side.
	Limits->Set(ELimit::Width, 320.f);
	TestTrue(TEXT("A typed width is on, for both"), One.bOverrideWidth && One.Width == 320.f && Two.bOverrideWidth && Two.Width == 320.f);
	TestEqual(TEXT("...and shows"), Limits->GetNumber(ELimit::Width).Get(-1.f), 320.f);
	if (GEditor)
	{
		GEditor->UndoTransaction();
		TestTrue(TEXT("One undo takes the number and its check box back"), !One.bOverrideWidth && One.Width == 0.f && !Two.bOverrideWidth);
		Limits->Set(ELimit::Width, 320.f);
	}

	// Not on screen and never set: a width of 0 would make the widget disappear.
	Limits->SetToShown(ELimit::MinWidth);
	TestTrue(TEXT("A limit added off screen is not 0"), One.bOverrideMinWidth && One.MinWidth > 0.f);
	Limits->Clear({ ELimit::MinWidth, ELimit::MinHeight });
	TestFalse(TEXT("Cleared"), One.bOverrideMinWidth || Two.bOverrideMinWidth);

	// The lock keeps the proportions and lets the height follow; typing a height turns that around.
	Limits->Set(ELimit::Height, 160.f);
	const FVector2D Before = One.Apply(FVector2D(10.0, 10.0));
	Limits->ToggleRatio();
	TestTrue(TEXT("Locked at 2:1 with the width fixed"), One.bOverrideAspectRatio && One.AspectRatio == 2.f && One.bOverrideWidth && !One.bOverrideHeight);
	TestTrue(TEXT("...and the size stays"), One.Apply(FVector2D(10.0, 10.0)).Equals(Before));
	Limits->Set(ELimit::Height, 100.f);
	TestTrue(TEXT("A typed height takes over"), One.bOverrideHeight && !One.bOverrideWidth && One.Apply(FVector2D(10.0, 10.0)).Equals(FVector2D(200.0, 100.0)));
	Limits->ToggleRatio();
	TestFalse(TEXT("Unlocked"), One.bOverrideAspectRatio);

	// Only one of two has a limit: neither on nor off.
	Get<FPrismSizeConstraints>(*First, TEXT("Size")).bOverrideMaxWidth = true;
	TestTrue(TEXT("Half on is seen"), !Limits->IsOn(ELimit::MaxWidth).IsSet() && Limits->IsOnAnywhere(ELimit::MaxWidth) && !Limits->GetNumber(ELimit::MaxWidth).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDragHandleTest, "PrismUI.LayoutRow.DragHandle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDragHandleTest::RunTest(const FString& Parameters)
{
	TOptional<float> Value = 4.5f;
	int32 Begun = 0;
	int32 Ended = 0;
	const TSharedRef<FPrismNumberBoxArgs> Args = MakeShared<FPrismNumberBoxArgs>();
	Args->Min = 0.f;
	Args->Value = TAttribute<TOptional<float>>::CreateLambda([&Value]() { return Value; });
	Args->Begin = [&Begun]() { ++Begun; };
	Args->End = [&Ended]() { ++Ended; };
	Args->Set = [&Value](float Number) { Value = Number; };
	const TSharedRef<SPrismDragHandle> Handle = SNew(SPrismDragHandle, Args)[SNullWidget::NullWidget];

	const auto MakeEvent = [](float Moved, const FModifierKeysState& Keys)
	{
		return FPointerEvent(0, FVector2D(Moved, 0.f), FVector2D::ZeroVector, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, Keys);
	};
	const FModifierKeysState None;
	const FModifierKeysState Shift(true, false, false, false, false, false, false, false, false);
	const FModifierKeysState Ctrl(false, false, true, false, false, false, false, false, false);
	const FGeometry Geometry;
	const auto Press = [&]() { return Handle->OnMouseButtonDown(Geometry, MakeEvent(0.f, None)).IsEventHandled(); };
	const auto Move = [&](float Moved, const FModifierKeysState& Keys) { Handle->OnMouseMove(Geometry, MakeEvent(Moved, Keys)); };
	const auto Release = [&]() { Handle->OnMouseButtonUp(Geometry, MakeEvent(0.f, None)); };

	Move(5.f, None);
	TestEqual(TEXT("Moving over it changes nothing"), Value.Get(-1.f), 4.5f);
	Press();
	Release();
	TestTrue(TEXT("A click is no change"), Begun == 0 && Ended == 0 && Value.Get(-1.f) == 4.5f);

	Press();
	Move(3.f, None);
	TestEqual(TEXT("A step for each pixel"), Value.Get(-1.f), 7.5f);
	Move(1.f, Shift);
	TestEqual(TEXT("Ten with Shift"), Value.Get(-1.f), 17.5f);
	Move(-5.f, Ctrl);
	TestEqual(TEXT("A tenth with Ctrl"), Value.Get(-1.f), 17.f, 0.001f);
	Move(-100.f, None);
	TestEqual(TEXT("Not below the least"), Value.Get(-1.f), 0.f);
	Move(2.f, None);
	TestEqual(TEXT("...and back from there at once"), Value.Get(-1.f), 2.f, 0.001f);
	Release();
	TestTrue(TEXT("The whole drag is one edit"), Begun == 1 && Ended == 1);
	Move(9.f, None);
	TestEqual(TEXT("After it the mouse moves alone"), Value.Get(-1.f), 2.f, 0.001f);

	Value.Reset();
	TestFalse(TEXT("Without a number there is nothing to drag"), Press());
	return true;
}

#endif
