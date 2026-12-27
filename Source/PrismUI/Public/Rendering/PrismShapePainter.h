#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapeMesh.h"
#include "Rendering/RenderingCommon.h"

class FSlateWindowElementList;
struct FGeometry;

/**
 * Draws one shape and caches its geometry.
 *
 * Every Prism widget that has a background, a track, a thumb or a frame owns one of these: it is the single place
 * where fills, strokes and shadows are turned into draw elements. The mesh is rebuilt only when the description,
 * the size or the scale changes; a paint with unchanged inputs only transforms the cached vertices.
 *
 * Plain C++ on purpose (no UObject, no SWidget), so it can be a member of any Slate widget.
 */
class PRISMUI_API FPrismShapePainter
{
public:
	/** Sets what to draw. Returns true when it differs from the current shape (the caller then invalidates paint). */
	bool SetShape(const FPrismShapeDesc& InDesc);
	const FPrismShapeDesc& GetShape() const { return Desc; }

	/**
	 * Rounds the shape's position to whole device pixels when it is not rotated, so one-pixel strokes and straight
	 * edges stay crisp. On by default.
	 */
	void SetPixelSnapping(bool bInPixelSnapping) { bPixelSnapping = bInPixelSnapping; }
	bool GetPixelSnapping() const { return bPixelSnapping; }

	/**
	 * Adds the shape's draw elements. Returns the highest layer used, so the caller can paint its content above it.
	 * Tint multiplies every colour (pass the widget style's colour and opacity).
	 */
	int32 Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& AllottedGeometry, const FLinearColor& Tint, ESlateDrawEffect DrawEffects) const;

	/** The cached mesh for a size and scale, building it when needed. Exposed for tests and tools. */
	const FPrismShapeMesh& GetMesh(FVector2f Size, float PixelScale) const;

	/** How many times the mesh has been rebuilt. A widget that is not animating should not make this grow. */
	int32 GetBuildCount() const { return BuildCount; }

private:
	void PaintBackgroundBlur(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& AllottedGeometry, float PixelScale, float TintAlpha) const;

	FPrismShapeDesc Desc;
	bool bPixelSnapping = true;

	mutable FPrismShapeMesh Mesh;
	mutable FVector2f BuiltSize = FVector2f::ZeroVector;
	mutable float BuiltScale = 0.f;
	mutable bool bMeshDirty = true;
	mutable int32 BuildCount = 0;

	/** Reused between paints so painting does not allocate. */
	mutable TArray<FSlateVertex> ScratchVertices;
};
