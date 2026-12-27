#include "Fill/SPrismColorPad.h"

#include "Fill/PrismHsv.h"
#include "PrismEditorStyle.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

namespace PrismColorPadPrivate
{
	/** Slate blends between two colours in linear light and the eye does not: with this many the difference is not seen. Six hues share it evenly. */
	constexpr int32 Steps = 24;
	constexpr float AreaHandle = 14.f;
	constexpr float TrackHandle = 14.f;
	constexpr float TrackHeight = 10.f;
	constexpr float Ring = 2.f;
	const FVector2D AreaSize(200.0, 180.0);
	const FLinearColor Shade(0.f, 0.f, 0.f, 0.5f);

	/** Colours from left to right. */
	void PaintLine(FSlateWindowElementList& Out, int32 Layer, const FPaintGeometry& Box, const FVector2f& Size, float Radius, TFunctionRef<FLinearColor(float)> ColorAt)
	{
		TArray<FSlateGradientStop> Stops;
		Stops.Reserve(Steps + 1);
		for (int32 Index = 0; Index <= Steps; ++Index)
		{
			const float Share = static_cast<float>(Index) / Steps;
			Stops.Emplace(FVector2f(Size.X * Share, 0.f), ColorAt(Share));
		}
		// Slate names the direction of the bands, not of the blend.
		FSlateDrawElement::MakeGradient(Out, Layer, Box, MoveTemp(Stops), Orient_Vertical, ESlateDrawEffect::None, FVector4f(Radius, Radius, Radius, Radius));
	}

	/**
	 * Colours in both directions, as a mesh with the exact colour at each corner. Black laid over a line of colours would do,
	 * but an alpha has too few steps for the dark end.
	 */
	void PaintArea(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, TFunctionRef<FLinearColor(const FVector2f&)> ColorAt)
	{
		const FSlateRenderTransform& Transform = Geometry.GetAccumulatedRenderTransform();
		const FVector2f Size = FVector2f(Geometry.GetLocalSize());
		constexpr int32 Side = Steps + 1;
		TArray<FSlateVertex> Vertices;
		TArray<SlateIndex> Indices;
		Vertices.Reserve(Side * Side);
		Indices.Reserve(Steps * Steps * 6);
		for (int32 Row = 0; Row < Side; ++Row)
		{
			for (int32 Column = 0; Column < Side; ++Column)
			{
				const FVector2f Place(static_cast<float>(Column) / Steps, static_cast<float>(Row) / Steps);
				Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, Place * Size, FVector2f::ZeroVector, ColorAt(Place).ToFColorSRGB()));
				if (Row < Steps && Column < Steps)
				{
					const SlateIndex First = static_cast<SlateIndex>(Row * Side + Column);
					Indices.Append({ First, static_cast<SlateIndex>(First + 1), static_cast<SlateIndex>(First + Side) });
					Indices.Append({ static_cast<SlateIndex>(First + 1), static_cast<SlateIndex>(First + Side + 1), static_cast<SlateIndex>(First + Side) });
				}
			}
		}
		FSlateDrawElement::MakeCustomVerts(Out, Layer, FSlateResourceHandle(), Vertices, Indices, nullptr, 0, 0);
	}
}

SPrismColorPad::~SPrismColorPad()
{
	Finish();
}

void SPrismColorPad::Pick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2f Size = FVector2f(Geometry.GetLocalSize());
	if (Size.X > 0.f && Size.Y > 0.f)
	{
		const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) / Size;
		Args.Set(FVector2f(FMath::Clamp(Place.X, 0.f, 1.f), FMath::Clamp(Place.Y, 0.f, 1.f)));
	}
}

void SPrismColorPad::Finish()
{
	if (bDragging)
	{
		bDragging = false;
		Args.End();
	}
}

FReply SPrismColorPad::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || bDragging)
	{
		return FReply::Unhandled();
	}
	bDragging = true;
	Args.Begin();
	Pick(Geometry, Event);
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SPrismColorPad::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bDragging)
	{
		return FReply::Unhandled();
	}
	Pick(Geometry, Event);
	return FReply::Handled();
}

FReply SPrismColorPad::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	if (!bDragging || Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	Finish();
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismColorPad::OnMouseCaptureLost(const FCaptureLostEvent&)
{
	Finish();
}

int32 SPrismColorPad::PaintHandle(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer, const FLinearColor& Color, float Size) const
{
	using namespace PrismColorPadPrivate;
	const TOptional<FVector2f> Place = Args.Get();
	if (!Place.IsSet())
	{
		return Layer;
	}
	const FVector2f Center = FVector2f(Geometry.GetLocalSize()) * *Place;
	const auto PaintDisc = [&](float Diameter, const FLinearColor& Tint)
	{
		const FVector2f Box(Diameter, Diameter);
		FSlateDrawElement::MakeBox(Out, ++Layer, Geometry.ToPaintGeometry(Box, FSlateLayoutTransform(Center - Box * 0.5f)), PrismEditorStyle::GetBrush(PrismEditorStyle::Dot),
			ESlateDrawEffect::None, Tint);
	};
	PaintDisc(Size + 1.f, Shade);
	PaintDisc(Size, FLinearColor::White);
	PaintDisc(Size - Ring - Ring, Color);
	return Layer;
}

void SPrismColorArea::Construct(const FArguments&, TFunction<const FPrismHsv&()> InGetColor, FPrismPadArgs InPad)
{
	GetColor = MoveTemp(InGetColor);
	Args = MoveTemp(InPad);
	SetCursor(EMouseCursor::Crosshairs);
	SetClipping(EWidgetClipping::Inherit);
}

FVector2D SPrismColorArea::ComputeDesiredSize(float) const
{
	return PrismColorPadPrivate::AreaSize;
}

int32 SPrismColorArea::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	using namespace PrismColorPadPrivate;
	const FPrismHsv Color = GetColor();
	PaintArea(Out, Layer, Geometry, [&Color](const FVector2f& Place) { return FPrismHsv{ Color.Hue, Place.X, 1.f - Place.Y }.ToColor(); });
	return PaintHandle(Geometry, Out, Layer, Color.ToColor(), AreaHandle);
}

void SPrismColorTrack::Construct(const FArguments& InArgs, TFunction<FLinearColor(float)> InColorAt, FPrismPadArgs InPad)
{
	bChecker = InArgs._bChecker;
	ColorAt = MoveTemp(InColorAt);
	Args = MoveTemp(InPad);
}

FVector2D SPrismColorTrack::ComputeDesiredSize(float) const
{
	return FVector2D(PrismColorPadPrivate::AreaSize.X, PrismColorPadPrivate::TrackHandle);
}

int32 SPrismColorTrack::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	using namespace PrismColorPadPrivate;
	const FVector2f Full = FVector2f(Geometry.GetLocalSize());
	const FVector2f Size(Full.X, FMath::Min(Full.Y, TrackHeight));
	const FPaintGeometry Box = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2f(0.f, (Full.Y - Size.Y) * 0.5f)));
	const float Radius = bChecker ? 0.f : Size.Y * 0.5f;
	if (bChecker)
	{
		FSlateDrawElement::MakeBox(Out, Layer, Box, FAppStyle::GetBrush("Checkerboard"));
		++Layer;
	}
	PaintLine(Out, Layer, Box, Size, Radius, ColorAt);
	const TOptional<FVector2f> Place = Args.Get();
	return PaintHandle(Geometry, Out, Layer, Place.IsSet() ? ColorAt(Place->X).CopyWithNewOpacity(1.f) : FLinearColor::White, TrackHandle);
}
