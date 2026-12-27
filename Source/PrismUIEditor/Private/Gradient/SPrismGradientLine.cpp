#include "Gradient/SPrismGradientLine.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientModel.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Rendering/DrawElements.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientLineWidgetPrivate
{
	constexpr float SquareSize = 22.f;
	constexpr float SquareFrame = 3.f;
	/** From the line to the middle of a stop's square. */
	constexpr double SquareDistance = 20.0;
	constexpr float DotSize = 11.f;
	constexpr double DotReach = 8.0;
	constexpr double LineReach = 6.0;
	constexpr float LineThickness = 2.f;
	constexpr float ShadowThickness = 4.f;
	const FLinearColor ShadowColor(0.f, 0.f, 0.f, 0.45f);
	const FLinearColor LineColor = FLinearColor::White;
	const FLinearColor LockedColor = FLinearColor::FromSRGBColor(FColor(0x80, 0x80, 0x80));
	constexpr int32 RoundSegments = 96;
	/** A stop at the end of a ring is where the first one is. */
	constexpr float RingEnd = 0.9999f;

	const FSlateBrush* GetDot()
	{
		static const FSlateRoundedBoxBrush Dot(FLinearColor::White, DotSize * 0.5f, FLinearColor(0.02f, 0.02f, 0.02f), 1.f);
		return &Dot;
	}

	const EPrismGradientPart LinearHandles[] = { EPrismGradientPart::Start, EPrismGradientPart::End };
	const EPrismGradientPart RadialHandles[] = { EPrismGradientPart::Center, EPrismGradientPart::RadiusX, EPrismGradientPart::RadiusY };
	const EPrismGradientPart AngularHandles[] = { EPrismGradientPart::Center, EPrismGradientPart::Angle };

	FText GetStepName(EPrismGradientPart Part)
	{
		switch (Part)
		{
		case EPrismGradientPart::Stop: return LOCTEXT("MoveStop", "Move Gradient Stop");
		case EPrismGradientPart::Center: return LOCTEXT("MoveCenter", "Move Gradient Centre");
		case EPrismGradientPart::RadiusX:
		case EPrismGradientPart::RadiusY: return LOCTEXT("ChangeRadius", "Change Gradient Radius");
		case EPrismGradientPart::Angle: return LOCTEXT("TurnGradient", "Turn Gradient");
		default: return LOCTEXT("MoveLine", "Move Gradient Line");
		}
	}
}

FVector2D SPrismGradientLine::FScene::GetPoint(float Position) const
{
	return Box.ToSurface(PrismGradientLine::GetPoint(Shape, Box.Size, Anchor, Position));
}

FVector2D SPrismGradientLine::FScene::GetDirection(float Position) const
{
	constexpr float Step = 0.01f;
	const FVector2D Along = (GetPoint(Position + Step) - GetPoint(Position - Step)).GetSafeNormal();
	return Along.IsZero() ? FVector2D(1.0, 0.0) : Along;
}

FVector2D SPrismGradientLine::FScene::GetSquare(float Position) const
{
	using namespace PrismGradientLineWidgetPrivate;
	const FVector2D Along = GetDirection(Position);
	// To the right of a line and out of a ring; above a radius, where the lower handle is not.
	FVector2D Side(-Along.Y, Along.X);
	if (Shape.Type == EPrismGradientType::Radial || (Shape.Type == EPrismGradientType::Angular && Position < RingEnd))
	{
		Side = -Side;
	}
	return GetPoint(Position) + Side * SquareDistance;
}

FVector2D SPrismGradientLine::FScene::GetHandle(EPrismGradientPart Handle) const
{
	switch (Handle)
	{
	case EPrismGradientPart::Start: return GetPoint(Ends.Min);
	case EPrismGradientPart::End: return GetPoint(Ends.Max);
	case EPrismGradientPart::RadiusX: return GetPoint(1.f);
	case EPrismGradientPart::RadiusY: return Box.ToSurface((Shape.Center + FVector2D(0.0, Shape.Radius.Y)) * Box.Size);
	case EPrismGradientPart::Angle: return GetPoint(0.f);
	default: return Box.ToSurface(Shape.Center * Box.Size);
	}
}

TConstArrayView<EPrismGradientPart> SPrismGradientLine::FScene::GetHandles() const
{
	using namespace PrismGradientLineWidgetPrivate;
	switch (Shape.Type)
	{
	case EPrismGradientType::Radial: return RadialHandles;
	case EPrismGradientType::Angular: return AngularHandles;
	default: return LinearHandles;
	}
}

FFloatInterval SPrismGradientLine::FScene::GetLine() const
{
	switch (Shape.Type)
	{
	case EPrismGradientType::Radial: return FFloatInterval(0.f, FMath::Max(Ends.Max, 1.f));
	case EPrismGradientType::Angular: return FFloatInterval(0.f, 1.f);
	default: return Ends;
	}
}

void SPrismGradientLine::Construct(const FArguments& InArgs)
{
	GetSession = InArgs._Session;
	Box = InArgs._Box;
	SurfaceSize = InArgs._SurfaceSize;
	SetVisibility(TAttribute<EVisibility>::CreateSP(this, &SPrismGradientLine::FindVisibility));
}

SPrismGradientLine::FScene SPrismGradientLine::Read() const
{
	FScene Scene;
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession.IsBound() ? GetSession.Execute() : nullptr;
	if (Session.IsValid() && Session->GetShape().IsSet() && !Session->GetStops().IsEmpty())
	{
		Scene.Session = Session;
		Scene.Shape = *Session->GetShape();
		Scene.Box = Box.Get();
		Scene.Anchor = Session->GetView()->LineAnchor;
		Scene.Ends = PrismGradientLine::GetEnds(Session->GetStops());
	}
	return Scene;
}

EVisibility SPrismGradientLine::FindVisibility() const
{
	if (Dragged != EPrismGradientPart::None)
	{
		return EVisibility::Visible;
	}
	if (!Read().IsValid())
	{
		return EVisibility::Collapsed;
	}
	// It lies over the designer's own handles: away from the line the mouse goes through it.
	int32 Stop = INDEX_NONE;
	const FVector2D Mouse = GetTickSpaceGeometry().AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
	return FindPart(Mouse, Stop) == EPrismGradientPart::None ? EVisibility::HitTestInvisible : EVisibility::Visible;
}

EPrismGradientPart SPrismGradientLine::FindPart(const FVector2D& Point, int32& OutStop) const
{
	using namespace PrismGradientLineWidgetPrivate;
	OutStop = INDEX_NONE;
	const FScene Scene = Read();
	if (!Scene.IsValid())
	{
		return EPrismGradientPart::None;
	}
	const TArray<FPrismGradientStop>& Stops = Scene.Session->GetStops();
	const PrismGradientStopEdits::FSelection& Selection = Scene.Session->GetView()->Selection;
	const auto FindStop = [&](auto&& IsOn)
	{
		// A selected one lies on top.
		for (int32 Index = 0; Index < Stops.Num(); ++Index)
		{
			if (IsOn(Stops[Index].Position) && (OutStop == INDEX_NONE || Selection.Contains(Index) || !Selection.Contains(OutStop)))
			{
				OutStop = Index;
			}
		}
		return OutStop != INDEX_NONE;
	};
	if (FindStop([&](float Position)
	{
		const FVector2D Along = Scene.GetDirection(Position);
		const FVector2D Away = Point - Scene.GetSquare(Position);
		return FMath::Abs(FVector2D::DotProduct(Away, Along)) <= SquareSize * 0.5f && FMath::Abs(FVector2D::CrossProduct(Away, Along)) <= SquareSize * 0.5f;
	}))
	{
		return EPrismGradientPart::Stop;
	}
	for (const EPrismGradientPart Handle : Scene.GetHandles())
	{
		if (FVector2D::Distance(Point, Scene.GetHandle(Handle)) <= DotReach)
		{
			return Handle;
		}
	}
	if (FindStop([&](float Position) { return FVector2D::Distance(Point, Scene.GetPoint(Position)) <= DotReach; }))
	{
		return EPrismGradientPart::Stop;
	}
	const FFloatInterval Line = Scene.GetLine();
	const float Nearest = PrismGradientLine::GetPosition(Scene.Shape, Scene.Box.Size, Scene.Box.FromSurface(Point), 0.5f);
	return FVector2D::Distance(Point, Scene.GetPoint(FMath::Clamp(Nearest, Line.Min, Line.Max))) <= LineReach ? EPrismGradientPart::Line : EPrismGradientPart::None;
}

FVector2D SPrismGradientLine::GetSquare(int32 Index) const
{
	const FScene Scene = Read();
	return Scene.IsValid() && Scene.Session->GetStops().IsValidIndex(Index) ? Scene.GetSquare(Scene.Session->GetStops()[Index].Position) : FVector2D::ZeroVector;
}

FLinearColor SPrismGradientLine::GetStopColor(int32 Index) const
{
	using namespace PrismGradientLineWidgetPrivate;
	const FScene Scene = Read();
	if (Scene.IsValid() && !Scene.Session->CanEdit())
	{
		return LockedColor;
	}
	return Scene.IsValid() && Scene.Session->GetView()->Selection.Contains(Index) ? PrismEditorStyle::Purple : LineColor;
}

FVector2D SPrismGradientLine::GetHandle(EPrismGradientPart Handle) const
{
	const FScene Scene = Read();
	return Scene.IsValid() ? Scene.GetHandle(Handle) : FVector2D::ZeroVector;
}

int32 SPrismGradientLine::OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle&, bool) const
{
	using namespace PrismGradientLineWidgetPrivate;
	const FScene Scene = Read();
	if (!Scene.IsValid())
	{
		return LayerId;
	}
	const auto PaintLine = [&](const TArray<FVector2f>& Points)
	{
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, ShadowColor, true, ShadowThickness);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, LineColor, true, LineThickness);
	};
	const FVector2f Center(Scene.GetHandle(EPrismGradientPart::Center));
	switch (Scene.Shape.Type)
	{
	case EPrismGradientType::Radial:
	{
		const FFloatInterval Line = Scene.GetLine();
		PaintLine({ FVector2f(Scene.GetPoint(Line.Min)), FVector2f(Scene.GetPoint(Line.Max)) });
		const auto GetEdge = [&Scene](int32 Segment)
		{
			double Sine;
			double Cosine;
			FMath::SinCos(&Sine, &Cosine, UE_DOUBLE_TWO_PI * Segment / RoundSegments);
			return FVector2f(Scene.Box.ToSurface((Scene.Shape.Center + Scene.Shape.Radius * FVector2D(Cosine, Sine)) * Scene.Box.Size));
		};
		for (int32 Segment = 0; Segment < RoundSegments; Segment += 2)
		{
			PaintLine({ GetEdge(Segment), GetEdge(Segment + 1) });
		}
		break;
	}
	case EPrismGradientType::Angular:
	{
		TArray<FVector2f> Ring;
		for (int32 Segment = 0; Segment <= RoundSegments; ++Segment)
		{
			Ring.Emplace(Scene.GetPoint(static_cast<float>(Segment) / RoundSegments));
		}
		PaintLine(Ring);
		PaintLine({ Center, FVector2f(Scene.GetPoint(0.f)) });
		break;
	}
	default:
		PaintLine({ FVector2f(Scene.GetPoint(Scene.Ends.Min)), FVector2f(Scene.GetPoint(Scene.Ends.Max)) });
		break;
	}
	LayerId += 2;

	const auto PaintDot = [&](const FVector2D& Point, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2f(DotSize), FSlateLayoutTransform(FVector2f(Point) - FVector2f(DotSize * 0.5f))), GetDot(), ESlateDrawEffect::None, Color);
	};
	const TArray<FPrismGradientStop>& Stops = Scene.Session->GetStops();
	for (const FPrismGradientStop& Stop : Stops)
	{
		PaintDot(Scene.GetPoint(Stop.Position), Scene.Session->CanEdit() ? LineColor : LockedColor);
	}
	for (const EPrismGradientPart Handle : Scene.GetHandles())
	{
		// These still turn and move a preset's gradient.
		PaintDot(Scene.GetHandle(Handle), LineColor);
	}
	++LayerId;

	const FSlateBrush* const Round = PrismEditorStyle::GetBrush(PrismEditorStyle::RoundBox);
	const auto PaintBox = [&](const FVector2D& Middle, float Size, float Angle, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeRotatedBox(OutDrawElements, LayerId++, AllottedGeometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(Middle) - FVector2f(Size * 0.5f))),
			Round, ESlateDrawEffect::None, Angle, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Color);
	};
	const PrismGradientStopEdits::FSelection& Selection = Scene.Session->GetView()->Selection;
	for (const bool bSelected : { false, true })
	{
		for (int32 Index = 0; Index < Stops.Num(); ++Index)
		{
			if (Selection.Contains(Index) == bSelected)
			{
				const FVector2D Along = Scene.GetDirection(Stops[Index].Position);
				const FVector2D Middle = Scene.GetSquare(Stops[Index].Position);
				const float Angle = static_cast<float>(FMath::Atan2(Along.Y, Along.X));
				PaintBox(Middle, SquareSize + 2.f, Angle, ShadowColor);
				PaintBox(Middle, SquareSize, Angle, GetStopColor(Index));
				PaintBox(Middle, SquareSize - 2.f * SquareFrame, Angle, Scene.Session->GetModel()->ResolveBase(Stops[Index].Color).CopyWithNewOpacity(1.f));
			}
		}
	}
	return LayerId;
}

FReply SPrismGradientLine::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Point = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	int32 Stop = INDEX_NONE;
	const EPrismGradientPart Part = MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ? FindPart(Point, Stop) : EPrismGradientPart::None;
	if (Part == EPrismGradientPart::None)
	{
		return FReply::Unhandled();
	}
	const FScene Scene = Read();
	const TSharedPtr<FPrismGradientEditSession>& Session = Scene.Session;
	// With the keyboard here Delete removes the stop, not the widget.
	const FReply Reply = FReply::Handled().SetUserFocus(AsShared(), EFocusCause::Mouse);
	if (Part == EPrismGradientPart::Stop)
	{
		Session->GetView()->Selection.Click(Stop, MouseEvent.IsShiftDown(), MouseEvent.IsControlDown());
	}
	if (!Session->CanEdit() && (Part == EPrismGradientPart::Stop || Part == EPrismGradientPart::Line))
	{
		return Reply;
	}

	DragStart = MouseEvent.GetScreenSpacePosition();
	DragOffset = FVector2D::ZeroVector;
	bDragStarted = false;
	Dragged = Part;
	DraggedStop = Stop;
	if (Part == EPrismGradientPart::Line)
	{
		// The new stop is in hand at once: the click and the drag after it are one undo step.
		const float Position = PrismGradientLine::GetPosition(Scene.Shape, Scene.Box.Size, Scene.Box.FromSurface(Point), 0.5f);
		Session->BeginDrag(LOCTEXT("AddStop", "Add Gradient Stop"));
		Session->Drag([&Session, Position](FPrismGradientEdit& Gradient) { Session->AddStopTo(Gradient, Position); });
		Dragged = EPrismGradientPart::Stop;
		DraggedStop = Session->GetStops().Num() - 1;
		bDragStarted = true;
	}
	else
	{
		DragOffset = (Part == EPrismGradientPart::Stop ? Scene.GetPoint(Session->GetStops()[Stop].Position) : Scene.GetHandle(Part)) - Point;
		Before.Stops = Session->GetStops();
		Before.Shape = Scene.Shape;
		AnchorBefore = Scene.Anchor;
	}
	return FReply(Reply).CaptureMouse(AsShared());
}

FReply SPrismGradientLine::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	int32 Stop = INDEX_NONE;
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton
		|| FindPart(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()), Stop) != EPrismGradientPart::Stop)
	{
		// Slate sends a quick second click only as a double click: without this it is lost.
		return OnMouseButtonDown(MyGeometry, MouseEvent);
	}
	const TSharedPtr<FPrismGradientEditSession> Session = Read().Session;
	Session->GetView()->Selection.Click(Stop, false, false);
	Session->PickColor(Stop, AsShared());
	return FReply::Handled();
}

FReply SPrismGradientLine::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	using namespace PrismGradientLineWidgetPrivate;
	const FScene Scene = Read();
	if (Dragged == EPrismGradientPart::None || !Scene.IsValid())
	{
		return FReply::Unhandled();
	}
	const TSharedPtr<FPrismGradientEditSession>& Session = Scene.Session;
	if (!bDragStarted)
	{
		if (!FSlateApplication::Get().HasTraveledFarEnoughToTriggerDrag(MouseEvent, DragStart))
		{
			return FReply::Handled();
		}
		Session->BeginDrag(GetStepName(Dragged));
		bDragStarted = true;
	}
	const FVector2D Point = Scene.Box.FromSurface(FVector2D(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())) + DragOffset);
	if (Dragged == EPrismGradientPart::Stop)
	{
		Session->DragStop(DraggedStop, [&Scene, &Point](FPrismGradientStop& Stop)
		{
			Stop.Position = PrismGradientLine::GetPosition(Scene.Shape, Scene.Box.Size, Point, Stop.Position);
		});
		return FReply::Handled();
	}
	FVector2D Anchor = AnchorBefore;
	const FPrismGradientEdit After = PrismGradientLine::DragHandle(Before, Dragged, Scene.Box.Size, Point, !Session->CanEdit(), MouseEvent.IsShiftDown(), Anchor);
	Session->GetView()->LineAnchor = Anchor;
	Session->Drag([&After](FPrismGradientEdit& Gradient)
	{
		Gradient.Stops = After.Stops;
		Gradient.Shape = After.Shape;
	});
	return FReply::Handled();
}

FReply SPrismGradientLine::OnMouseButtonUp(const FGeometry&, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || Dragged == EPrismGradientPart::None)
	{
		return FReply::Unhandled();
	}
	EndDrag();
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismGradientLine::OnMouseCaptureLost(const FCaptureLostEvent&)
{
	EndDrag();
}

void SPrismGradientLine::EndDrag()
{
	const bool bEnd = bDragStarted;
	Dragged = EPrismGradientPart::None;
	DraggedStop = INDEX_NONE;
	bDragStarted = false;
	if (const TSharedPtr<FPrismGradientEditSession> Session = bEnd ? Read().Session : nullptr)
	{
		Session->EndDrag();
	}
}

FCursorReply SPrismGradientLine::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	int32 Stop = INDEX_NONE;
	const EPrismGradientPart Part = Dragged != EPrismGradientPart::None ? Dragged : FindPart(MyGeometry.AbsoluteToLocal(CursorEvent.GetScreenSpacePosition()), Stop);
	switch (Part)
	{
	case EPrismGradientPart::None: return FCursorReply::Unhandled();
	case EPrismGradientPart::Line:
	case EPrismGradientPart::Stop:
		if (const TSharedPtr<FPrismGradientEditSession> Session = Read().Session; Session.IsValid() && !Session->CanEdit())
		{
			return FCursorReply::Cursor(EMouseCursor::SlashedCircle);
		}
		return FCursorReply::Cursor(Part == EPrismGradientPart::Line ? EMouseCursor::Crosshairs : EMouseCursor::Hand);
	default: return FCursorReply::Cursor(EMouseCursor::CardinalCross);
	}
}

FReply SPrismGradientLine::OnKeyDown(const FGeometry&, const FKeyEvent& KeyEvent)
{
	const TSharedPtr<FPrismGradientEditSession> Session = Read().Session;
	if (!Session.IsValid() || (KeyEvent.GetKey() != EKeys::Delete && KeyEvent.GetKey() != EKeys::BackSpace))
	{
		return FReply::Unhandled();
	}
	// Never passed on, not even without a selected stop: the designer would delete the widget.
	if (!Session->IsDragging())
	{
		Session->RemoveStops(Session->GetView()->Selection.Indices);
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
