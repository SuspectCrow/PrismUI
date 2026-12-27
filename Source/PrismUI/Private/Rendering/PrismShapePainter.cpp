#include "Rendering/PrismShapePainter.h"

#include "Core/PrismStats.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformMisc.h"
#include "Layout/Clipping.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Textures/SlateShaderResource.h"

namespace PrismShapePainterPrivate
{
	/** Largest blur kernel the engine's blur pass accepts (same limit as SBackgroundBlur's default). */
	constexpr int32 MaxBlurKernelSize = 255;

	/**
	 * A change of scale below this share does not rebuild the mesh. Scale only sets the width of the anti-aliasing
	 * fringe and how finely curves are cut, and a hover animation that scales a button by a few percent should not
	 * rebuild its geometry every frame.
	 */
	constexpr float ScaleRebuildTolerance = 0.1f;
}

bool FPrismShapePainter::SetShape(const FPrismShapeDesc& InDesc)
{
	if (Desc == InDesc)
	{
		return false;
	}
	Desc = InDesc;
	bMeshDirty = true;
	return true;
}

const FPrismShapeMesh& FPrismShapePainter::GetMesh(FVector2f Size, float PixelScale) const
{
	const bool bScaleChanged = BuiltScale <= 0.f || FMath::Abs(PixelScale / BuiltScale - 1.f) > PrismShapePainterPrivate::ScaleRebuildTolerance;
	if (bMeshDirty || bScaleChanged || !BuiltSize.Equals(Size, 0.01f))
	{
		FPrismShapeBuildParams Params;
		Params.Size = Size;
		Params.PixelScale = PixelScale;
		FPrismShapeMeshBuilder::Build(Desc, Params, Mesh);
		BuiltSize = Size;
		BuiltScale = PixelScale;
		bMeshDirty = false;
		++BuildCount;
	}
	return Mesh;
}

int32 FPrismShapePainter::Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& AllottedGeometry, const FLinearColor& Tint, ESlateDrawEffect DrawEffects) const
{
	PRISM_SCOPE_CYCLE(STAT_PrismShapePaint, "PrismUI.ShapePaint");
	INC_DWORD_STAT(STAT_PrismShapePaints);
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	if (Size.X <= 0.f || Size.Y <= 0.f || Tint.A <= 0.f || !Desc.HasAnythingToDraw())
	{
		return LayerId;
	}

	FSlateRenderTransform Transform = AllottedGeometry.GetAccumulatedRenderTransform();
	float M00, M01, M10, M11;
	Transform.GetMatrix().GetMatrix(M00, M01, M10, M11);
	const float PixelScale = FMath::Sqrt(FMath::Abs(M00 * M11 - M01 * M10));
	if (PixelScale <= UE_SMALL_NUMBER)
	{
		return LayerId;
	}

	if (bPixelSnapping && FMath::IsNearlyZero(M01) && FMath::IsNearlyZero(M10))
	{
		// GetTranslation returns FVector2D whatever the transform's own precision is.
		const FVector2f Translation(Transform.GetTranslation());
		Transform.SetTranslation(FVector2f(FMath::RoundToFloat(Translation.X), FMath::RoundToFloat(Translation.Y)));
	}

	const FPrismShapeMesh& BuiltMesh = GetMesh(Size, PixelScale);
	const TConstArrayView<FPrismMeshSection> Sections = BuiltMesh.GetSections();

	const uint16 PixelSizeX = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(Size.X * PixelScale), 0, 65535));
	const uint16 PixelSizeY = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(Size.Y * PixelScale), 0, 65535));
	const FVector2f InvSize(1.f / Size.X, 1.f / Size.Y);

	int32 Layer = LayerId;
	bool bBlurPainted = Desc.BackgroundBlur <= 0.f;

	for (int32 SectionIndex = 0; SectionIndex <= Sections.Num(); ++SectionIndex)
	{
		if (!bBlurPainted && SectionIndex == BuiltMesh.NumSectionsBelowBackdrop)
		{
			PaintBackgroundBlur(OutDrawElements, Layer, AllottedGeometry, PixelScale, Tint.A);
			++Layer;
			bBlurPainted = true;
		}
		if (SectionIndex == Sections.Num())
		{
			break;
		}

		const FPrismMeshSection& Section = Sections[SectionIndex];
		if (Section.Indices.Num() == 0)
		{
			continue;
		}

		// An invalid handle draws with the white texture, which is what untextured geometry wants.
		FSlateResourceHandle ResourceHandle;
		FVector2f UVStart = FVector2f::ZeroVector;
		FVector2f UVSize = FVector2f::UnitVector;
		if (Section.Brush.IsValid() && FSlateApplication::IsInitialized())
		{
			ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Section.Brush);
			if (const FSlateShaderResourceProxy* Proxy = ResourceHandle.GetResourceProxy())
			{
				// Atlased textures occupy part of a bigger texture.
				UVStart = Proxy->StartUV;
				UVSize = Proxy->SizeUV;
			}
			const FBox2f Region = Section.Brush->GetUVRegion();
			if (Region.bIsValid)
			{
				UVStart += Region.Min * UVSize;
				UVSize *= Region.GetSize();
			}
		}

		const int32 NumVertices = Section.Vertices.Num();
		ScratchVertices.SetNumUninitialized(NumVertices, EAllowShrinking::No);
		for (int32 Index = 0; Index < NumVertices; ++Index)
		{
			const FPrismMeshVertex& Source = Section.Vertices[Index];
			FSlateVertex& Target = ScratchVertices[Index];
			const FVector2f UV = UVStart + Source.UV * UVSize;
			Target.TexCoords[0] = UV.X;
			Target.TexCoords[1] = UV.Y;
			Target.TexCoords[2] = 1.f;
			Target.TexCoords[3] = 1.f;
			Target.MaterialTexCoords = Source.Position * InvSize;
			Target.Position = TransformPoint(Transform, Source.Position);
			// Slate vertex colours are sRGB encoded; the vertex shader decodes them.
			Target.Color = (Source.Color * Tint).ToFColorSRGB();
			Target.SecondaryColor = FColor(0, 0, 0, 0);
			Target.PixelSize[0] = PixelSizeX;
			Target.PixelSize[1] = PixelSizeY;
		}

		const ESlateBatchDrawFlag BatchFlags = Section.bTile ? (ESlateBatchDrawFlag::TileU | ESlateBatchDrawFlag::TileV) : ESlateBatchDrawFlag::None;
		FSlateDrawElement::MakeCustomVerts(OutDrawElements, Layer, ResourceHandle, ScratchVertices, Section.Indices, nullptr, 0, 0, DrawEffects, BatchFlags);
		++Layer;
	}

	return FMath::Max(Layer - 1, LayerId);
}

void FPrismShapePainter::PaintBackgroundBlur(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& AllottedGeometry, float PixelScale, float TintAlpha) const
{
	using namespace PrismShapePainterPrivate;

	if (!FPlatformMisc::SupportsBackbufferSampling())
	{
		// No blur on this platform: the shape's fills are still drawn and act as the fallback.
		return;
	}

	// Figma's blur radius is twice the gaussian's standard deviation; the engine's blur pass takes the deviation in
	// device pixels. Fading the widget fades the blur with it.
	const float Strength = Desc.BackgroundBlur * 0.5f * PixelScale * Desc.Opacity * TintAlpha;
	if (Strength <= 0.f)
	{
		return;
	}

	const FSlateRect RenderBoundingRect = AllottedGeometry.GetRenderBoundingRect();
	const FPaintGeometry PaintGeometry(RenderBoundingRect.GetTopLeft(), RenderBoundingRect.GetSize(), AllottedGeometry.GetAccumulatedLayoutTransform().GetScale());

	int32 RenderTargetWidth = FMath::RoundToInt32(RenderBoundingRect.GetSize().X);
	int32 RenderTargetHeight = FMath::RoundToInt32(RenderBoundingRect.GetSize().Y);

	// Same kernel and downsample rules as SBackgroundBlur, so the two look alike at the same strength.
	int32 KernelSize = FMath::RoundToInt32(Strength * 3.f);
	int32 DownsampleAmount = 0;
	if (KernelSize > 9)
	{
		DownsampleAmount = KernelSize >= 64 ? (KernelSize >= 96 ? 4 : 3) : 2;
		KernelSize /= DownsampleAmount;
	}
	if (KernelSize % 2 == 0)
	{
		++KernelSize;
	}
	KernelSize = FMath::Clamp(KernelSize, 3, MaxBlurKernelSize);

	float ComputedStrength = FMath::Max(0.5f, Strength);
	if (DownsampleAmount > 0)
	{
		RenderTargetWidth = FMath::DivideAndRoundUp(RenderTargetWidth, DownsampleAmount);
		RenderTargetHeight = FMath::DivideAndRoundUp(RenderTargetHeight, DownsampleAmount);
		ComputedStrength /= static_cast<float>(DownsampleAmount);
	}
	if (RenderTargetWidth <= 0 || RenderTargetHeight <= 0)
	{
		return;
	}

	// Radii that do not fit are scaled down together, like the mesh does, so blur and fill share one outline.
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	FVector4f Radii = Desc.CornerRadii;
	if (Desc.bCutCorners)
	{
		// The engine's blur knows only arcs. The largest one inside a cut touches its middle, so no blur shows beyond it.
		constexpr float ArcInsideCut = 1.7071f;
		Radii *= ArcInsideCut;
	}
	const float MaxRadius = FMath::Min(Size.X, Size.Y) * 0.5f;
	Radii.X = FMath::Clamp(Radii.X, 0.f, MaxRadius);
	Radii.Y = FMath::Clamp(Radii.Y, 0.f, MaxRadius);
	Radii.Z = FMath::Clamp(Radii.Z, 0.f, MaxRadius);
	Radii.W = FMath::Clamp(Radii.W, 0.f, MaxRadius);

	// The engine rounds the corners in the pixels of the downsampled picture, but does not scale the radii to it.
	const float RadiusScale = PixelScale / static_cast<float>(FMath::Max(DownsampleAmount, 1));

	OutDrawElements.PushClip(FSlateClippingZone(AllottedGeometry));
	FSlateDrawElement::MakePostProcessBlur(
		OutDrawElements,
		LayerId,
		PaintGeometry,
		FVector4f(static_cast<float>(KernelSize), ComputedStrength, static_cast<float>(RenderTargetWidth), static_cast<float>(RenderTargetHeight)),
		DownsampleAmount,
		Radii * RadiusScale);
	OutDrawElements.PopClip();
}
