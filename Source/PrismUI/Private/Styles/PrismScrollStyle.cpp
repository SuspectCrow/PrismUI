#include "Styles/PrismScrollStyle.h"

namespace PrismScrollStylePrivate
{
	/** The track is a faint groove: the thumb is what the eye should find. */
	constexpr float TrackOpacity = 0.4f;
	constexpr float DisabledThumbOpacity = 0.5f;
	constexpr float EdgeShadowOpacity = 0.35f;
}

FPrismScrollLook::FPrismScrollLook()
{
	const FPrismCornerRadius Pill(FName(TEXT("Radius.Full")));
	Track = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Border"))), Pill);
	Track.Opacity = PrismScrollStylePrivate::TrackOpacity;

	// Each step gains contrast with the background, in the dark theme and in the light one alike.
	Thumb.Normal.Shape = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Border.Strong"))), Pill);
	Thumb.Hovered.bOverrideFills = true;
	Thumb.Hovered.Fills.Emplace(FPrismColor(FName(TEXT("Text.Disabled"))));
	Thumb.Pressed.bOverrideFills = true;
	Thumb.Pressed.Fills.Emplace(FPrismColor(FName(TEXT("Text.Secondary"))));
	Thumb.Disabled.bOverrideOpacity = true;
	Thumb.Disabled.Opacity = PrismScrollStylePrivate::DisabledThumbOpacity;
	Thumb.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));

	// The theme's shadow colour at the edge, gone at the strip's inner end.
	EdgeShadow.Fills.Add(FPrismFill::MakeLinearGradient(180.f,
		FPrismColor(FName(TEXT("Shadow")), PrismScrollStylePrivate::EdgeShadowOpacity),
		FPrismColor(FName(TEXT("Shadow")), 0.f)));
}
