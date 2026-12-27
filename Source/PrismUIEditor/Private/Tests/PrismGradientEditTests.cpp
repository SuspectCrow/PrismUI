#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Gradient/PrismGradientCustomization.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/PrismGradientStopField.h"
#include "Gradient/PrismGradientStopEdits.h"
#include "Gradient/SPrismGradientStrip.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IDetailTreeNode.h"
#include "InputCoreTypes.h"
#include "IPropertyRowGenerator.h"
#include "Misc/ScopeExit.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Rendering/PrismShapeDesc.h"
#include "ScopedTransaction.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismTextStyle.h"
#include "UObject/Package.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismGradientEditTests
{
	const FName Token(TEXT("Gradient.Test"));

	/** A mouse on a strip this wide, without a window around it. */
	struct FStripMouse
	{
		static constexpr float Width = 222.f;
		static constexpr float OnSquares = 8.f;
		static constexpr float OnGradient = 50.f;

		TSharedRef<SPrismGradientStrip> Strip;
		FGeometry Geometry = FGeometry::MakeRoot(FVector2f(Width, 61.f), FSlateLayoutTransform());
		FVector2f Last = FVector2f::ZeroVector;

		explicit FStripMouse(const TSharedRef<FPrismGradientEditSession>& Session)
			: Strip(SNew(SPrismGradientStrip, Session->GetModel()).View(Session->GetView().ToSharedPtr()))
		{
		}

		FPointerEvent MakeEvent(FVector2f Point, const FKey& Button, const FModifierKeysState& Modifiers = FModifierKeysState())
		{
			const FVector2f From = Last;
			Last = Point;
			return FPointerEvent(0, Point, From, TSet<FKey>({ Button }), Button, 0.f, Modifiers);
		}

		void Press(float Position, float Y, const FModifierKeysState& Modifiers = FModifierKeysState())
		{
			Strip->OnMouseButtonDown(Geometry, MakeEvent(FVector2f(Strip->ToX(Position, Width), Y), EKeys::LeftMouseButton, Modifiers));
		}

		void Move(float Position)
		{
			Strip->OnMouseMove(Geometry, MakeEvent(FVector2f(Strip->ToX(Position, Width), OnSquares), EKeys::LeftMouseButton));
		}

		void Release()
		{
			Strip->OnMouseButtonUp(Geometry, MakeEvent(Last, EKeys::LeftMouseButton));
		}
	};

	/** Red at 0, a token at 0.5 (green when no theme has it), blue at 1 with half opacity. */
	TArray<FPrismGradientStop> ThreeStops()
	{
		FPrismColor Tokened(Token);
		Tokened.Value = FLinearColor::Green;
		FPrismColor HalfBlue(FLinearColor::Blue);
		HalfBlue.Opacity = 0.5f;
		return { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(0.5f, Tokened), FPrismGradientStop(1.f, HalfBlue) };
	}

	TArray<FPrismGradientStop> BlackToWhite()
	{
		return { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Black)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
	}

	/** The shapes' own evaluation of these stops. */
	FPrismPaint ShapePaint(const TArray<FPrismGradientStop>& Stops, const UPrismTheme* Theme)
	{
		FPrismFill Fill;
		Fill.Type = EPrismFillType::LinearGradient;
		Fill.Stops = Stops;
		FPrismPaint Paint;
		Fill.Resolve(Theme, Paint);
		return Paint;
	}

	/** The first node of the Details tree whose property is a struct of this type. */
	TSharedPtr<IDetailTreeNode> FindStructNode(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, const UScriptStruct* Type)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->IsValidHandle())
			{
				const FStructProperty* Struct = CastField<FStructProperty>(Handle->GetProperty());
				if (Struct && Struct->Struct == Type)
				{
					return Node;
				}
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			if (const TSharedPtr<IDetailTreeNode> Found = FindStructNode(Children, Type))
			{
				return Found;
			}
		}
		return nullptr;
	}

	TSharedPtr<IPropertyHandle> FindFillHandle(const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		const TSharedPtr<IDetailTreeNode> Node = FindStructNode(Nodes, FPrismFill::StaticStruct());
		return Node.IsValid() ? Node->CreatePropertyHandle() : nullptr;
	}

	UPrismShapeStyle* MakeStyle(const TArray<FPrismGradientStop>& Stops)
	{
		UPackage* Package = CreatePackage(TEXT("/Temp/PrismGradientEditTests"));
		UPrismShapeStyle* Style = NewObject<UPrismShapeStyle>(Package, NAME_None, RF_Transactional);
		FPrismFill Fill;
		Fill.Type = EPrismFillType::LinearGradient;
		Fill.Stops = Stops;
		Style->Appearance.Fills = { Fill };
		return Style;
	}

	/** The session of a style's first fill, as the Details panel makes it. */
	TSharedPtr<FPrismGradientEditSession> MakeSession(UObject* Object, TSharedPtr<IPropertyRowGenerator>& OutGenerator)
	{
		OutGenerator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		OutGenerator->SetObjects({ Object });
		const TSharedPtr<IPropertyHandle> Fill = FindFillHandle(OutGenerator->GetRootTreeNodes());
		if (!Fill.IsValid())
		{
			return nullptr;
		}
		const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
			Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(), Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)),
			Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)), Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken)));
		Session->Attach();
		return Session;
	}

	/** Undoes the last transaction if it is the one named, so a failed edit never undoes something else. */
	bool UndoNamed(FAutomationTestBase& Test, const FString& Title)
	{
		const FString Last = GEditor->Trans->GetUndoContext(false).Title.ToString();
		if (!Test.TestEqual(TEXT("The last undo step is the edit"), Last, Title))
		{
			return false;
		}
		return GEditor->UndoTransaction();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientModelTest, "PrismUI.Gradient.Model",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismGradientModelTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	FPrismGradientModel Model;
	Model.SetGradient(ThreeStops(), true, nullptr);
	TestTrue(TEXT("A stop with half opacity can be seen through"), Model.HasAlpha());

	// The strip draws what the shapes draw.
	const FPrismPaint Paint = ShapePaint(ThreeStops(), nullptr);
	for (const float T : { 0.f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.f })
	{
		TestTrue(FString::Printf(TEXT("Colour at %.2f is the shapes' colour"), T), Model.Evaluate(T).Equals(Paint.EvaluateStops(T), 1.e-5f));
	}
	TestTrue(TEXT("A stop's own colour comes without its opacity"), Model.ResolveBase(ThreeStops()[2].Color).Equals(FLinearColor::Blue));

	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
	const FLinearColor Yellow(1.f, 1.f, 0.f, 1.f);
	Theme->Colors.Add(Token, Yellow);
	Model.SetGradient(ThreeStops(), true, Theme);
	TestTrue(TEXT("A token has the theme's colour"), Model.Evaluate(0.5f).Equals(Yellow, 1.e-5f) && Model.ResolveBase(ThreeStops()[1].Color).Equals(Yellow));

	Model.SetGradient(BlackToWhite(), true, nullptr);
	TestFalse(TEXT("Opaque stops cannot be seen through"), Model.HasAlpha());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStopOrderTest, "PrismUI.Gradient.StopOrder",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStopOrderTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	const auto MakeStop = [](float Position, const FLinearColor& Color) { return FPrismGradientStop(Position, FPrismColor(Color)); };

	// Red, then a hard edge from green to blue, listed out of order.
	TArray<FPrismGradientStop> Stops = { MakeStop(0.75f, FLinearColor::Green), MakeStop(0.75f, FLinearColor::Blue), MakeStop(0.f, FLinearColor::Red) };
	const FPrismPaint Before = ShapePaint(Stops, nullptr);
	const TArray<int32> NewIndices = PrismGradientStopEdits::Sort(Stops);
	TestTrue(TEXT("Each stop's new place"), NewIndices == TArray<int32>({ 1, 2, 0 }));
	TestTrue(TEXT("The stops of a hard edge keep their order"), Stops[1].Color.Value == FLinearColor::Green && Stops[2].Color.Value == FLinearColor::Blue);

	PrismGradientStopEdits::Reverse(Stops);
	TestTrue(TEXT("Reversed, the last stop is first"), Stops[0].Color.Value == FLinearColor::Blue && Stops[0].Position == 0.25f && Stops[2].Position == 1.f);
	const FPrismPaint After = ShapePaint(Stops, nullptr);
	for (const float T : { 0.f, 0.2f, 0.3f, 0.6f, 0.9f, 1.f })
	{
		TestTrue(FString::Printf(TEXT("Reversed, the colour at %.1f is the one that was opposite"), T), After.EvaluateStops(T).Equals(Before.EvaluateStops(1.f - T), 1.e-4f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStripTest, "PrismUI.Gradient.Strip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStripTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPrismShapeStyle* Style = MakeStyle(ThreeStops());
	const auto StyleStops = [Style]() -> const TArray<FPrismGradientStop>& { return Style->Appearance.Fills[0].Stops; };
	TSharedPtr<IPropertyRowGenerator> Generator;
	const TSharedPtr<FPrismGradientEditSession> Session = MakeSession(Style, Generator);
	if (!TestTrue(TEXT("Details has the fill"), Session.IsValid()))
	{
		return false;
	}
	FStripMouse Mouse(Session.ToSharedRef());
	const auto Selected = [&Session]() { return Session->GetView()->Selection.Indices; };

	// A click selects and makes no undo step.
	const int32 QueueBefore = GEditor->Trans->GetQueueLength();
	Mouse.Press(0.5f, FStripMouse::OnSquares);
	Mouse.Release();
	TestTrue(TEXT("A click on a stop selects it"), Selected() == TArray<int32>({ 1 }));
	TestTrue(TEXT("...and changes nothing"), FPrismGradientModel::SameStops(StyleStops(), ThreeStops()) && GEditor->Trans->GetQueueLength() == QueueBefore);
	Mouse.Press(1.f, FStripMouse::OnSquares, FModifierKeysState(true, false, false, false, false, false, false, false, false));
	Mouse.Release();
	TestTrue(TEXT("Shift and a click selects a range"), Selected() == TArray<int32>({ 1, 2 }));

	// A drag past its neighbour.
	Mouse.Press(0.f, FStripMouse::OnSquares);
	Mouse.Move(0.3f);
	TestEqual(TEXT("The stop follows the mouse"), StyleStops()[0].Position, 0.3f, 0.001f);
	Mouse.Move(0.8f);
	TestEqual(TEXT("...and keeps its place in the list until the drag ends"), StyleStops()[0].Position, 0.8f, 0.001f);
	Mouse.Release();
	TestTrue(TEXT("Then the stops are in order"), StyleStops()[0].Color.Token == Token && StyleStops()[1].Color.Value == FLinearColor::Red);
	TestTrue(TEXT("...and the dragged one is still selected"), Selected() == TArray<int32>({ 1 }));
	TestEqual(TEXT("The others keep their token and opacity"), StyleStops()[2].Color.Opacity, 0.5f);
	if (UndoNamed(*this, TEXT("Move Gradient Stop")))
	{
		TestTrue(TEXT("One undo takes the whole drag back"), FPrismGradientModel::SameStops(StyleStops(), ThreeStops()));
	}

	// A click beside the stops adds one where it is, without changing the gradient.
	const FPrismPaint Paint = ShapePaint(ThreeStops(), nullptr);
	Mouse.Press(0.25f, FStripMouse::OnGradient);
	Mouse.Release();
	if (TestEqual(TEXT("A click on the gradient adds a stop"), StyleStops().Num(), 4))
	{
		const FPrismGradientStop& Added = StyleStops()[1];
		TestEqual(TEXT("...where it was clicked"), Added.Position, 0.25f, 0.001f);
		TestTrue(TEXT("...with the colour that was there"), Added.Color.Value.Equals(Paint.EvaluateStops(Added.Position), 1.e-4f));
		TestTrue(TEXT("...and it is selected"), Selected() == TArray<int32>({ 1 }));
	}
	if (UndoNamed(*this, TEXT("Add Gradient Stop")))
	{
		TestTrue(TEXT("One undo takes it away"), FPrismGradientModel::SameStops(StyleStops(), ThreeStops()));
		TestTrue(TEXT("...and nothing is selected"), Selected().IsEmpty());
	}

	// Pressed, dragged and released at once is one step too.
	Mouse.Press(0.25f, FStripMouse::OnGradient);
	Mouse.Move(0.6f);
	Mouse.Release();
	TestTrue(TEXT("A new stop can be dragged at once"), StyleStops().Num() == 4 && FMath::IsNearlyEqual(StyleStops()[2].Position, 0.6f, 0.001f));
	if (UndoNamed(*this, TEXT("Add Gradient Stop")))
	{
		TestEqual(TEXT("...and is one undo step with its drag"), StyleStops().Num(), 3);
	}

	// Found by hand on 2026-12-10: a stop added to a clear gradient took the clear colour as its own alpha, which no row shows.
	FPrismColor Clear(FLinearColor::Red);
	Clear.Opacity = 0.f;
	Session->EditStops(INVTEXT("Clear Test Stops"), [&Clear](TArray<FPrismGradientStop>& Stops) { Stops = { FPrismGradientStop(0.f, Clear) }; });
	Mouse.Press(0.5f, FStripMouse::OnGradient);
	Mouse.Release();
	if (TestEqual(TEXT("A stop was added"), StyleStops().Num(), 2))
	{
		TestEqual(TEXT("The new stop's colour is opaque"), StyleStops()[1].Color.Value.A, 1.f);
		TestEqual(TEXT("Its transparency is in Opacity, where the list shows it"), StyleStops()[1].Color.Opacity, 0.f);
	}

	// Stops outside 0 to 1: the strip is as long as they need, and does not grow during a drag.
	Session->EditStops(INVTEXT("Wide Test Stops"), [](TArray<FPrismGradientStop>& Stops) { Stops = BlackToWhite(); Stops[1].Position = 1.5f; });
	Mouse.Press(1.5f, FStripMouse::OnSquares);
	Mouse.Move(0.5f);
	Mouse.Move(1.25f);
	TestEqual(TEXT("A stop past the end is dragged on the same length"), StyleStops()[1].Position, 1.25f, 0.001f);
	Mouse.Release();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientShapeEditTest, "PrismUI.Gradient.ShapeEdit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientShapeEditTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPrismShapeStyle* Style = MakeStyle(BlackToWhite());
	FPrismFill& Fill = Style->Appearance.Fills[0];
	TSharedPtr<IPropertyRowGenerator> Generator;
	const TSharedPtr<FPrismGradientEditSession> Session = MakeSession(Style, Generator);
	if (!TestTrue(TEXT("Details has the fill"), Session.IsValid()) || !TestTrue(TEXT("A fill has a shape"), Session->GetShape().IsSet()))
	{
		return false;
	}
	TestTrue(TEXT("...the fill's own"), Session->GetShape()->Type == EPrismGradientType::Linear && Session->GetShape()->Angle == Fill.Angle);

	Session->SetShape(INVTEXT("Test Type"), [](FPrismGradientShape& Shape) { Shape.Type = EPrismGradientType::Angular; });
	TestTrue(TEXT("The type reaches the fill"), Fill.Type == EPrismFillType::AngularGradient);
	if (UndoNamed(*this, TEXT("Test Type")))
	{
		TestTrue(TEXT("Undo gives it back"), Fill.Type == EPrismFillType::LinearGradient && Session->GetShape()->Type == EPrismGradientType::Linear);
	}

	// The angle and the stops in one drag, as on the shape.
	const float AngleBefore = Fill.Angle;
	Session->BeginDrag(INVTEXT("Test Line"));
	for (const float Angle : { 100.f, 120.f })
	{
		Session->Drag([Angle](FPrismGradientEdit& Gradient)
		{
			Gradient.Shape.Angle = Angle;
			Gradient.Stops[1].Position = Angle / 100.f;
		});
	}
	Session->EndDrag();
	TestTrue(TEXT("Both are in the fill"), Fill.Angle == 120.f && Fill.Stops[1].Position == 1.2f);
	if (UndoNamed(*this, TEXT("Test Line")))
	{
		TestTrue(TEXT("One undo takes both back"), Fill.Angle == AngleBefore && FPrismGradientModel::SameStops(Fill.Stops, BlackToWhite()));
	}

	// A preset gives the stops: the shape is still the fill's own.
	UPrismGradientPreset* Preset = NewObject<UPrismGradientPreset>(Style->GetOuter(), NAME_None, RF_Transactional);
	Preset->Stops = ThreeStops();
	Session->UsePreset(Preset);
	TestTrue(TEXT("The preset is used"), Fill.Preset == Preset && !Session->CanEdit());
	Session->Edit(INVTEXT("Test Preset Angle"), [](FPrismGradientEdit& Gradient)
	{
		Gradient.Shape.Angle = 45.f;
		Gradient.Stops[0].Position = 0.4f;
	});
	TestEqual(TEXT("The angle turns"), Fill.Angle, 45.f);
	TestTrue(TEXT("...the stops stay, the fill's and the preset's"), FPrismGradientModel::SameStops(Fill.Stops, BlackToWhite()) && FPrismGradientModel::SameStops(Preset->Stops, ThreeStops()));

	// A solid fill has none.
	Fill.Type = EPrismFillType::Solid;
	Session->Refresh();
	TestFalse(TEXT("A plain colour has no shape"), Session->GetShape().IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStopTokenTest, "PrismUI.Gradient.StopToken",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStopTokenTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPrismShapeStyle* Style = MakeStyle(BlackToWhite());
	// Asked for each time: an edit or an undo makes a new array.
	const auto Color = [Style]() -> const FPrismColor& { return Style->Appearance.Fills[0].Stops[1].Color; };
	TSharedPtr<IPropertyRowGenerator> Generator;
	const TSharedPtr<FPrismGradientEditSession> Session = MakeSession(Style, Generator);
	const TSharedPtr<FPrismGradientStopField> Field = Session.IsValid() ? FPrismGradientStopField::Make(Session->GetView(), 1) : nullptr;
	if (!TestTrue(TEXT("The stop has a token field"), Field.IsValid()))
	{
		return false;
	}
	const FName Accent(TEXT("Accent"));
	const int32 QueueBefore = GEditor->Trans->GetQueueLength();
	Style->GetPackage()->SetDirtyFlag(false);
	Field->Try(Accent);
	TestEqual(TEXT("A tried token shows"), Color().Token, Accent);
	Field->EndTry();
	TestTrue(TEXT("...and goes, without an undo step or a change to save"), Color().Token.IsNone() && GEditor->Trans->GetQueueLength() == QueueBefore && !Style->GetPackage()->IsDirty());

	Field->Try(Accent);
	Field->SetToken(Accent);
	TestEqual(TEXT("A chosen token stays"), Color().Token, Accent);
	const FLinearColor Given = Color().Resolve(FPrismThemeRegistry::GetDefaultTheme());
	Field->Detach();
	TestTrue(TEXT("Detached, the colour is the token's"), Color().Token.IsNone() && Color().Resolve(nullptr).Equals(Given, 1.e-4f));
	GEditor->UndoTransaction();
	TestEqual(TEXT("Undo binds it again"), Color().Token, Accent);
	GEditor->UndoTransaction();
	TestTrue(TEXT("...and once more gives the first colour"), Color().Token.IsNone() && Color().Value == FLinearColor::White);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientSessionUndoTest, "PrismUI.Gradient.SessionUndo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientSessionUndoTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPrismShapeStyle* Style = MakeStyle(BlackToWhite());
	const auto StyleStops = [Style]() -> const TArray<FPrismGradientStop>& { return Style->Appearance.Fills[0].Stops; };

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style });
	const TSharedPtr<IPropertyHandle> Fill = FindFillHandle(Generator->GetRootTreeNodes());
	if (!TestTrue(TEXT("Details has the fill"), Fill.IsValid()))
	{
		return false;
	}
	const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)));
	Session->Attach();
	TestTrue(TEXT("The session shows the asset's stops"), FPrismGradientModel::SameStops(Session->GetStops(), BlackToWhite()));

	// One edit from the list, one undo step; the session follows the undo.
	Session->AddStop();
	TestEqual(TEXT("Add Stop writes into the asset"), StyleStops().Num(), 3);
	if (UndoNamed(*this, TEXT("Add Gradient Stop")))
	{
		TestEqual(TEXT("Undo removes the stop from the asset"), StyleStops().Num(), 2);
		TestEqual(TEXT("The session shows the undone stops"), Session->GetStops().Num(), 2);
	}

	// A spin box drag: many steps, one undo step.
	Session->BeginDrag(INVTEXT("Drag Test Stop"));
	Session->DragStop(1, [](FPrismGradientStop& Stop) { Stop.Position = 0.8f; });
	Session->DragStop(1, [](FPrismGradientStop& Stop) { Stop.Position = 0.6f; });
	Session->EndDrag();
	TestEqual(TEXT("The drag's last step is in the asset"), StyleStops()[1].Position, 0.6f);
	if (UndoNamed(*this, TEXT("Drag Test Stop")))
	{
		TestEqual(TEXT("One undo takes the whole drag back"), StyleStops()[1].Position, 1.f);
	}

	// Nothing changed: nothing to undo.
	const int32 QueueBefore = GEditor->Trans->GetQueueLength();
	TestFalse(TEXT("An edit that changes nothing says so"), Session->EditStops(INVTEXT("No Test Edit"), [](TArray<FPrismGradientStop>&) {}));
	TestEqual(TEXT("...and is no undo step"), GEditor->Trans->GetQueueLength(), QueueBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientSessionMultipleTest, "PrismUI.Gradient.SessionMultipleObjects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientSessionMultipleTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const auto MakeSession = [&PropertyEditor](const TArray<UObject*>& Objects, TSharedPtr<IPropertyRowGenerator>& OutGenerator)
	{
		OutGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		OutGenerator->SetObjects(Objects);
		const TSharedPtr<IPropertyHandle> Fill = FindFillHandle(OutGenerator->GetRootTreeNodes());
		TSharedPtr<FPrismGradientEditSession> Session;
		if (Fill.IsValid())
		{
			Session = MakeShared<FPrismGradientEditSession>(Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(), nullptr);
			Session->Attach();
		}
		return Session;
	};

	// Different gradients: shown, not editable.
	UPrismShapeStyle* First = MakeStyle(BlackToWhite());
	UPrismShapeStyle* Second = MakeStyle(ThreeStops());
	TSharedPtr<IPropertyRowGenerator> Generator;
	const TSharedPtr<FPrismGradientEditSession> Different = MakeSession({ First, Second }, Generator);
	if (!TestTrue(TEXT("Details has the fill of both"), Different.IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("Different gradients are multiple values"), Different->HasMultipleValues());
	Different->AddStop();
	TestEqual(TEXT("Nothing is written to the first"), First->Appearance.Fills[0].Stops.Num(), 2);
	TestEqual(TEXT("Nothing is written to the second"), Second->Appearance.Fills[0].Stops.Num(), 3);

	// The same gradient: one edit changes both.
	UPrismShapeStyle* Third = MakeStyle(BlackToWhite());
	TSharedPtr<IPropertyRowGenerator> SameGenerator;
	const TSharedPtr<FPrismGradientEditSession> Same = MakeSession({ First, Third }, SameGenerator);
	if (!TestTrue(TEXT("Details has the fill of both"), Same.IsValid()))
	{
		return false;
	}
	TestFalse(TEXT("The same gradient is one value"), Same->HasMultipleValues());
	Same->AddStop();
	TestEqual(TEXT("The first gets the stop"), First->Appearance.Fills[0].Stops.Num(), 3);
	TestEqual(TEXT("The second gets the stop"), Third->Appearance.Fills[0].Stops.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientTextDetailsTest, "PrismUI.Gradient.TextDetails",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientTextDetailsTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismGradientEditTests"));
	UPrismTextStyle* Style = NewObject<UPrismTextStyle>(Package, NAME_None, RF_Transactional);
	Style->ColorMode = EPrismTextColorMode::Gradient;
	Style->TextGradient.Stops = BlackToWhite();

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style });
	const TSharedPtr<IDetailTreeNode> Node = FindStructNode(Generator->GetRootTreeNodes(), FPrismGradient::StaticStruct());
	if (!TestTrue(TEXT("Details has the text gradient"), Node.IsValid()))
	{
		return false;
	}

	// The stops are the strip on the gradient's own row; the shape and the blend keep theirs.
	TArray<TSharedRef<IDetailTreeNode>> Children;
	Node->GetChildren(Children, true);
	TSet<FName> Rows;
	for (const TSharedRef<IDetailTreeNode>& Child : Children)
	{
		const TSharedPtr<IPropertyHandle> Handle = Child->CreatePropertyHandle();
		if (Handle.IsValid() && Handle->IsValidHandle())
		{
			Rows.Add(Handle->GetProperty()->GetFName());
		}
	}
	TestFalse(TEXT("The stop array has no row of its own"), Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Stops)));
	TestFalse(TEXT("The preset has no row of its own: it is picked beside the strip"), Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Preset)));
	TestTrue(TEXT("Type, Angle, Center, Radius and Blend keep their rows"), Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Type))
		&& Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Angle)) && Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Center))
		&& Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, Radius)) && Rows.Contains(GET_MEMBER_NAME_CHECKED(FPrismGradient, bBlendLikeFigma)));

	// The window edits the text gradient as it edits a fill: into the asset, one undo step each.
	const TSharedPtr<IPropertyHandle> Gradient = Node->CreatePropertyHandle();
	const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
		Gradient->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, Stops)).ToSharedRef(),
		Gradient->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismGradient, bBlendLikeFigma)));
	Session->Attach();
	TestTrue(TEXT("The session shows the text gradient's stops"), FPrismGradientModel::SameStops(Session->GetStops(), BlackToWhite()));
	Session->AddStop();
	TestEqual(TEXT("Add Stop writes into the text gradient"), Style->TextGradient.Stops.Num(), 3);
	if (UndoNamed(*this, TEXT("Add Gradient Stop")))
	{
		TestEqual(TEXT("Undo takes it back"), Style->TextGradient.Stops.Num(), 2);
	}

	// The note shows while the effects' Material is set, which the gradient takes the place of.
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextGradient.M_PrismTextGradient"));
	TestFalse(TEXT("Text Style without an effects material: no note"), FPrismGradientCustomization::HasEffectsMaterial(*Style));
	Style->Effects.Material = Material;
	TestTrue(TEXT("Text Style with an effects material: the note"), FPrismGradientCustomization::HasEffectsMaterial(*Style));
	UPrismText* Text = NewObject<UPrismText>(Package);
	TestFalse(TEXT("Prism Text without one: no note"), FPrismGradientCustomization::HasEffectsMaterial(*Text));
	FPrismTextEffects Effects;
	Effects.Material = Material;
	Text->SetEffects(Effects);
	TestTrue(TEXT("Prism Text with one: the note"), FPrismGradientCustomization::HasEffectsMaterial(*Text));
	TestFalse(TEXT("An object without text effects: no note"), FPrismGradientCustomization::HasEffectsMaterial(*Package));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStopDuplicateTest, "PrismUI.Gradient.StopDuplicate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStopDuplicateTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	// The list is not in position order: the copy goes below its original in the list, halfway to the next position.
	TArray<FPrismGradientStop> Stops = { FPrismGradientStop(1.f, FPrismColor(FLinearColor::Blue)), FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)),
		FPrismGradientStop(0.4f, FPrismColor(Token)) };
	Stops[2].Color.Opacity = 0.5f;
	TestTrue(TEXT("The middle stop is duplicated"), PrismGradientStopEdits::Duplicate(Stops, 2));
	if (TestEqual(TEXT("One stop more"), Stops.Num(), 4))
	{
		TestEqual(TEXT("The copy is halfway to the next stop"), Stops[3].Position, 0.7f, KINDA_SMALL_NUMBER);
		TestEqual(TEXT("The copy keeps the token"), Stops[3].Color.Token, Token);
		TestEqual(TEXT("The copy keeps the opacity"), Stops[3].Color.Opacity, 0.5f);
	}
	TestTrue(TEXT("The last stop is duplicated"), PrismGradientStopEdits::Duplicate(Stops, 0));
	TestEqual(TEXT("The last stop's copy is halfway back to the one before it"), Stops[1].Position, 0.85f, KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Its copy is blue"), Stops[1].Color.Value.Equals(FLinearColor::Blue));

	TArray<FPrismGradientStop> One = { FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
	PrismGradientStopEdits::Duplicate(One, 0);
	TestEqual(TEXT("A lone stop at the end: the copy goes to the middle"), One[1].Position, 0.5f, KINDA_SMALL_NUMBER);
	TestFalse(TEXT("A wrong index changes nothing"), PrismGradientStopEdits::Duplicate(One, 5));

	// Before 0 and after 1.
	TArray<FPrismGradientStop> Wide = { FPrismGradientStop(-0.5f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(1.5f, FPrismColor(FLinearColor::Blue)) };
	const FFloatInterval Shown = PrismGradientStopEdits::GetShownRange(Wide);
	TestTrue(TEXT("The strip shows stops outside 0 to 1"), Shown.Min == -0.5f && Shown.Max == 1.5f);
	const FFloatInterval Usual = PrismGradientStopEdits::GetShownRange(One);
	TestTrue(TEXT("...and never less than 0 to 1"), Usual.Min == 0.f && Usual.Max == 1.f);
	TArray<FPrismGradientStop> Read;
	TestTrue(TEXT("Copied, they keep their places"), PrismGradientStopEdits::FromText(PrismGradientStopEdits::ToText(Wide), Read) && Read[0].Position == -0.5f && Read[1].Position == 1.5f);
	PrismGradientStopEdits::Duplicate(Wide, 0);
	TestEqual(TEXT("A copy of a stop before 0 is halfway to the next one"), Wide[1].Position, 0.5f, KINDA_SMALL_NUMBER);
	PrismGradientStopEdits::Duplicate(Wide, 2);
	TestEqual(TEXT("...of one after 1 halfway back"), Wide[3].Position, 1.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("...and adds nothing"), One.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStopSelectionTest, "PrismUI.Gradient.StopSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStopSelectionTest::RunTest(const FString& Parameters)
{
	const auto Join = [](const TArray<int32>& Values) { return FString::JoinBy(Values, TEXT(","), [](int32 Value) { return LexToString(Value); }); };
	PrismGradientStopEdits::FSelection Selection;
	Selection.Click(3, true, false);
	TestEqual(TEXT("Shift+click with nothing clicked before selects one row"), Join(Selection.Indices), TEXT("3"));
	Selection.Click(1, true, false);
	TestEqual(TEXT("Shift+click selects the range from the last click, either way"), Join(Selection.Indices), TEXT("1,2,3"));
	Selection.Click(5, false, true);
	TestEqual(TEXT("Ctrl+click adds a row, in order"), Join(Selection.Indices), TEXT("1,2,3,5"));
	Selection.Click(2, false, true);
	TestEqual(TEXT("Ctrl+click on a selected row removes it"), Join(Selection.Indices), TEXT("1,3,5"));
	Selection.Click(4, true, false);
	TestEqual(TEXT("Shift+click ranges from the last Ctrl+click"), Join(Selection.Indices), TEXT("2,3,4"));
	Selection.Click(0, false, false);
	TestEqual(TEXT("A plain click selects only that row"), Join(Selection.Indices), TEXT("0"));
	Selection.Clear();
	Selection.Click(2, true, false);
	TestEqual(TEXT("Clear forgets where the range starts"), Join(Selection.Indices), TEXT("2"));

	const auto Positions = [](const TArray<FPrismGradientStop>& Stops)
	{
		return FString::JoinBy(Stops, TEXT(","), [](const FPrismGradientStop& Stop) { return FString::Printf(TEXT("%g"), Stop.Position); });
	};
	const auto Stops = []()
	{
		return TArray<FPrismGradientStop>{ FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(0.5f, FPrismColor(FLinearColor::Green)),
			FPrismGradientStop(1.f, FPrismColor(FLinearColor::Blue)) };
	};
	TArray<FPrismGradientStop> Many = Stops();
	TestTrue(TEXT("Several stops are duplicated"), PrismGradientStopEdits::DuplicateEach(Many, { 2, 0, 2 }));
	TestEqual(TEXT("Each copy sits below its original, halfway to its neighbour; a repeated index counts once"),
		Positions(Many), TEXT("0,0.25,0.5,1,0.75"));
	TestFalse(TEXT("Wrong indices duplicate nothing"), PrismGradientStopEdits::DuplicateEach(Many, { 9 }));

	Many = Stops();
	TestTrue(TEXT("Several stops are removed"), PrismGradientStopEdits::RemoveEach(Many, { 0, 2 }));
	TestEqual(TEXT("...the right ones"), Positions(Many), TEXT("0.5"));
	Many = Stops();
	TestFalse(TEXT("Removing every stop is refused"), PrismGradientStopEdits::RemoveEach(Many, { 0, 1, 2 }));
	TestEqual(TEXT("...and changes nothing"), Many.Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientStopCopyPasteTest, "PrismUI.Gradient.StopCopyPaste",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientStopCopyPasteTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientEditTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}

	// The text form keeps every field: positions, colours, tokens, opacity.
	TArray<FPrismGradientStop> Read;
	TestTrue(TEXT("Stops read back from their text"), PrismGradientStopEdits::FromText(PrismGradientStopEdits::ToText(ThreeStops()), Read));
	TestTrue(TEXT("...the same stops"), FPrismGradientModel::SameStops(Read, ThreeStops()));
	TestFalse(TEXT("Other text is not stops"), PrismGradientStopEdits::FromText(TEXT("(Position=0.5)"), Read));
	TestFalse(TEXT("A broken stop line is refused"), PrismGradientStopEdits::FromText(FString(TEXT("PrismGradientStops")) + LINE_TERMINATOR + TEXT("hello"), Read));
	TestTrue(TEXT("...and leaves nothing behind"), Read.IsEmpty());

	// From one gradient window to another through the clipboard, which the test gives back afterwards.
	FString UserClipboard;
	FPlatformApplicationMisc::ClipboardPaste(UserClipboard);
	ON_SCOPE_EXIT { FPlatformApplicationMisc::ClipboardCopy(*UserClipboard); };

	UPrismShapeStyle* Source = MakeStyle(ThreeStops());
	UPrismShapeStyle* Target = MakeStyle(BlackToWhite());
	TSharedPtr<IPropertyRowGenerator> SourceGenerator;
	TSharedPtr<IPropertyRowGenerator> TargetGenerator;
	const TSharedPtr<FPrismGradientEditSession> From = MakeSession(Source, SourceGenerator);
	const TSharedPtr<FPrismGradientEditSession> To = MakeSession(Target, TargetGenerator);
	if (!TestTrue(TEXT("Details has both fills"), From.IsValid() && To.IsValid()))
	{
		return false;
	}

	PrismGradientStopEdits::CopyToClipboard(MakeArrayView(&From->GetStops()[1], 1));
	TArray<FPrismGradientStop> Pasted;
	if (!TestTrue(TEXT("The clipboard holds the copied stop"), PrismGradientStopEdits::ReadClipboard(Pasted)))
	{
		return false;
	}
	To->EditStops(INVTEXT("Paste Test Stops"), [&Pasted](TArray<FPrismGradientStop>& Stops) { Stops.Append(Pasted); });
	const TArray<FPrismGradientStop>& TargetStops = Target->Appearance.Fills[0].Stops;
	if (TestEqual(TEXT("Paste adds the stop to the other gradient"), TargetStops.Num(), 3))
	{
		TestEqual(TEXT("...with its token, in the order of the positions"), TargetStops[1].Color.Token, Token);
		TestEqual(TEXT("...at its position"), TargetStops[1].Position, 0.5f);
	}
	if (UndoNamed(*this, TEXT("Paste Test Stops")))
	{
		TestTrue(TEXT("One undo takes the paste back"), FPrismGradientModel::SameStops(TargetStops, BlackToWhite()));
	}

	PrismGradientStopEdits::CopyToClipboard(From->GetStops());
	TestTrue(TEXT("Every stop is on the clipboard"), PrismGradientStopEdits::ReadClipboard(Pasted) && Pasted.Num() == 3);
	To->EditStops(INVTEXT("Replace Test Stops"), [&Pasted](TArray<FPrismGradientStop>& Stops) { Stops = Pasted; });
	TestTrue(TEXT("Paste in place of all makes the other gradient the same"), FPrismGradientModel::SameStops(TargetStops, ThreeStops()));
	TestTrue(TEXT("The source is unchanged"), FPrismGradientModel::SameStops(Source->Appearance.Fills[0].Stops, ThreeStops()));
	return true;
}

#endif
