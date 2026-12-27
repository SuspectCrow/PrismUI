#include "Styles/PrismSelectStyle.h"

#include "Styles/PrismBuiltInStyles.h"
#include "Widgets/PrismTooltip.h"

namespace PrismSelectStylePrivate
{
	FPrismColor Token(const TCHAR* Name)
	{
		return FPrismColor(FName(Name));
	}
}

FPrismSelectLook::FPrismSelectLook()
{
	using namespace PrismSelectStylePrivate;

	// The header is a field, not a button: the outline button's look without the press shrink, on the same surface
	// as a Prism Text Input so the two read as fields of one form.
	Header = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Outline);
	Header.Normal.Shape.Fills.Reset();
	Header.Normal.Shape.Fills.Emplace(Token(TEXT("Surface")));
	Header.Pressed.bOverrideScale = false;

	// A raised panel: the elevated surface, a thin border and a medium shadow.
	Panel = FPrismShapeAppearance::MakeSolid(Token(TEXT("Surface.Elevated")), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
	FPrismStroke Border(Token(TEXT("Border")), 1.f, EPrismStrokeAlignment::Inside);
	Border.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	Panel.Strokes.Add(Border);
	Panel.ShadowPreset = TEXT("Shadow.Md");

	// A row: no fill at rest, the hover fill while highlighted, primary text while chosen.
	Entry.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Sm")));
	Entry.Normal.bSetContentColor = true;
	Entry.Normal.ContentColor = Token(TEXT("Text.Primary"));
	Entry.Hovered.bOverrideFills = true;
	Entry.Hovered.Fills.Emplace(Token(TEXT("Surface.Hover")));
	Entry.Selected.bOverrideContentColor = true;
	Entry.Selected.ContentColor = Token(TEXT("Primary"));
	Entry.Disabled.bOverrideContentColor = true;
	Entry.Disabled.ContentColor = Token(TEXT("Text.Disabled"));
	Entry.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));
}
