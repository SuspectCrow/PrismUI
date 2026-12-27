#pragma once

#include "CoreMinimal.h"

/**
 * One section of scrolled content as it was measured: where it starts and ends along the scroll direction, in content
 * units (0 is the start of the content, so the numbers do not change while the content scrolls).
 */
struct PRISMUI_API FPrismSectionSpan
{
	float Start = 0.f;
	float End = 0.f;

	/** The section this one sits in, as an index into the same list, or INDEX_NONE at the top level. Parents come first. */
	int32 Parent = INDEX_NONE;

	/** False for a section that is not laid out (collapsed, or not built yet): it is never active and cannot be scrolled to. */
	bool bMeasured = true;
};

/** Where scrolled content is, in content units. */
struct PRISMUI_API FPrismScrollView
{
	/** How far the content is scrolled: the content position at the start (top or left) of the view. */
	float Offset = 0.f;

	/** The furthest Offset the content can scroll to; 0 when it fits. */
	float MaxOffset = 0.f;

	/** The length of the whole content. */
	float ContentLength = 0.f;
};

/**
 * The rules of a scroll box's sections, without any widget: which section the reader is in, and where to scroll to
 * show one. Prism Scroll Box measures its Prism Sections and asks these.
 */
namespace PrismScrollSections
{
	/** How far a position may be off and still count as reached: layout rounds to fractions of a unit. */
	inline constexpr float Tolerance = 0.5f;

	/**
	 * Where the reading line is, in content units. It is LineOffset past the start of the view, so a section scrolled
	 * to (see GetTargetOffset) is on it. Sections near the end may start too late to ever reach it: from the last
	 * offset that brings a section's start to the line, the line moves on down the view and reaches the end of the
	 * content when the content can scroll no further, so each of those sections is on the line for a stretch of the
	 * scroll, the last one at the end.
	 */
	PRISMUI_API float GetReadingLine(TConstArrayView<FPrismSectionSpan> Sections, const FPrismScrollView& View, float LineOffset);

	/**
	 * The active section: the last one, at any depth, whose start the reading line (GetReadingLine) has passed. It stays
	 * active past its own end until the next one starts, so the space after a sub-section does not hand the reading back
	 * to its parent. Before the first section, the first one is. INDEX_NONE only when no section is measured.
	 */
	PRISMUI_API int32 FindActive(TConstArrayView<FPrismSectionSpan> Sections, const FPrismScrollView& View, float LineOffset);

	/** The deepest section with this position (in content units) between its start and its end, or INDEX_NONE between sections. */
	PRISMUI_API int32 FindAt(TConstArrayView<FPrismSectionSpan> Sections, float Position);

	/** The offset that puts the section's start LineOffset past the start of the view, as close as the content allows. */
	PRISMUI_API float GetTargetOffset(const FPrismSectionSpan& Section, const FPrismScrollView& View, float LineOffset);

	/** How many sections the section sits in: 0 at the top level. */
	PRISMUI_API int32 GetDepth(TConstArrayView<FPrismSectionSpan> Sections, int32 Index);

	/** The top-level section the section sits in, or the section itself at the top level. */
	PRISMUI_API int32 GetTopLevel(TConstArrayView<FPrismSectionSpan> Sections, int32 Index);

	/** The number of the section's top-level section among the top-level sections (0 for the first), or INDEX_NONE. */
	PRISMUI_API int32 GetTopLevelNumber(TConstArrayView<FPrismSectionSpan> Sections, int32 Index);

	/** The index of the top-level section with that number, or INDEX_NONE. */
	PRISMUI_API int32 FindTopLevelByNumber(TConstArrayView<FPrismSectionSpan> Sections, int32 Number);
}
