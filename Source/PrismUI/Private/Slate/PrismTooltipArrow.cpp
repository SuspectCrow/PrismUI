#include "Slate/PrismTooltipArrow.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/PrismPath.h"
#include "Rendering/PrismShapeDesc.h"

namespace PrismTooltipArrowPrivate
{
	void AddVertex(TArray<FSlateVertex>& Vertices, const FSlateRenderTransform& Transform, FVector2f Position, const FLinearColor& Color, float Coverage)
	{
		FSlateVertex& Vertex = Vertices.AddZeroed_GetRef();
		Vertex.TexCoords[2] = 1.f;
		Vertex.TexCoords[3] = 1.f;
		Vertex.Position = Transform.TransformPoint(Position);
		Vertex.Color = Color.CopyWithNewOpacity(Color.A * Coverage).ToFColorSRGB();
	}
}

PrismTooltipArrow::FTriangle PrismTooltipArrow::Compute(FVector2f PanelSize, float CornerRadius, EPrismTooltipPlacement Placement, float Along, float Length, float Width, float Inset)
{
	const bool bOnHorizontalEdge = Placement == EPrismTooltipPlacement::Top || Placement == EPrismTooltipPlacement::Bottom;
	const float EdgeLength = bOnHorizontalEdge ? PanelSize.X : PanelSize.Y;
	const float HalfWidth = Width * 0.5f;
	const float Clear = CornerRadius + HalfWidth;
	// A side too short for corners and arrow has it in the middle.
	const float Middle = Clear * 2.f >= EdgeLength ? EdgeLength * 0.5f : FMath::Clamp(Along, Clear, EdgeLength - Clear);

	// The tooltip above its widget has the arrow at its bottom, and so on: out of the panel, away from its middle.
	const bool bFarEdge = Placement == EPrismTooltipPlacement::Top || Placement == EPrismTooltipPlacement::Left;
	const float Edge = bFarEdge ? (bOnHorizontalEdge ? PanelSize.Y : PanelSize.X) : 0.f;
	const float Outward = bFarEdge ? 1.f : -1.f;
	const auto Point = [bOnHorizontalEdge](float AlongEdge, float Across) { return bOnHorizontalEdge ? FVector2f(AlongEdge, Across) : FVector2f(Across, AlongEdge); };

	FTriangle Result;
	Result.BaseStart = Point(Middle - HalfWidth, Edge - Outward * Inset);
	Result.Tip = Point(Middle, Edge + Outward * Length);
	Result.BaseEnd = Point(Middle + HalfWidth, Edge - Outward * Inset);
	return Result;
}

void PrismTooltipArrow::Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry, const FPrismShapeDesc& Panel, EPrismTooltipPlacement Placement, float Along, float Length, float Width, const FLinearColor& Tint)
{
	using namespace PrismTooltipArrowPrivate;

	const FVector2f Size = Geometry.GetLocalSize();
	const float Scale = Geometry.GetAccumulatedRenderTransform().GetMatrix().GetScale().GetVector().X;
	if (Length <= 0.f || Width <= 0.f || Size.X <= 0.f || Size.Y <= 0.f || Scale <= 0.f)
	{
		return;
	}
	const float PixelSize = 1.f / Scale;

	// The panel's own first stroke runs on around the arrow; the fill covers the piece of it the arrow stands on.
	const FPrismStrokeLayer* Stroke = Panel.Strokes.FindByPredicate([](const FPrismStrokeLayer& Layer) { return Layer.IsVisible(); });
	float StrokeWidth = 0.f;
	float StrokeOutside = 0.f;
	if (Stroke)
	{
		switch (Placement)
		{
		case EPrismTooltipPlacement::Bottom: StrokeWidth = Stroke->Widths.Top; break;
		case EPrismTooltipPlacement::Left: StrokeWidth = Stroke->Widths.Right; break;
		case EPrismTooltipPlacement::Right: StrokeWidth = Stroke->Widths.Left; break;
		default: StrokeWidth = Stroke->Widths.Bottom; break;
		}
		StrokeOutside = Stroke->Alignment == EPrismStrokeAlignment::Outside ? StrokeWidth : Stroke->Alignment == EPrismStrokeAlignment::Center ? StrokeWidth * 0.5f : 0.f;
	}
	const float CornerRadius = FMath::Min(FMath::Max(FMath::Max(Panel.CornerRadii.X, Panel.CornerRadii.Y), FMath::Max(Panel.CornerRadii.Z, Panel.CornerRadii.W)), FMath::Min(Size.X, Size.Y) * 0.5f);
	const FTriangle Edges = Compute(Size, CornerRadius, Placement, Along, Length, Width, StrokeWidth * 0.5f - StrokeOutside);
	const FTriangle Ground = Compute(Size, CornerRadius, Placement, Along, Length, FMath::Max(Width - StrokeWidth, 0.f), StrokeWidth - StrokeOutside);

	const FPrismPaint* Fill = Panel.Fills.FindByPredicate([](const FPrismPaint& Paint) { return Paint.IsVisible(); });
	const FVector2f Base = (Edges.BaseStart + Edges.BaseEnd) * 0.5f;
	const FLinearColor FillColor = (Fill ? Fill->Evaluate(Base, Size) : FLinearColor::Transparent) * Tint;
	const FLinearColor StrokeColor = StrokeWidth > 0.f ? Stroke->Paint.Evaluate(Base, Size) * Tint : FillColor;

	FSlateRenderTransform Transform = Geometry.GetAccumulatedRenderTransform();
	// As the panel does, or the two would meet a fraction of a pixel apart.
	const FVector2f Translation(Transform.GetTranslation());
	Transform.SetTranslation(FVector2f(FMath::RoundToFloat(Translation.X), FMath::RoundToFloat(Translation.Y)));

	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	for (const FVector2f& Corner : { Edges.BaseStart, Edges.Tip, Edges.BaseEnd, Ground.BaseEnd, Ground.BaseStart })
	{
		AddVertex(Vertices, Transform, Corner, FillColor, 1.f);
	}
	Indices.Append({ 0, 1, 2, 0, 2, 3, 0, 3, 4 });

	// Without a stroke a line of the fill's colour, one pixel wide, gives the sides their soft edge.
	PrismPath::FStrokeMesh Line;
	PrismPath::Stroke({ Edges.BaseStart, Edges.Tip, Edges.BaseEnd }, /*bClosed*/ false, StrokeWidth > 0.f ? StrokeWidth : PixelSize, PixelSize, /*bRoundCaps*/ false, Line);
	const int32 First = Vertices.Num();
	for (int32 Index = 0; Index < Line.NumVertices(); ++Index)
	{
		AddVertex(Vertices, Transform, Line.Positions[Index], StrokeColor, Line.Alphas[Index]);
	}
	for (const uint32 Index : Line.Indices)
	{
		Indices.Add(static_cast<SlateIndex>(First + Index));
	}
	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, FSlateResourceHandle(), Vertices, Indices, nullptr, 0, 0, ESlateDrawEffect::None);
}
