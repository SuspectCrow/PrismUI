#include "Styles/PrismSectionStyle.h"

#include "Styles/PrismBuiltInStyles.h"

namespace PrismSectionStylePrivate
{
	/** How strongly the text colour tints the header under the pointer and while it is pressed. */
	constexpr float HoverTint = 0.06f;
	constexpr float PressTint = 0.12f;

	void SetTint(FPrismLookOverride& Override, float Opacity)
	{
		Override.bOverrideFills = true;
		Override.Fills.Reset();
		Override.Fills.Emplace(FPrismColor(FName(TEXT("Text.Primary")), Opacity));
	}
}

FPrismSectionLook::FPrismSectionLook()
{
	// Nothing behind a section at rest; the one being read gets a soft panel, so the eye finds its place.
	Background.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
	Background.Selected.bOverrideFills = true;
	Background.Selected.Fills.Emplace(FPrismColor(FName(TEXT("Surface.Hover"))));
	Background.Transition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

	// A ghost button that does not shrink: the texts over it would stay behind. Its hover fill is the active section's
	// fill, on which it would not show, so it is tinted instead.
	Header = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Ghost);
	Header.Pressed.bOverrideScale = false;
	PrismSectionStylePrivate::SetTint(Header.Hovered, PrismSectionStylePrivate::HoverTint);
	PrismSectionStylePrivate::SetTint(Header.Pressed, PrismSectionStylePrivate::PressTint);
}
