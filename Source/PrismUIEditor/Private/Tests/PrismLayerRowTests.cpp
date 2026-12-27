// The rows of fills, strokes, shadows and states in the Details panel: what they show, what they write, and that a search finds what they hide.

#include "Editor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/DragAndDrop.h"
#include "IDetailTreeNode.h"
#include "IDetailsView.h"
#include "IPropertyRowGenerator.h"
#include "Layers/PrismLayerList.h"
#include "Layers/PrismStrokeSides.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "States/PrismStateParts.h"
#include "Styles/PrismStyleAsset.h"
#include "TickableEditorObject.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/IToolTip.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismLayerRowTestsPrivate
{
	using FNodes = TArray<TSharedRef<IDetailTreeNode>>;

	const FString OpenTip(TEXT("The layer's other settings"));
	const FString DeleteTip(TEXT("Delete this layer"));
	const FString AddTip(TEXT("Add a layer"));
	const FString EyeTip(TEXT("Show or hide this layer"));
	const FString ChangeTip(TEXT("Change this in this state. It starts as it is in Normal."));

	template <typename AssetType>
	AssetType* Make()
	{
		return NewObject<AssetType>(GetTransientPackage(), NAME_None, RF_Transactional);
	}

	TSharedRef<IPropertyRowGenerator> Generate(const TArray<UObject*>& Objects)
	{
		const TSharedRef<IPropertyRowGenerator> Generator =
			FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		Generator->SetObjects(Objects);
		return Generator;
	}

	/** The rows a person sees, or with bHidden all there are. */
	void Collect(const FNodes& Nodes, bool bHidden, FNodes& OutNodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			OutNodes.Add(Node);
			FNodes Children;
			Node->GetChildren(Children, bHidden);
			Collect(Children, bHidden, OutNodes);
		}
	}

	/** The property's rows, in the order of the panel. Owner tells apart members with the same name. */
	FNodes Find(IPropertyRowGenerator& Generator, const UStruct* Owner, const TCHAR* Property, bool bHidden = false)
	{
		FNodes All;
		Collect(Generator.GetRootTreeNodes(), bHidden, All);
		return All.FilterByPredicate([Owner, Property](const TSharedRef<IDetailTreeNode>& Node)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FProperty* Found = Handle.IsValid() ? Handle->GetProperty() : nullptr;
			return Found && Found->GetFName() == Property && Found->GetOwnerStruct() == Owner && Handle->GetIndexInArray() == INDEX_NONE;
		});
	}

	FNodes GetLayers(const TSharedRef<IDetailTreeNode>& Array)
	{
		FNodes Layers;
		Array->GetChildren(Layers);
		return Layers;
	}

	FString GetText(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == TEXT("STextBlock"))
		{
			return StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString();
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			const FString Text = GetText(Children->GetChildAt(Index));
			if (!Text.IsEmpty())
			{
				return Text;
			}
		}
		return FString();
	}

	/** A button that says this, on it or in its tooltip. */
	TSharedPtr<SButton> FindButton(const TSharedRef<SWidget>& Widget, const FString& Label)
	{
		if (Widget->GetType() == TEXT("SButton"))
		{
			const TSharedPtr<IToolTip> Tip = Widget->GetToolTip();
			if (GetText(Widget) == Label || (Tip.IsValid() && GetText(Tip->AsWidget()) == Label))
			{
				return StaticCastSharedRef<SButton>(Widget);
			}
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SButton> Found = FindButton(Children->GetChildAt(Index), Label))
			{
				return Found;
			}
		}
		return nullptr;
	}

	/** One layer's row, without keeping it: a row that outlives its deleted layer asks for values that are gone. */
	TSharedPtr<IDetailTreeNode> GetLayer(const TSharedRef<IDetailTreeNode>& Array, int32 Row)
	{
		const FNodes Layers = GetLayers(Array);
		return Layers.IsValidIndex(Row) ? TSharedPtr<IDetailTreeNode>(Layers[Row]) : nullptr;
	}

	/** Makes the row as the panel does and presses one of its buttons. */
	bool Press(TSharedPtr<IDetailTreeNode> Row, const FString& Label)
	{
		if (!Row.IsValid())
		{
			return false;
		}
		const FNodeWidgets Widgets = Row->CreateNodeWidgets();
		Row.Reset();
		for (const TSharedPtr<SWidget>& Part : { Widgets.WholeRowWidget, Widgets.ValueWidget })
		{
			if (Part.IsValid())
			{
				Part->SlatePrepass(1.f);
				if (const TSharedPtr<SButton> Button = FindButton(Part.ToSharedRef(), Label))
				{
					Button->SimulateClick();
					FTickableEditorObject::TickObjects(0.f);
					FTickableEditorObject::TickObjects(0.f);
					return true;
				}
			}
		}
		return false;
	}

	/** The texts a person can see in the panel. */
	void CollectTexts(const TSharedRef<SWidget>& Widget, TSet<FString>& OutTexts)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->GetType() == TEXT("STextBlock"))
		{
			OutTexts.Add(StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString());
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			CollectTexts(Children->GetChildAt(Index), OutTexts);
		}
	}

	/** Every widget of a type, in the order of the tree. */
	void CollectWidgets(const TSharedRef<SWidget>& Widget, const FName Type, TArray<TSharedRef<SWidget>>& OutWidgets)
	{
		if (Widget->GetType() == Type)
		{
			OutWidgets.Add(Widget);
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			CollectWidgets(Children->GetChildAt(Index), Type, OutWidgets);
		}
	}

	FPrismStroke MakeStroke(float Width, FName Token = NAME_None)
	{
		FPrismStroke Stroke;
		Stroke.Width.Value = Width;
		Stroke.Width.Token = Token;
		return Stroke;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStrokeSidesTest, "PrismUI.LayerRow.StrokeSides",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismStrokeSidesTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const FName Token(TEXT("Border.Thick"));
	FPrismStroke Stroke = MakeStroke(3.f, Token);
	TestTrue(TEXT("One width: every side"), PrismStrokeSides::Get(Stroke) == EPrismStrokeSides::All);

	PrismStrokeSides::Set(Stroke, EPrismStrokeSides::Bottom);
	TestTrue(TEXT("Bottom only"), PrismStrokeSides::Get(Stroke) == EPrismStrokeSides::Bottom && Stroke.SideWidths == FMargin(0.f, 0.f, 0.f, 3.f));
	TestTrue(TEXT("...with the token, and only there"), Stroke.SideWidthTokens.Bottom == Token && Stroke.SideWidthTokens.Left.IsNone() && Stroke.SideWidthTokens.Top.IsNone() && Stroke.SideWidthTokens.Right.IsNone());

	Stroke.SideWidths.Bottom = 5.f;
	Stroke.SideWidthTokens.Bottom = NAME_None;
	PrismStrokeSides::Set(Stroke, EPrismStrokeSides::Left);
	TestTrue(TEXT("The width moves to the other side"), PrismStrokeSides::Get(Stroke) == EPrismStrokeSides::Left && Stroke.SideWidths == FMargin(5.f, 0.f, 0.f, 0.f));

	PrismStrokeSides::Set(Stroke, EPrismStrokeSides::Custom);
	TestTrue(TEXT("Custom from one side keeps the widths"), Stroke.SideWidths == FMargin(5.f, 0.f, 0.f, 0.f));
	PrismStrokeSides::Set(Stroke, EPrismStrokeSides::All);
	TestTrue(TEXT("Back to all sides, with that width"), !Stroke.bPerSideWidth && Stroke.Width.Value == 5.f && Stroke.Width.Token.IsNone());

	PrismStrokeSides::Set(Stroke, EPrismStrokeSides::Custom);
	TestTrue(TEXT("Custom from all sides starts with the same width on each"), Stroke.bPerSideWidth && Stroke.SideWidths == FMargin(5.f));
	Stroke.SideWidths = FMargin(1.f, 2.f, 0.f, 0.f);
	TestTrue(TEXT("Two sides are custom"), PrismStrokeSides::Get(Stroke) == EPrismStrokeSides::Custom);

	// Through the panel's handles: each stroke with its own width, and one undo step.
	const TStrongObjectPtr<UPrismShapeStyle> First(Make<UPrismShapeStyle>());
	const TStrongObjectPtr<UPrismShapeStyle> Second(Make<UPrismShapeStyle>());
	First->Appearance.Strokes = { MakeStroke(1.f) };
	Second->Appearance.Strokes = { MakeStroke(4.f) };
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ First.Get(), Second.Get() });
	const FNodes Lists = Find(*Generator, FPrismShapeAppearance::StaticStruct(), TEXT("Strokes"));
	if (!TestEqual(TEXT("The strokes have a list"), Lists.Num(), 1) || !TestEqual(TEXT("...with the stroke"), GetLayers(Lists[0]).Num(), 1))
	{
		return false;
	}
	const TSharedRef<IPropertyHandle> Handle = GetLayers(Lists[0])[0]->CreatePropertyHandle().ToSharedRef();
	PrismStrokeSides::Write(Handle, EPrismStrokeSides::Top);
	TestTrue(TEXT("Both strokes are on top, each as wide as it was"),
		First->Appearance.Strokes[0].SideWidths == FMargin(0.f, 1.f, 0.f, 0.f) && Second->Appearance.Strokes[0].SideWidths == FMargin(0.f, 4.f, 0.f, 0.f));
	TestTrue(TEXT("...and read as one choice"), PrismStrokeSides::Read(*Handle) == EPrismStrokeSides::Top);
	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo takes it back"), !First->Appearance.Strokes[0].bPerSideWidth && !Second->Appearance.Strokes[0].bPerSideWidth);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStatePartsTest, "PrismUI.LayerRow.StateParts",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismStatePartsTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const TStrongObjectPtr<UPrismInteractiveStyle> First(Make<UPrismInteractiveStyle>());
	const TStrongObjectPtr<UPrismInteractiveStyle> Second(Make<UPrismInteractiveStyle>());
	First->Look = Second->Look = FPrismInteractiveLook();
	First->Look.Normal.Shape.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
	Second->Look.Normal.Shape.Fills = { FPrismFill(FPrismColor(FLinearColor::Green)), FPrismFill(FPrismColor(FLinearColor::Blue)) };
	First->Look.Normal.Shape.Opacity = 0.5f;
	First->Look.Hovered.Opacity = 0.25f;
	TestFalse(TEXT("A new state changes nothing"), PrismStateParts::ChangesAnything(First->Look.Hovered));

	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ First.Get(), Second.Get() });
	const FNodes States = Find(*Generator, FPrismInteractiveLook::StaticStruct(), TEXT("Hovered"), /*bHidden*/ true);
	if (!TestEqual(TEXT("Hovered has a row"), States.Num(), 1))
	{
		return false;
	}
	const TSharedRef<IPropertyHandle> Hovered = States[0]->CreatePropertyHandle().ToSharedRef();
	PrismStateParts::TurnOn(Hovered, EPrismLookPart::Fills);
	TestTrue(TEXT("Each object's fills start as in its own Normal"), First->Look.Hovered.bOverrideFills && First->Look.Hovered.Fills.Num() == 1 && Second->Look.Hovered.Fills.Num() == 2
		&& First->Look.Hovered.Fills[0].Color.Value == FLinearColor::Red && Second->Look.Hovered.Fills[1].Color.Value == FLinearColor::Blue);
	TestTrue(TEXT("The state changes something now"), PrismStateParts::ChangesAnything(First->Look.Hovered) && PrismStateParts::IsOn(*Hovered, EPrismLookPart::Fills));
	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo takes it back"), !First->Look.Hovered.bOverrideFills && First->Look.Hovered.Fills.IsEmpty() && !Second->Look.Hovered.bOverrideFills);

	PrismStateParts::TurnOn(Hovered, EPrismLookPart::Opacity);
	TestEqual(TEXT("A value from before is kept"), First->Look.Hovered.Opacity, 0.25f);
	PrismStateParts::TurnOff(Hovered, EPrismLookPart::Opacity);
	TestTrue(TEXT("Turned off, the value stays for the next time"), !First->Look.Hovered.bOverrideOpacity && First->Look.Hovered.Opacity == 0.25f);

	FPrismLookOverride Added;
	Added.AddedStrokes.AddDefaulted();
	TestTrue(TEXT("A stroke added on top is a change"), PrismStateParts::ChangesAnything(Added));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayerListTest, "PrismUI.LayerRow.Layers",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismLayerListTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const TStrongObjectPtr<UPrismShapeStyle> Style(Make<UPrismShapeStyle>());
	Style->Appearance = FPrismShapeAppearance();
	Style->Appearance.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ Style.Get() });
	const auto GetFills = [&Generator]() { return Find(*Generator, FPrismShapeAppearance::StaticStruct(), TEXT("Fills")); };
	const auto GetTypes = [&Generator]() { return Find(*Generator, FPrismFill::StaticStruct(), TEXT("Type")).Num(); };
	if (!TestEqual(TEXT("The fills have a list"), GetFills().Num(), 1) || !TestEqual(TEXT("...with one layer"), GetLayers(GetFills()[0]).Num(), 1))
	{
		return false;
	}

	TestEqual(TEXT("A layer starts closed"), GetTypes(), 0);
	TestTrue(TEXT("It has an arrow"), Press(GetLayers(GetFills()[0])[0], OpenTip));
	TestEqual(TEXT("...that opens its settings"), GetTypes(), 1);
	Press(GetLayers(GetFills()[0])[0], OpenTip);
	TestEqual(TEXT("...and closes them"), GetTypes(), 0);

	TestTrue(TEXT("It has an eye"), Press(GetLayers(GetFills()[0])[0], EyeTip));
	TestFalse(TEXT("...that hides it"), Style->Appearance.Fills[0].bVisible);

	TestTrue(TEXT("The list has a plus"), Press(GetFills()[0], AddTip));
	TestEqual(TEXT("...that adds a layer"), Style->Appearance.Fills.Num(), 2);
	if (TestEqual(TEXT("...with a row"), GetLayers(GetFills()[0]).Num(), 2))
	{
		const auto GetIndex = [&](int32 Row) { return GetLayers(GetFills()[0])[Row]->CreatePropertyHandle()->GetIndexInArray(); };
		TestTrue(TEXT("...above the older one: the fill drawn last is on top"), GetIndex(0) == 1 && GetIndex(1) == 0);
		TestTrue(TEXT("A layer has a bin"), Press(GetLayer(GetFills()[0], 0), DeleteTip));
		TestTrue(TEXT("...that deletes that one"), Style->Appearance.Fills.Num() == 1 && !Style->Appearance.Fills[0].bVisible);
		TestEqual(TEXT("...and its row"), GetLayers(GetFills()[0]).Num(), 1);
	}

	// Dragging: what is above in the panel is after in the array.
	const auto MakeFill = [](const FLinearColor& Color) { return FPrismFill(FPrismColor(Color)); };
	const auto GetOrder = [&Style]()
	{
		return FString::JoinBy(Style->Appearance.Fills, TEXT(""), [](const FPrismFill& Fill)
		{
			return FString(Fill.Color.Value == FLinearColor::Red ? TEXT("R") : Fill.Color.Value == FLinearColor::Green ? TEXT("G") : TEXT("B"));
		});
	};
	Style->Appearance.Fills = { MakeFill(FLinearColor::Red), MakeFill(FLinearColor::Green), MakeFill(FLinearColor::Blue) };
	Generator->SetObjects({ Style.Get() });
	const auto MoveRow = [&](int32 Row, int32 Target, EItemDropZone Zone)
	{
		const FNodes Rows = GetLayers(GetFills()[0]);
		const bool bMoved = FPrismLayerList::Move(Rows[Row]->CreatePropertyHandle().ToSharedRef(), Rows[Target]->CreatePropertyHandle().ToSharedRef(), Zone);
		FTickableEditorObject::TickObjects(0.f);
		FTickableEditorObject::TickObjects(0.f);
		return bMoved;
	};
	TestTrue(TEXT("The top row goes under the bottom one"), MoveRow(0, 2, EItemDropZone::BelowItem));
	TestEqual(TEXT("...and is drawn first"), GetOrder(), FString(TEXT("BRG")));
	TestTrue(TEXT("The bottom row goes between the others"), MoveRow(2, 1, EItemDropZone::AboveItem));
	TestEqual(TEXT("...and is drawn between them"), GetOrder(), FString(TEXT("RBG")));
	TestTrue(TEXT("The bottom row goes above the top one"), MoveRow(2, 0, EItemDropZone::AboveItem));
	TestEqual(TEXT("...and is drawn last"), GetOrder(), FString(TEXT("BGR")));
	TestFalse(TEXT("Under the row above it there is nothing to move"), MoveRow(1, 0, EItemDropZone::BelowItem));
	TestEqual(TEXT("Every layer still has its row"), GetLayers(GetFills()[0]).Num(), 3);
	GEditor->UndoTransaction();
	TestEqual(TEXT("One undo takes a move back"), GetOrder(), FString(TEXT("RBG")));

	Style->Appearance.Shadows = { FPrismShadow(), FPrismShadow() };
	Style->Appearance.Shadows[0].Blur = 77.f;
	Generator->SetObjects({ Style.Get() });
	const auto GetShadows = [&Generator]() { return Find(*Generator, FPrismShapeAppearance::StaticStruct(), TEXT("Shadows")); };
	TestEqual(TEXT("The first shadow is the top one, so its row is first"), GetLayers(GetShadows()[0])[0]->CreatePropertyHandle()->GetIndexInArray(), 0);
	TestTrue(TEXT("The shadows have a plus"), Press(GetShadows()[0], AddTip));
	TestTrue(TEXT("...that adds one on top too"), Style->Appearance.Shadows.Num() == 3 && Style->Appearance.Shadows[1].Blur == 77.f);

	// Every setting of a layer is somewhere: a new member of these structs must not get lost.
	Style->Appearance.Strokes.AddDefaulted();
	Style->Appearance.Shadows.AddDefaulted();
	Generator->SetObjects({ Style.Get() });
	// In the layer's own line, edited in the gradient window, or behind a control that writes several at once.
	const TSet<FName> Elsewhere = { TEXT("bVisible"), TEXT("Stops"), TEXT("bOverrideCornerRadius"), TEXT("bPerSideWidth"), TEXT("SideWidths"), TEXT("SideWidthTokens"),
		TEXT("Dash"), TEXT("Gap"), TEXT("Paint"), TEXT("bPerSideColor") };
	for (const UScriptStruct* Struct : { FPrismFill::StaticStruct(), FPrismStroke::StaticStruct(), FPrismShadow::StaticStruct() })
	{
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			const bool bInShadowLine = Struct == FPrismShadow::StaticStruct() && (It->GetFName() == TEXT("Type") || It->GetFName() == TEXT("Color"));
			if (It->HasAnyPropertyFlags(CPF_Edit) && !Elsewhere.Contains(It->GetFName()) && !bInShadowLine)
			{
				TestTrue(*FString::Printf(TEXT("%s of %s has a row"), *It->GetName(), *Struct->GetName()), !Find(*Generator, Struct, *It->GetName(), /*bHidden*/ true).IsEmpty());
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStateTabTest, "PrismUI.LayerRow.StateTabs",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismStateTabTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const TStrongObjectPtr<UPrismInteractiveStyle> Style(Make<UPrismInteractiveStyle>());
	Style->Look = FPrismInteractiveLook();
	Style->Look.Normal.Shape.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
	const TSharedRef<IPropertyRowGenerator> Generator = Generate({ Style.Get() });
	const UStruct* Look = FPrismInteractiveLook::StaticStruct();
	const auto IsShown = [&Generator, Look](const TCHAR* State) { return !Find(*Generator, Look, State).IsEmpty(); };
	if (!TestTrue(TEXT("Only Normal is there at first"), IsShown(TEXT("Normal")) && !IsShown(TEXT("Hovered")) && !IsShown(TEXT("Loading"))))
	{
		return false;
	}
	TestTrue(TEXT("There is a tab for Hovered"), Press(Find(*Generator, Look, TEXT("Normal"))[0], TEXT("Hovered")));
	if (!TestTrue(TEXT("...that shows it instead"), !IsShown(TEXT("Normal")) && IsShown(TEXT("Hovered"))))
	{
		return false;
	}

	const auto GetFills = [&Generator]() { return Find(*Generator, FPrismLookOverride::StaticStruct(), TEXT("Fills")); };
	if (TestEqual(TEXT("An unchanged part has a row"), GetFills().Num(), 1))
	{
		TestTrue(TEXT("...with a plus"), Press(GetFills()[0], ChangeTip));
		TestTrue(TEXT("...that changes it in this state"), Style->Look.Hovered.bOverrideFills && Style->Look.Hovered.Fills.Num() == 1);
		TestTrue(TEXT("...and shows its layer"), GetFills().Num() == 1 && GetLayers(GetFills()[0]).Num() == 1);
		GEditor->UndoTransaction();
		FTickableEditorObject::TickObjects(0.f);
		FTickableEditorObject::TickObjects(0.f);
		TestTrue(TEXT("An undo brings the unchanged row back"), GetFills().Num() == 1 && GetLayers(GetFills()[0]).IsEmpty());
	}
	Press(Find(*Generator, Look, TEXT("Hovered"))[0], TEXT("Normal"));
	TestTrue(TEXT("Back to Normal"), IsShown(TEXT("Normal")) && !IsShown(TEXT("Hovered")));
	return true;
}

/** The panel makes its rows only while it is drawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayerSearchTest, "PrismUI.LayerRow.Search",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismLayerSearchTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const FVector2D Size(500.0, 900.0);
	const TStrongObjectPtr<UPrismInteractiveStyle> Style(Make<UPrismInteractiveStyle>());
	Style->Look = FPrismInteractiveLook();
	Style->Look.Disabled.AddedStrokes.AddDefaulted();
	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	const TSharedRef<IDetailsView> View = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(Args);
	View->SetObject(Style.Get());
	const TSharedRef<SWindow> Window = SNew(SWindow).ClientSize(Size).ActivationPolicy(EWindowActivationPolicy::Never)[View];
	FSlateApplication::Get().AddWindow(Window);
	const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>(GetTransientPackage()));
	Target->InitAutoFormat(static_cast<int32>(Size.X), static_cast<int32>(Size.Y));
	const auto Show = [&View, &Target, Size]()
	{
		// A row that comes or goes makes the panel lay itself out again on its next tick.
		constexpr int32 Frames = 4;
		FWidgetRenderer* Renderer = new FWidgetRenderer(/*bUseGammaCorrection*/ true);
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			FSlateApplication::Get().Tick();
			Renderer->DrawWidget(Target.Get(), View, 1.f, Size, 0.f);
			FlushRenderingCommands();
		}
		BeginCleanup(Renderer);
		TSet<FString> Texts;
		CollectTexts(View, Texts);
		return Texts;
	};

	const FString Setting(TEXT("Position"));
	const TSet<FString> Before = Show();
	TestTrue(TEXT("The tabs are there"), Before.Contains(TEXT("Hovered")) && Before.Contains(TEXT("Disabled")));
	TestFalse(TEXT("A stroke's setting in a closed state is not"), Before.Contains(Setting));
	View->SetSearchText(FText::FromString(Setting));
	const TSet<FString> Found = Show();
	TestTrue(TEXT("A search finds it, under the name of its state"), Found.Contains(Setting) && Found.Contains(TEXT("Disabled")));
	TestFalse(TEXT("...and leaves out the states without it"), Found.Contains(TEXT("Hovered")));
	View->SetSearchText(FText::GetEmpty());
	const TSet<FString> After = Show();
	TestTrue(TEXT("Without the search everything is as before"), After.Contains(TEXT("Hovered")) && !After.Contains(Setting));
	FSlateApplication::Get().DestroyWindowImmediately(Window);
	return true;
}

/** Drags every layer to every place with the panel's own handle, as the mouse does. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayerDragTest, "PrismUI.LayerRow.Drag",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismLayerDragTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayerRowTestsPrivate;
	const FVector2D Size(500.0, 600.0);
	const TArray<FLinearColor> Colors = { FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue, FLinearColor::White };
	const TStrongObjectPtr<UPrismShapeStyle> Style(Make<UPrismShapeStyle>());
	Style->Appearance = FPrismShapeAppearance();
	Style->Appearance.Fills.Reset();
	for (const FLinearColor& Color : Colors)
	{
		Style->Appearance.Fills.Add(FPrismFill(FPrismColor(Color)));
	}
	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	const TSharedRef<IDetailsView> View = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(Args);
	View->SetObject(Style.Get());
	const TSharedRef<SWindow> Window = SNew(SWindow).ClientSize(Size).ActivationPolicy(EWindowActivationPolicy::Never)[View];
	FSlateApplication::Get().AddWindow(Window);
	const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>(GetTransientPackage()));
	Target->InitAutoFormat(static_cast<int32>(Size.X), static_cast<int32>(Size.Y));

	/** The colours in the order of the panel: the array's last fill is the first row. */
	const auto GetOrder = [&Style, &Colors]()
	{
		TArray<int32> Order;
		for (int32 Index = Style->Appearance.Fills.Num() - 1; Index >= 0; --Index)
		{
			Order.Add(Colors.IndexOfByKey(Style->Appearance.Fills[Index].Color.Value));
		}
		return Order;
	};
	const auto GetRows = [&View, &Target, Size]()
	{
		constexpr int32 Frames = 3;
		FWidgetRenderer* Renderer = new FWidgetRenderer(/*bUseGammaCorrection*/ true);
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			FSlateApplication::Get().Tick();
			Renderer->DrawWidget(Target.Get(), View, 1.f, Size, 0.f);
			FlushRenderingCommands();
		}
		BeginCleanup(Renderer);
		TArray<TSharedRef<SWidget>> Rows;
		CollectWidgets(View, TEXT("SDetailSingleItemRow"), Rows);
		return Rows.FilterByPredicate([](const TSharedRef<SWidget>& Row)
		{
			TArray<TSharedRef<SWidget>> Handles;
			CollectWidgets(Row, TEXT("SArrayRowHandle"), Handles);
			return !Handles.IsEmpty();
		});
	};

	const int32 Num = Colors.Num();
	for (int32 From = 0; From < Num; ++From)
	{
		for (int32 To = 0; To < Num; ++To)
		{
			// Near the edges and on both sides of the middle.
			for (const float Height : { 0.1f, 0.4f, 0.6f, 0.9f })
			{
				const TArray<TSharedRef<SWidget>> Rows = GetRows();
				if (!TestEqual(TEXT("Every layer has a row that can be dragged"), Rows.Num(), Num))
				{
					FSlateApplication::Get().DestroyWindowImmediately(Window);
					return false;
				}
				TArray<int32> Expected = GetOrder();
				const FString Before = FString::JoinBy(Expected, TEXT(""), [](int32 Color) { return FString::FromInt(Color); });
				const int32 Moved = Expected[From];
				const int32 Gap = Height < 0.5f ? To : To + 1;
				Expected.RemoveAt(From);
				Expected.Insert(Moved, From < Gap ? Gap - 1 : Gap);

				const FGeometry Geometry = Rows[To]->GetTickSpaceGeometry();
				const FVector2f Position = Geometry.LocalToAbsolute(FVector2f(Geometry.GetLocalSize().X * 0.5f, Geometry.GetLocalSize().Y * Height));
				const FPointerEvent Mouse(0, Position, Position, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
				TArray<TSharedRef<SWidget>> Handles;
				CollectWidgets(Rows[From], TEXT("SArrayRowHandle"), Handles);
				const TSharedPtr<FDragDropOperation> Operation = Handles[0]->OnDragDetected(Geometry, Mouse).GetDragDropContent();
				if (!TestTrue(TEXT("The handle starts a drag"), Operation.IsValid()))
				{
					continue;
				}
				const FDragDropEvent Event(Mouse, Operation);
				Rows[To]->OnDragOver(Geometry, Event);
				Rows[To]->OnDrop(Geometry, Event);
				const FString After = FString::JoinBy(GetOrder(), TEXT(""), [](int32 Color) { return FString::FromInt(Color); });
				TestEqual(*FString::Printf(TEXT("%s: row %d dropped at %.0f %% of row %d"), *Before, From, Height * 100.f, To), After,
					FString::JoinBy(Expected, TEXT(""), [](int32 Color) { return FString::FromInt(Color); }));
			}
		}
	}
	FSlateApplication::Get().DestroyWindowImmediately(Window);
	return true;
}

#endif
