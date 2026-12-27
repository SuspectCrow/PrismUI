#include "Slate/SPrismSkeleton.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Types/PaintArgs.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SWindow.h"

namespace PrismSkeletonPrivate
{
	constexpr float MinCycleTime = 0.2f;
	/** Larger than any block: the mesh builder caps radii at half the shorter side, which makes a Circle block round. */
	constexpr float CircleRadius = 100000.f;
	/** A cut piece of a triangle has at most this many corners: three, plus one for each of the two cuts. */
	constexpr int32 MaxClipVertices = 5;

	struct FClipVertex
	{
		FVector2f Position;
		float Coverage;
	};

	/** Keeps the part of a convex polygon on one side of a vertical line: X >= Edge when Side is 1, X <= Edge when -1. */
	int32 ClipToVerticalLine(const FClipVertex* In, int32 NumIn, float Edge, float Side, FClipVertex* Out)
	{
		int32 NumOut = 0;
		for (int32 Index = 0; Index < NumIn && NumOut < MaxClipVertices; ++Index)
		{
			const FClipVertex& A = In[Index];
			const FClipVertex& B = In[(Index + 1) % NumIn];
			const float DistanceA = (A.Position.X - Edge) * Side;
			const float DistanceB = (B.Position.X - Edge) * Side;
			if (DistanceA >= 0.f)
			{
				Out[NumOut++] = A;
			}
			if ((DistanceA >= 0.f) != (DistanceB >= 0.f) && NumOut < MaxClipVertices)
			{
				const float Alpha = DistanceA / (DistanceA - DistanceB);
				Out[NumOut++] = { FMath::Lerp(A.Position, B.Position, Alpha), FMath::Lerp(A.Coverage, B.Coverage, Alpha) };
			}
		}
		return NumOut;
	}
}

bool FPrismSkeletonParams::operator==(const FPrismSkeletonParams& Other) const
{
	return Color == Other.Color
		&& HighlightColor == Other.HighlightColor
		&& CornerRadii == Other.CornerRadii
		&& Shape == Other.Shape
		&& Motion == Other.Motion
		&& CycleTime == Other.CycleTime
		&& ShimmerWidth == Other.ShimmerWidth;
}

float PrismSkeleton::PulseAmount(double Time, float CycleTime)
{
	const double Cycle = FMath::Max(CycleTime, PrismSkeletonPrivate::MinCycleTime);
	// Starts at rest, peaks half way, back at rest: a breath, with no jump where one cycle meets the next.
	return static_cast<float>(0.5 - 0.5 * FMath::Cos(UE_DOUBLE_TWO_PI * FMath::Frac(Time / Cycle)));
}

float PrismSkeleton::ShimmerCenter(double Time, float CycleTime, float WindowWidth, float BandWidth)
{
	const double Cycle = FMath::Max(CycleTime, PrismSkeletonPrivate::MinCycleTime);
	const float Travel = FMath::Max(WindowWidth, 0.f) + BandWidth;
	return -BandWidth * 0.5f + static_cast<float>(FMath::Frac(Time / Cycle)) * Travel;
}

bool PrismSkeleton::ComputeShimmerStops(float BlockLeft, float BlockWidth, float BandCenter, float BandWidth, TArray<FPrismPaintStop, TInlineAllocator<4>>& OutStops)
{
	OutStops.Reset();
	if (BlockWidth <= 0.f || BandWidth <= 0.f)
	{
		return false;
	}
	const float Start = (BandCenter - BandWidth * 0.5f - BlockLeft) / BlockWidth;
	const float Middle = (BandCenter - BlockLeft) / BlockWidth;
	const float End = (BandCenter + BandWidth * 0.5f - BlockLeft) / BlockWidth;
	if (End <= 0.f || Start >= 1.f)
	{
		return false;
	}

	// The light's strength at a position: a tent, clear at its ends and full at its centre.
	const auto Strength = [Start, Middle, End](float Position)
	{
		if (Position <= Middle)
		{
			return Middle > Start ? FMath::Clamp((Position - Start) / (Middle - Start), 0.f, 1.f) : 1.f;
		}
		return End > Middle ? FMath::Clamp((End - Position) / (End - Middle), 0.f, 1.f) : 1.f;
	};
	const auto AddStop = [&OutStops, &Strength](float Position)
	{
		FPrismPaintStop Stop;
		Stop.Position = Position;
		Stop.Color = FLinearColor(1.f, 1.f, 1.f, Strength(Position));
		OutStops.Add(Stop);
	};

	AddStop(FMath::Max(Start, 0.f));
	if (Middle > 0.f && Middle < 1.f)
	{
		AddStop(Middle);
	}
	AddStop(FMath::Min(End, 1.f));
	return true;
}

void PrismSkeleton::CutToBand(TConstArrayView<FPrismMeshVertex> Vertices, TConstArrayView<SlateIndex> Indices, float BlockWidth, TConstArrayView<FPrismPaintStop> Stops, PrismPath::FStrokeMesh& Out)
{
	using namespace PrismSkeletonPrivate;

	for (int32 Pair = 0; Pair + 1 < Stops.Num(); ++Pair)
	{
		const float Left = Stops[Pair].Position * BlockWidth;
		const float Right = Stops[Pair + 1].Position * BlockWidth;
		if (Right - Left <= UE_KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const float LeftStrength = Stops[Pair].Color.A;
		const float RightStrength = Stops[Pair + 1].Color.A;
		const float InvWidth = 1.f / (Right - Left);

		for (int32 Corner = 0; Corner + 2 < Indices.Num(); Corner += 3)
		{
			FClipVertex Triangle[3];
			float MinX = TNumericLimits<float>::Max();
			float MaxX = TNumericLimits<float>::Lowest();
			float MaxCoverage = 0.f;
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FPrismMeshVertex& Source = Vertices[Indices[Corner + Index]];
				Triangle[Index] = { Source.Position, Source.Color.A };
				MinX = FMath::Min(MinX, Source.Position.X);
				MaxX = FMath::Max(MaxX, Source.Position.X);
				MaxCoverage = FMath::Max(MaxCoverage, Source.Color.A);
			}
			if (MaxX <= Left || MinX >= Right || MaxCoverage <= 0.f)
			{
				continue;
			}

			FClipVertex Cut[MaxClipVertices];
			FClipVertex Piece[MaxClipVertices];
			int32 NumPiece = ClipToVerticalLine(Triangle, 3, Left, 1.f, Cut);
			NumPiece = ClipToVerticalLine(Cut, NumPiece, Right, -1.f, Piece);
			if (NumPiece < 3)
			{
				continue;
			}
			const uint32 Base = static_cast<uint32>(Out.Positions.Num());
			for (int32 Index = 0; Index < NumPiece; ++Index)
			{
				const float Along = FMath::Clamp((Piece[Index].Position.X - Left) * InvWidth, 0.f, 1.f);
				Out.Positions.Add(Piece[Index].Position);
				Out.Alphas.Add(Piece[Index].Coverage * FMath::Lerp(LeftStrength, RightStrength, Along));
			}
			for (int32 Index = 1; Index + 1 < NumPiece; ++Index)
			{
				Out.Indices.Append({ Base, Base + Index, Base + Index + 1 });
			}
		}
	}
}

FVector2D PrismSkeleton::ComputeDesiredSize(const FVector2D& ContentSize, const FVector2D& MinSize, bool bHasContent)
{
	if (!bHasContent)
	{
		return MinSize;
	}
	return FVector2D(
		ContentSize.X > UE_KINDA_SMALL_NUMBER ? ContentSize.X : MinSize.X,
		ContentSize.Y > UE_KINDA_SMALL_NUMBER ? ContentSize.Y : MinSize.Y);
}

FVector2f PrismSkeleton::ComputeBlockSize(FVector2f RoomSize, EPrismSkeletonShape Shape)
{
	if (Shape == EPrismSkeletonShape::Circle)
	{
		const float Side = FMath::Min(RoomSize.X, RoomSize.Y);
		return FVector2f(Side, Side);
	}
	return RoomSize;
}

FVector4f PrismSkeleton::ComputeBlockRadii(EPrismSkeletonShape Shape, const FVector4f& CornerRadii)
{
	if (Shape == EPrismSkeletonShape::Circle)
	{
		// All four spelled out: FVector4f's one-value constructor sets X only (and W to 1).
		constexpr float R = PrismSkeletonPrivate::CircleRadius;
		return FVector4f(R, R, R, R);
	}
	return CornerRadii;
}

void SPrismSkeleton::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	ChildSlot
	[
		SAssignNew(ContentBox, SBox)
	];
	RefreshShapes();
}

void SPrismSkeleton::SetContent(const TSharedRef<SWidget>& InContent)
{
	ContentBox->SetContent(InContent);
	bHasContent = InContent != SNullWidget::NullWidget;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismSkeleton::SetParams(const FPrismSkeletonParams& InParams)
{
	if (Params == InParams)
	{
		return;
	}
	Params = InParams;
	RefreshShapes();
	Invalidate(EInvalidateWidgetReason::Paint);
	UpdateTimer();
}

void SPrismSkeleton::SetMinSize(const FVector2D& InMinSize)
{
	const FVector2D Clamped = FVector2D::Max(InMinSize, FVector2D::ZeroVector);
	if (MinSize != Clamped)
	{
		MinSize = Clamped;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismSkeleton::SetActive(bool bInActive)
{
	if (bActive == bInActive)
	{
		return;
	}
	bActive = bInActive;
	// Hidden keeps the content's layout, so the block has its size, and takes it out of painting, clicks and focus.
	ContentBox->SetVisibility(bActive ? EVisibility::Hidden : EVisibility::SelfHitTestInvisible);
	Invalidate(EInvalidateWidgetReason::Paint);
	UpdateTimer();
}

void SPrismSkeleton::RefreshShapes()
{
	FPrismShapeDesc Block;
	Block.CornerRadii = PrismSkeleton::ComputeBlockRadii(Params.Shape, Params.CornerRadii);
	Block.Fills.Add(FPrismPaint::MakeSolid(FLinearColor::White));
	BlockPainter.SetShape(Block);
}

void SPrismSkeleton::UpdateTimer()
{
	if (IsAnimating() && !Timer.IsValid())
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismSkeleton::HandleTimer));
	}
}

EActiveTimerReturnType SPrismSkeleton::HandleTimer(double CurrentTime, float DeltaTime)
{
	if (IsAnimating())
	{
		// Paint reads the application's clock itself, so every skeleton on screen shows the same moment.
		Invalidate(EInvalidateWidgetReason::Paint);
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

int32 SPrismSkeleton::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Layer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (!bActive)
	{
		return Layer;
	}

	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	const double Time = Args.GetCurrentTime();

	// The block sits in the middle of the room: all of it, or the largest circle that fits.
	const FVector2f RoomSize = AllottedGeometry.GetLocalSize();
	const FVector2f BlockSize = PrismSkeleton::ComputeBlockSize(RoomSize, Params.Shape);
	const FGeometry BlockGeometry = AllottedGeometry.MakeChild(BlockSize, FSlateLayoutTransform((RoomSize - BlockSize) * 0.5f));

	if (BlockSize.X <= 0.f || BlockSize.Y <= 0.f)
	{
		return Layer;
	}

	FLinearColor BlockColor = Params.Color;
	if (Params.Motion == EPrismSkeletonMotion::Pulse)
	{
		BlockColor = FMath::Lerp(Params.Color, Params.HighlightColor, PrismSkeleton::PulseAmount(Time, Params.CycleTime));
	}
	BlockColor *= Tint;
	const FLinearColor LightColor = Params.HighlightColor * Tint;

	FSlateRenderTransform Transform = BlockGeometry.GetAccumulatedRenderTransform();
	float M00, M01, M10, M11;
	Transform.GetMatrix().GetMatrix(M00, M01, M10, M11);
	const float PixelScale = FMath::Sqrt(FMath::Abs(M00 * M11 - M01 * M10));
	if (PixelScale <= UE_SMALL_NUMBER)
	{
		return Layer;
	}
	if (FMath::IsNearlyZero(M01) && FMath::IsNearlyZero(M10))
	{
		// Whole device pixels, as the shape painter snaps, so the block's straight edges stay crisp.
		const FVector2f Translation(Transform.GetTranslation());
		Transform.SetTranslation(FVector2f(FMath::RoundToFloat(Translation.X), FMath::RoundToFloat(Translation.Y)));
	}

	const TConstArrayView<FPrismMeshSection> Sections = BlockPainter.GetMesh(BlockSize, PixelScale).GetSections();
	if (Sections.Num() != 1 || Sections[0].Brush.IsValid())
	{
		// A white solid shape is one untextured section; anything else is not the block this paint expects.
		return BlockPainter.Paint(OutDrawElements, Layer + 1, BlockGeometry, BlockColor, ESlateDrawEffect::None);
	}
	const FPrismMeshSection& Block = Sections[0];

	LightMesh.Reset();
	if (Params.Motion == EPrismSkeletonMotion::Shimmer)
	{
		// Measured in window pixels, so the one light runs across every block on screen at once.
		const SWindow* Window = OutDrawElements.GetPaintWindow();
		const float WindowWidth = Window ? static_cast<float>(Window->GetSizeInScreen().X) : MyCullingRect.GetSize().X;
		const float BandWidth = Params.ShimmerWidth * BlockGeometry.Scale;
		const float Center = PrismSkeleton::ShimmerCenter(Time, Params.CycleTime, WindowWidth, BandWidth);
		TArray<FPrismPaintStop, TInlineAllocator<4>> Stops;
		if (LightColor.A > 0.f && PrismSkeleton::ComputeShimmerStops(BlockGeometry.GetAbsolutePosition().X, BlockGeometry.GetAbsoluteSize().X, Center, BandWidth, Stops))
		{
			PrismSkeleton::CutToBand(Block.Vertices, Block.Indices, BlockSize.X, Stops, LightMesh);
		}
	}

	const int32 NumBlock = Block.Vertices.Num();
	const int32 NumLight = LightMesh.NumVertices();
	ScratchVertices.SetNumUninitialized(NumBlock + NumLight, EAllowShrinking::No);
	const uint16 PixelSizeX = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(BlockSize.X * PixelScale), 0, 65535));
	const uint16 PixelSizeY = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(BlockSize.Y * PixelScale), 0, 65535));
	const FVector2f InvSize(1.f / BlockSize.X, 1.f / BlockSize.Y);
	// Both meshes are white, varying only in coverage, and an FColor's alpha is linear: the sRGB colour is worked out
	// once and only the alpha changes per vertex.
	const FColor BlockBase = FLinearColor(BlockColor.R, BlockColor.G, BlockColor.B, 1.f).ToFColorSRGB();
	const FColor LightBase = FLinearColor(LightColor.R, LightColor.G, LightColor.B, 1.f).ToFColorSRGB();
	const auto WriteVertex = [&](int32 Index, const FVector2f& Position, const FColor& Base, float Alpha)
	{
		FSlateVertex& Target = ScratchVertices[Index];
		Target.TexCoords[0] = 0.f;
		Target.TexCoords[1] = 0.f;
		Target.TexCoords[2] = 1.f;
		Target.TexCoords[3] = 1.f;
		Target.MaterialTexCoords = Position * InvSize;
		Target.Position = TransformPoint(Transform, Position);
		Target.Color = Base;
		Target.Color.A = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Alpha * 255.f), 0, 255));
		Target.SecondaryColor = FColor(0, 0, 0, 0);
		Target.PixelSize[0] = PixelSizeX;
		Target.PixelSize[1] = PixelSizeY;
	};
	for (int32 Index = 0; Index < NumBlock; ++Index)
	{
		WriteVertex(Index, Block.Vertices[Index].Position, BlockBase, Block.Vertices[Index].Color.A * BlockColor.A);
	}
	for (int32 Index = 0; Index < NumLight; ++Index)
	{
		WriteVertex(NumBlock + Index, LightMesh.Positions[Index], LightBase, LightMesh.Alphas[Index] * LightColor.A);
	}

	// The light's triangles come after the block's, so within the one draw call they are blended over it.
	ScratchIndices.Reset();
	ScratchIndices.Append(Block.Indices);
	for (const uint32 Index : LightMesh.Indices)
	{
		ScratchIndices.Add(static_cast<SlateIndex>(NumBlock + Index));
	}
	FSlateDrawElement::MakeCustomVerts(OutDrawElements, Layer + 1, FSlateResourceHandle(), ScratchVertices, ScratchIndices, nullptr, 0, 0, ESlateDrawEffect::None);
	return Layer + 1;
}

FVector2D SPrismSkeleton::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return PrismSkeleton::ComputeDesiredSize(SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier), MinSize, bHasContent);
}
