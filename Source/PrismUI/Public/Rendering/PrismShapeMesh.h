#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/RenderingCommon.h"

/** One vertex of a shape mesh, in the widget's local space. Colours stay linear until paint time. */
struct FPrismMeshVertex
{
	FVector2f Position;
	/** 0..1 across the image for image fills; unused otherwise. */
	FVector2f UV;
	FLinearColor Color;
};

/** Triangles that share one texture, and therefore one draw call. */
struct FPrismMeshSection
{
	/** Null for untextured geometry (colours, gradients, strokes, shadows). */
	TSharedPtr<const FSlateBrush> Brush;
	bool bTile = false;
	TArray<FPrismMeshVertex> Vertices;
	TArray<SlateIndex> Indices;
};

/**
 * Geometry of one shape, split into sections in draw order.
 *
 * A shape without image fills is a single section: shadows, fills and strokes all go into one vertex buffer. With a
 * background blur the drop shadows form a section of their own, because they have to be drawn before the blur.
 */
struct PRISMUI_API FPrismShapeMesh
{
	/** Empties the mesh but keeps its memory, so rebuilding an animated shape does not allocate. */
	void Reset();

	TConstArrayView<FPrismMeshSection> GetSections() const { return MakeArrayView(Sections.GetData(), NumSections); }

	/** Sections [0, NumSectionsBelowBackdrop) are drawn under the background blur, the rest above it. */
	int32 NumSectionsBelowBackdrop = 0;

	int32 GetNumVertices() const;
	int32 GetNumTriangles() const;

	/** Bounding box of every vertex that is not fully transparent. */
	FBox2f ComputeVisibleBounds() const;

	/** Returns the section to append to: the last one when it uses the same texture, a new one otherwise. */
	FPrismMeshSection& AcquireSection(const TSharedPtr<const FSlateBrush>& Brush, bool bTile);

	/** Forces the next AcquireSection to start a new section even when the texture matches. */
	void CloseSection() { bLastSectionClosed = true; }

	/** Where the mesh ends now: what is added after it can be moved with TranslateSince. */
	struct FMark
	{
		int32 Section = 0;
		int32 Vertex = 0;
	};
	FMark GetEndMark() const;

	/** Moves every vertex added after Mark. */
	void TranslateSince(const FMark& Mark, FVector2f Delta);

private:
	TArray<FPrismMeshSection> Sections;
	int32 NumSections = 0;
	bool bLastSectionClosed = false;
};

struct FPrismShapeBuildParams
{
	/** Size of the shape in Slate units (the widget's local size). */
	FVector2f Size = FVector2f::ZeroVector;

	/** Device pixels per Slate unit. Sets the width of the anti-aliasing fringe and how finely curves are cut. */
	float PixelScale = 1.f;
};

/**
 * Turns a shape description into triangles.
 *
 * Edges are anti-aliased with a one-pixel fringe whose alpha falls to zero while its colour stays that of the edge.
 * Because the colour never changes across the fringe, a translucent fill cannot pick up the dark outline that brush
 * based rounded boxes show. Shadows are meshes with per-vertex gaussian coverage: no material, no render target.
 */
class PRISMUI_API FPrismShapeMeshBuilder
{
public:
	static void Build(const FPrismShapeDesc& Desc, const FPrismShapeBuildParams& Params, FPrismShapeMesh& OutMesh);
};
