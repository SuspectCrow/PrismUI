#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Editor/TransBuffer.h"
#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientDesigner.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientLine.h"
#include "Gradient/SPrismGradientLine.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Rendering/PrismShapeDesc.h"
#include "Styles/PrismGradientPreset.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintEditor.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismShape.h"
#include "Widgets/SWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismGradientLineTestsPrivate
{
	constexpr double Near = 0.05;
	const FVector2D BoxSize(300.0, 170.0);
	const FVector2D Middle(0.5, 0.5);

	/** A Prism Shape's own look is protected: tests reach it by its property. */
	FPrismShapeAppearance& GetLook(UPrismShape& Shape)
	{
		return *FindFProperty<FStructProperty>(UPrismShape::StaticClass(), TEXT("Appearance"))->ContainerPtrToValuePtr<FPrismShapeAppearance>(&Shape);
	}

	TSharedPtr<IPropertyHandle> FindStruct(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, const UScriptStruct* Struct)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FStructProperty* Property = Handle.IsValid() && Handle->IsValidHandle() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
			if (Property && Property->Struct == Struct)
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			if (const TSharedPtr<IPropertyHandle> Found = FindStruct(Children, Struct))
			{
				return Found;
			}
		}
		return nullptr;
	}

	/** A shape with one gradient fill, a session on it, and the line over a surface twice the shape's size. */
	struct FLineScene
	{
		TStrongObjectPtr<UPrismShape> Shape;
		TSharedPtr<IPropertyRowGenerator> Generator;
		TSharedPtr<FPrismGradientEditSession> Session;
		TSharedPtr<SPrismGradientLine> Line;
		FGeometry Surface = FGeometry::MakeRoot(FVector2f(BoxSize * 2.0), FSlateLayoutTransform());
		FGeometry Widget = Surface.MakeChild(FVector2f(BoxSize), FSlateLayoutTransform(FVector2f(BoxSize * 0.5)));
		FVector2f Last = FVector2f::ZeroVector;

		explicit FLineScene(const FPrismFill& Fill)
			: Shape(NewObject<UPrismShape>(GetTransientPackage(), NAME_None, RF_Transactional))
		{
			GetLook(*Shape).Fills = { Fill };
			Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
			Generator->SetObjects({ Shape.Get() });
			const TSharedPtr<IPropertyHandle> Handle = FindStruct(Generator->GetRootTreeNodes(), FPrismFill::StaticStruct());
			if (!Handle.IsValid())
			{
				return;
			}
			Session = MakeShared<FPrismGradientEditSession>(Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
				Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)), Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)),
				Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken)));
			Session->Attach();
			SAssignNew(Line, SPrismGradientLine)
				.Session_Lambda([this]() { return Session; })
				.Box_Lambda([this]() { return PrismGradientDesigner::MakeBox(*Session, Widget, Surface); })
				.SurfaceSize(BoxSize * 2.0);
		}

		const FPrismFill& GetFill() const { return GetLook(*Shape).Fills[0]; }

		FPointerEvent MakeEvent(const FVector2D& Point, bool bShift = false)
		{
			const FVector2f From = Last;
			Last = FVector2f(Point);
			return FPointerEvent(0, Last, From, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f,
				FModifierKeysState(bShift, false, false, false, false, false, false, false, false));
		}
		bool Press(const FVector2D& Point) { return Line->OnMouseButtonDown(Surface, MakeEvent(Point)).IsEventHandled(); }
		void Move(const FVector2D& Point, bool bShift = false) { Line->OnMouseMove(Surface, MakeEvent(Point, bShift)); }
		void Release() { Line->OnMouseButtonUp(Surface, MakeEvent(FVector2D(Last))); }
		EMouseCursor::Type GetCursor(const FVector2D& Point) { return Line->OnCursorQuery(Surface, MakeEvent(Point)).GetCursorType(); }
		void Drag(const FVector2D& From, const FVector2D& To, bool bShift = false)
		{
			Press(From);
			// Past the distance that makes it a drag, and there in two steps.
			Move((From + To) * 0.5, bShift);
			Move(To, bShift);
			Release();
		}
	};

	FPrismFill MakeFill(EPrismFillType Type, float Angle)
	{
		FPrismFill Fill;
		Fill.Type = Type;
		Fill.Angle = Angle;
		Fill.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(0.5f, FPrismColor(FLinearColor::Green)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::Blue)) };
		return Fill;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientLineMathTest, "PrismUI.Gradient.LineMath",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismGradientLineMathTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientLineTestsPrivate;

	// The points are where the renderer has these positions.
	FPrismGradientShape Shape;
	Shape.Center = FVector2D(0.3, 0.6);
	Shape.Radius = FVector2D(0.4, 0.7);
	for (const EPrismGradientType Type : { EPrismGradientType::Linear, EPrismGradientType::Radial, EPrismGradientType::Angular })
	{
		Shape.Type = Type;
		for (const float Angle : { 0.f, 37.f, 90.f, 200.f, 315.f })
		{
			Shape.Angle = Angle;
			FPrismPaint Paint;
			Paint.AngleDegrees = Angle;
			Paint.Center = FVector2f(Shape.Center);
			Paint.Radius = FVector2f(Shape.Radius);
			for (const float Position : { 0.1f, 0.5f, 0.9f })
			{
				const FVector2D Point = PrismGradientLine::GetPoint(Shape, BoxSize, FVector2D(0.2, 0.9), Position);
				const float Drawn = Type == EPrismGradientType::Linear ? Paint.LinearT(FVector2f(Point), FVector2f(BoxSize))
					: Type == EPrismGradientType::Radial ? Paint.RadialT(FVector2f(Point), FVector2f(BoxSize)) : Paint.AngularT(FVector2f(Point), FVector2f(BoxSize));
				const FString Name = FString::Printf(TEXT("Type %d, angle %.0f, position %.1f"), static_cast<int32>(Type), Angle, Position);
				TestNearlyEqual(*(Name + TEXT(" is drawn there")), Drawn, Position, 0.001f);
				TestNearlyEqual(*(Name + TEXT(" is found there")), PrismGradientLine::GetPosition(Shape, BoxSize, Point, Position), Position, 0.001f);
			}
		}
	}
	Shape.Type = EPrismGradientType::Angular;
	Shape.Angle = 0.f;
	const FVector2D JustBeforeUp = Shape.Center * BoxSize + FVector2D(-1.0, -40.0);
	TestTrue(TEXT("A stop at the start of a ring does not jump to its end"), PrismGradientLine::GetPosition(Shape, BoxSize, JustBeforeUp, 0.02f) == 0.f);
	TestTrue(TEXT("...and one near the end stays there"), PrismGradientLine::GetPosition(Shape, BoxSize, JustBeforeUp, 0.9f) > 0.98f);

	// Dragging an end of a linear gradient: it goes to the mouse, the other end and the shares between stay.
	FPrismGradientEdit Before;
	Before.Stops = MakeFill(EPrismFillType::LinearGradient, 90.f).Stops;
	Before.Shape.Angle = 90.f;
	for (const EPrismGradientPart End : { EPrismGradientPart::End, EPrismGradientPart::Start })
	{
		FVector2D Anchor = Middle;
		const bool bLast = End == EPrismGradientPart::End;
		const FVector2D Fixed = PrismGradientLine::GetPoint(Before.Shape, BoxSize, Anchor, bLast ? 0.f : 1.f);
		const FVector2D Target(380.0, -40.0);
		const FPrismGradientEdit After = PrismGradientLine::DragHandle(Before, End, BoxSize, Target, false, false, Anchor);
		const auto GetPoint = [&](int32 Stop) { return PrismGradientLine::GetPoint(After.Shape, BoxSize, Anchor, After.Stops[Stop].Position); };
		const FString Name = bLast ? TEXT("End: ") : TEXT("Start: ");
		TestTrue(*(Name + TEXT("it is at the mouse")), GetPoint(bLast ? 2 : 0).Equals(Target, Near));
		TestTrue(*(Name + TEXT("the other one is where it was")), GetPoint(bLast ? 0 : 2).Equals(Fixed, Near));
		TestTrue(*(Name + TEXT("the middle one is half way")), GetPoint(1).Equals((Target + Fixed) * 0.5, Near));
		TestTrue(*(Name + TEXT("the order stays")), After.Stops[0].Position < After.Stops[1].Position && After.Stops[1].Position < After.Stops[2].Position);
	}
	FVector2D Anchor = Middle;
	const FPrismGradientEdit Snapped = PrismGradientLine::DragHandle(Before, EPrismGradientPart::End, BoxSize, FVector2D(300.0, 40.0), false, true, Anchor);
	TestNearlyEqual(TEXT("With Shift the angle is a multiple of 15"), FMath::Fmod(Snapped.Shape.Angle, 15.f), 0.f, 0.001f);
	TestNotEqual(TEXT("...and turned"), Snapped.Shape.Angle, 90.f);
	Anchor = Middle;
	const FPrismGradientEdit Turned = PrismGradientLine::DragHandle(Before, EPrismGradientPart::Start, BoxSize, FVector2D(150.0, 170.0), true, false, Anchor);
	TestNearlyEqual(TEXT("A preset's line only turns"), Turned.Shape.Angle, 0.f, 0.01f);
	TestTrue(TEXT("...its stops stay"), Turned.Stops[0].Position == 0.f && Turned.Stops[2].Position == 1.f);

	// A box on a zoomed and turned widget.
	FPrismGradientBox Box;
	Box.Size = BoxSize;
	Box.Origin = FVector2D(40.0, 60.0);
	Box.AxisX = FVector2D(1.2, 0.9);
	Box.AxisY = FVector2D(-0.7, 1.1);
	const FVector2D Point(33.0, 71.0);
	TestTrue(TEXT("A turned box goes both ways"), Box.FromSurface(Box.ToSurface(Point)).Equals(Point, 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientLineMouseTest, "PrismUI.Gradient.LineMouse",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismGradientLineMouseTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientLineTestsPrivate;
	if (!TestNotNull(TEXT("Undo is available"), GEditor ? GEditor->Trans.Get() : nullptr))
	{
		return false;
	}
	const auto GetQueue = []() { return GEditor->Trans->GetQueueLength(); };
	{
		FLineScene Scene(MakeFill(EPrismFillType::LinearGradient, 90.f));
		if (!TestTrue(TEXT("Details has the fill"), Scene.Line.IsValid()))
		{
			return false;
		}
		TestTrue(TEXT("The gradient is the shape's"), PrismGradientDesigner::IsOn(*Scene.Session, *Scene.Shape));
		TestFalse(TEXT("...not another shape's"), PrismGradientDesigner::IsOn(*Scene.Session, *NewObject<UPrismShape>()));
		int32 Stop = INDEX_NONE;
		TestTrue(TEXT("Away from the line the designer has the mouse"), Scene.Line->FindPart(FVector2D(300.0, 100.0), Stop) == EPrismGradientPart::None && !Scene.Press(FVector2D(300.0, 100.0)));

		const int32 Queue = GetQueue();
		Scene.Press(Scene.Line->GetSquare(1));
		Scene.Release();
		TestTrue(TEXT("A click selects a stop without an undo step"), Scene.Session->GetView()->Selection.Contains(1) && GetQueue() == Queue);

		const FVector2D Square = Scene.Line->GetSquare(1);
		Scene.Drag(Square, Square + FVector2D(60.0, 0.0));
		TestNearlyEqual(TEXT("A drag moves it along the line"), Scene.GetFill().Stops[1].Position, 0.7f, 0.002f);
		TestEqual(TEXT("...in one undo step"), GetQueue(), Queue + 1);

		const FVector2D End = Scene.Line->GetHandle(EPrismGradientPart::End);
		Scene.Drag(End, End + FVector2D(0.0, -200.0));
		TestTrue(TEXT("Dragging an end turns the gradient"), Scene.GetFill().Angle > 45.f && Scene.GetFill().Angle < 89.f);
		TestTrue(TEXT("...and the end stays under the mouse"), Scene.Line->GetHandle(EPrismGradientPart::End).Equals(End + FVector2D(0.0, -200.0), 0.2));
		TestEqual(TEXT("...in one undo step"), GetQueue(), Queue + 2);
		GEditor->UndoTransaction();
		TestNearlyEqual(TEXT("Undo gives the angle back"), Scene.GetFill().Angle, 90.f, 0.001f);
		GEditor->UndoTransaction();
		TestNearlyEqual(TEXT("...and then the stop"), Scene.GetFill().Stops[1].Position, 0.5f, 0.001f);

		// A click between two stops.
		const FVector2D Quarter = (Scene.Line->GetHandle(EPrismGradientPart::Start) * 3.0 + Scene.Line->GetHandle(EPrismGradientPart::End)) * 0.25;
		Scene.Press(Quarter);
		Scene.Release();
		if (TestEqual(TEXT("A click on the line adds a stop"), Scene.GetFill().Stops.Num(), 4))
		{
			TestNearlyEqual(TEXT("...there"), Scene.GetFill().Stops[1].Position, 0.25f, 0.002f);
			TestTrue(TEXT("...and selects it"), Scene.Session->GetView()->Selection.Indices == TArray<int32>({ 1 }));
		}
		const auto PressDelete = [&Scene]()
		{
			return Scene.Line->OnKeyDown(Scene.Surface, FKeyEvent(EKeys::Delete, FModifierKeysState(), 0, false, 0, 0)).IsEventHandled();
		};
		TestTrue(TEXT("Delete is the line's"), PressDelete());
		TestEqual(TEXT("...and removes the stop"), Scene.GetFill().Stops.Num(), 3);
		Scene.Session->GetView()->Selection.Clear();
		TestTrue(TEXT("Without a selected stop Delete does not reach the designer"), PressDelete());
		TestEqual(TEXT("...and removes nothing"), Scene.GetFill().Stops.Num(), 3);
		GEditor->UndoTransaction();
		GEditor->UndoTransaction();
	}
	{
		FPrismFill Fill = MakeFill(EPrismFillType::RadialGradient, 0.f);
		Fill.Padding.Values = FMargin(20.f, 10.f, 0.f, 0.f);
		FLineScene Scene(Fill);
		const FVector2D Center = Scene.Line->GetHandle(EPrismGradientPart::Center);
		TestTrue(TEXT("The box leaves out the fill's padding"), Center.Equals(BoxSize * 0.5 + (BoxSize + FVector2D(20.0, 10.0)) * 0.5, Near));
		Scene.Drag(Center, Center + FVector2D(28.0, 0.0));
		TestNearlyEqual(TEXT("The centre moves"), Scene.GetFill().Center.X, 0.6, 0.001);
		const FVector2D Bottom = Scene.Line->GetHandle(EPrismGradientPart::RadiusY);
		Scene.Drag(Bottom, Bottom + FVector2D(5.0, 32.0));
		TestTrue(TEXT("The lower handle changes the height alone"), FMath::IsNearlyEqual(Scene.GetFill().Radius.Y, 0.7, 0.001) && Scene.GetFill().Radius.X == 0.5);
		GEditor->UndoTransaction();
		GEditor->UndoTransaction();
		TestTrue(TEXT("Both are undone"), Scene.GetFill().Center == Middle && Scene.GetFill().Radius == Middle);
	}
	{
		FLineScene Scene(MakeFill(EPrismFillType::AngularGradient, 0.f));
		const FVector2D Center = Scene.Line->GetHandle(EPrismGradientPart::Center);
		Scene.Drag(Scene.Line->GetHandle(EPrismGradientPart::Angle), Center + FVector2D(80.0, 3.0), true);
		TestNearlyEqual(TEXT("The start turns, with Shift in steps"), Scene.GetFill().Angle, 90.f, 0.001f);
		TestTrue(TEXT("The first and the last stop are not on top of each other"), FVector2D::Distance(Scene.Line->GetSquare(0), Scene.Line->GetSquare(2)) > 30.0);
		GEditor->UndoTransaction();
	}
	{
		const TStrongObjectPtr<UPrismGradientPreset> Preset(NewObject<UPrismGradientPreset>());
		Preset->Stops = MakeFill(EPrismFillType::LinearGradient, 0.f).Stops;
		FPrismFill Fill = MakeFill(EPrismFillType::LinearGradient, 90.f);
		Fill.Preset = Preset.Get();
		FLineScene Scene(Fill);
		FLineScene Own(MakeFill(EPrismFillType::LinearGradient, 90.f));
		TestTrue(TEXT("A preset's stops have a colour of their own"), Scene.Line->GetStopColor(1) != Own.Line->GetStopColor(1));
		TestTrue(TEXT("...under a mouse that says no"), Scene.GetCursor(Scene.Line->GetSquare(1)) == EMouseCursor::SlashedCircle
			&& Own.GetCursor(Own.Line->GetSquare(1)) == EMouseCursor::Hand);
		const FVector2D End = Scene.Line->GetHandle(EPrismGradientPart::End);
		TestTrue(TEXT("...but not over an end, which turns it"), Scene.GetCursor(End) == EMouseCursor::CardinalCross);
		Scene.Drag(End, BoxSize + FVector2D(0.0, 90.0));
		TestNearlyEqual(TEXT("A preset's gradient turns"), Scene.GetFill().Angle, 180.f, 0.5f);
		const FVector2D Square = Scene.Line->GetSquare(1);
		Scene.Drag(Square, Square + FVector2D(0.0, 40.0));
		TestTrue(TEXT("A click does not light a stop that cannot change"), Scene.Line->GetStopColor(1) == Scene.Line->GetStopColor(0));
		Scene.Session->DetachPreset();
		TestTrue(TEXT("Detached, they look as any other"), Scene.Line->GetStopColor(0) == Own.Line->GetStopColor(0));
		GEditor->UndoTransaction();
		TestTrue(TEXT("...and its stops stay"), Preset->Stops[1].Position == 0.5f && Preset->Stops[2].Position == 1.f && Scene.GetFill().Stops[2].Position == 1.f);
		GEditor->UndoTransaction();
	}
	return true;
}

/** The line in a real designer: there only while the window is open, and exactly over the shape. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientLineDesignerTest, "PrismUI.Gradient.LineInDesigner",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismGradientLineDesignerTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientLineTestsPrivate;
	UAssetEditorSubsystem* Editors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
	Factory->ParentClass = UUserWidget::StaticClass();
	UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), CreatePackage(TEXT("/Temp/PrismDesigner/WBP_GradientLine")),
		TEXT("WBP_GradientLine"), RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
	if (!TestTrue(TEXT("An editor and a Widget Blueprint"), Editors && Blueprint))
	{
		return false;
	}
	UCanvasPanel* Canvas = Blueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	Blueprint->WidgetTree->RootWidget = Canvas;
	UPrismShape* Shape = Blueprint->WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Shape"));
	UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Shape);
	Slot->SetPosition(FVector2D(500.0, 300.0));
	Slot->SetSize(FVector2D(700.0, 400.0));
	GetLook(*Shape).Fills = { MakeFill(EPrismFillType::LinearGradient, 60.f) };
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	Editors->OpenEditorForAsset(Blueprint);
	FWidgetBlueprintEditor* Editor = static_cast<FWidgetBlueprintEditor*>(Editors->FindEditorForAsset(Blueprint, false));
	const FWidgetReference Reference = Editor ? Editor->GetReferenceFromTemplate(Shape) : FWidgetReference();
	const auto Tick = []()
	{
		constexpr int32 Frames = 6;
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			FSlateApplication::Get().Tick();
		}
	};
	const auto FindLine = [Editor]()
	{
		TSharedPtr<SPrismGradientLine> Found;
		const TFunction<void(const TSharedRef<SWidget>&)> Visit = [&Found, &Visit](const TSharedRef<SWidget>& Widget)
		{
			if (Widget->GetType() == TEXT("SPrismGradientLine"))
			{
				Found = StaticCastSharedRef<SPrismGradientLine>(Widget);
				return;
			}
			FChildren* Children = Widget->GetAllChildren();
			for (int32 Index = 0; Index < Children->Num() && !Found.IsValid(); ++Index)
			{
				Visit(Children->GetChildAt(Index));
			}
		};
		if (const TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(Editor->GetToolkitHost()->GetParentWidget()))
		{
			Visit(Window.ToSharedRef());
		}
		return Found;
	};
	if (TestTrue(TEXT("The designer shows the shape"), Reference.GetPreview() != nullptr))
	{
		Editor->SelectWidgets({ Reference }, false);
		Tick();
		const TSharedRef<IPropertyRowGenerator> Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		Generator->SetObjects({ Reference.GetPreview() });
		const TSharedPtr<IPropertyHandle> Handle = FindStruct(Generator->GetRootTreeNodes(), FPrismFill::StaticStruct());
		const TSharedPtr<SPrismGradientLine> Line = FindLine();
		if (TestTrue(TEXT("The line is in the designer"), Line.IsValid()) && TestTrue(TEXT("Details has the fill"), Handle.IsValid()))
		{
			TestTrue(TEXT("...hidden while no gradient window is open"), Line->GetVisibility() == EVisibility::Collapsed);
			const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
				Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)));
			Session->Attach();
			Session->OpenWindow();
			Session->GetView()->Selection.Click(1, false, false);
			Tick();
			TestTrue(TEXT("It shows with the window"), Line->GetVisibility() != EVisibility::Collapsed);
			const FGeometry& Drawn = Reference.GetPreview()->GetCachedWidget()->GetTickSpaceGeometry();
			const FVector2f Expected = Drawn.LocalToAbsolute(Drawn.GetLocalSize() * 0.5f);
			const FVector2D Between = (Line->GetHandle(EPrismGradientPart::Start) + Line->GetHandle(EPrismGradientPart::End)) * 0.5;
			const FVector2f Shown = Line->GetTickSpaceGeometry().LocalToAbsolute(FVector2f(Between));
			TestTrue(FString::Printf(TEXT("Its middle %s is the shape's %s"), *Shown.ToString(), *Expected.ToString()), Shown.Equals(Expected, 1.5f));

			if (const TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(FSlateApplication::Get().GetKeyboardFocusedWidget().IsValid() ? FSlateApplication::Get().GetKeyboardFocusedWidget().ToSharedRef() : Line.ToSharedRef()))
			{
				if (Window != FSlateApplication::Get().FindWidgetWindow(Line.ToSharedRef()))
				{
					FSlateApplication::Get().DestroyWindowImmediately(Window.ToSharedRef());
				}
			}
			Tick();
			TestTrue(TEXT("...and goes with it"), Line->GetVisibility() == EVisibility::Collapsed);
		}
	}
	Editors->CloseAllEditorsForAsset(Blueprint);
	Blueprint->ClearFlags(RF_Public | RF_Standalone);
	Blueprint->GetPackage()->SetDirtyFlag(false);
	return true;
}

#endif
