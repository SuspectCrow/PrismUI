#pragma once

#include "CoreMinimal.h"

class SWidget;
class UGameViewportClient;

#if !UE_BUILD_SHIPPING

/**
 * What `Prism.Debug 1` shows in the corner of every game viewport: sizes and scale, the focused widget, the input device,
 * the theme and how many shape meshes are built. Not in Shipping builds.
 */
namespace PrismDebugOverlay
{
	/** Shape meshes built over the last few frames, in every window of the process. */
	struct FMeshCount
	{
		float PerFrame = 0.f;
		uint32 Most = 0;
	};

	/** Shows the overlay in viewports made from now on while Prism.Debug is on. */
	void Startup();
	void Shutdown();

	/** Adds the overlay to the game viewports that lack it, or removes it from all, as Prism.Debug says. */
	void Sync();

	/** A Slate widget as its Blueprint names it. The button inside a Prism control counts as the control. */
	FString DescribeWidget(const SWidget& Slate);

	/** The overlay's text for a viewport of this size, in pixels. */
	FString Describe(const UGameViewportClient& Viewport, FIntPoint ScreenSize, const FMeshCount& Meshes);
}

#endif
