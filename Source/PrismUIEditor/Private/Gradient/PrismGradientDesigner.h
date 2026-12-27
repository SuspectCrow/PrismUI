#pragma once

#include "CoreMinimal.h"

class FPrismGradientEditSession;
class UWidget;
struct FGeometry;
struct FPrismGradientBox;

/** Puts the line of the open gradient window (SPrismGradientLine) on the selected widget in the UMG designer. */
namespace PrismGradientDesigner
{
	void Startup();
	void Shutdown();

	/** The session's gradient is one that Widget draws over its whole box: a fill, a stroke or a text gradient of its own look. */
	bool IsOn(const FPrismGradientEditSession& Session, const UWidget& Widget);
	/** The box the session's gradient spans, in Surface's space. Both geometries are from one frame. */
	FPrismGradientBox MakeBox(const FPrismGradientEditSession& Session, const FGeometry& Widget, const FGeometry& Surface);
}
