#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;

/**
 * Image fills cut into three columns and three rows. The outer ones keep their size, the middle ones stretch, so a frame's
 * corners look the same on a shape of any size. The cells are clipped to the shape's outline as every image fill is.
 */
namespace PrismMeshBuild
{
	namespace
	{
		/** Further than any shape reaches. */
		constexpr float Outside = 1.e6f;

		/** One axis: where the four lines lie on the shape and in the image (0..1). */
		struct FSliceAxis
		{
			float Lines[4];
			float UVs[4];

			FSliceAxis(float Size, float ImageSize, float Near, float Far, float Scale)
				: Lines{ 0.f, Near * Scale, Size - Far * Scale, Size }
				, UVs{ 0.f, Near / ImageSize, 1.f - Far / ImageSize, 1.f }
			{
			}

			float GetLength(int32 Cell) const { return Lines[Cell + 1] - Lines[Cell]; }

			float ToUV(int32 Cell, float Position) const
			{
				return UVs[Cell] + (UVs[Cell + 1] - UVs[Cell]) * (Position - Lines[Cell]) / GetLength(Cell);
			}

			/** Where a cell begins and ends. The soft edge lies half a pixel outside the shape, so the outermost cells go on. */
			float GetStart(int32 Cell) const { return Cell == 0 || (Cell == 1 && IsEmpty(0)) || (Cell == 2 && IsEmpty(0) && IsEmpty(1)) ? -Outside : Lines[Cell]; }
			float GetEnd(int32 Cell) const { return Cell == 2 || (Cell == 1 && IsEmpty(2)) || (Cell == 0 && IsEmpty(1) && IsEmpty(2)) ? Outside : Lines[Cell + 1]; }

			bool IsEmpty(int32 Cell) const { return GetLength(Cell) <= UE_KINDA_SMALL_NUMBER; }
		};
	}

	void AddNineSliceFill(FContext& Context, const FPrismPaint& Paint, FVector2f ImageSize, const FLinearColor& Tint)
	{
		// Two margins cannot take more than the image has.
		const auto FitImage = [](float& Near, float& Far, float Available)
		{
			if (Near + Far > Available)
			{
				const float Share = Available / (Near + Far);
				Near *= Share;
				Far *= Share;
			}
		};
		FMargin Slice = Paint.Slice;
		FitImage(Slice.Left, Slice.Right, ImageSize.X);
		FitImage(Slice.Top, Slice.Bottom, ImageSize.Y);

		// One scale for all four corners, as CSS has it: a narrow shape does not squash them.
		float Scale = 1.f;
		if (Slice.Left + Slice.Right > Context.Size.X)
		{
			Scale = Context.Size.X / (Slice.Left + Slice.Right);
		}
		if ((Slice.Top + Slice.Bottom) * Scale > Context.Size.Y)
		{
			Scale = Context.Size.Y / (Slice.Top + Slice.Bottom);
		}
		const FSliceAxis Columns(Context.Size.X, ImageSize.X, Slice.Left, Slice.Right, Scale);
		const FSliceAxis Rows(Context.Size.Y, ImageSize.Y, Slice.Top, Slice.Bottom, Scale);

		const int32 CornerSegments = ComputeCornerSegments((Context.Shape.GetMaxRadius() + Context.HalfPixel) * Context.PixelScale);
		FContour Body, Fringe;
		BuildContour(Context.Shape.Offset(-Context.HalfPixel), CornerSegments, nullptr, Body);
		BuildContour(Context.Shape.Offset(Context.HalfPixel), CornerSegments, nullptr, Fringe);

		FWriter Writer(Context.Mesh.AcquireSection(Paint.Brush, false));
		FPolygon Column, Cell, Scratch;
		// Each part lies in one cell, where the image is not bent.
		const auto AddClipped = [&](const FPolygon& Polygon, auto&& AlphaAt)
		{
			const FBox2f Bounds(Polygon.GetData(), Polygon.Num());
			for (int32 X = 0; X < 3; ++X)
			{
				if (Columns.IsEmpty(X) || Bounds.Max.X <= Columns.GetStart(X) || Bounds.Min.X >= Columns.GetEnd(X))
				{
					continue;
				}
				ClipPolygon(Polygon, FVector2f(1.f, 0.f), Columns.GetStart(X), Scratch);
				ClipPolygon(Scratch, FVector2f(-1.f, 0.f), -Columns.GetEnd(X), Column);
				for (int32 Y = 0; Y < 3; ++Y)
				{
					if (Rows.IsEmpty(Y) || Bounds.Max.Y <= Rows.GetStart(Y) || Bounds.Min.Y >= Rows.GetEnd(Y))
					{
						continue;
					}
					ClipPolygon(Column, FVector2f(0.f, 1.f), Rows.GetStart(Y), Scratch);
					ClipPolygon(Scratch, FVector2f(0.f, -1.f), -Rows.GetEnd(Y), Cell);
					Writer.AddConvexPolygon(Cell, [&](FVector2f Point, FLinearColor& OutColor, FVector2f& OutUV)
					{
						OutColor = WithAlpha(Tint, Tint.A * AlphaAt(Point));
						OutUV = FVector2f(Columns.ToUV(X, Point.X), Rows.ToUV(Y, Point.Y));
					});
				}
			}
		};

		FPolygon Polygon;
		Polygon.Append(Body.Points);
		AddClipped(Polygon, [](FVector2f) { return 1.f; });

		// The soft edge, a triangle at a time: over one the alpha is a plane, so a cut through it stays exact.
		const auto AddSoftTriangle = [&](FVector2f A, float AlphaA, FVector2f B, float AlphaB, FVector2f C, float AlphaC)
		{
			const float Area = FVector2f::CrossProduct(B - A, C - A);
			if (FMath::Abs(Area) < 1.e-6f)
			{
				return;
			}
			Polygon.Reset();
			Polygon.Append({ A, B, C });
			AddClipped(Polygon, [=](FVector2f Point)
			{
				const float ShareB = FVector2f::CrossProduct(Point - A, C - A) / Area;
				const float ShareC = FVector2f::CrossProduct(B - A, Point - A) / Area;
				return FMath::Clamp(AlphaA + (AlphaB - AlphaA) * ShareB + (AlphaC - AlphaA) * ShareC, 0.f, 1.f);
			});
		};
		for (int32 Index = 0; Index < Body.Num(); ++Index)
		{
			const int32 Next = (Index + 1) % Body.Num();
			AddSoftTriangle(Body.Points[Index], 1.f, Body.Points[Next], 1.f, Fringe.Points[Next], 0.f);
			AddSoftTriangle(Body.Points[Index], 1.f, Fringe.Points[Next], 0.f, Fringe.Points[Index], 0.f);
		}
	}
}
