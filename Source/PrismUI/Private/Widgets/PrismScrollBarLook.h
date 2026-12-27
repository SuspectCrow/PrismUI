#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"

class SPrismScrollBar;
class SPrismScrollFrame;
class UPrismTheme;
struct FPrismInteractiveLook;
struct FPrismScrollLook;
struct FPrismShapeAppearance;

/** A widget's scroll settings besides its look: what the Prism Scroll Box, List View and Tile View each expose. */
struct FPrismScrollFrameSettings
{
	EPrismScrollBarVisibility Visibility = EPrismScrollBarVisibility::Always;
	EPrismScrollBarPlacement Placement = EPrismScrollBarPlacement::Beside;
	float Gap = 0.f;
	bool bShowEdges = true;
	bool bRightStick = true;
	float RightStickSpeed = 0.f;
	EOrientation Orientation = Orient_Vertical;
};

/** Hands a scroll look to a Prism scroll bar and its frame: shared by every Prism widget that scrolls. */
namespace PrismScrollBarLook
{
	/** The track and the measurements, resolved with the theme. */
	void ApplyBar(SPrismScrollBar& Bar, const FPrismScrollLook& Look, const UPrismTheme* Theme, EPrismScrollBarVisibility Visibility);

	/** The bar, the edge strips, the bar's placement and the right stick, all at once. The thumb is ApplyThumb's. */
	void ApplyFrame(SPrismScrollFrame& Frame, const FPrismScrollLook& Look, const FPrismScrollFrameSettings& Settings, const UPrismTheme* Theme);

	/** The states the thumb is in: disabled with its widget, hovered while the pointer is on the bar, pressed while dragged. */
	EPrismWidgetState GetThumbStates(const SPrismScrollBar& Bar, bool bEnabled);

	/** The thumb for its current states; with bAnimate it moves there with the look's transition. */
	void ApplyThumb(SPrismScrollBar& Bar, const FPrismInteractiveLook& Thumb, bool bEnabled, const UPrismTheme* Theme, bool bAnimate);

	/**
	 * The edge strip, designed for the top edge, turned to face another edge: 90 is the right edge, 180 the bottom, 270
	 * the left. Gradients and corners turn with it.
	 */
	FPrismShapeAppearance FaceEdge(const FPrismShapeAppearance& TopEdge, int32 RotationDegrees);
}
