#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapeMesh.h"
#include "Slate/PrismBarGeometry.h"

class FSlateWindowElementList;
struct FGeometry;

/** One arc of a ring. Angles are in radians, clockwise from the top; a negative Sweep goes the other way. */
struct FPrismRingArc
{
	float Start = 0.f;
	float Sweep = 0.f;
	/** Of the middle of the line. */
	float Radius = 0.f;
	float Width = 0.f;
	/** All the way round: a line without ends. */
	bool bClosed = false;
};

/**
 * Draws a progress bar as a ring: the bar, bent into a circle that starts at the top.
 *
 * Segments, gaps, padding and the cut at the value are the bar's own (PrismBarGeometry). Track, buffer and fill are one
 * draw call. The geometry is built again only after MarkDirty or in another size or scale. Of the three shapes it takes the
 * colour and gradient fills, the opacity, and from the corner radius whether the ends are round.
 */
class PRISMUI_API FPrismProgressRing
{
public:
	/** What to draw. Only for the length of one call. */
	struct FContent
	{
		const FPrismProgressLayout& Layout;
		const FPrismShapeDesc& Track;
		const FPrismShapeDesc& Fill;
		const FPrismShapeDesc& Buffer;
		float Percent = 0.f;
		float BufferPercent = 0.f;
		bool bIndeterminate = false;
		/** One turn of the indeterminate piece for each 1. */
		float Phase = 0.f;
	};

	typedef TArray<FPrismRingArc, TInlineAllocator<16>> FArcs;

	void MarkDirty() { bDirty = true; }
	void Paint(const FContent& Content, const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Tint) const;

	/** The arcs a range (0..1 from the top) is drawn as. */
	static void ComputeArcs(const FPrismProgressLayout& Layout, float Diameter, float From, float To, const FMargin& Padding, FArcs& OutArcs);

	/** The whole ring in a box of Diameter by Diameter. */
	static void Build(const FContent& Content, float Diameter, float PixelScale, FPrismMeshSection& OutMesh);

private:
	mutable FPrismMeshSection Mesh;
	mutable float BuiltDiameter = 0.f;
	mutable float BuiltScale = 0.f;
	mutable bool bDirty = true;
	/** Reused between paints so painting does not allocate. */
	mutable TArray<FSlateVertex> ScratchVertices;
};
